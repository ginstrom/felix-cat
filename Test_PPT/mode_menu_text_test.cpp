#include "stdafx.h"
#include "mode_menu_target_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// #80 and #105: the Get/Set items and the mode item of the PowerPoint Felix menu.
BOOST_AUTO_TEST_SUITE( mode_menu_text_test )

	const bool TRANSLATION = true ;
	const bool REVIEW = false ;

	// Sets the text as CConnect does, and checks that each item got
	// `caption` as both its caption and its tooltip, set once.
	void check_item( bool translation_mode, int lang, mode_menu_item item, int caption )
	{
		mode_menu_target_fake menu ;
		set_mode_menu_text( menu, translation_mode, lang ) ;
		BOOST_CHECK_EQUAL( menu.caption( item ), caption ) ;
		BOOST_CHECK_EQUAL( menu.tooltip( item ), caption ) ;
		BOOST_CHECK_EQUAL( menu.times_set[ item ], 1 ) ;
	}

	// The saved language is PREF_LANG_JAPANESE, not the Windows LANG_JAPANESE.
	BOOST_AUTO_TEST_CASE( saved_japanese_is_japanese )
	{
		BOOST_CHECK( gui_is_japanese( PREF_LANG_JAPANESE ) ) ;
	}
	BOOST_AUTO_TEST_CASE( saved_english_is_not_japanese )
	{
		BOOST_CHECK( ! gui_is_japanese( PREF_LANG_ENGLISH ) ) ;
	}
	BOOST_AUTO_TEST_CASE( windows_language_id_is_not_a_saved_language )
	{
		BOOST_CHECK( ! gui_is_japanese( LANG_JAPANESE ) ) ;
	}

	// #80: each item's label names the command it runs.
	BOOST_AUTO_TEST_CASE( english_translation_mode_get_set_labels )
	{
		check_item( TRANSLATION, PREF_LANG_ENGLISH, mode_menu_get, IDB_GET ) ;
		check_item( TRANSLATION, PREF_LANG_ENGLISH, mode_menu_get_and_next, IDB_GET_AND_NEXT ) ;
		check_item( TRANSLATION, PREF_LANG_ENGLISH, mode_menu_set, IDB_SET ) ;
		check_item( TRANSLATION, PREF_LANG_ENGLISH, mode_menu_set_and_next, IDB_SET_AND_NEXT ) ;
	}
	// #80: in Review Mode the same commands restore and correct.
	BOOST_AUTO_TEST_CASE( english_review_mode_get_set_labels )
	{
		check_item( REVIEW, PREF_LANG_ENGLISH, mode_menu_get, IDS_MENU_RESTORE_E ) ;
		check_item( REVIEW, PREF_LANG_ENGLISH, mode_menu_get_and_next, IDS_MENU_RESTORE_AND_NEXT_E ) ;
		check_item( REVIEW, PREF_LANG_ENGLISH, mode_menu_set, IDS_MENU_CORRECT_E ) ;
		check_item( REVIEW, PREF_LANG_ENGLISH, mode_menu_set_and_next, IDS_MENU_CORRECT_AND_NEXT_E ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_translation_mode_get_set_labels )
	{
		check_item( TRANSLATION, PREF_LANG_JAPANESE, mode_menu_get, IDS_GET_J ) ;
		check_item( TRANSLATION, PREF_LANG_JAPANESE, mode_menu_get_and_next, IDS_GET_AND_NEXT_J ) ;
		check_item( TRANSLATION, PREF_LANG_JAPANESE, mode_menu_set, IDS_SET_J ) ;
		check_item( TRANSLATION, PREF_LANG_JAPANESE, mode_menu_set_and_next, IDS_SET_AND_NEXT_J ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_review_mode_get_set_labels )
	{
		check_item( REVIEW, PREF_LANG_JAPANESE, mode_menu_get, IDS_MENU_RESTORE_J ) ;
		check_item( REVIEW, PREF_LANG_JAPANESE, mode_menu_get_and_next, IDS_MENU_RESTORE_AND_NEXT_J ) ;
		check_item( REVIEW, PREF_LANG_JAPANESE, mode_menu_set, IDS_CORRECT_TRANS_J ) ;
		check_item( REVIEW, PREF_LANG_JAPANESE, mode_menu_set_and_next, IDS_MENU_CORRECT_AND_NEXT_J ) ;
	}

	// #173: the item was captioned with its tooltip.
	BOOST_AUTO_TEST_CASE( extend_lookup_has_its_own_caption_and_tooltip )
	{
		const bool modes[] = { TRANSLATION, REVIEW } ;
		for ( int m = 0 ; m < 2 ; ++m )
		{
			mode_menu_target_fake menu ;
			set_mode_menu_text( menu, modes[ m ], PREF_LANG_ENGLISH ) ;
			BOOST_CHECK_EQUAL( menu.caption( mode_menu_extend_lookup ), IDS_EXTEND_LOOKUP ) ;
			BOOST_CHECK_EQUAL( menu.tooltip( mode_menu_extend_lookup ), IDS_EXTEND_LOOKUP_TT ) ;
			check_item( modes[ m ], PREF_LANG_JAPANESE, mode_menu_extend_lookup, IDS_EXTEND_LOOKUP_J ) ;
		}
	}

	// #105: the mode item names the mode it switches to, in the menu's language.
	BOOST_AUTO_TEST_CASE( english_translation_mode_switch_item )
	{
		check_item( TRANSLATION, PREF_LANG_ENGLISH, mode_menu_switch_mode, IDS_TO_REVIEW_MODE_E ) ;
	}
	BOOST_AUTO_TEST_CASE( english_review_mode_switch_item )
	{
		check_item( REVIEW, PREF_LANG_ENGLISH, mode_menu_switch_mode, IDS_TO_TRANS_MODE_E ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_translation_mode_switch_item )
	{
		check_item( TRANSLATION, PREF_LANG_JAPANESE, mode_menu_switch_mode, IDS_TO_REVIEW_MODE_J ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_review_mode_switch_item )
	{
		check_item( REVIEW, PREF_LANG_JAPANESE, mode_menu_switch_mode, IDS_TO_TRANS_MODE_J ) ;
	}

	// A mode switch, then a language change, as CConnect calls it: the last call wins.
	BOOST_AUTO_TEST_CASE( switch_then_change_language )
	{
		mode_menu_target_fake menu ;
		set_mode_menu_text( menu, TRANSLATION, PREF_LANG_ENGLISH ) ;
		set_mode_menu_text( menu, REVIEW, PREF_LANG_ENGLISH ) ;
		BOOST_CHECK_EQUAL( menu.caption( mode_menu_switch_mode ), IDS_TO_TRANS_MODE_E ) ;
		set_mode_menu_text( menu, REVIEW, PREF_LANG_JAPANESE ) ;
		BOOST_CHECK_EQUAL( menu.caption( mode_menu_switch_mode ), IDS_TO_TRANS_MODE_J ) ;
		BOOST_CHECK_EQUAL( menu.caption( mode_menu_get_and_next ), IDS_MENU_RESTORE_AND_NEXT_J ) ;
		set_mode_menu_text( menu, TRANSLATION, PREF_LANG_JAPANESE ) ;
		BOOST_CHECK_EQUAL( menu.caption( mode_menu_switch_mode ), IDS_TO_REVIEW_MODE_J ) ;
	}

	// Every item gets text, and nothing else is touched.
	BOOST_AUTO_TEST_CASE( sets_all_six_items_once )
	{
		mode_menu_target_fake menu ;
		set_mode_menu_text( menu, REVIEW, PREF_LANG_JAPANESE ) ;
		BOOST_CHECK_EQUAL( menu.text.size(), 6u ) ;
		for ( int item = 0 ; item < mode_menu_item_count ; ++item )
		{
			BOOST_CHECK_EQUAL( menu.times_set[ item ], 1 ) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
