#include "StdAfx.h"
#include "memory_remote.h"
#include "connection_string.h"
#include "winhttp_transport.h"
#include "logging.h"

namespace mem_engine
{
	using namespace except ;

	namespace
	{
		//! "host:port" from "http://host:port/api/v1", for messages.
		wstring host_and_port(const wstring &base_url)
		{
			wstring rest = base_url ;
			const size_t scheme = rest.find(L"://") ;
			if (scheme != wstring::npos)
			{
				rest = rest.substr(scheme + 3) ;
			}
			return rest.substr(0, rest.find(L'/')) ;
		}

		wstring number_text(long number)
		{
			std::wostringstream out ;
			out << number ;
			return out.str() ;
		}

		//! "http://host:port" from "http://host:port/api/v1", for messages.
		wstring server_address(const wstring &base_url)
		{
			const size_t scheme = base_url.find(L"://") ;
			const size_t path = base_url.find(L'/', scheme == wstring::npos ? 0 : scheme + 3) ;
			return base_url.substr(0, path) ;
		}

		CString with_text(UINT format_id, const wstring &text)
		{
			CString result = R2TS(format_id) ;
			result.Replace(_T("%1"), text.c_str()) ;
			return result ;
		}

		//! The technical detail of a failed write, for felix.log: the HTTP
		//! status and the server's code and message, or the WinHTTP error.
		void log_write_failure(const char *what, CException &e)
		{
			logging::log_error(what) ;
			if (memory_serves_error *server = dynamic_cast<memory_serves_error*>(&e))
			{
				std::ostringstream detail ;
				detail << "Memory Serves answered HTTP " << server->status() << " (" << server->code() << ")" ;
				logging::log_error(detail.str()) ;
			}
			else if (transport_error *transport = dynamic_cast<transport_error*>(&e))
			{
				std::ostringstream detail ;
				detail << "WinHTTP error " << transport->code() ;
				logging::log_error(detail.str()) ;
			}
			logging::log_exception(e) ;
		}

		//! What the user is told when a write fails: the action (a resource
		//! string such as IDS_REMOTE_ACT_ADD) and a plain cause. The technical
		//! detail is only logged.
		remote_write_error write_error(UINT action_id, const wstring &base_url, CException &e)
		{
			const wstring address = server_address(base_url) ;
			CString text = R2TS(action_id) ;
			remote_write_error::kind_type kind = remote_write_error::failed ;
			memory_serves_error *server = dynamic_cast<memory_serves_error*>(&e) ;
			transport_error *transport = dynamic_cast<transport_error*>(&e) ;
			if (server && server->status() == 401)
			{
				kind = remote_write_error::login_refused ;
				text += R2TS(IDS_REMOTE_LOGIN_REFUSED) ;
			}
			else if (server && server->status() == 403)
			{
				kind = remote_write_error::no_permission ;
				text += R2TS(IDS_REMOTE_NO_PERMISSION) ;
			}
			else if (server && server->code() != "bad_response" && server->code() != "not_v1")
			{
				// a real Memory Serves error: its own message is for the user
				kind = remote_write_error::server_error ;
				text += with_text(IDS_REMOTE_SERVER_ERROR, static_cast<LPCWSTR>(server->what())) ;
			}
			else if (transport && transport->is_unreachable())
			{
				kind = remote_write_error::unreachable ;
				text += with_text(IDS_REMOTE_UNREACHABLE, address) ;
			}
			else
			{
				text += with_text(IDS_REMOTE_COMM_FAILED, address) ;
			}
			return remote_write_error(kind, text) ;
		}

		__declspec(noreturn) void unreachable(const wstring &base_url)
		{
			const wstring message = L"Could not reach Memory Serves at " + host_and_port(base_url) + L"." ;
			throw CException(CString(message.c_str())) ;
		}

		//! GET /info: checks for a v1 server and learns its max_results.
		void check_server(memory_serves_client &client, const wstring &base_url)
		{
			try
			{
				client.check_server() ;
			}
			catch (memory_serves_error &e)
			{
				if (e.code() == "not_v1")
				{
					throw CException(_T("This server is Memory Serves 2.x or older. Felix 3 needs Memory Serves 3.0 or later.")) ;
				}
				throw ;
			}
			catch (CException &)
			{
				unreachable(base_url) ;
			}
		}

