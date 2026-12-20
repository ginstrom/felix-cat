#include "stdafx.h"
#include "app_state.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
BOOST_AUTO_TEST_SUITE( app_state_test )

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
	BOOST_AUTO_TEST_CASE( test_initial_values_seg_chars )
	{
		app_state state ;
		CString expected = CW2T(maru_char_array) ;
		CString actual(state.m_data.m_segChars) ;
		BOOST_CHECK_EQUAL( expected, actual) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #82: PowerPoint kept its preferences in the Word add-in's registry key.
BOOST_AUTO_TEST_SUITE( app_state_registry_key_test )

	BOOST_AUTO_TEST_CASE( powerpoint_key_is_not_words )
	{
		BOOST_CHECK( CString( PPT_PROPERTIES_KEY ) != CString( WORD_PROPERTIES_KEY ) ) ;
		BOOST_CHECK_EQUAL( CString( PPT_PROPERTIES_KEY ), CString( _T("Software\\AssistantSuite\\FelixPowerPointInterface") ) ) ;
	}

	// The shared key held Word's language values (0, 1) or PowerPoint's (IDC_LANG_*).
	BOOST_AUTO_TEST_CASE( shared_word_japanese_is_japanese )
	{
		BOOST_CHECK_EQUAL( gui_lang_from_shared_key( 1 ), (int)PREF_LANG_JAPANESE ) ;
	}
	BOOST_AUTO_TEST_CASE( shared_powerpoint_japanese_is_japanese )
	{
		BOOST_CHECK_EQUAL( gui_lang_from_shared_key( PREF_LANG_JAPANESE ), (int)PREF_LANG_JAPANESE ) ;
	}
	BOOST_AUTO_TEST_CASE( shared_word_english_is_english )
	{
		BOOST_CHECK_EQUAL( gui_lang_from_shared_key( 0 ), (int)PREF_LANG_ENGLISH ) ;
	}
	BOOST_AUTO_TEST_CASE( shared_powerpoint_english_is_english )
	{
		BOOST_CHECK_EQUAL( gui_lang_from_shared_key( PREF_LANG_ENGLISH ), (int)PREF_LANG_ENGLISH ) ;
	}
	BOOST_AUTO_TEST_CASE( shared_unknown_language_is_english )
	{
		BOOST_CHECK_EQUAL( gui_lang_from_shared_key( 0x1234 ), (int)PREF_LANG_ENGLISH ) ;
	}

	// Keys under HKEY_CURRENT_USER\Software\Felix-unit-tests, deleted before and after each test.
	const LPCTSTR TEST_ROOT = _T("Software\\Felix-unit-tests") ;
	const LPCTSTR TEST_FROM = _T("Software\\Felix-unit-tests\\FelixWordInterface") ;
	const LPCTSTR TEST_TO = _T("Software\\Felix-unit-tests\\FelixPowerPointInterface") ;

	struct test_keys
	{
		test_keys() { ::RegDeleteTree( HKEY_CURRENT_USER, TEST_ROOT ) ; }
		~test_keys() { ::RegDeleteTree( HKEY_CURRENT_USER, TEST_ROOT ) ; }

		void set( LPCTSTR key, LPCTSTR name, DWORD value )
		{
			CRegKey rk ;
			BOOST_REQUIRE_EQUAL( rk.Create( HKEY_CURRENT_USER, key ), ERROR_SUCCESS ) ;
			BOOST_REQUIRE_EQUAL( rk.SetDWORDValue( name, value ), ERROR_SUCCESS ) ;
		}
		bool get( LPCTSTR key, LPCTSTR name, DWORD &value )
		{
			CRegKey rk ;
			if ( rk.Open( HKEY_CURRENT_USER, key, KEY_READ ) != ERROR_SUCCESS )
			{
				return false ;
			}
			return rk.QueryDWORDValue( name, value ) == ERROR_SUCCESS ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( migration_copies_the_shared_values )
	{
		test_keys keys ;
		keys.set( _T("Software\\Felix-unit-tests\\FelixWordInterface\\PROPERTIES"), _T("RAISE_FELIX"), 1 ) ;
		keys.set( _T("Software\\Felix-unit-tests\\FelixWordInterface\\PROPERTIES"), _T("NAVIGATION_RULE"), NAV_TYPE_ASK ) ;

		BOOST_CHECK( migrate_shared_properties( HKEY_CURRENT_USER, TEST_FROM, TEST_TO ) ) ;

		DWORD value = 0 ;
		BOOST_CHECK( keys.get( _T("Software\\Felix-unit-tests\\FelixPowerPointInterface\\PROPERTIES"), _T("RAISE_FELIX"), value ) ) ;
		BOOST_CHECK_EQUAL( value, 1u ) ;
		BOOST_CHECK( keys.get( _T("Software\\Felix-unit-tests\\FelixPowerPointInterface\\PROPERTIES"), _T("NAVIGATION_RULE"), value ) ) ;
		BOOST_CHECK_EQUAL( value, (DWORD)NAV_TYPE_ASK ) ;
	}
	BOOST_AUTO_TEST_CASE( migration_converts_words_japanese )
	{
		test_keys keys ;
		keys.set( _T("Software\\Felix-unit-tests\\FelixWordInterface\\PROPERTIES"), _T("PREFERRED_GUI_LANG"), 1 ) ;

		migrate_shared_properties( HKEY_CURRENT_USER, TEST_FROM, TEST_TO ) ;

		DWORD value = 0 ;
		BOOST_CHECK( keys.get( _T("Software\\Felix-unit-tests\\FelixPowerPointInterface\\PROPERTIES"), _T("PREFERRED_GUI_LANG"), value ) ) ;
		BOOST_CHECK_EQUAL( value, (DWORD)PREF_LANG_JAPANESE ) ;
	}
	BOOST_AUTO_TEST_CASE( migration_leaves_the_word_key_alone )
	{
		test_keys keys ;
		keys.set( _T("Software\\Felix-unit-tests\\FelixWordInterface\\PROPERTIES"), _T("PREFERRED_GUI_LANG"), 1 ) ;

		migrate_shared_properties( HKEY_CURRENT_USER, TEST_FROM, TEST_TO ) ;

		DWORD value = 0 ;
		BOOST_CHECK( keys.get( _T("Software\\Felix-unit-tests\\FelixWordInterface\\PROPERTIES"), _T("PREFERRED_GUI_LANG"), value ) ) ;
		BOOST_CHECK_EQUAL( value, 1u ) ;
	}
	BOOST_AUTO_TEST_CASE( migration_does_not_overwrite_powerpoints_own_key )
	{
		test_keys keys ;
		keys.set( _T("Software\\Felix-unit-tests\\FelixWordInterface\\PROPERTIES"), _T("RAISE_FELIX"), 1 ) ;
		keys.set( _T("Software\\Felix-unit-tests\\FelixPowerPointInterface\\PROPERTIES"), _T("RAISE_FELIX"), 0 ) ;

		BOOST_CHECK( ! migrate_shared_properties( HKEY_CURRENT_USER, TEST_FROM, TEST_TO ) ) ;

		DWORD value = 1 ;
		BOOST_CHECK( keys.get( _T("Software\\Felix-unit-tests\\FelixPowerPointInterface\\PROPERTIES"), _T("RAISE_FELIX"), value ) ) ;
		BOOST_CHECK_EQUAL( value, 0u ) ;
	}
	BOOST_AUTO_TEST_CASE( migration_without_a_word_key_does_nothing )
	{
		test_keys keys ;

		BOOST_CHECK( ! migrate_shared_properties( HKEY_CURRENT_USER, TEST_FROM, TEST_TO ) ) ;

		DWORD value = 0 ;
		BOOST_CHECK( ! keys.get( _T("Software\\Felix-unit-tests\\FelixPowerPointInterface\\PROPERTIES"), _T("RAISE_FELIX"), value ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif
