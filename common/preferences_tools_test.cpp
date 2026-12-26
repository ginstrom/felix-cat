#include "stdafx.h"
#include "preferences_tools.h"

#ifdef UNIT_TEST
#include <boost/test/unit_test.hpp>

// #211, #212. What the buttons show needs a dialog, so that isn't covered here.
BOOST_AUTO_TEST_SUITE( TestPreferencesTools )

	BOOST_AUTO_TEST_CASE( unregistered_server )
	{
		BOOST_CHECK(! are_preferences_tools_installed(L"Felix.NoSuchServer")) ;
	}
	BOOST_AUTO_TEST_CASE( registered_server )
	{
		BOOST_CHECK(are_preferences_tools_installed(L"Scripting.FileSystemObject")) ;	// part of Windows
	}
	BOOST_AUTO_TEST_CASE( messages_in_both_languages )
	{
		const std::wstring rules = no_rule_manager_message(false) ;
		const std::wstring shortcuts = no_shortcuts_editor_message(false) ;
		BOOST_CHECK(rules.find(L"doesn't include the Rule Manager") != std::wstring::npos) ;
		BOOST_CHECK(shortcuts.find(L"doesn't include the keyboard shortcuts editor") != std::wstring::npos) ;
		BOOST_CHECK(std::wstring(no_rule_manager_message(true)).find(L"\x7F6E\x63DB\x30EB\x30FC\x30EB") != std::wstring::npos) ;
		BOOST_CHECK(std::wstring(no_shortcuts_editor_message(true)).find(L"\x30B7\x30E7\x30FC\x30C8") != std::wstring::npos) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