		//! A failed login or memory read during connect, as the user sees it
		//! (design 4.3). Other errors keep the server's message.
		__declspec(noreturn) void connect_failed(memory_serves_error &e, long memory_id)
		{
			switch (e.status())
			{
			case 401:
				throw remote_login_error(_T("The user name or password is wrong.")) ;
			case 403:
				throw CException(_T("This user can't read that memory.")) ;
			case 404:
				{
					const wstring message = L"There is no memory with ID " + number_text(memory_id) + L" on this server." ;
					throw CException(CString(message.c_str())) ;
				}
			default:
				throw ;
			}
		}

		//! Server UTC text -> Felix's local "yyyy/MM/dd HH:mm:ss"; other text unchanged.
		wstring local_date_text(const wstring &wire)
		{
			misc_wrappers::date utc ;
			misc_wrappers::date local ;
			if (parse_wire_time(string(CW2A(wire.c_str(), CP_UTF8)), utc) && utc_to_local(utc, local))
			{
				return local.get_date_time_string() ;
			}
			return wire ;
		}

		//! Concordance gives at most the server's max_results records; a full
		//! answer may have left some out.
		void note_result_limit(size_t found, size_t max_results)
		{
			if (max_results > 0 && found >= max_results)
			{
				logging::log_warn("Memory Serves: remote search results may be incomplete (server result limit reached)") ;
			}
		}

		void log_lookup_failure(const char *what, CException &e)
		{
			logging::log_error(string("Memory Serves ") + what + " failed; no remote results for this lookup") ;
			logging::log_exception(e) ;
		}
	}

	memory_remote::memory_remote(app_props::props_ptr props, double min_score, transport_ptr transport) :
		CTranslationMemory(props, min_score),
		m_transport(transport ? transport : transport_ptr(std::make_shared<winhttp_transport>())),
		m_remote_id(0),
		m_info_tick(0),
		m_info_read(false)
	{
		m_match_maker.set_minimum_score(min_score) ;
		m_is_saved = true ;
	}

	bool memory_remote::connect( CString conn_str, CString username, CString password )
	{
		m_conn_str = conn_str ;
		m_client.reset() ;
		clear_info_cache() ;

		const connection_target target = parse_connection_string(static_cast<LPCWSTR>(CT2W(conn_str))) ;
		m_base_url = target.base_url ;
		m_remote_id = target.memory_id ;

		// A new client for every connect: a failed login as another user must
		// not leave the previous user's token in use.
		m_client = std::make_shared<memory_serves_client>(m_transport, m_base_url) ;
		check_server(*m_client, m_base_url) ;

		try
		{
			if (! username.IsEmpty())
			{
				m_client->login(static_cast<LPCWSTR>(CT2W(username)), static_cast<LPCWSTR>(CT2W(password))) ;
			}
			m_info = m_client->get_memory(m_remote_id) ;
			m_info_tick = ::GetTickCount() ;
			m_info_read = true ;
		}
		catch (memory_serves_error &e)
		{
			connect_failed(e, m_remote_id) ;
		}
		catch (CException &)
		{
			unreachable(m_base_url) ;
		}

		refresh_status() ;
		return true ;
	}

	bool memory_remote::login(CString username, CString password)
	{
		if (m_base_url.empty())
		{
			throw CException(_T("Not connected to Memory Serves")) ;
		}
		// A new client, so a failed login as another user drops the old token.
		m_client = std::make_shared<memory_serves_client>(m_transport, m_base_url) ;
		clear_info_cache() ;
		check_server(*m_client, m_base_url) ;
		try
		{
			m_client->login(static_cast<LPCWSTR>(CT2W(username)), static_cast<LPCWSTR>(CT2W(password))) ;
		}
		catch (memory_serves_error &e)
		{
			if (e.status() == 401)
			{
				throw remote_login_error(_T("The user name or password is wrong.")) ;
			}
			throw ;
		}
		catch (CException &)
		{
			unreachable(m_base_url) ;
		}
		return true ;
	}

	std::shared_ptr<memory_serves_client> memory_remote::client() const
	{
		if (! m_client)
		{
			throw CException(_T("Not connected to Memory Serves")) ;
		}
		return m_client ;
	}

