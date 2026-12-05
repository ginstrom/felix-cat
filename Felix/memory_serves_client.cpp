#include "StdAfx.h"
#include "memory_serves_client.h"

#include <boost/json.hpp>

// Never log request bodies or headers here: /login carries the password, and
// every authenticated request carries the token.

namespace mem_engine
{
	namespace json = boost::json ;

	// ---------------------------------------------------------------- memory_serves_error

	memory_serves_error::memory_serves_error(int status, const std::string &code, const CString message) :
		except::CException(message),
		m_status(status),
		m_code(code)
	{
	}

	int memory_serves_error::status() const
	{
		return m_status ;
	}

	std::string memory_serves_error::code() const
	{
		return m_code ;
	}

	// ---------------------------------------------------------------- times

	bool parse_wire_time(const std::string &text, misc_wrappers::date &utc)
	{
		// The server always sends whole seconds with a Z: 2026-11-30T08:00:00Z.
		const char *pattern = "dddd-dd-ddTdd:dd:ddZ" ;
		if (text.size() != strlen(pattern))
		{
			return false ;
		}
		for (size_t i = 0 ; i < text.size() ; ++i)
		{
			const bool digit = text[i] >= '0' && text[i] <= '9' ;
			if (pattern[i] == 'd' ? ! digit : text[i] != pattern[i])
			{
				return false ;
			}
		}
		misc_wrappers::date parsed(
			static_cast<WORD>(atoi(text.substr(0, 4).c_str())),
			static_cast<WORD>(atoi(text.substr(5, 2).c_str())),
			static_cast<WORD>(atoi(text.substr(8, 2).c_str())),
			static_cast<WORD>(atoi(text.substr(11, 2).c_str())),
			static_cast<WORD>(atoi(text.substr(14, 2).c_str())),
			static_cast<WORD>(atoi(text.substr(17, 2).c_str()))) ;
		// SystemTimeToFileTime rejects impossible dates (month 13, 30 February).
		FILETIME check ;
		if (! ::SystemTimeToFileTime(&parsed, &check))
		{
			return false ;
		}
		utc = parsed ;
		return true ;
	}

	std::string format_wire_time(const misc_wrappers::date &utc)
	{
		char text[32] = {0} ;
		sprintf_s(text, "%04u-%02u-%02uT%02u:%02u:%02uZ",
			static_cast<unsigned>(utc.wYear), static_cast<unsigned>(utc.wMonth), static_cast<unsigned>(utc.wDay),
			static_cast<unsigned>(utc.wHour), static_cast<unsigned>(utc.wMinute), static_cast<unsigned>(utc.wSecond)) ;
		return text ;
	}

	namespace
	{
		//! The zone to convert with: the one given, else this computer's.
		//! The Ex conversions apply the rules for the date's own year.
		DYNAMIC_TIME_ZONE_INFORMATION zone_or_local(const DYNAMIC_TIME_ZONE_INFORMATION *zone)
		{
			if (zone)
			{
				return *zone ;
			}
			DYNAMIC_TIME_ZONE_INFORMATION local = {} ;
			::GetDynamicTimeZoneInformation(&local) ;
			return local ;
		}

		//! The zone's own fields as a TIME_ZONE_INFORMATION, for the classic
		//! conversions.
		TIME_ZONE_INFORMATION fixed_rules(const DYNAMIC_TIME_ZONE_INFORMATION &zone)
		{
			TIME_ZONE_INFORMATION fixed = {} ;
			fixed.Bias = zone.Bias ;
			wcscpy_s(fixed.StandardName, zone.StandardName) ;
			fixed.StandardDate = zone.StandardDate ;
			fixed.StandardBias = zone.StandardBias ;
			wcscpy_s(fixed.DaylightName, zone.DaylightName) ;
			fixed.DaylightDate = zone.DaylightDate ;
			fixed.DaylightBias = zone.DaylightBias ;
			return fixed ;
		}

		//! The Ex conversions look the zone up by its registry key name and
		//! apply that year's DST rules, even when the zone says automatic DST is
		//! off. So they are used only for a named zone with automatic DST on;
		//! anything else, or an Ex failure (a key name Windows doesn't know),
		//! uses the zone's fixed rules.
		bool use_year_rules(const DYNAMIC_TIME_ZONE_INFORMATION &zone)
		{
			return zone.TimeZoneKeyName[0] && ! zone.DynamicDaylightTimeDisabled ;
		}
	}

