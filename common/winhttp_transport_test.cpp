#include "StdAfx.h"
#include "winhttp_transport.h"
#include "Exceptions.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

// Integration tests for the real transport (design §7): a minimal Winsock
// listener on 127.0.0.1 with an ephemeral port reads one request and sends
// a canned reply. Windows.h already brings in winsock.h, which has all
// this needs.

BOOST_AUTO_TEST_SUITE( test_winhttp_transport )

	using namespace std ;

	namespace
	{
		//! Listens on 127.0.0.1:<ephemeral>, accepts one connection, reads one
		//! request (headers plus Content-Length bytes), sends `reply`, closes.
		class one_shot_server
		{
			SOCKET m_listener ;
			int m_port ;
			string m_reply ;
			string m_request ;
			thread m_thread ;
			bool m_started ;

			void serve()
			{
				fd_set ready ;
				FD_ZERO(&ready) ;
				FD_SET(m_listener, &ready) ;
				timeval wait = { 10, 0 } ;
				if (::select(0, &ready, NULL, NULL, &wait) != 1)
				{
					return ;
				}
				SOCKET client = ::accept(m_listener, NULL, NULL) ;
				if (client == INVALID_SOCKET)
				{
					return ;
				}
				DWORD timeout_ms = 5000 ;
				::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms)) ;
				char buffer[4096] ;
				for (;;)
				{
					const int got = ::recv(client, buffer, sizeof(buffer), 0) ;
					if (got <= 0)
					{
						break ;
					}
					m_request.append(buffer, static_cast<size_t>(got)) ;
					if (request_complete())
					{
						break ;
					}
				}
				::send(client, m_reply.c_str(), static_cast<int>(m_reply.size()), 0) ;
				::shutdown(client, 1) ;	// SD_SEND
				::closesocket(client) ;
			}

			bool request_complete() const
			{
				const size_t end = m_request.find("\r\n\r\n") ;
				if (end == string::npos)
				{
					return false ;
				}
				size_t length = 0 ;
				const string marker("\r\nContent-Length:") ;
				const size_t pos = m_request.find(marker) ;
				if (pos != string::npos && pos < end)
				{
					length = static_cast<size_t>(atoi(m_request.c_str() + pos + marker.size())) ;
				}
				return m_request.size() >= end + 4 + length ;
			}

		public:
			explicit one_shot_server(const string &reply) :
				m_listener(INVALID_SOCKET), m_port(0), m_reply(reply), m_started(false)
			{
				WSADATA data ;
				::WSAStartup(MAKEWORD(2, 2), &data) ;
				m_listener = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) ;
				sockaddr_in address = {} ;
				address.sin_family = AF_INET ;
				address.sin_addr.s_addr = htonl(INADDR_LOOPBACK) ;
				address.sin_port = 0 ;
				if (::bind(m_listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
					::listen(m_listener, 1) != 0)
				{
					return ;
				}
				int size = sizeof(address) ;
				::getsockname(m_listener, reinterpret_cast<sockaddr*>(&address), &size) ;
				m_port = ntohs(address.sin_port) ;
				m_thread = thread([this] { serve() ; }) ;
				m_started = true ;
			}
			~one_shot_server()
			{
				finish() ;
				if (m_listener != INVALID_SOCKET)
				{
					::closesocket(m_listener) ;
				}
				::WSACleanup() ;
			}
			int port() const { return m_port ; }
			//! Waits for the server thread and returns the raw request it read.
			string request()
			{
				finish() ;
				return m_request ;
			}
			void finish()
			{
				if (m_started && m_thread.joinable())
				{
					m_thread.join() ;
				}
			}
		} ;

		wstring loopback_url(int port, const wstring &path)
		{
			wostringstream out ;
			out << L"http://127.0.0.1:" << port << path ;
			return out.str() ;
		}

		bool contains(const string &text, const string &part)
		{
			return text.find(part) != string::npos ;
		}

		//! A loopback port with nothing listening: bind one, then close it.
		int closed_port()
		{
			WSADATA data ;
			::WSAStartup(MAKEWORD(2, 2), &data) ;
			SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) ;
			sockaddr_in address = {} ;
			address.sin_family = AF_INET ;
			address.sin_addr.s_addr = htonl(INADDR_LOOPBACK) ;
			::bind(s, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ;
			int size = sizeof(address) ;
			::getsockname(s, reinterpret_cast<sockaddr*>(&address), &size) ;
			const int port = ntohs(address.sin_port) ;
			::closesocket(s) ;
			::WSACleanup() ;
			return port ;
		}
	}

	BOOST_AUTO_TEST_CASE( post_sends_headers_and_body_and_returns_status_and_body )
	{
		const string reply_body = "{\"ok\":true,\"text\":\"\xE6\x97\xA5\xE6\x9C\xAC\"}" ;
		ostringstream reply ;
		reply << "HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\n"
			<< "Content-Length: " << reply_body.size() << "\r\nConnection: close\r\n\r\n" << reply_body ;
		one_shot_server server(reply.str()) ;
		BOOST_REQUIRE(server.port() != 0) ;

		http_request req ;
		req.method = L"POST" ;
		req.url = loopback_url(server.port(), L"/api/v1/memories/1/search?x=1") ;
		req.headers.push_back(make_pair(wstring(L"Content-Type"), wstring(L"application/json; charset=utf-8"))) ;
		req.headers.push_back(make_pair(wstring(L"Authorization"), wstring(L"Bearer abc"))) ;
		req.body = "{\"query\":\"\xE6\x97\xA5\"}" ;

		winhttp_transport transport ;
		const http_response response = transport.send(req) ;
		const string seen = server.request() ;

		BOOST_CHECK_EQUAL(response.status, 200) ;
		BOOST_CHECK_EQUAL(response.body, reply_body) ;
		BOOST_CHECK_MESSAGE(contains(seen, "POST /api/v1/memories/1/search?x=1 HTTP/1.1\r\n"), seen) ;
		BOOST_CHECK_MESSAGE(contains(seen, "\r\nContent-Type: application/json; charset=utf-8\r\n"), seen) ;
		BOOST_CHECK_MESSAGE(contains(seen, "\r\nAuthorization: Bearer abc\r\n"), seen) ;
		BOOST_CHECK_MESSAGE(contains(seen, "\r\nContent-Length: 15\r\n"), seen) ;
		BOOST_CHECK_MESSAGE(! contains(seen, "Transfer-Encoding"), seen) ;
		BOOST_CHECK_MESSAGE(contains(seen, "\r\nUser-Agent: Felix/"), seen) ;
		BOOST_CHECK_EQUAL(seen.substr(seen.find("\r\n\r\n") + 4), req.body) ;
	}

	BOOST_AUTO_TEST_CASE( a_redirect_is_returned_not_followed )
	{
		one_shot_server server("HTTP/1.1 302 Found\r\nLocation: http://127.0.0.1:1/elsewhere\r\n"
			"Content-Length: 0\r\nConnection: close\r\n\r\n") ;
		BOOST_REQUIRE(server.port() != 0) ;

		http_request req ;
		req.method = L"GET" ;
		req.url = loopback_url(server.port(), L"/api/v1/info") ;

		winhttp_transport transport ;
		const http_response response = transport.send(req) ;
		const string seen = server.request() ;

		BOOST_CHECK_EQUAL(response.status, 302) ;
		BOOST_CHECK_EQUAL(response.body, "") ;
		BOOST_CHECK_MESSAGE(contains(seen, "GET /api/v1/info HTTP/1.1\r\n"), seen) ;
	}

	BOOST_AUTO_TEST_CASE( a_closed_port_throws )
	{
		http_request req ;
		req.method = L"GET" ;
		req.url = loopback_url(closed_port(), L"/api/v1/info") ;

		winhttp_transport transport ;
		BOOST_CHECK_THROW(transport.send(req), except::CException) ;
	}

	// #170: the UI tells "can't reach the server" from other failures by the
	// WinHTTP code, so a transport failure carries it.
	BOOST_AUTO_TEST_CASE( a_closed_port_throws_a_transport_error_with_the_winhttp_code )
	{
		http_request req ;
		req.method = L"GET" ;
		req.url = loopback_url(closed_port(), L"/api/v1/info") ;

		winhttp_transport transport ;
		try
		{
			transport.send(req) ;
			BOOST_FAIL("expected an exception") ;
		}
		catch (transport_error &e)
		{
			BOOST_CHECK_MESSAGE(e.is_unreachable(), "code " << e.code()) ;
			const std::string text(CW2A(static_cast<LPCWSTR>(e.what()), CP_UTF8)) ;
			BOOST_CHECK_MESSAGE(text.find("failed (error " + std::to_string(e.code()) + ")") != std::string::npos, text) ;
		}
	}

	BOOST_AUTO_TEST_CASE( a_bad_address_is_not_a_transport_error_with_a_code )
	{
		http_request req ;
		req.method = L"GET" ;
		req.url = L"https://localhost:8765/api/v1/info" ;

		winhttp_transport transport ;
		try
		{
			transport.send(req) ;
			BOOST_FAIL("expected an exception") ;
		}
		catch (transport_error &)
		{
			BOOST_FAIL("HTTPS isn't a WinHTTP failure") ;
		}
		catch (except::CException &)
		{
		}
	}

	BOOST_AUTO_TEST_CASE( transport_error_unreachable_codes )
	{
		BOOST_CHECK(transport_error(12002, _T("")).is_unreachable()) ;	// timed out
		BOOST_CHECK(transport_error(12007, _T("")).is_unreachable()) ;	// name not resolved
		BOOST_CHECK(transport_error(12029, _T("")).is_unreachable()) ;	// cannot connect
		BOOST_CHECK(transport_error(12030, _T("")).is_unreachable()) ;	// connection aborted
		BOOST_CHECK(! transport_error(12152, _T("")).is_unreachable()) ;	// invalid server response
		BOOST_CHECK(! transport_error(12175, _T("")).is_unreachable()) ;	// secure failure
	}

	BOOST_AUTO_TEST_CASE( sessions_never_use_a_proxy )
	{
		// Memory Serves is plain HTTP on the LAN: a system proxy would see the
		// password and tokens, and "<local>" doesn't cover dotted IP addresses.
		winhttp::internet_handle session(winhttp_transport::open_session()) ;
		BOOST_REQUIRE(session) ;
		WINHTTP_PROXY_INFO info = {} ;
		DWORD size = sizeof(info) ;
		BOOST_REQUIRE(::WinHttpQueryOption(session, WINHTTP_OPTION_PROXY, &info, &size)) ;
		BOOST_CHECK_EQUAL(info.dwAccessType, static_cast<DWORD>(WINHTTP_ACCESS_TYPE_NO_PROXY)) ;
		if (info.lpszProxy) { ::GlobalFree(info.lpszProxy) ; }
		if (info.lpszProxyBypass) { ::GlobalFree(info.lpszProxyBypass) ; }
	}

	BOOST_AUTO_TEST_CASE( https_is_rejected )
	{
		http_request req ;
		req.method = L"GET" ;
		req.url = L"https://127.0.0.1:8765/api/v1/info" ;

		winhttp_transport transport ;
		try
		{
			transport.send(req) ;
			BOOST_FAIL("expected an exception") ;
		}
		catch (except::CException &e)
		{
			const wstring message = static_cast<LPCWSTR>(e.what()) ;
			BOOST_CHECK_MESSAGE(message.find(L"http://") != wstring::npos, string(CW2A(message.c_str()))) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

#endif // UNIT_TEST
