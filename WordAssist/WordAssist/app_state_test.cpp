#include "stdafx.h"
#include "app_state.h"
#include "Properties.h"
#include "trans_history.h"
#include "test_hkcu.h"


#include <boost/test/unit_test.hpp>

static const wchar_t maru_char_array[] =
{
	0x0021	// EXCLAMATION MARK
	, 0x002E	// FULL STOP
	, 0x003F	// QUESTION MARK

	, 0x3002	// IDEOGRAPHIC FULL STOP
	, 0xFF61	// HALFWIDTH IDEOGRAPHIC FULL STOP

	, 0xFF0E	// FULLWIDTH FULL STOP
	, 0xFF1F	// FULLWIDTH QUESTION MARK
	, 0xFF01	// FULLWIDTH EXCLAMATION MARK

	, L'\0'		// end of array
} ;

BOOST_AUTO_TEST_SUITE( test_app_state )

BOOST_AUTO_TEST_CASE( initial_values_seg_chars )
{
	app_state state ;
	CString expected = CW2T(maru_char_array) ;
	CString actual(state.m_data.m_segChars) ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}

BOOST_AUTO_TEST_CASE( initial_values_manual_url )
{
	app_state state ;
	CString expected = _T("https://ginstrom.github.io/felix-cat/manual/en/word.html") ;
	CString actual(state.m_data.m_manual_url) ;
	BOOST_CHECK_EQUAL( expected, actual) ;
}

// #82: PowerPoint wrote its own language values (0xCA English, 0xCE Japanese) to Word's key,
// and Word's Preferences then opened in Japanese with no language selected.
BOOST_AUTO_TEST_CASE( known_gui_lang_keeps_english )
{
	BOOST_CHECK_EQUAL( known_gui_lang( PREF_LANG_ENGLISH ), (int)PREF_LANG_ENGLISH ) ;
}
BOOST_AUTO_TEST_CASE( known_gui_lang_keeps_japanese )
{
	BOOST_CHECK_EQUAL( known_gui_lang( PREF_LANG_JAPANESE ), (int)PREF_LANG_JAPANESE ) ;
}
BOOST_AUTO_TEST_CASE( known_gui_lang_makes_an_unknown_value_english )
{
	BOOST_CHECK_EQUAL( known_gui_lang( 0xCA ), (int)PREF_LANG_ENGLISH ) ;
	BOOST_CHECK_EQUAL( known_gui_lang( 0xCE ), (int)PREF_LANG_ENGLISH ) ;
	BOOST_CHECK_EQUAL( known_gui_lang( -1 ), (int)PREF_LANG_ENGLISH ) ;
}
BOOST_AUTO_TEST_SUITE_END()

// #82: OnMenuPreferences corrects the language before opening the dialog.
// The dialog used to read the registry again, so the dialog showed the
// uncorrected value (0xCA: neither language button selected).
BOOST_AUTO_TEST_SUITE( preferences_dialog_test )

	// A registry of our own where Word's key holds 0xCA. Without it, the
	// tests would pass whatever the dialog does on a machine with no such key.
	struct saved_powerpoint_language
	{
		TestHkcu hkcu ;

		saved_powerpoint_language()
		{
			app_state saved ;
			saved.set_preferred_gui_lang( 0xCA ) ;
			BOOST_REQUIRE( saved.write_to_registry() ) ;

			// Reading it back must work, or the dialog tests prove nothing.
			app_state read ;
			BOOST_REQUIRE( read.read_from_registry() ) ;
			BOOST_REQUIRE_EQUAL( read.get_preferred_gui_lang(), 0xCA ) ;
		}
	} ;

	BOOST_FIXTURE_TEST_CASE( english_dialog_shows_the_given_properties, saved_powerpoint_language )
	{
		app_state props ;
		props.set_preferred_gui_lang( 12345 ) ;
		CPropertiesDlgE dlg( props ) ;
		BOOST_CHECK_EQUAL( dlg.get_properties().get_preferred_gui_lang(), 12345 ) ;
	}
	BOOST_FIXTURE_TEST_CASE( japanese_dialog_shows_the_given_properties, saved_powerpoint_language )
	{
		app_state props ;
		props.set_preferred_gui_lang( 12345 ) ;
		CPropertiesDlgJ dlg( props ) ;
		BOOST_CHECK_EQUAL( dlg.get_properties().get_preferred_gui_lang(), 12345 ) ;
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
		props.m_data.m_use_trans_hist = TRUE ;
		BOOST_CHECK_EQUAL( props.get_use_trans_hist() != FALSE, is_trans_history_installed( WORD_TRANS_HISTORY_SERVER ) ) ;
	}
	BOOST_AUTO_TEST_CASE( setting_off_stays_off )
	{
		app_state props ;
		props.m_data.m_use_trans_hist = FALSE ;
		BOOST_CHECK( ! props.get_use_trans_hist() ) ;
	}
	// The dialog has a Translation History tab only if it's installed
	BOOST_AUTO_TEST_CASE( preferences_tab_only_if_installed )
	{
		const int num_tabs = is_trans_history_installed( WORD_TRANS_HISTORY_SERVER ) ? 4 : 3 ;
		app_state props ;
		CPropertiesDlgE english( props ) ;
		BOOST_CHECK_EQUAL( english.GetPageCount(), num_tabs ) ;
		CPropertiesDlgJ japanese( props ) ;
		BOOST_CHECK_EQUAL( japanese.GetPageCount(), num_tabs ) ;
	}

BOOST_AUTO_TEST_SUITE_END()
