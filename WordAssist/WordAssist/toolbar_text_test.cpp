#include "stdafx.h"
#include "toolbar_text.h"
#include "toolbar_text_target_fake.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

// The text of the Word Felix toolbar's buttons, by mode and language.
BOOST_AUTO_TEST_SUITE( word_toolbar_text_test )

	// Sets the text as CConnect does, and checks the button got `string_id`, once.
	void check_button( toolbar_mode mode, int lang, toolbar_button button, int string_id )
	{
		toolbar_text_target_fake toolbar ;
		set_toolbar_text( toolbar, mode, lang ) ;
		BOOST_CHECK_EQUAL( toolbar.text_of( button ), string_id ) ;
		BOOST_CHECK_EQUAL( toolbar.times_set[ button ], 1 ) ;
	}

	BOOST_AUTO_TEST_CASE( classic_interface_has_no_review_mode )
	{
		BOOST_CHECK_EQUAL( current_toolbar_mode( true, true ), toolbar_classic_mode ) ;
		BOOST_CHECK_EQUAL( current_toolbar_mode( true, false ), toolbar_classic_mode ) ;
		BOOST_CHECK_EQUAL( current_toolbar_mode( false, true ), toolbar_translation_mode ) ;
		BOOST_CHECK_EQUAL( current_toolbar_mode( false, false ), toolbar_review_mode ) ;
	}

	// Review finding: a language change showed the mode again, and no mode
	// set the Help button's text, so it stayed in the old language until
	// Word restarted.
	BOOST_AUTO_TEST_CASE( help_button_is_labelled_in_every_mode_and_language )
	{
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_help, IDS_MENU_HELP ) ;
		check_button( toolbar_translation_mode, PREF_LANG_JAPANESE, toolbar_help, IDS_MENU_HELP_J ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_help, IDS_MENU_HELP ) ;
		check_button( toolbar_review_mode, PREF_LANG_JAPANESE, toolbar_help, IDS_MENU_HELP_J ) ;
		check_button( toolbar_classic_mode, PREF_LANG_ENGLISH, toolbar_help, IDS_CLASSIC_MENU_HELP ) ;
		check_button( toolbar_classic_mode, PREF_LANG_JAPANESE, toolbar_help, IDS_CLASSIC_MENU_HELP_J ) ;
	}
	BOOST_AUTO_TEST_CASE( language_change_relabels_help )
	{
		toolbar_text_target_fake toolbar ;
		set_toolbar_text( toolbar, toolbar_review_mode, PREF_LANG_ENGLISH ) ;
		set_toolbar_text( toolbar, toolbar_review_mode, PREF_LANG_JAPANESE ) ;
		BOOST_CHECK_EQUAL( toolbar.text_of( toolbar_help ), IDS_MENU_HELP_J ) ;
	}

	BOOST_AUTO_TEST_CASE( every_button_is_labelled_once_in_every_mode_and_language )
	{
		const toolbar_mode modes[] = { toolbar_classic_mode, toolbar_translation_mode, toolbar_review_mode } ;
		const int langs[] = { PREF_LANG_ENGLISH, PREF_LANG_JAPANESE } ;
		for ( int m = 0 ; m < 3 ; ++m )
		{
			for ( int l = 0 ; l < 2 ; ++l )
			{
				toolbar_text_target_fake toolbar ;
				set_toolbar_text( toolbar, modes[ m ], langs[ l ] ) ;
				BOOST_CHECK_EQUAL( toolbar.text.size(), static_cast< size_t >( toolbar_button_count ) ) ;
				for ( int button = 0 ; button < toolbar_button_count ; ++button )
				{
					BOOST_CHECK_EQUAL( toolbar.times_set[ button ], 1 ) ;
				}
			}
		}
	}

	// The labels switch_to_*_toolbar gave the other buttons before this table.
	BOOST_AUTO_TEST_CASE( english_translation_mode_labels )
	{
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_lookup, IDS_MENU_LOOKUP ) ;
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_lookup_next, IDS_MENU_LOOKUP_NEXT ) ;
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_get, IDS_MENU_GET ) ;
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_get_and_next, IDS_MENU_GET_AND_NEXT ) ;
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_set, IDS_MENU_REGISTER ) ;
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_set_and_next, IDS_MENU_SET_AND_NEXT ) ;
		check_button( toolbar_translation_mode, PREF_LANG_ENGLISH, toolbar_switch_mode, IDS_MENU_TO_REVIEW_MODE ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_translation_mode_labels )
	{
		check_button( toolbar_translation_mode, PREF_LANG_JAPANESE, toolbar_lookup, IDS_MENU_LOOKUP_J ) ;
		check_button( toolbar_translation_mode, PREF_LANG_JAPANESE, toolbar_get, IDS_MENU_GET_J ) ;
		check_button( toolbar_translation_mode, PREF_LANG_JAPANESE, toolbar_set, IDS_MENU_REGISTER_J ) ;
		check_button( toolbar_translation_mode, PREF_LANG_JAPANESE, toolbar_switch_mode, IDS_MENU_TO_REVIEW_MODE_J ) ;
	}
	BOOST_AUTO_TEST_CASE( english_review_mode_labels )
	{
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_lookup, IDS_MENU_LOOKUP_TRANS ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_lookup_next, IDS_MENU_LOOKUP_NEXT_TRANS ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_get, IDS_MENU_RESTORE ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_get_and_next, IDS_MENU_RESTORE_AND_NEXT ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_set, IDS_MENU_CORRECT_TRANS ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_set_and_next, IDS_MENU_CORRECT_AND_NEXT ) ;
		check_button( toolbar_review_mode, PREF_LANG_ENGLISH, toolbar_switch_mode, IDS_MENU_TO_TRANS_MODE ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_review_mode_labels )
	{
		check_button( toolbar_review_mode, PREF_LANG_JAPANESE, toolbar_get, IDS_MENU_RESTORE_J ) ;
		check_button( toolbar_review_mode, PREF_LANG_JAPANESE, toolbar_switch_mode, IDS_MENU_TO_TRANS_MODE_J ) ;
	}
	BOOST_AUTO_TEST_CASE( classic_labels )
	{
		check_button( toolbar_classic_mode, PREF_LANG_ENGLISH, toolbar_lookup, IDS_CLASSIC_MENU_LOOKUP ) ;
		check_button( toolbar_classic_mode, PREF_LANG_ENGLISH, toolbar_get, IDS_CLASSIC_MENU_GET ) ;
		check_button( toolbar_classic_mode, PREF_LANG_ENGLISH, toolbar_switch_mode, IDS_CLASSIC_MENU_GLOSS_N ) ;
		check_button( toolbar_classic_mode, PREF_LANG_JAPANESE, toolbar_lookup, IDS_CLASSIC_MENU_LOOKUP_J ) ;
		check_button( toolbar_classic_mode, PREF_LANG_JAPANESE, toolbar_switch_mode, IDS_CLASSIC_MENU_GLOSS_N_J ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
