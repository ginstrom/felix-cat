#include "StdAfx.h"
#include "winhttp_transport.h"
#include "winhttp_handle.h"
#include "Exceptions.h"

using winhttp::internet_handle ;

namespace
{
	// resolve, connect, send, receive (milliseconds); contract C7.
	const int RESOLVE_TIMEOUT = 5000 ;
	const int CONNECT_TIMEOUT = 5000 ;
	const int SEND_TIMEOUT = 15000 ;
	const int RECEIVE_TIMEOUT = 15000 ;

	//! Far above anything the API returns (search answers at most 20 matches);
	//! stops a broken server from eating memory.
	const size_t MAX_BODY = 64 * 1024 * 1024 ;

	__declspec(noreturn) void fail(const std::string &message)
	{
		throw except::CException(CString(message.c_str())) ;
	}

	//! Throws a transport_error: "<step> failed (error <code>)", with the
	//! WinHTTP code from GetLastError. Call it straight after the failing call.
	__declspec(noreturn) void fail_winhttp(const char *step)
	{
		const DWORD code = ::GetLastError() ;	// before anything can overwrite it
		std::ostringstream out ;
		out << step << " failed (error " << code << ")" ;
		throw transport_error(code, CString(out.str().c_str())) ;
	}

	std::wstring header_block(const http_request &req)
	{
		std::wstring block ;
		for (auto header = req.headers.begin() ; header != req.headers.end() ; ++header)
		{
			block += header->first + L": " + header->second + L"\r\n" ;
		}
		return block ;
	}
}

HINTERNET winhttp_transport::open_session()
{
	std::wstring agent(L"Felix/") ;
	agent += CA2W(VERSION) ;

	// Never a proxy: Memory Serves is plain HTTP on the LAN, so a proxy would
	// see the password and tokens, and the "<local>" bypass doesn't cover
	// dotted IP addresses. (The update check, to GitHub, does use the proxy.)
	return ::WinHttpOpen(agent.c_str(),
		WINHTTP_ACCESS_TYPE_NO_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS,
		0) ;
}

http_response winhttp_transport::send(const http_request &req)
{
	URL_COMPONENTS parts = {} ;
	parts.dwStructSize = sizeof(parts) ;
	parts.dwSchemeLength = (DWORD)-1 ;
	parts.dwHostNameLength = (DWORD)-1 ;
	parts.dwUrlPathLength = (DWORD)-1 ;
	parts.dwExtraInfoLength = (DWORD)-1 ;
	if (! ::WinHttpCrackUrl(req.url.c_str(), static_cast<DWORD>(req.url.size()), 0, &parts))
	{
		fail_winhttp("WinHttpCrackUrl") ;
	}
	if (parts.nScheme != INTERNET_SCHEME_HTTP)
	{
		fail("Memory Serves addresses must start with http:// (HTTPS isn't supported).") ;
	}
	const std::wstring host(parts.lpszHostName, parts.dwHostNameLength) ;
	std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength) ;
	path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength) ;
	if (path.empty())
	{
		path = L"/" ;
	}

	internet_handle session(open_session()) ;
	if (! session)
	{
		fail_winhttp("WinHttpOpen") ;
	}
	if (! ::WinHttpSetTimeouts(session, RESOLVE_TIMEOUT, CONNECT_TIMEOUT, SEND_TIMEOUT, RECEIVE_TIMEOUT))
	{
		fail_winhttp("WinHttpSetTimeouts") ;
	}

	internet_handle connection(::WinHttpConnect(session, host.c_str(), parts.nPort, 0)) ;
	if (! connection)
	{
		fail_winhttp("WinHttpConnect") ;
	}

	internet_handle request(::WinHttpOpenRequest(connection,
		req.method.c_str(),
		path.c_str(),
		NULL,
		WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES,
		0)) ;
	if (! request)
	{
		fail_winhttp("WinHttpOpenRequest") ;
	}

	DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER ;
	if (! ::WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)))
	{
		fail_winhttp("WinHttpSetOption") ;
	}

	// Giving the total length makes WinHTTP send Content-Length (the server
	// rejects chunked bodies).
	const std::wstring headers = header_block(req) ;
	const DWORD body_size = static_cast<DWORD>(req.body.size()) ;
	LPVOID body = body_size ? const_cast<char*>(req.body.data()) : WINHTTP_NO_REQUEST_DATA ;
	if (! ::WinHttpSendRequest(request,
		headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(),
		headers.empty() ? 0 : (DWORD)-1L,
		body,
		body_size,
		body_size,
		0))
	{
		fail_winhttp("WinHttpSendRequest") ;
	}
	if (! ::WinHttpReceiveResponse(request, NULL))
	{
		fail_winhttp("WinHttpReceiveResponse") ;
	}

	DWORD status = 0 ;
	DWORD status_size = sizeof(status) ;
	if (! ::WinHttpQueryHeaders(request,
		WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		WINHTTP_HEADER_NAME_BY_INDEX,
		&status,
		&status_size,
		WINHTTP_NO_HEADER_INDEX))
	{
		fail_winhttp("WinHttpQueryHeaders") ;
	}

	http_response response ;
	response.status = static_cast<int>(status) ;
	for (;;)
	{
		DWORD available = 0 ;
		if (! ::WinHttpQueryDataAvailable(request, &available))
		{
			fail_winhttp("WinHttpQueryDataAvailable") ;
		}
		if (available == 0)
		{
			break ;
		}
		std::vector<char> buffer(available) ;
		DWORD read = 0 ;
		if (! ::WinHttpReadData(request, &buffer[0], available, &read))
		{
			fail_winhttp("WinHttpReadData") ;
		}
		response.body.append(&buffer[0], read) ;
		if (response.body.size() > MAX_BODY)
		{
			fail("The server's response is too large.") ;
		}
	}
	return response ;
}
