/*!
	@brief A minimal HTTP transport interface (contract C7).

	winhttp_transport is the real implementation; tests use the one shared
	fake, FakeTransport (Felix/fake_transport.h).
 */
#pragma once

#include "Exceptions.h"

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

//! A transport failure that has a WinHTTP error code: Felix got no HTTP
//! answer. After a timeout, the server may still have handled the request. what() is the technical text ("WinHttpSendRequest failed
//! (error 12029)"), for the log; the UI says it in plain words.
class transport_error : public except::CException
{
	unsigned long m_code ;
public:
	transport_error(unsigned long code, const CString message) :
		except::CException(message),
		m_code(code)
	{
	}
	unsigned long code() const { return m_code ; }
	//! True if there was no contact with the server: timed out (12002), name
	//! not resolved (12007), cannot connect (12029), or the connection was
	//! reset or aborted (12030).
	bool is_unreachable() const
	{
		return m_code == 12002 || m_code == 12007 || m_code == 12029 || m_code == 12030 ;
	}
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