	const remote_memory_info &memory_remote::info() const
	{
		if (! m_client)
		{
			return m_info ;	// not connected: empty info, nothing to log
		}
		if (m_info_read && ::GetTickCount() - m_info_tick < INFO_LIFETIME_MS)
		{
			return m_info ;
		}
		// A failed read also waits out the lifetime, so a server that is down
		// isn't asked again (and waited for) on every info getter.
		m_info_tick = ::GetTickCount() ;
		m_info_read = true ;
		try
		{
			m_info = m_client->get_memory(m_remote_id) ;
		}
		catch (CException &e)
		{
			logging::log_error("Memory Serves: failed to read the memory info; keeping the last info") ;
			logging::log_exception(e) ;
		}
		return m_info ;
	}

	void memory_remote::clear_info_cache()
	{
		m_info_read = false ;
	}

	void memory_remote::add_candidates(trans_set &candidates, const std::vector<remote_match> &matches)
	{
		FOREACH(const remote_match &match, matches)
		{
			match.record->set_cmp_maker(&m_cmp_maker) ;
			candidates.insert(match.record) ;
		}
	}

	void memory_remote::add_candidates(trans_set &candidates, const std::vector<record_pointer> &records)
	{
		FOREACH(record_pointer record, records)
		{
			record->set_cmp_maker(&m_cmp_maker) ;
			candidates.insert(record) ;
		}
	}

	/************************************************************************/
	/* Lookups: a failure is logged and gives no remote results (R17)       */
	/************************************************************************/

	void memory_remote::get_match_candidates( trans_set &candidates, const wstring query, double min_score )
	{
		try
		{
			add_candidates(candidates, client()->search(m_remote_id, query, min_score, false)) ;
		}
		catch (CException &e)
		{
			log_lookup_failure("search", e) ;
		}
	}

	void memory_remote::get_rmatch_candidates( trans_set &candidates, const wstring query, double min_score )
	{
		try
		{
			add_candidates(candidates, client()->search(m_remote_id, query, min_score, true)) ;
		}
		catch (CException &e)
		{
			log_lookup_failure("reverse search", e) ;
		}
	}

	double memory_remote::get_best_match_score( const wstring query )
	{
		trans_set candidates ;

		this->get_match_candidates(candidates, query, 0.5f);

		Distance distance ;
		double best_score = 0.0f ;
		// check each of the records for a match
		Segment segment(&m_cmp_maker, query) ;
		const wstring query_cmp = segment.cmp() ;
		FOREACH ( record_pointer record, candidates )
		{
			const double score = distance.edist_score(query_cmp, record->get_source_rich()) ;
			if (score > best_score)
			{
				best_score = score ;
			}
		}

		return best_score ;
	}

	bool memory_remote::get_glossary_matches( search_match_container &matches,
												const search_query_params &params )
	{
		if ( ! m_is_active )
		{
			return true ;
		}
		if ( params.m_source.empty() )
		{
			return true ;
		}

		set_cmp_params(params);

		const double min_score = static_cast< double >( m_gloss_properties->get_min_score() ) / 100.0f ;

		trans_set candidates ;
		try
		{
			add_candidates(candidates, client()->gloss(m_remote_id, params.get_source_rich(), min_score)) ;
		}
		catch (CException &e)
		{
			log_lookup_failure("glossary lookup", e) ;
			return false ;
		}

		if ( m_gloss_properties->get_min_score() < 100 )
		{
			set_minimum_score( m_gloss_properties->get_min_score() ) ;
			const Segment haystack(&m_cmp_maker, params.get_source_rich()) ;

			search_match_ptr match(this->make_match()) ;
			FOREACH(record_pointer record, candidates)
			{
				const Segment needle(&m_cmp_maker, record->get_source_rich()) ;
				match->set_record(record) ;
				if(m_match_maker.fuzzy_gloss_score(needle, haystack, match))
				{
					set_gloss_fuzzy_match(matches, params, match);
					match = this->make_match() ;
				}
			}

			set_minimum_score( m_mem_properties->get_min_score() ) ;
		}
		else
		{
			FOREACH( record_pointer record, candidates)
			{
				search_match_ptr match(this->make_match(record)) ;
				match->set_values_to_record() ;
				matches.insert( match ) ;
			}
		}
		return ( false == matches.empty() ) ;
	}

