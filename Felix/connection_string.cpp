#include "StdAfx.h"
#include "connection_string.h"
#include "Exceptions.h"

namespace mem_engine
{
	namespace
	{
		__declspec(noreturn) void not_a_connection_string()
		{
			throw except::CException(_T("That isn't a Memory Serves connection string.")) ;
		}

		std::wstring lower(std::wstring text)
		{
			for (size_t i = 0 ; i < text.size() ; ++i)
			{
				if (text[i] >= L'A' && text[i] <= L'Z')
				{
					text[i] = static_cast<wchar_t>(text[i] - L'A' + L'a') ;
				}
			}
			return text ;
		}

		bool starts_with(const std::wstring &text, const std::wstring &prefix)
		{
			return text.compare(0, prefix.size(), prefix) == 0 ;
		}

		bool all_digits(const std::wstring &text)
		{
			if (text.empty())
			{
				return false ;
			}
			for (size_t i = 0 ; i < text.size() ; ++i)
			{
				if (text[i] < L'0' || text[i] > L'9')
				{
					return false ;
				}
			}
			return true ;
		}

		std::wstring trimmed(const std::wstring &text)
		{
			const wchar_t *space = L" \t\r\n" ;
			const size_t first = text.find_first_not_of(space) ;
			if (first == std::wstring::npos)
			{
				return std::wstring() ;
			}
			const size_t last = text.find_last_not_of(space) ;
			return text.substr(first, last - first + 1) ;
		}

		//! host or host:port, with a numeric port.
		bool is_host(const std::wstring &host)
		{
			if (host.empty())
			{
				return false ;
			}
			const size_t colon = host.find(L':') ;
			if (colon == std::wstring::npos)
			{
				return true ;
			}
			return colon > 0 && all_digits(host.substr(colon + 1)) && host.substr(colon + 1).size() <= 5 ;
		}
	}

	connection_target parse_connection_string(const std::wstring &conn)
	{
		std::wstring rest = trimmed(conn) ;
		const std::wstring folded = lower(rest) ;
		if (starts_with(folded, L"https://"))
		{
			throw except::CException(_T("Memory Serves 3.0 doesn't support HTTPS yet.")) ;
		}
		if (starts_with(folded, L"http://"))
		{
			rest = rest.substr(7) ;
		}
		else if (rest.find(L"://") != std::wstring::npos)
		{
			not_a_connection_string() ;
		}

		const size_t slash = rest.find(L'/') ;
		if (slash == std::wstring::npos)
		{
			not_a_connection_string() ;
		}
		const std::wstring host = rest.substr(0, slash) ;
		std::wstring path = lower(rest.substr(slash)) ;
		if (! is_host(host))
		{
			not_a_connection_string() ;
		}
		if (! path.empty() && path[path.size() - 1] == L'/')
		{
			path.erase(path.size() - 1) ;	// one trailing slash
		}

		const wchar_t *prefixes[] = { L"/api/v1/memories/", L"/api/mems/", L"/jsonapi/mems/" } ;
		std::wstring id_text ;
		bool known = false ;
		for (size_t i = 0 ; i < sizeof(prefixes) / sizeof(prefixes[0]) ; ++i)
		{
			if (starts_with(path, prefixes[i]))
			{
				id_text = path.substr(wcslen(prefixes[i])) ;
				known = true ;
				break ;
			}
		}
		// The id: digits only, at most 9 of them (fits a long), and not 0.
		if (! known || ! all_digits(id_text) || id_text.size() > 9)
		{
			not_a_connection_string() ;
		}
		const long id = _wtol(id_text.c_str()) ;
		if (id <= 0)
		{
			not_a_connection_string() ;
		}

		connection_target target ;
		target.base_url = L"http://" + host + L"/api/v1" ;
		target.memory_id = id ;
		return target ;
	}
}
