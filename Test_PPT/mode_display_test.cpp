#include "stdafx.h"
#include "mode_display_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// Whether an activated window's Felix menu and toolbar must be updated.
BOOST_AUTO_TEST_SUITE( mode_display_test )

	const bool SHORTCUTS_ON = true ;
	const bool SHORTCUTS_OFF = false ;

	BOOST_AUTO_TEST_CASE( menu_caption_shows_the_shortcut_state )
	{
		BOOST_CHECK( felix_menu_caption( SHORTCUTS_ON ) == L"Feli&x" ) ;
		BOOST_CHECK( felix_menu_caption( SHORTCUTS_OFF ) == L"Feli&x [-]" ) ;
	}
	BOOST_AUTO_TEST_CASE( up_to_date_window_is_left_alone )
	{
		const mode_display_fake on( L"Feli&x", L"to review", L"review" ) ;
		BOOST_CHECK( shows_mode( on, L"to review", L"review", SHORTCUTS_ON ) ) ;
		const mode_display_fake off( L"Feli&x [-]", L"to review", L"review" ) ;
		BOOST_CHECK( shows_mode( off, L"to review", L"review", SHORTCUTS_OFF ) ) ;
	}
	BOOST_AUTO_TEST_CASE( window_showing_another_mode_is_not_up_to_date )
	{
		const mode_display_fake window( L"Feli&x", L"to review", L"review" ) ;
		BOOST_CHECK( ! shows_mode( window, L"to translation", L"review", SHORTCUTS_ON ) ) ;
		BOOST_CHECK( ! shows_mode( window, L"to review", L"translation", SHORTCUTS_ON ) ) ;
	}
	// Review finding: turning the shortcuts on or off changes only the active
	// window's menu, and the other windows' "[-]" was never checked.
	BOOST_AUTO_TEST_CASE( shortcuts_turned_off_in_another_window )
	{
		const mode_display_fake window( L"Feli&x", L"to review", L"review" ) ;
		BOOST_CHECK( ! shows_mode( window, L"to review", L"review", SHORTCUTS_OFF ) ) ;
	}
	BOOST_AUTO_TEST_CASE( shortcuts_turned_on_in_another_window )
	{
		const mode_display_fake window( L"Feli&x [-]", L"to review", L"review" ) ;
		BOOST_CHECK( ! shows_mode( window, L"to review", L"review", SHORTCUTS_ON ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