	bool memory_remote::perform_search( search_match_container &matches,
										const search_query_params &params )
	{
		if( ! m_is_active )
		{
			return true ;
		}

		// No support for regular expressions...
		if ( params.m_use_regex )
		{
			return false ;
		}

		trans_set candidates ;
		try
		{
			if (! params.m_source.empty() || ! params.m_trans.empty())
			{
				const bool on_trans = params.m_source.empty() ;
				std::shared_ptr<memory_serves_client> server = client() ;
				const std::vector<record_pointer> records =
					server->concordance(m_remote_id, on_trans ? params.m_trans : params.m_source, on_trans) ;
				note_result_limit(records.size(), server->max_results()) ;
				add_candidates(candidates, records) ;
			}
		}
		catch (CException &e)
		{
			log_lookup_failure("concordance", e) ;
			return false ;
		}

		FOREACH(record_pointer record, candidates)
		{
			search_match_ptr match(this->make_match(record)) ;
			match->set_values_to_record() ;
			matches.insert(match);
		}
		return ( ! matches.empty() ) ;
	}

	size_t memory_remote::get_perfect_matches( search_match_container &matches, const wstring &query )
	{
		trans_set candidates ;
		try
		{
			add_candidates(candidates, client()->search(m_remote_id, query, 1.0, false)) ;
		}
		catch (CException &e)
		{
			log_lookup_failure("perfect-match search", e) ;
		}

		// Collect the matches with exact match of plain source
		FOREACH(record_pointer record, candidates)
		{
			if (record->get_source_plain() == query)
			{
				search_match_ptr match = this->make_match(record) ;
				matches.insert(match) ;
			}
		}
		return matches.size() ;
	}

	bool memory_remote::record_exists( record_pointer rec )
	{
		try
		{
			return !! client()->record_by_id(m_remote_id, rec->get_id()) ;
		}
		catch (CException &e)
		{
			log_lookup_failure("record_exists", e) ;
			return false ;
		}
	}

	/************************************************************************/
	/* Writes: a failure throws, and the UI says the change wasn't saved    */
	/************************************************************************/

	bool memory_remote::erase( const record_pointer record )
	{
		clear_info_cache() ;
		try
		{
			client()->delete_record(m_remote_id, record->get_id()) ;	// 404 is success
		}
		catch (CException &e)
		{
			log_write_failure("Failed to remove record from remote memory", e) ;
			throw write_error(IDS_REMOTE_ACT_DELETE, m_base_url, e) ;
		}
		return true ;
	}

	bool memory_remote::add_record( record_pointer record )
	{
		clear_info_cache() ;
		try
		{
			if (record->get_context_rich().empty() && ! m_default_context.empty())
			{
				record->set_context(m_default_context) ;
			}
			// A new record answers 201; one whose key exists answers 200 with
			// the existing record. Either way, take the server's id.
			record_pointer added = client()->add_record(m_remote_id, record) ;
			record->set_id(added->get_id()) ;
		}
		catch (CException &e)
		{
			log_write_failure("Failed to add remote record", e) ;
			throw write_error(IDS_REMOTE_ACT_ADD, m_base_url, e) ;
		}
		return true ;
	}

	bool memory_remote::replace( const record_pointer old_rec, record_pointer new_rec )
	{
		clear_info_cache() ;
		try
		{
			new_rec->set_id(old_rec->get_id()) ;
			try
			{
				client()->update_record(m_remote_id, new_rec) ;
			}
			catch (memory_serves_error &e)
			{
				if (e.status() != 404)
				{
					throw ;
				}
				// Deleted on the server while Felix held it: add it again.
				record_pointer added = client()->add_record(m_remote_id, new_rec) ;
				new_rec->set_id(added->get_id()) ;
			}
		}
		catch (CException &e)
		{
			log_write_failure("Failed to update remote record", e) ;
			throw write_error(IDS_REMOTE_ACT_SAVE, m_base_url, e) ;
		}
		return true ;
	}

