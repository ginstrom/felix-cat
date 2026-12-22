#include "stdafx.h"
#include "menu_controls_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// Making the Felix menu again without leaving old menus in the Normal
// template (#195).
BOOST_AUTO_TEST_SUITE( felix_menu_test )

	static void add_button( menu_controls_fake &menu, const std::wstring &text )
	{
		menu.add_button( menu.count() + 1 ) ;
		menu.controls.back().text = text ;
	}
	static void add_menu( menu_controls_fake &menu, const std::wstring &text )
	{
		menu.add_menu() ;
		menu.controls.back().text = text ;
	}

	// Makes the menu as CConnect does: items, the glossary submenu, an item.
	static void make_menu( menu_controls_fake &bar, const std::wstring &caption, const std::wstring &item )
	{
		const int position = find_felix_menu( bar ) ;
		bar.controls.at( position - 1 ).text = caption ;
		menu_controls_fake &menu = bar.menu_at( position ) ;
		menu_filler items( menu ) ;
		menu.controls.at( items.next_button() - 1 ).text = item + L"1" ;
		menu.controls.at( items.next_button() - 1 ).text = item + L"2" ;
		const int glossary = items.next_menu() ;
		menu.controls.at( glossary - 1 ).text = L"glossary" ;
		menu_controls_fake &submenu = menu.menu_at( glossary ) ;
		menu_filler entries( submenu ) ;
		submenu.controls.at( entries.next_button() - 1 ).text = item + L"entry" ;
		entries.finish() ;
		menu.controls.at( items.next_button() - 1 ).text = item + L"last" ;
		items.finish() ;
	}

	BOOST_AUTO_TEST_CASE( first_menu_goes_after_words_own )
	{
		menu_controls_fake bar ;
		add_button( bar, L"File" ) ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		BOOST_CHECK( bar.captions() == L"File Feli&x(t1 t2 glossary(tentry) tlast)" ) ;
		BOOST_CHECK_EQUAL( *bar.deleted_menus, 0 ) ;
	}

	BOOST_AUTO_TEST_CASE( new_menu_replaces_all_the_old_items_in_order )
	{
		menu_controls_fake bar ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		make_menu( bar, L"Feli&x [*]", L"r" ) ;
		BOOST_CHECK( bar.captions() == L"Feli&x [*](r1 r2 glossary(rentry) rlast)" ) ;
	}

	BOOST_AUTO_TEST_CASE( making_the_menu_again_deletes_no_menu )
	{
		menu_controls_fake bar ;
		for ( int i = 0 ; i < 10 ; ++i )
		{
			make_menu( bar, i % 2 ? L"Feli&x [*]" : L"Feli&x [-]", L"t" ) ;
		}
		BOOST_CHECK_EQUAL( bar.count(), 1 ) ;
		BOOST_CHECK_EQUAL( *bar.deleted_menus, 0 ) ;
	}

	// Switching modes or changing the preferences from the menu makes the menu
	// again while Word handles the click. Word refused to delete the item.
	BOOST_AUTO_TEST_CASE( menu_can_be_made_again_from_its_own_item )
	{
		menu_controls_fake bar ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		bar.menu_at( 1 ).controls.back().clicked = true ;
		BOOST_CHECK_NO_THROW( make_menu( bar, L"Feli&x [*]", L"r" ) ) ;
		BOOST_CHECK( bar.captions() == L"Feli&x [*](r1 r2 glossary(rentry) rlast)" ) ;
	}

	BOOST_AUTO_TEST_CASE( menu_stays_where_it_was )
	{
		menu_controls_fake bar ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		add_button( bar, L"Other" ) ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		BOOST_CHECK( bar.captions() == L"Feli&x(t1 t2 glossary(tentry) tlast) Other" ) ;
	}

	// One menu is kept; any more would show Felix twice.
	BOOST_AUTO_TEST_CASE( extra_felix_menus_are_deleted )
	{
		menu_controls_fake bar ;
		add_menu( bar, L"T&ransAssist" ) ;
		add_menu( bar, L"&Other" ) ;
		add_menu( bar, L"Feli&x" ) ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		BOOST_CHECK( bar.captions() == L"Feli&x(t1 t2 glossary(tentry) tlast) &Other()" ) ;
		BOOST_CHECK_EQUAL( *bar.deleted_menus, 1 ) ;
	}

	// A menu saved by another version can have other items.
	BOOST_AUTO_TEST_CASE( longer_old_menu_loses_the_items_that_are_left )
	{
		menu_controls_fake bar ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		add_button( bar.menu_at( 1 ), L"old" ) ;
		add_menu( bar.menu_at( 1 ), L"old menu" ) ;
		add_button( bar.menu_at( 1 ).menu_at( 3 ), L"old entry" ) ;
		make_menu( bar, L"Feli&x", L"r" ) ;
		BOOST_CHECK( bar.captions() == L"Feli&x(r1 r2 glossary(rentry) rlast)" ) ;
	}

	BOOST_AUTO_TEST_CASE( submenu_in_another_place_is_still_used_again )
	{
		menu_controls_fake early ;
		add_menu( early, L"Felix" ) ;
		add_menu( early.menu_at( 1 ), L"glossary" ) ;
		make_menu( early, L"Feli&x", L"t" ) ;
		BOOST_CHECK( early.captions() == L"Feli&x(t1 t2 glossary(tentry) tlast)" ) ;
		BOOST_CHECK_EQUAL( *early.deleted_menus, 0 ) ;

		menu_controls_fake late ;
		add_menu( late, L"Felix" ) ;
		for ( int i = 0 ; i < 4 ; ++i )
		{
			add_button( late.menu_at( 1 ), L"old" ) ;
		}
		add_menu( late.menu_at( 1 ), L"glossary" ) ;
		make_menu( late, L"Feli&x", L"t" ) ;
		BOOST_CHECK( late.captions() == L"Feli&x(t1 t2 glossary(tentry) tlast)" ) ;
		BOOST_CHECK_EQUAL( *late.deleted_menus, 0 ) ;
	}

	// A button can't hold the items, so it can't be kept.
	BOOST_AUTO_TEST_CASE( button_with_the_felix_caption_is_replaced )
	{
		menu_controls_fake bar ;
		add_button( bar, L"Felix" ) ;
		make_menu( bar, L"Feli&x", L"t" ) ;
		BOOST_CHECK( bar.captions() == L"Feli&x(t1 t2 glossary(tentry) tlast)" ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
