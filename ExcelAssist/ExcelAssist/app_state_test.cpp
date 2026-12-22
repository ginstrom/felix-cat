#include "stdafx.h"
#include "app_state.h"
#include "trans_history.h"

#ifdef UNIT_TEST


#include <boost/test/unit_test.hpp>
BOOST_AUTO_TEST_SUITE( test_app_state )

	BOOST_AUTO_TEST_CASE(test_toolbar_visible)
	{
		app_state properties ;
		BOOST_CHECK(properties.get_toolbar_visible()) ;
		properties.set_toolbar_visible(FALSE) ;
		BOOST_CHECK(! properties.get_toolbar_visible()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #94: without the history component, which the installer doesn't include, "Use
// translation history" caused a COM error in Get and Next, Reflect Trans Edits and more.
BOOST_AUTO_TEST_SUITE( trans_history_test )

	BOOST_AUTO_TEST_CASE( installed_only_if_registered )
	{
		BOOST_CHECK( is_trans_history_installed( L"Scripting.FileSystemObject" ) ) ;
		BOOST_CHECK( ! is_trans_history_installed( L"FelixTransHistory.NoSuchServer" ) ) ;
	}
	BOOST_AUTO_TEST_CASE( setting_ignored_if_not_installed )
	{
		app_state props ;
		props.m_use_trans_hist = TRUE ;
		BOOST_CHECK_EQUAL( props.get_use_trans_hist() != FALSE, is_trans_history_installed( EXCEL_TRANS_HISTORY_SERVER ) ) ;
	}
	BOOST_AUTO_TEST_CASE( setting_off_stays_off )
	{
		app_state props ;
		props.m_use_trans_hist = FALSE ;
		BOOST_CHECK( ! props.get_use_trans_hist() ) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif
