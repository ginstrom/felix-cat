/*!
	@brief FakeTransport: the one shared fake for http_transport (contract C7).
	Test code only: include it from _test.cpp files.

	It replays the vendored Memory Serves contract exchanges
	(TestData\memory_serves\v1\contract\*.json, contract C6), in file-name
	order. A request matches an exchange when:
	- the method is the same;
	- the path is the same (the URL without scheme, host and port; query kept);
	- the body matches the fixture's request body, compared as parsed JSON.
	  A fixture body of null matches only an empty body. A fixture object
	  matches an object that has each of its keys with a matching value (extra
	  keys in the request are allowed, because clients send whole records
	  while the fixtures name only the fields the server needs); arrays match
	  element by element; numbers compare by value; "<any>" matches anything.
	  A request missing a fixture field doesn't match.
	- the Authorization header fits the fixture's: "Bearer <token>" matches
	  any Bearer token; any other value matches only itself; a fixture without
	  Authorization matches only a request without one. Other headers aren't
	  compared.

	Scripted responses (script) and failures (fail_next) come first, in the
	order they were queued. Every request is recorded in `requests`. An
	unmatched request gets 599 with a fake_unmatched error, so a test fails
	loudly instead of hanging.

	"<any>" in a fixture response becomes "fake-token" under "token",
	"2026-01-01T00:00:00Z" under a time field, and "" elsewhere.
 */
#pragma once

#include "http_transport.h"
#include "Exceptions.h"
#include "test_paths.h"

#include <boost/json.hpp>

#include <algorithm>
#include <deque>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>

class FakeTransport : public http_transport
{
public:
	struct exchange
	{
		std::string name ;
		std::wstring method ;
		std::string path ;
		boost::json::value body ;	//!< the fixture's request body (null for none)
		std::wstring authorization ;	//!< the fixture's Authorization header ("" for none)
		http_response response ;	//!< "<any>" already substituted
	} ;

	std::vector<http_request> requests ;
	std::vector<exchange> exchanges ;

	static std::shared_ptr<FakeTransport> from_fixtures()
	{
		std::shared_ptr<FakeTransport> fake(new FakeTransport) ;
		const CString folder = test_paths::repo_path(_T("TestData\\memory_serves\\v1\\contract")) ;
		std::vector<std::wstring> names ;
		WIN32_FIND_DATA found = {} ;
		HANDLE search = ::FindFirstFile(folder + _T("\\*.json"), &found) ;
		if (search != INVALID_HANDLE_VALUE)
		{
			do
			{
				names.push_back(found.cFileName) ;
			} while (::FindNextFile(search, &found)) ;
			::FindClose(search) ;
		}
		std::sort(names.begin(), names.end()) ;
		for (auto name = names.begin() ; name != names.end() ; ++name)
		{
			const std::wstring path = std::wstring(static_cast<LPCWSTR>(folder)) + L"\\" + *name ;
			std::ifstream in(path.c_str(), std::ios::binary) ;
			const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) ;
			const boost::json::value parsed = boost::json::parse(text) ;
			const boost::json::object &file = parsed.as_object() ;
			if (! file.contains("request"))
			{
				continue ;	// seed.json
			}
			const boost::json::object &request = file.at("request").as_object() ;
			const boost::json::object &response = file.at("response").as_object() ;
			exchange item ;
			item.name = boost::json::value_to<std::string>(file.at("name")) ;
			item.method = widen(boost::json::value_to<std::string>(request.at("method"))) ;
			item.path = boost::json::value_to<std::string>(request.at("path")) ;
			item.body = request.at("body") ;
			const boost::json::object &headers = request.at("headers").as_object() ;
			if (headers.contains("Authorization"))
			{
				item.authorization = widen(boost::json::value_to<std::string>(headers.at("Authorization"))) ;
			}
			item.response.status = static_cast<int>(response.at("status").to_number<int64_t>()) ;
			const boost::json::value &body = response.at("body") ;
			if (! body.is_null())
			{
				item.response.body = boost::json::serialize(substitute_any(body, "")) ;
			}
			fake->exchanges.push_back(item) ;
		}
		return fake ;
	}

	//! Queues a response, returned before any fixture matching.
	void script(http_response r)
	{
		queued item ;
		item.fail = false ;
		item.response = r ;
		m_queue.push_back(item) ;
	}

	//! Queues a transport failure: that send throws except::CException.
	void fail_next(std::wstring message)
	{
		queued item ;
		item.fail = true ;
		item.message = message ;
		m_queue.push_back(item) ;
	}

	//! Queues a WinHTTP failure with its error code, as winhttp_transport
	//! throws it: that send throws a transport_error.
	void fail_next_winhttp(unsigned long code, std::wstring message)
	{
		queued item ;
		item.fail = true ;
		item.message = message ;
		item.winhttp_code = code ;
		m_queue.push_back(item) ;
	}

	//! The fixture exchange with this name (throws std::out_of_range if none).
	const exchange &fixture(const std::string &name) const
	{
		for (auto item = exchanges.begin() ; item != exchanges.end() ; ++item)
		{
			if (item->name == name)
			{
				return *item ;
			}
		}
		throw std::out_of_range("no contract exchange named " + name) ;
	}

	//! The path part of a URL: scheme, host and port removed, query kept.
	static std::string path_of(const std::wstring &url)
	{
		std::wstring rest = url ;
		const size_t scheme = rest.find(L"://") ;
		if (scheme != std::wstring::npos)
		{
			const size_t slash = rest.find(L'/', scheme + 3) ;
			rest = slash == std::wstring::npos ? std::wstring(L"/") : rest.substr(slash) ;
		}
		return std::string(CW2A(rest.c_str(), CP_UTF8)) ;
	}

	http_response send(const http_request &req)
	{
		requests.push_back(req) ;
		if (! m_queue.empty())
		{
			const queued item = m_queue.front() ;
			m_queue.pop_front() ;
			if (item.fail)
			{
				if (item.winhttp_code)
				{
					throw transport_error(item.winhttp_code, CString(item.message.c_str())) ;
				}
				throw except::CException(CString(item.message.c_str())) ;
			}
			return item.response ;
		}
		const std::string path = path_of(req.url) ;
		for (auto item = exchanges.begin() ; item != exchanges.end() ; ++item)
		{
			if (item->method == req.method && item->path == path &&
				authorization_matches(item->authorization, authorization_of(req)) &&
				body_matches(item->body, req.body))
			{
				return item->response ;
			}
		}
		boost::json::object detail ;
		detail["code"] = "fake_unmatched" ;
		detail["message"] = std::string(CW2A(req.method.c_str(), CP_UTF8)) + " " + path ;
		boost::json::object error ;
		error["error"] = detail ;
		http_response unmatched ;
		unmatched.status = 599 ;
		unmatched.body = boost::json::serialize(error) ;
		return unmatched ;
	}

