#include "StdAfx.h"
#include "view_interface.h"
#include "record_local.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( test_view_interface )

	using namespace mem_engine;

	BOOST_AUTO_TEST_CASE( get_doc_path)
	{
		frame_view vi ;
		string expected = "http://localhost/" ;
		wstring url = L"http://localhost/foo.html" ;
		wstring docpath = vi.get_doc_path(url) ;
		CStringA actual = docpath.c_str() ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_doc_path_filesystem)
	{
		frame_view vi ;
		string expected = "file://C:/Users/RyanVista/AppData/Local/Felix/html/en/" ;
		wstring url = L"file://C:\\Users\\RyanVista\\AppData\\Local\\Felix\\html\\en\\start.html" ;
		wstring docpath = vi.get_doc_path(url) ;
		CStringA actual = docpath.c_str() ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
