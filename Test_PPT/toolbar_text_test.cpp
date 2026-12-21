#include "stdafx.h"
#include "toolbar_text.h"
#include "toolbar_text_target_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// The text of the PowerPoint Felix toolbar's buttons, by mode and language.
BOOST_AUTO_TEST_SUITE( toolbar_text_test )

	const bool TRANSLATION = true ;
	const bool REVIEW = false ;

	// Sets the text as CConnect does, and checks the button got `string_id`, once.
	void check_button( bool translation_mode, int lang, toolbar_button button, int string_id )
	{
		toolbar_text_target_fake toolbar ;
		set_toolbar_text( toolbar, translation_mode, lang ) ;
		BOOST_CHECK_EQUAL( toolbar.text_of( button ), string_id ) ;
		BOOST_CHECK_EQUAL( toolbar.times_set[ button ], 1 ) ;
	}

	// Review finding: Review Mode didn't set the Help button's text, so after a
	// language change it stayed in the old language.
	BOOST_AUTO_TEST_CASE( help_button_is_labelled_in_every_mode_and_language )
	{
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_help, IDB_HELP ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_help, IDS_HELP_J ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_help, IDB_HELP ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_help, IDS_HELP_J ) ;
	}
	BOOST_AUTO_TEST_CASE( language_change_in_review_mode_relabels_help )
	{
		toolbar_text_target_fake toolbar ;
		set_toolbar_text( toolbar, REVIEW, PREF_LANG_ENGLISH ) ;
		set_toolbar_text( toolbar, REVIEW, PREF_LANG_JAPANESE ) ;
		BOOST_CHECK_EQUAL( toolbar.text_of( toolbar_help ), IDS_HELP_J ) ;
	}

	BOOST_AUTO_TEST_CASE( every_button_is_labelled_once_in_every_mode_and_language )
	{
		const bool modes[] = { TRANSLATION, REVIEW } ;
		const int langs[] = { PREF_LANG_ENGLISH, PREF_LANG_JAPANESE } ;
		for ( int m = 0 ; m < 2 ; ++m )
		{
			for ( int l = 0 ; l < 2 ; ++l )
			{
				toolbar_text_target_fake toolbar ;
				set_toolbar_text( toolbar, modes[ m ], langs[ l ] ) ;
				BOOST_CHECK_EQUAL( toolbar.text.size(), static_cast< size_t >( toolbar_button_count ) ) ;
				for ( int button = 0 ; button < toolbar_button_count ; ++button )
				{
					BOOST_CHECK_EQUAL( toolbar.times_set[ button ], 1 ) ;
					BOOST_CHECK( toolbar.text_of( static_cast< toolbar_button >( button ) ) != 0 ) ;
				}
			}
		}
	}

	// #196: in Translation Mode the mode button was labelled as the glossary command.
	BOOST_AUTO_TEST_CASE( english_translation_mode_labels )
	{
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_lookup, IDB_LOOKUP ) ;
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_lookup_next, IDB_LOOKUP_NEXT ) ;
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_get, IDB_GET ) ;
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_get_and_next, IDB_GET_AND_NEXT ) ;
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_set, IDB_SET ) ;
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_set_and_next, IDB_SET_AND_NEXT ) ;
		check_button( TRANSLATION, PREF_LANG_ENGLISH, toolbar_switch_mode, IDS_TO_REVIEW_MODE_E ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_translation_mode_labels )
	{
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_lookup, IDS_LOOKUP_J ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_lookup_next, IDS_LOOKUP_NEXT_J ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_get, IDS_GET_J ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_get_and_next, IDS_GET_AND_NEXT_J ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_set, IDS_SET_J ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_set_and_next, IDS_SET_AND_NEXT_J ) ;
		check_button( TRANSLATION, PREF_LANG_JAPANESE, toolbar_switch_mode, IDS_TO_REVIEW_MODE_J ) ;
	}
	BOOST_AUTO_TEST_CASE( english_review_mode_labels )
	{
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_lookup, IDS_LOOKUP_REVIEW_TB_E ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_lookup_next, IDS_LOOKUP_NEXT_REVIEW_TB_E ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_get, IDS_GET_REVIEW_TB_E ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_get_and_next, IDS_GET_AND_NEXT_REVIEW_TB_E ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_set, IDS_SET_REVIEW_TB_E ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_set_and_next, IDS_SET_AND_NEXT_REVIEW_TB_E ) ;
		check_button( REVIEW, PREF_LANG_ENGLISH, toolbar_switch_mode, IDS_TO_TRANS_MODE_E ) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_review_mode_labels )
	{
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_lookup, IDS_LOOKUP_REVIEW_TB_J ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_lookup_next, IDS_LOOKUP_NEXT_REVIEW_TB_J ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_get, IDS_GET_REVIEW_TB_J ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_get_and_next, IDS_GET_AND_NEXT_REVIEW_TB_J ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_set, IDS_SET_REVIEW_TB_J ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_set_and_next, IDS_SET_AND_NEXT_REVIEW_TB_J ) ;
		check_button( REVIEW, PREF_LANG_JAPANESE, toolbar_switch_mode, IDS_TO_TRANS_MODE_J ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