	// Correct Translation and add_by_id: update the record in place with one
	// PUT, so it keeps its ID (3.0.3 #75), instead of the base class's delete
	// and add. Empty text is refused before anything is sent, and `record` is
	// changed only once the server has the change.
	bool memory_remote::update_record( record_pointer record, const wstring source, const wstring trans )
	{
		if ( source.empty() || trans.empty() )
		{
			throw except::CBadRecordException( IDS_TRANS_OR_SOURCE_EMPTY ) ;
		}
		record_pointer updated = record->clone() ;
		updated->set_source( source ) ;
		updated->set_trans( trans ) ;
		this->replace( record, updated ) ;	// throws if it wasn't saved

		record->set_source( source ) ;
		record->set_trans( trans ) ;
		record->set_id( updated->get_id() ) ;	// a new ID only if it had gone from the server
		return true ;
	}

	mem_engine::record_pointer memory_remote::add_by_id( size_t recid, const wstring source, const wstring trans )
	{
		record_pointer record ;
		try
		{
			record = client()->record_by_id(m_remote_id, recid) ;
		}
		catch (CException &e)
		{
			log_write_failure("Failed to retrieve remote record by id", e) ;
			throw write_error(IDS_REMOTE_ACT_SAVE, m_base_url, e) ;
		}

		if (record)
		{
			record->set_cmp_maker(&m_cmp_maker) ;
			record->set_source(source) ;
			record->set_trans(trans) ;
			this->replace(record, record) ;
			return record ;
		}

		// Not on the server: add it, and the server assigns the id (2.x's
		// client also dropped the id before adding).
		record = record_pointer(new record_local) ;
		record->set_cmp_maker(&m_cmp_maker) ;
		record->set_source(source) ;
		record->set_trans(trans) ;
		this->add_record(record) ;
		return record ;
	}

	/************************************************************************/
	/* Not supported for remote memories                                    */
	/************************************************************************/