	bool utc_to_local(const misc_wrappers::date &utc, misc_wrappers::date &local, const DYNAMIC_TIME_ZONE_INFORMATION *zone)
	{
		const DYNAMIC_TIME_ZONE_INFORMATION rules = zone_or_local(zone) ;
		SYSTEMTIME result = {} ;
		BOOL converted = use_year_rules(rules) && ::SystemTimeToTzSpecificLocalTimeEx(&rules, &utc, &result) ;
		if (! converted)
		{
			const TIME_ZONE_INFORMATION fixed = fixed_rules(rules) ;
			converted = ::SystemTimeToTzSpecificLocalTime(&fixed, &utc, &result) ;
		}
		if (! converted)
		{
			return false ;
		}
		local = misc_wrappers::date(result) ;
		return true ;
	}

	bool local_to_utc(const misc_wrappers::date &local, misc_wrappers::date &utc, const DYNAMIC_TIME_ZONE_INFORMATION *zone)
	{
		FILETIME check ;
		if (! ::SystemTimeToFileTime(&local, &check))
		{
			return false ;	// all zero, or otherwise not a time
		}
		const DYNAMIC_TIME_ZONE_INFORMATION rules = zone_or_local(zone) ;
		SYSTEMTIME result = {} ;
		BOOL converted = use_year_rules(rules) && ::TzSpecificLocalTimeToSystemTimeEx(&rules, &local, &result) ;
		if (! converted)
		{
			const TIME_ZONE_INFORMATION fixed = fixed_rules(rules) ;
			converted = ::TzSpecificLocalTimeToSystemTime(&fixed, &local, &result) ;
		}
		if (! converted)
		{
			return false ;
		}
		utc = misc_wrappers::date(result) ;
		return true ;
	}

	// ---------------------------------------------------------------- JSON helpers

