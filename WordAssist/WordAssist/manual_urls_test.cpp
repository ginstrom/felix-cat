#include "stdafx.h"
#include "manual_urls.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

// issue #50: the add-in Help entries open the refreshed manual pages
BOOST_AUTO_TEST_SUITE( test_manual_urls )

	BOOST_AUTO_TEST_CASE( english_page )
	{
		BOOST_CHECK_EQUAL( CString(_T("https://ginstrom.github.io/felix-cat/manual/en/word.html")),
						   felix_manual_url(_T("word.html"), false) ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_page )
	{
		BOOST_CHECK_EQUAL( CString(_T("https://ginstrom.github.io/felix-cat/manual/jp/powerpoint.html")),
						   felix_manual_url(_T("powerpoint.html"), true) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
