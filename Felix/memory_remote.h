/*!
	@brief A memory or glossary on a Memory Serves 3 server (API v1).

	Built on memory_serves_client (contract C7); no COM and no Python.
	- Lookups (search, gloss, concordance) that fail are logged and give no
	  remote results; they never show a dialog (R17).
	- Writes (add, update, delete) that fail throw except::CException, which the
	  UI shows: the change wasn't saved (R17).
	- The memory's info (GET /memories/{id}) is cached for 10 seconds and the
	  cache is cleared on every write.
	- m_conn_str is the user's original connection string: the key for Felix's
	  history and for the credentials in Windows Credential Manager (R15, R16).
 */
#pragma once

#include "TranslationMemory.h"
#include "memory_info.h"
#include "memory_serves_client.h"
#include "remote_errors.h"

namespace mem_engine
{

	class memory_remote :
			public CTranslationMemory,
			public MemoryInfo
	{
	public:
		//! How long the memory info is kept before it is read again.
		static const DWORD INFO_LIFETIME_MS = 10000 ;

		CString m_conn_str ;

		//! A null transport means the real one (WinHTTP).
		memory_remote(app_props::props_ptr props,
					  double min_score = 0.5f,
					  transport_ptr transport = transport_ptr()) ;

		~memory_remote()
		{
		}

		//! Parses the connection string, checks that the server speaks v1,
		//! logs in if username isn't empty, and reads the memory. Throws
		//! except::CException with a message for the user on failure.
		bool connect(CString conn_str, CString username = _T(""), CString password = _T(""));
		//! Logs in again (with a new client, so a failed login as another
		//! user doesn't keep the old user's token).
		bool login(CString username, CString password);

		/************************************************************************/
		/* MemoryInfo implementation                                            */
		/************************************************************************/

		MemoryInfo* get_memory_info()
		{
			return static_cast<MemoryInfo*>(this) ;
		}

		const MemoryInfo* get_memory_info_const() const
		{
			return static_cast<const MemoryInfo*>(this) ;
		}
		// getters
		bool is_locked() const;
		bool is_locked() ;

		wstring get_current_user();

		wstring get_creator() const;
		wstring get_field() const;
		//! The server's UTC time, shown as local time in Felix's usual
		//! "yyyy/MM/dd HH:mm:ss" form (as local memories store it).
		wstring get_created_on() const;

		wstring get_modified_by() const;
		//! As get_created_on.
		wstring get_modified_on() const;

		wstring get_source_language() const;
		wstring get_target_language() const;
		wstring get_client() const;
		wstring get_creation_tool() const;
		wstring get_creation_tool_version() const;
		long get_count() const;
		bool is_memory() const;

		// setters
		void set_creator( const wstring setting );
		void set_field( const wstring setting );
		void set_created_on( const wstring setting );
		void set_source_language( const wstring setting );
		void set_target_language( const wstring setting );
		void set_client( const wstring setting );
		void set_count( const long setting );
		void set_is_memory_on();
		void set_is_memory_off();
		void set_creation_tool( const wstring setting );
		void set_creation_tool_version( const wstring setting );

		void set_modified_by(const wstring modified_by);
		void set_modified_on(const wstring modified_on);
		void set_modified_now();
		void modified_by_current_user();

		void set_locked_off();
		void set_locked_on();
		void set_creator_to_current_user();
		void set_is_memory(bool setting);
		void set_is_locked(bool setting);

		/************************************************************************/
		/* TranslationMemory implementation                                     */
		/************************************************************************/

		// memory name
		CString get_location( );
		void set_location( CString location );
		void set_mem_location(CString location);
		CString get_fullpath();
		bool is_new();

		// batch/stats ops
		void batch_set_reliability( size_t rel );
		void batch_set_validation( bool val );
		wstring get_validated_percent();
		rel_tuple get_reliability_stats();

		record_collection_type& get_records();
		bool add_record ( record_pointer record );
		bool replace(const record_pointer old_rec, record_pointer new_rec);
		//! One PUT, so the record keeps its ID (3.0.3 #75).
		bool update_record(record_pointer record, const wstring source, const wstring trans);
		size_t size();
		bool empty();
		bool save_memory();
		bool is_local();
		void tabulate_fonts( font_tabulator &);
		record_pointer get_record_at( const size_t index );
		void set_cmp_params( const search_query_params &);
		bool record_exists( record_pointer rec );
		bool clear_memory();

		bool erase( const record_pointer record );
		void get_match_candidates(trans_set &candidates,
			const wstring query,
			double min_score);
		void get_rmatch_candidates(trans_set &candidates,
			const wstring query,
			double min_score);

		double get_best_match_score( const wstring query );
		bool get_glossary_matches( search_match_container &matches,
									const search_query_params &params );
		bool perform_search( search_match_container &matches,
			const search_query_params &params );

		record_pointer add_by_id(size_t recid, const wstring source, const wstring trans);

		// load
		bool load( const CString &file_name );
		size_t get_perfect_matches(search_match_container &matches, const wstring &query);

	private:
		transport_ptr m_transport ;
		std::shared_ptr<memory_serves_client> m_client ;
		wstring m_base_url ;
		long m_remote_id ;

		// The info cache (mutable: the MemoryInfo getters are const).
		mutable remote_memory_info m_info ;
		mutable DWORD m_info_tick ;
		mutable bool m_info_read ;

		//! The connected client; throws except::CException if not connected.
		std::shared_ptr<memory_serves_client> client() const ;
		//! The cached memory info, read again when older than INFO_LIFETIME_MS.
		//! A failed read is logged and keeps the last info.
		const remote_memory_info &info() const ;
		void clear_info_cache() ;
		void add_candidates(trans_set &candidates, const std::vector<remote_match> &matches) ;
		void add_candidates(trans_set &candidates, const std::vector<record_pointer> &records) ;
	};

}
