/*!
	@brief The real http_transport, over WinHTTP (contract C7).

	HTTP only (no TLS), any port, no redirects. Timeouts: resolve 5 s,
	connect 5 s, send 15 s, receive 15 s.
 */
#pragma once

#include "http_transport.h"
#include "winhttp_handle.h"

class winhttp_transport : public http_transport
{
public:
	http_response send(const http_request &req) ;
	//! The WinHTTP session send uses (the caller closes it); NULL on failure.
	static HINTERNET open_session() ;
} ;
