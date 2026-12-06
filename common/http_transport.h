/*!
	@brief A minimal HTTP transport interface (contract C7).

	winhttp_transport is the real implementation; tests use the one shared
	fake, FakeTransport (Felix/fake_transport.h).
 */
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

struct http_request
{
	std::wstring method ;
	std::wstring url ;
	std::vector<std::pair<std::wstring, std::wstring>> headers ;
	std::string body ;	//!< UTF-8
} ;

struct http_response
{
	int status = 0 ;
	std::string body ;
} ;

class http_transport
{
public:
	virtual ~http_transport() {}
	//! Sends the request and returns the response, whatever its status.
	//! Throws except::CException on transport failure (unreachable host, timeout).
	virtual http_response send(const http_request &req) = 0 ;
} ;

typedef std::shared_ptr<http_transport> transport_ptr ;