private:
	struct queued
	{
		queued() : fail(false), winhttp_code(0) {}
		bool fail ;
		unsigned long winhttp_code ;
		std::wstring message ;
		http_response response ;
	} ;
	std::deque<queued> m_queue ;

	static std::wstring widen(const std::string &text)
	{
		return std::wstring(CA2W(text.c_str(), CP_UTF8)) ;
	}

	static std::wstring authorization_of(const http_request &req)
	{
		for (auto header = req.headers.begin() ; header != req.headers.end() ; ++header)
		{
			if (_wcsicmp(header->first.c_str(), L"Authorization") == 0)
			{
				return header->second ;
			}
		}
		return std::wstring() ;
	}

	static bool authorization_matches(const std::wstring &fixture, const std::wstring &actual)
	{
		const std::wstring bearer(L"Bearer ") ;
		if (fixture == L"Bearer <token>")
		{
			return actual.size() > bearer.size() && actual.compare(0, bearer.size(), bearer) == 0 ;
		}
		return fixture == actual ;
	}

	static bool is_any(const boost::json::value &value)
	{
		return value.is_string() && value.get_string() == "<any>" ;
	}

	static bool body_matches(const boost::json::value &fixture, const std::string &body)
	{
		if (fixture.is_null())
		{
			return body.empty() ;
		}
		boost::system::error_code error ;
		const boost::json::value actual = boost::json::parse(body, error) ;
		if (error)
		{
			return false ;
		}
		return matches(fixture, actual) ;
	}

	static bool matches(const boost::json::value &pattern, const boost::json::value &actual)
	{
		if (is_any(pattern))
		{
			return true ;
		}
		if (pattern.is_object())
		{
			if (! actual.is_object())
			{
				return false ;
			}
			const boost::json::object &have = actual.get_object() ;
			const boost::json::object &want = pattern.get_object() ;
			for (auto field = want.begin() ; field != want.end() ; ++field)
			{
				auto found = have.find(field->key()) ;
				if (found == have.end() || ! matches(field->value(), found->value()))
				{
					return false ;
				}
			}
			return true ;
		}
		if (pattern.is_array())
		{
			if (! actual.is_array() || actual.get_array().size() != pattern.get_array().size())
			{
				return false ;
			}
			for (size_t i = 0 ; i < pattern.get_array().size() ; ++i)
			{
				if (! matches(pattern.get_array()[i], actual.get_array()[i]))
				{
					return false ;
				}
			}
			return true ;
		}
		if (pattern.is_number())
		{
			return actual.is_number() && pattern.to_number<double>() == actual.to_number<double>() ;
		}
		return pattern == actual ;
	}

	static bool is_time_field(const std::string &key)
	{
		return key == "date_created" || key == "last_modified" || key == "created_on" || key == "modified_on" ;
	}

	static boost::json::value substitute_any(const boost::json::value &value, const std::string &key)
	{
		if (is_any(value))
		{
			if (key == "token")
			{
				return boost::json::value("fake-token") ;
			}
			if (is_time_field(key))
			{
				return boost::json::value("2026-01-01T00:00:00Z") ;
			}
			return boost::json::value("") ;
		}
		if (value.is_object())
		{
			boost::json::object result ;
			const boost::json::object &object = value.get_object() ;
			for (auto field = object.begin() ; field != object.end() ; ++field)
			{
				result[field->key()] = substitute_any(field->value(), std::string(field->key())) ;
			}
			return result ;
		}
		if (value.is_array())
		{
			boost::json::array result ;
			const boost::json::array &array = value.get_array() ;
			for (auto item = array.begin() ; item != array.end() ; ++item)
			{
				result.push_back(substitute_any(*item, key)) ;
			}
			return result ;
		}
		return value ;
	}
} ;
