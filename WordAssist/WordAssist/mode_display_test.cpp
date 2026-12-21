#include "stdafx.h"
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

BOOST_AUTO_TEST_SUITE_END()

#endif