	namespace
	{
		std::string to_utf8(const wstring &text)
		{
			if (text.empty())
			{
				return std::string() ;
			}
			const int size = ::WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), NULL, 0, NULL, NULL) ;
			std::string result(static_cast<size_t>(size), '\0') ;
			::WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], size, NULL, NULL) ;
			return result ;
		}

		wstring from_utf8(const json::string &text)
		{
			if (text.empty())
			{
				return wstring() ;
			}
			const int size = ::MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), NULL, 0) ;
			wstring result(static_cast<size_t>(size), L'\0') ;
			::MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], size) ;
			return result ;
		}

		CString message_text(const std::string &utf8)
		{
			return CString(from_utf8(json::string(utf8)).c_str()) ;
		}

		__declspec(noreturn) void bad_response(int status, const std::string &why)
		{
			std::ostringstream out ;
			out << "Memory Serves sent an unexpected answer (HTTP " << status << "): " << why ;
			throw memory_serves_error(status, "bad_response", message_text(out.str())) ;
		}

		//! False if the body isn't JSON.
		bool try_parse(const http_response &response, json::value &value)
		{
			json::parse_options options ;
			options.allow_invalid_utf16 = true ;	// lone surrogates become U+FFFD
			boost::system::error_code error ;
			value = json::parse(response.body, error, json::storage_ptr(), options) ;
			return ! error ;
		}

		//! Parses a response body as JSON; a body that isn't JSON is bad_response.
		json::value parse_body(const http_response &response)
		{
			json::value value ;
			if (! try_parse(response, value))
			{
				bad_response(response.status, "the answer isn't JSON") ;
			}
			return value ;
		}

		__declspec(noreturn) void not_v1(int status)
		{
			throw memory_serves_error(status, "not_v1",
				_T("This server doesn't speak the Memory Serves 3 API (/api/v1).")) ;
		}

		const json::object &as_object(const json::value &value, int status)
		{
			if (! value.is_object())
			{
				bad_response(status, "expected a JSON object") ;
			}
			return value.get_object() ;
		}

		const json::array &array_field(const json::object &object, const char *name, int status)
		{
			const json::value *field = object.if_contains(name) ;
			if (! field || ! field->is_array())
			{
				bad_response(status, std::string("expected a list in '") + name + "'") ;
			}
			return field->get_array() ;
		}

		wstring text_field(const json::object &object, const char *name)
		{
			const json::value *field = object.if_contains(name) ;
			if (field && field->is_string())
			{
				return from_utf8(field->get_string()) ;
			}
			return wstring() ;
		}

		bool has_number(const json::object &object, const char *name)
		{
			const json::value *field = object.if_contains(name) ;
			return field && field->is_number() ;
		}

		double number_field(const json::object &object, const char *name)
		{
			const json::value *field = object.if_contains(name) ;
			if (field && field->is_number())
			{
				return field->to_number<double>() ;
			}
			return 0.0 ;
		}

		size_t count_field(const json::object &object, const char *name)
		{
			const double value = number_field(object, name) ;
			return value > 0 ? static_cast<size_t>(value) : 0u ;
		}

		bool time_field(const json::object &object, const char *name, misc_wrappers::date &local)
		{
			const json::value *field = object.if_contains(name) ;
			if (! field || ! field->is_string())
			{
				return false ;
			}
			misc_wrappers::date utc ;
			const json::string &text = field->get_string() ;
			if (! parse_wire_time(std::string(text.data(), text.size()), utc))
			{
				return false ;
			}
			return utc_to_local(utc, local) ;
		}

		//! API Record (or Match) -> record_local. Text and counts first: their
		//! setters stamp the record as modified now, so names and times go last.
		record_pointer record_from_json(const json::value &value, int status)
		{
			const json::object &object = as_object(value, status) ;
			if (! has_number(object, "id"))
			{
				bad_response(status, "a record has no 'id'") ;
			}
			record_pointer rec(new record_local()) ;
			rec->set_source(text_field(object, "source")) ;
			rec->set_trans(text_field(object, "trans")) ;
			rec->set_context(text_field(object, "context")) ;
			rec->set_reliability(count_field(object, "reliability")) ;
			const json::value *validated = object.if_contains("validated") ;
			if (validated && validated->is_bool() && validated->get_bool())
			{
				rec->set_validated_on() ;
			}
			else
			{
				rec->set_validated_off() ;
			}
			rec->set_refcount(count_field(object, "ref_count")) ;
			rec->set_creator(text_field(object, "created_by")) ;
			rec->set_modified_by(text_field(object, "modified_by")) ;
			misc_wrappers::date when ;
			if (time_field(object, "date_created", when))
			{
				rec->set_created(when) ;
			}
			if (time_field(object, "last_modified", when))
			{
				rec->set_modified(when) ;
			}
			rec->set_id(count_field(object, "id")) ;
			return rec ;
		}

		//! record_local -> API Record fields. Empty names and invalid times are
		//! left out, so the server fills them in.
		json::object record_to_json(record_pointer rec)
		{
			json::object object ;
			object["source"] = to_utf8(rec->get_source_rich()) ;
			object["trans"] = to_utf8(rec->get_trans_rich()) ;
			object["context"] = to_utf8(rec->get_context_rich()) ;
			object["reliability"] = static_cast<std::uint64_t>(rec->get_reliability()) ;
			object["validated"] = rec->is_validated() ;
			object["ref_count"] = static_cast<std::uint64_t>(rec->get_refcount()) ;
			const wstring creator = rec->get_creator() ;
			if (! creator.empty())
			{
				object["created_by"] = to_utf8(creator) ;
			}
			const wstring modified_by = rec->get_modified_by() ;
			if (! modified_by.empty())
			{
				object["modified_by"] = to_utf8(modified_by) ;
			}
			misc_wrappers::date utc ;
			if (local_to_utc(rec->get_created(), utc))
			{
				object["date_created"] = format_wire_time(utc) ;
			}
			if (local_to_utc(rec->get_modified(), utc))
			{
				object["last_modified"] = format_wire_time(utc) ;
			}
			return object ;
		}

		std::vector<remote_match> matches_from(const http_response &response)
		{
			const json::value body = parse_body(response) ;
			const json::array &items = array_field(as_object(body, response.status), "matches", response.status) ;
			std::vector<remote_match> matches ;
			for (auto item = items.begin() ; item != items.end() ; ++item)
			{
				remote_match match ;
				match.record = record_from_json(*item, response.status) ;
				match.score = number_field(item->get_object(), "score") ;
				matches.push_back(match) ;
			}
			return matches ;
		}

		bool is_success(const http_response &response)
		{
			return response.status >= 200 && response.status < 300 ;
		}

		//! Throws memory_serves_error for a non-2xx response.
		void check_status(const http_response &response)
		{
			if (is_success(response))
			{
				return ;
			}
			json::value body ;
			if (try_parse(response, body) && body.is_object())
			{
				const json::value *detail = body.get_object().if_contains("error") ;
				if (detail && detail->is_object())
				{
					const json::object &fields = detail->get_object() ;
					const json::value *code = fields.if_contains("code") ;
					if (code && code->is_string())
					{
						const json::string &code_text = code->get_string() ;
						throw memory_serves_error(response.status,
							std::string(code_text.data(), code_text.size()),
							CString(text_field(fields, "message").c_str())) ;
					}
				}
			}
			bad_response(response.status, "the error isn't Memory Serves JSON") ;
		}

		wstring number_text(size_t number)
		{
			std::wostringstream out ;
			out << number ;
			return out.str() ;
		}

		wstring field_name(bool on_trans)
		{
			return on_trans ? L"trans" : L"source" ;
		}
	}

	// ---------------------------------------------------------------- memory_serves_client

	memory_serves_client::memory_serves_client(transport_ptr transport, wstring base_url) :
		m_transport(transport),
		m_base_url(base_url),
		m_has_credentials(false),
		m_max_results(0)
	{
		while (! m_base_url.empty() && m_base_url[m_base_url.size() - 1] == L'/')
		{
			m_base_url.erase(m_base_url.size() - 1) ;
		}
	}

	wstring memory_serves_client::memory_path(long id) const
	{
		return L"/memories/" + number_text(static_cast<size_t>(id)) ;
	}

	http_response memory_serves_client::send_once(const wchar_t *method, const wstring &path, const std::string &body)
	{
		http_request req ;
		req.method = method ;
		req.url = m_base_url + path ;
		req.headers.push_back(std::make_pair(wstring(L"Content-Type"), wstring(L"application/json; charset=utf-8"))) ;
		req.headers.push_back(std::make_pair(wstring(L"Accept"), wstring(L"application/json"))) ;
		// /login never carries a token: the server answers 401 to a stale one.
		// /info needs none, so it never carries one either.
		if (! m_token.empty() && path != L"/login" && path != L"/info")
		{
			req.headers.push_back(std::make_pair(wstring(L"Authorization"),
				L"Bearer " + from_utf8(json::string(m_token)))) ;
		}
		req.body = body ;
		return m_transport->send(req) ;
	}

	http_response memory_serves_client::call(const wchar_t *method, const wstring &path, const std::string &body)
	{
		http_response response = send_once(method, path, body) ;
		if (response.status == 401 && m_has_credentials && path != L"/login")
		{
			login(m_user, m_pass) ;	// once; its own 401 throws
			response = send_once(method, path, body) ;
		}
		return response ;
	}

	void memory_serves_client::check_server()
	{
		const http_response response = send_once(L"GET", L"/info", std::string()) ;
		// A 2.1.3 server answers /api/v1/info with 404 or an HTML page.
		if (response.status == 404 || response.status == 410)
		{
			not_v1(response.status) ;
		}
		check_status(response) ;
		json::value body ;
		const json::value *version = (try_parse(response, body) && body.is_object()) ?
			body.get_object().if_contains("api_version") : NULL ;
		if (! version || ! version->is_number() || version->to_number<double>() != 1.0)
		{
			not_v1(response.status) ;
		}
		m_max_results = count_field(body.get_object(), "max_results") ;
	}

	size_t memory_serves_client::max_results() const
	{
		return m_max_results ;
	}

	void memory_serves_client::login(wstring user, wstring pass)
	{
		json::object body ;
		body["username"] = to_utf8(user) ;
		body["password"] = to_utf8(pass) ;
		// The old token stays until a login succeeds: without one, later calls
		// would go out as anonymous and never see a 401 again. /login itself
		// never sends it.
		const http_response response = send_once(L"POST", L"/login", json::serialize(body)) ;
		if (response.status == 401)
		{
			m_user.clear() ;
			m_pass.clear() ;
			m_has_credentials = false ;
		}
		check_status(response) ;
		const json::value parsed = parse_body(response) ;
		const json::value *token = as_object(parsed, response.status).if_contains("token") ;
		if (! token || ! token->is_string() || token->get_string().empty())
		{
			bad_response(response.status, "the login answer has no token") ;
		}
		m_token = std::string(token->get_string().data(), token->get_string().size()) ;
		m_user = user ;
		m_pass = pass ;
		m_has_credentials = true ;
	}

	remote_memory_info memory_serves_client::get_memory(long id)
	{
		const http_response response = call(L"GET", memory_path(id), std::string()) ;
		check_status(response) ;
		const json::value body = parse_body(response) ;
		const json::object &object = as_object(body, response.status) ;
		remote_memory_info info ;
		info.id = static_cast<long>(number_field(object, "id")) ;
		info.name = text_field(object, "name") ;
		info.memtype = text_field(object, "memtype") ;
		info.size = static_cast<long>(number_field(object, "size")) ;
		info.creator = text_field(object, "creator") ;
		info.created_on = text_field(object, "created_on") ;
		info.client = text_field(object, "client") ;
		info.notes = text_field(object, "notes") ;
		info.source_language = text_field(object, "source_language") ;
		info.target_language = text_field(object, "target_language") ;
		info.modified_by = text_field(object, "modified_by") ;
		info.modified_on = text_field(object, "modified_on") ;
		return info ;
	}

	std::vector<remote_match> memory_serves_client::search(long id, wstring query, double min_score, bool on_trans)
	{
		json::object body ;
		body["query"] = to_utf8(query) ;
		body["min_score"] = min_score ;
		body["field"] = to_utf8(field_name(on_trans)) ;
		const http_response response = call(L"POST", memory_path(id) + L"/search", json::serialize(body)) ;
		check_status(response) ;
		return matches_from(response) ;
	}

	std::vector<remote_match> memory_serves_client::gloss(long id, wstring query, double min_score)
	{
		json::object body ;
		body["query"] = to_utf8(query) ;
		body["min_score"] = min_score ;
		const http_response response = call(L"POST", memory_path(id) + L"/gloss", json::serialize(body)) ;
		check_status(response) ;
		return matches_from(response) ;
	}

	std::vector<record_pointer> memory_serves_client::concordance(long id, wstring query, bool on_trans)
	{
		json::object body ;
		body["query"] = to_utf8(query) ;
		body["field"] = to_utf8(field_name(on_trans)) ;
		const http_response response = call(L"POST", memory_path(id) + L"/concordance", json::serialize(body)) ;
		check_status(response) ;
		const json::value parsed = parse_body(response) ;
		const json::array &items = array_field(as_object(parsed, response.status), "records", response.status) ;
		std::vector<record_pointer> records ;
		for (auto item = items.begin() ; item != items.end() ; ++item)
		{
			records.push_back(record_from_json(*item, response.status)) ;
		}
		return records ;
	}

	record_pointer memory_serves_client::record_by_id(long id, size_t rid)
	{
		const http_response response = call(L"GET", memory_path(id) + L"/records/" + number_text(rid), std::string()) ;
		if (response.status == 404)
		{
			return record_pointer() ;
		}
		check_status(response) ;
		return record_from_json(parse_body(response), response.status) ;
	}

	record_pointer memory_serves_client::add_record(long id, record_pointer rec)
	{
		const json::object body = record_to_json(rec) ;	// no "id": the server assigns it
		const http_response response = call(L"POST", memory_path(id) + L"/records", json::serialize(body)) ;
		check_status(response) ;
		return record_from_json(parse_body(response), response.status) ;
	}

	record_pointer memory_serves_client::update_record(long id, record_pointer rec)
	{
		json::object body = record_to_json(rec) ;
		// The server keeps its own creation time. Sending Felix's local one back
		// would move a time in a repeated (DST fall-back) hour on every update.
		body.erase("date_created") ;
		body["id"] = static_cast<std::uint64_t>(rec->get_id()) ;
		const http_response response = call(L"PUT", memory_path(id) + L"/records/" + number_text(rec->get_id()), json::serialize(body)) ;
		check_status(response) ;
		return record_from_json(parse_body(response), response.status) ;
	}

	void memory_serves_client::delete_record(long id, size_t rid)
	{
		const http_response response = call(L"DELETE", memory_path(id) + L"/records/" + number_text(rid), std::string()) ;
		if (response.status == 404)
		{
			return ;
		}
		check_status(response) ;
	}
}
