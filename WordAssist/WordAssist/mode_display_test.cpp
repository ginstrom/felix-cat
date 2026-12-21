#include "stdafx.h"
#include "mode_display_fake.h"
#include "mode_menus_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// The Felix menu's caption, which menu belongs to a mode, and whether an
// activated window's menu and toolbar must be updated.
BOOST_AUTO_TEST_SUITE( word_mode_display_test )

	const bool SHORTCUTS_ON = true ;
	const bool SHORTCUTS_OFF = false ;

	BOOST_AUTO_TEST_CASE( menu_caption_shows_the_mode_and_the_shortcut_state )
	{
		BOOST_CHECK( felix_menu_caption( toolbar_translation_mode, SHORTCUTS_ON ) == L"Feli&x" ) ;
		BOOST_CHECK( felix_menu_caption( toolbar_translation_mode, SHORTCUTS_OFF ) == L"Feli&x [-]" ) ;
		BOOST_CHECK( felix_menu_caption( toolbar_review_mode, SHORTCUTS_ON ) == L"Feli&x [*]" ) ;
		BOOST_CHECK( felix_menu_caption( toolbar_review_mode, SHORTCUTS_OFF ) == L"Feli&x [*] [-]" ) ;
	}
	// The classic menu was always "Feli&x", with the shortcuts off too.
	BOOST_AUTO_TEST_CASE( classic_menu_caption_shows_the_shortcut_state )
	{
		BOOST_CHECK( felix_menu_caption( toolbar_classic_mode, SHORTCUTS_ON ) == L"Feli&x" ) ;
		BOOST_CHECK( felix_menu_caption( toolbar_classic_mode, SHORTCUTS_OFF ) == L"Feli&x [-]" ) ;
	}

	BOOST_AUTO_TEST_CASE( each_new_interface_mode_gets_its_menu )
	{
		mode_menus_fake translation ;
		switch_to_mode_menu( translation, toolbar_translation_mode ) ;
		BOOST_CHECK_EQUAL( translation.made, "translation " ) ;
		mode_menus_fake review ;
		switch_to_mode_menu( review, toolbar_review_mode ) ;
		BOOST_CHECK_EQUAL( review.made, "review " ) ;
	}
	// Turning the shortcuts on or off replaced the classic menu with the
	// Translation Mode menu.
	BOOST_AUTO_TEST_CASE( classic_interface_gets_the_classic_menu )
	{
		mode_menus_fake classic ;
		switch_to_mode_menu( classic, toolbar_classic_mode ) ;
		BOOST_CHECK_EQUAL( classic.made, "classic " ) ;
	}

	BOOST_AUTO_TEST_CASE( felix_menu_is_known_by_its_caption )
	{
		BOOST_CHECK( is_felix_menu( L"Feli&x" ) ) ;
		BOOST_CHECK( is_felix_menu( L"Feli&x [*] [-]" ) ) ;
		BOOST_CHECK( is_felix_menu( L"&TransAssist" ) ) ;
		BOOST_CHECK( ! is_felix_menu( L"&File" ) ) ;
		BOOST_CHECK( ! is_felix_menu( L"" ) ) ;
	}

	BOOST_AUTO_TEST_CASE( up_to_date_window_is_left_alone )
	{
		const toolbar_mode modes[] = { toolbar_classic_mode, toolbar_translation_mode, toolbar_review_mode } ;
		const bool states[] = { SHORTCUTS_ON, SHORTCUTS_OFF } ;
		for ( int m = 0 ; m < 3 ; ++m )
		{
			for ( int s = 0 ; s < 2 ; ++s )
			{
				const mode_display_fake window( felix_menu_caption( modes[ m ], states[ s ] ), L"switch" ) ;
				BOOST_CHECK( shows_mode( window, modes[ m ], L"switch", states[ s ] ) ) ;
			}
		}
	}
	BOOST_AUTO_TEST_CASE( window_with_another_button_text_is_not_up_to_date )
	{
		const mode_display_fake window( L"Feli&x", L"to review" ) ;
		BOOST_CHECK( ! shows_mode( window, toolbar_translation_mode, L"to review (Japanese)", SHORTCUTS_ON ) ) ;
	}
	// Turning the shortcuts on or off changes only the active window's menu,
	// and the other windows' "[-]" was never checked.
	BOOST_AUTO_TEST_CASE( shortcuts_turned_off_in_another_window )
	{
		const mode_display_fake translation( L"Feli&x", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( translation, toolbar_translation_mode, L"switch", SHORTCUTS_OFF ) ) ;
		const mode_display_fake review( L"Feli&x [*]", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( review, toolbar_review_mode, L"switch", SHORTCUTS_OFF ) ) ;
		const mode_display_fake classic( L"Feli&x", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( classic, toolbar_classic_mode, L"switch", SHORTCUTS_OFF ) ) ;
	}
	BOOST_AUTO_TEST_CASE( shortcuts_turned_on_in_another_window )
	{
		const mode_display_fake translation( L"Feli&x [-]", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( translation, toolbar_translation_mode, L"switch", SHORTCUTS_ON ) ) ;
		const mode_display_fake review( L"Feli&x [*] [-]", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( review, toolbar_review_mode, L"switch", SHORTCUTS_ON ) ) ;
		const mode_display_fake classic( L"Feli&x [-]", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( classic, toolbar_classic_mode, L"switch", SHORTCUTS_ON ) ) ;
	}
	BOOST_AUTO_TEST_CASE( window_without_a_menu_is_not_up_to_date )
	{
		const mode_display_fake window( L"", L"switch" ) ;
		BOOST_CHECK( ! shows_mode( window, toolbar_translation_mode, L"switch", SHORTCUTS_ON ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
