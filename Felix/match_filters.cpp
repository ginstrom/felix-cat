#include "stdafx.h"
#include "match_filters.h"
#include "logging.h"
#include "replacer.h"
#include "matcher.h"

namespace mem_search
{

	using namespace replacer ;



	void search_runner::add_term( const wstring term )
	{
		m_terms.push_back(term) ;
	}

	void search_runner::remove_term( const size_t i )
	{
		std::vector<wstring>::iterator pos = m_terms.begin() ;
		std::advance(pos, i) ;
		m_terms.erase(pos) ;
	}

	void search_runner::get_matches( memory_pointer mem, search_match_container& matches )
	{
		set_matchers();

		if (is_wanted_mem(mem))
		{
			FOREACH(record_pointer rec, mem->get_records() | ad::map_values)
			{
				if (is_match(rec))
				{
					search_match_ptr match(new search_match) ;
					match->set_record(rec) ;
					match->get_markup()->SetTrans( rec->get_trans_rich() ) ;
					match->set_memory_location(wstring(mem->get_location())) ;
					match->set_memory_id(mem->get_id()) ;
					matches.insert(match) ;
				}
			}
		}
		
	}

	namespace
	{
		//! The text a remote memory's concordance can search for, and in
		//! which fields. False if term isn't plain text in source/trans.
		bool server_query(const wstring &term, wstring &text, bool &on_source, bool &on_trans)
		{
			const wstring REGEX_TAG = L"regex:" ;
			matcher_ptr matcher = get_matcher(term) ;
			wstring rest ;
			if (dynamic_cast<matcher_generic*>(matcher.get()))
			{
				rest = term ;
				on_source = on_trans = true ;
			}
			else if (dynamic_cast<matcher_source*>(matcher.get()))
			{
				rest = getrest(term, L"source:") ;
				on_source = true ;
				on_trans = false ;
			}
			else if (dynamic_cast<matcher_trans*>(matcher.get()))
			{
				rest = getrest(term, L"trans:") ;
				on_source = false ;
				on_trans = true ;
			}
			else
			{
				return false ;
			}
			if (boost::starts_with(rest, REGEX_TAG) || boost::trim_copy(rest).empty())
			{
				return false ;
			}
			text = rest ;
			return true ;
		}
	}

	void search_runner::get_remote_matches( memory_pointer mem, search_match_container& matches )
	{
		set_matchers();

		if (! is_wanted_mem(mem))
		{
			return ;
		}

		// The longest term the server can search narrows its answer most
		// (ties: the first; spaces at the ends don't count).
		wstring text ;
		bool on_source = false ;
		bool on_trans = false ;
		bool found_query = false ;
		FOREACH(wstring term, m_terms)
		{
			if (boost::starts_with(term, L"mem:") || boost::starts_with(term, L"gloss:"))
			{
				continue ;
			}
			wstring term_text ;
			bool term_source = false ;
			bool term_trans = false ;
			if (server_query(term, term_text, term_source, term_trans)
				&& (! found_query || boost::trim_copy(term_text).size() > boost::trim_copy(text).size()))
			{
				text = term_text ;
				on_source = term_source ;
				on_trans = term_trans ;
				found_query = true ;
			}
		}
		if (! found_query)
		{
			return ;
		}

		// perform_search logs a failed lookup and gives no results (R17).
		search_match_container candidates ;
		if (on_source)
		{
			search_query_params params ;
			params.m_source = text ;
			mem->perform_search(candidates, params) ;
		}
		if (on_trans)
		{
			search_query_params params ;
			params.m_trans = text ;
			mem->perform_search(candidates, params) ;
		}

		std::set<size_t> seen ;
		FOREACH(search_match_ptr candidate, candidates)
		{
			record_pointer rec = candidate->get_record() ;
			if (! seen.insert(rec->get_id()).second || ! is_match(rec))
			{
				continue ;
			}
			search_match_ptr match(new search_match) ;
			match->set_record(rec) ;
			match->get_markup()->SetTrans( rec->get_trans_rich() ) ;
			match->set_memory_location(wstring(mem->get_location())) ;
			match->set_memory_id(mem->get_id()) ;
			matches.insert(match) ;
		}
	}

	bool search_runner::is_wanted_mem( memory_pointer mem )
	{
		if (! m_required_name.empty())
		{
			wstring haystack = get_fname_from_loc(static_cast<const wchar_t *>(mem->get_location())) ;
			return boost::icontains(haystack, m_required_name) ;
		}
		return true ;
	}
	const std::vector<wstring> & search_runner::get_terms()
	{
		return m_terms ;
	}

	void search_runner::clear_terms()
	{
		m_terms.clear() ;
	}

	bool search_runner::is_match( const record_pointer rec ) const
	{

		FOREACH(matcher_ptr matcher, m_matchers)
		{
			if (! matcher->is_match(rec))
			{
				return false ;
			}
		}
		return true ;
	}



	void search_runner::set_matchers()
	{
		m_required_name.clear() ;
		m_matchers.clear() ;

		const wstring MEM_TAG = L"mem:" ;
		const wstring GLOSS_TAG = L"gloss:" ;
		FOREACH(wstring term, m_terms)
		{
			if (boost::starts_with(term, MEM_TAG) || boost::starts_with(term, GLOSS_TAG))
			{
				size_t pos = term.find(L':') + 1 ;
				m_required_name = term.substr(pos) ;
			}
			else
			{
				m_matchers.push_back(get_matcher(term)) ;
			}
		}
	}

}