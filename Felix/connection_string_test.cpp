#include "StdAfx.h"
#include "connection_string.h"
#include "Exceptions.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>

// Every row of the connection-string table in design 5.6.3.

BOOST_AUTO_TEST_SUITE( test_connection_string )

	using namespace mem_engine ;
	using std::wstring ;

	namespace
	{
		const char *HTTPS_ERROR = "Memory Serves 3.0 doesn't support HTTPS yet." ;
		const char *NOT_A_CONNECTION = "That isn't a Memory Serves connection string." ;

		std::string narrow(const wstring &text)
		{
			return std::string(CW2A(text.c_str(), CP_UTF8)) ;
		}

		//! The parser's error message, or "no error".
		std::string error_of(const wstring &conn)
		{
			try
			{
				parse_connection_string(conn) ;
			}
			catch (except::CException &e)
			{
				return std::string(CT2A(e.what())) ;
			}
			return "no error" ;
		}

		void check_parsed(const wstring &conn, const wstring &base, long id)
		{
			BOOST_TEST_CONTEXT(narrow(conn))
			{
				connection_target target ;
				BOOST_REQUIRE_NO_THROW(target = parse_connection_string(conn)) ;
				BOOST_CHECK_EQUAL(narrow(target.base_url), narrow(base)) ;
				BOOST_CHECK_EQUAL(target.memory_id, id) ;
			}
		}
	}

	BOOST_AUTO_TEST_CASE( v1_form )
	{
		check_parsed(L"http://h:8765/api/v1/memories/3", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( v1_form_with_a_trailing_slash )
	{
		check_parsed(L"http://h:8765/api/v1/memories/3/", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( old_api_form_with_a_trailing_slash )
	{
		check_parsed(L"http://h:8765/api/mems/3/", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( old_api_form_without_a_trailing_slash )
	{
		check_parsed(L"http://h:8765/api/mems/3", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( jsonapi_form_with_a_trailing_slash )
	{
		check_parsed(L"http://h:8765/jsonapi/mems/3/", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( jsonapi_form_without_a_trailing_slash )
	{
		check_parsed(L"http://h:8765/jsonapi/mems/3", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( no_scheme_assumes_http )
	{
		check_parsed(L"h:8765/api/mems/3", L"http://h:8765/api/v1", 3) ;
		check_parsed(L"127.0.0.1:8765/api/v1/memories/12/", L"http://127.0.0.1:8765/api/v1", 12) ;
	}

	BOOST_AUTO_TEST_CASE( scheme_and_path_ignore_case_and_surrounding_spaces )
	{
		check_parsed(L"  HTTP://h:8765/API/Mems/3/ ", L"http://h:8765/api/v1", 3) ;
	}

	BOOST_AUTO_TEST_CASE( https_is_rejected )
	{
		BOOST_CHECK_EQUAL(error_of(L"https://h:8765/api/v1/memories/3"), HTTPS_ERROR) ;
		BOOST_CHECK_EQUAL(error_of(L"HTTPS://h:8765/api/mems/3/"), HTTPS_ERROR) ;
	}

	BOOST_AUTO_TEST_CASE( garbage_is_rejected )
	{
		BOOST_CHECK_EQUAL(error_of(L""), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"spam"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"C:\\memories\\spam.ftm"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"ftp://h:8765/api/mems/3/"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/v1/memories/"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/v1/mems/3"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/mems/3/records"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http:///api/mems/3/"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:port/api/mems/3/"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/mems/3//"), NOT_A_CONNECTION) ;
	}

	BOOST_AUTO_TEST_CASE( a_non_numeric_id_is_rejected )
	{
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/mems/spam/"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/v1/memories/3a"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/v1/memories/-3"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/v1/memories/0"), NOT_A_CONNECTION) ;
		BOOST_CHECK_EQUAL(error_of(L"http://h:8765/api/v1/memories/99999999999999999999"), NOT_A_CONNECTION) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
