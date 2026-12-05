/*!
	@brief Typed client for the Memory Serves JSON API v1 (contract C7).

	Turns API calls into record_local records and memory_serves_error
	exceptions. Calls are synchronous; the transport's timeouts bound them.
	memory_remote (step 12) is built on this.

	Times: the API sends ISO 8601 UTC ("2026-11-30T08:00:00Z"). Records hold
	Felix's usual local time (record_local::create uses GetLocalTime), so record
	times are converted UTC <-> local with the Windows time zone rules for that
	date. remote_memory_info keeps the server's UTC text unchanged.
 */
#pragma once

#include "http_transport.h"
#include "record_local.h"
#include "Exceptions.h"

namespace mem_engine
{
	//! A non-2xx answer from the server, or an answer that isn't v1 JSON.
	//! status() is the HTTP status; code() is the API's error code
	//! ("not_found", "conflict", ...), or "bad_response" / "not_v1".
	class memory_serves_error : public except::CException
	{
		int m_status ;
		std::string m_code ;
	public:
		memory_serves_error(int status, const std::string &code, const CString message) ;
		int status() const ;
		std::string code() const ;
	} ;

	//! GET /memories/{id}. Times are the server's ISO 8601 UTC text.
	struct remote_memory_info
	{
		long id = 0 ;
		wstring name ;
		wstring memtype ;
		long size = 0 ;
		wstring creator, created_on, client, notes, source_language, target_language, modified_by, modified_on ;
	} ;

	struct remote_match
	{
		record_pointer record ;
		double score = 0.0 ;
	} ;

	//! "2026-11-30T08:00:00Z" -> a UTC date. False if the text isn't that form.
	bool parse_wire_time(const std::string &text, misc_wrappers::date &utc) ;
	//! A UTC date -> "2026-11-30T08:00:00Z".
	std::string format_wire_time(const misc_wrappers::date &utc) ;
	//! Local <-> UTC with the time zone rules for that date. False if the
	//! date isn't a valid time (for example, all zero). zone is the time zone
	//! to use; NULL means this computer's (GetDynamicTimeZoneInformation).
	bool utc_to_local(const misc_wrappers::date &utc, misc_wrappers::date &local,
		const DYNAMIC_TIME_ZONE_INFORMATION *zone = NULL) ;
	bool local_to_utc(const misc_wrappers::date &local, misc_wrappers::date &utc,
		const DYNAMIC_TIME_ZONE_INFORMATION *zone = NULL) ;

	class memory_serves_client
	{
		transport_ptr m_transport ;
		wstring m_base_url ;
		std::string m_token ;
		wstring m_user ;
		wstring m_pass ;
		bool m_has_credentials ;
		size_t m_max_results ;

	public:
		//! base_url ends in /api/v1 (a trailing slash is dropped).
		memory_serves_client(transport_ptr transport, wstring base_url) ;

		//! GET /info. Throws memory_serves_error code "not_v1" unless the
		//! server answers v1 JSON with api_version 1.
		void check_server() ;
		//! The server's max_results from GET /info (the most records a search,
		//! gloss or concordance returns); 0 until check_server has read it.
		size_t max_results() const ;
		//! POST /login. Remembers the credentials so that a later 401 logs in
		//! again once and retries the call once.
		void login(wstring user, wstring pass) ;

		remote_memory_info get_memory(long id) ;
		std::vector<remote_match> search(long id, wstring query, double min_score, bool on_trans) ;
		std::vector<remote_match> gloss(long id, wstring query, double min_score) ;
		std::vector<record_pointer> concordance(long id, wstring query, bool on_trans) ;
		//! nullptr on 404.
		record_pointer record_by_id(long id, size_t rid) ;
		//! POST .../records without an id; returns the server's record (with
		//! its id). rec isn't changed.
		record_pointer add_record(long id, record_pointer rec) ;
		//! PUT .../records/{rec->get_id()}. 404 and 409 throw.
		record_pointer update_record(long id, record_pointer rec) ;
		//! 404 is not an error.
		void delete_record(long id, size_t rid) ;

	private:
		http_response call(const wchar_t *method, const wstring &path, const std::string &body) ;
		http_response send_once(const wchar_t *method, const wstring &path, const std::string &body) ;
		wstring memory_path(long id) const ;
	} ;
}