	void memory_remote::batch_set_reliability( size_t )
	{
		logging::log_warn("batch_set_reliability not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::batch_set_validation( bool )
	{
		logging::log_warn("batch_set_validation not implemented for remote memories/glossaries.") ;
	}

	wstring memory_remote::get_validated_percent()
	{
		logging::log_warn("get_validated_percent not implemented for remote memories/glossaries.") ;
		return wstring() ;
	}

	rel_tuple memory_remote::get_reliability_stats()
	{
		logging::log_warn("get_reliability_stats not implemented for remote memories/glossaries.") ;
		return boost::make_tuple(0, 0, 0.0) ;
	}

	void memory_remote::tabulate_fonts( font_tabulator & )
	{
		logging::log_warn("tabulate_fonts not implemented for remote memories/glossaries.") ;
	}

	mem_engine::record_pointer memory_remote::get_record_at( const size_t )
	{
		logging::log_warn("get_record_at not implemented for remote memories/glossaries.") ;
		return record_pointer(new record_local) ;
	}

	void memory_remote::set_cmp_params( const search_query_params &params )
	{
		if (m_cmp_maker.m_ignore_case != params.m_ignore_case)
		{
			m_cmp_maker.m_ignore_case = params.m_ignore_case ;
		}
		if (m_cmp_maker.m_ignore_hira_kata != params.m_ignore_hira_kata)
		{
			m_cmp_maker.m_ignore_hira_kata = params.m_ignore_hira_kata ;
		}
		if (m_cmp_maker.m_ignore_width != params.m_ignore_width)
		{
			m_cmp_maker.m_ignore_width = params.m_ignore_width ;
		}
	}

	bool memory_remote::clear_memory()
	{
		logging::log_warn("clear_memory not implemented for remote memories/glossaries.") ;
		return false ;
	}

	void memory_remote::set_location( CString )
	{
		logging::log_warn("set_location not implemented for remote memories/glossaries.") ;
	}

	/************************************************************************/
	/* Size, name, location: from the cached memory info                    */
	/************************************************************************/

	size_t memory_remote::size()
	{
		const long count = info().size ;
		return count > 0 ? static_cast< size_t >( count ) : 0u ;
	}

	bool memory_remote::empty()
	{
		return (this->size() == 0) ;
	}

	CString memory_remote::get_location()
	{
		const wstring name = info().name ;
		if (name.empty())
		{
			return m_conn_str ;
		}
		return CString(name.c_str()) ;
	}

	CString memory_remote::get_fullpath()
	{
		return this->m_conn_str ;
	}

	bool memory_remote::is_new()
	{
		return false ;
	}

	bool memory_remote::save_memory()
	{
		return true ;
	}

	bool memory_remote::is_local()
	{
		return false ;
	}

	record_collection_type& memory_remote::get_records()
	{
		throw CProgramException("get_records not implemented for remote memories") ;
	}

	bool memory_remote::load( const CString &file_name )
	{
		file_name ;
		throw CProgramException("load not implemented for remote memories") ;
	}

	/************************************************************************/
	/* MemoryInfo                                                           */
	/************************************************************************/

	void memory_remote::set_locked_off()
	{
		logging::log_warn("set_locked_off not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_locked_on()
	{
		logging::log_warn("set_locked_on not implemented for remote memories/glossaries.") ;
	}

	bool memory_remote::is_locked()
	{
		logging::log_warn("is_locked not implemented for remote memories/glossaries.") ;
		return false;
	}
	bool memory_remote::is_locked() const
	{
		logging::log_warn("is_locked not implemented for remote memories/glossaries.") ;
		return false;
	}
	void memory_remote::set_is_memory(bool)
	{
		logging::log_warn("set_is_memory not implemented for remote memories/glossaries.") ;
	}
	void memory_remote::set_is_locked(bool)
	{
		logging::log_warn("set_is_locked not implemented for remote memories/glossaries.") ;
	}

	// The user name in Felix's preferences, as memory_header::get_current_user (app check s39)
	wstring memory_remote::get_current_user()
	{
		const wstring user_name = app_props::get_props()->m_gen_props.get_user_name() ;
		set_record_username(user_name) ;
		return user_name ;
	}

	// getters

	wstring memory_remote::get_creator() const
	{
		return info().creator ;
	}

	wstring memory_remote::get_field() const
	{
		return wstring() ;
	}

	wstring memory_remote::get_created_on() const
	{
		return local_date_text(info().created_on) ;
	}

	wstring memory_remote::get_modified_by() const
	{
		return info().modified_by ;
	}

	wstring memory_remote::get_modified_on() const
	{
		return local_date_text(info().modified_on) ;
	}

	wstring memory_remote::get_source_language() const
	{
		return info().source_language ;
	}

	wstring memory_remote::get_target_language() const
	{
		return info().target_language ;
	}

	wstring memory_remote::get_client() const
	{
		return info().client ;
	}

	wstring memory_remote::get_creation_tool() const
	{
		return wstring(L"MemoryServes") ;
	}

	wstring memory_remote::get_creation_tool_version() const
	{
		return string2wstring(VERSION) ;
	}

	long memory_remote::get_count() const
	{
		return static_cast<long>(const_cast<memory_remote*>(this)->size()) ;
	}

	bool memory_remote::is_memory() const
	{
		return info().memtype == L"m" ;
	}

	// setters

	void memory_remote::set_creator(const wstring )
	{
		logging::log_warn("set_creator not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_field(const wstring )
	{
		logging::log_warn("set_field not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_created_on(const wstring )
	{
		logging::log_warn("set_created_on not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_source_language(const wstring )
	{
		logging::log_warn("set_source_language not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_target_language(const wstring )
	{
		logging::log_warn("set_target_language not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_client(const wstring )
	{
		logging::log_warn("set_client not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_count(const long )
	{
		logging::log_warn("set_count not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_is_memory_on()
	{
		logging::log_warn("set_is_memory_on not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_is_memory_off()
	{
		logging::log_warn("set_is_memory_off not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_creation_tool(const wstring )
	{
		logging::log_warn("set_creation_tool not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_creation_tool_version(const wstring )
	{
		logging::log_warn("set_creation_tool_version not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_modified_by(const wstring)
	{
		logging::log_warn("set_modified_by not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_modified_on(const wstring)
	{
		logging::log_warn("set_modified_on not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_modified_now()
	{
		logging::log_warn("set_modified_now not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::modified_by_current_user()
	{
		logging::log_warn("modified_by_current_user not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_creator_to_current_user()
	{
		logging::log_warn("set_creator_to_current_user not implemented for remote memories/glossaries.") ;
	}

	void memory_remote::set_mem_location( CString location )
	{
		this->set_location( location ) ;
	}
}
