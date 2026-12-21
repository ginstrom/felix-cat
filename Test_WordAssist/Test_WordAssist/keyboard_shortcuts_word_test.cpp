#include "stdafx.h"
#include "keyboard_shortcuts_word.h"
#include "keyboard_shortcuts.h"
#include "key_mapper_word.h"
#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include "input_device_fake.h"
#include "output_device_fake.h"
#include "hooker.h"

bool new_keyboard_proc( WPARAM wParam, WORD wKeystrokeMsg ) ;

namespace
{
	// While alive, GetKeyState on this thread says Ctrl is down.
	struct ctrl_down
	{
		BYTE m_previous[256] ;
		ctrl_down()
		{
			::GetKeyState( VK_CONTROL ) ;
			::GetKeyboardState( m_previous ) ;
			BYTE keys[256] = { 0 } ;
			keys[VK_CONTROL] = 0x80 ;
			::SetKeyboardState( keys ) ;
		}
		~ctrl_down()
		{
			::SetKeyboardState( m_previous ) ;
		}
	};
}

BOOST_AUTO_TEST_SUITE( KeyboardShortcutsWordTest )

	using namespace shortcuts ;

	BOOST_AUTO_TEST_CASE(test_get_default_file_text)
	{
		const string text = get_default_file_text() ;
		KeyboardShortcuts keys(NULL) ;
		keys.load(text) ;

		BOOST_CHECK_EQUAL(23u, keys.m_alt_shortcuts.size()) ;
		BOOST_CHECK_EQUAL(2u, keys.m_ctrl_alt_shortcuts.size()) ;
		BOOST_CHECK_EQUAL(1u, keys.m_ctrl_shortcuts.size()) ;

		KeyboardShortcuts::shortcut_map_ptr cut = keys.m_alt_shortcuts[L'0'] ;
		BOOST_CHECK_EQUAL(CmdEntry0Action, (*cut)[0]->m_command) ;
		cut = keys.m_ctrl_shortcuts[VK_RIGHT] ;
		BOOST_CHECK_EQUAL(CmdExtendLookupAction, (*cut)[0]->m_command) ;
		cut = keys.m_ctrl_alt_shortcuts[VK_F9] ;
		BOOST_CHECK_EQUAL("ToggleShortcuts", (*cut)[0]->m_command) ;
	}
	BOOST_AUTO_TEST_CASE(test_empty_file_brings_default_text)
	{
		InputDeviceFake *fake = new InputDeviceFake ;
		fake->set_view("") ;
		input_device_ptr input(fake) ;

		output_device_ptr output(new OutputDeviceFake) ;

		string actual = get_shortcuts_text(_T("foo.xml"), input, output) ;
		string expected = get_default_file_text() ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE(test_write_default_shortcuts_file)
	{
		OutputDeviceFake *fake = new OutputDeviceFake ;
		output_device_ptr output(fake) ;

		write_default_shortcuts_file(_T("foo.xml"), output) ;

		string actual = string2string(fake->m_value) ;
		string expected = get_default_file_text() ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	// The keyboard hook has no on/off state of its own: Ctrl+Alt+F9 changes the
	// one that is saved and shown in the menu caption.
	BOOST_AUTO_TEST_CASE(test_hook_ctrl_alt_f9_toggles_the_saved_state)
	{
		KeyboardShortcuts keys(NULL) ;
		std::vector<bool> seen ;
		keys.m_on_toggle_shortcuts = [&seen](bool enabled) { seen.push_back(enabled) ; } ;
		keys.set_shortcuts_enabled(false) ;
		set_listener(&keys) ;
		{
			ctrl_down ctrl ;
			BOOST_CHECK(new_keyboard_proc(VK_F9, KF_ALTDOWN)) ;
			BOOST_CHECK(new_keyboard_proc(VK_F9, KF_ALTDOWN)) ;
		}
		set_listener(NULL) ;

		BOOST_REQUIRE_EQUAL(2u, seen.size()) ;
		BOOST_CHECK_EQUAL(true, seen[0]) ;
		BOOST_CHECK_EQUAL(false, seen[1]) ;
	}
BOOST_AUTO_TEST_SUITE_END()

#endif // #ifdef _DEBUG
