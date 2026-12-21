#include "stdafx.h"
#include "keyboard_shortcuts.h"
#include "key_mapper_fake.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
BOOST_AUTO_TEST_SUITE( KeyboardShortcutsLoadTest )

	using namespace shortcuts ;

	BOOST_AUTO_TEST_CASE(test_load_simple)
	{
		KeyMapperFake mapper ;
		shortcuts::KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		string text = "<shortcuts>"
			"<shortcut>"
			"<type>CTRL</type>"
			"<first>k</first>"
			"<second />"
			"<command>GetAndNext</command>"
			"</shortcut>"
			"</shortcuts>" ;
		keyboard_shortcuts.load(text) ;
		BOOST_CHECK_EQUAL(1u, keyboard_shortcuts.m_ctrl_shortcuts.size()) ;
		KeyboardShortcuts::shortcut_map_ptr cut = keyboard_shortcuts.m_ctrl_shortcuts[L'K'] ;
		shortcut_ptr keyboard_shortcut = (*cut)[0] ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_type, shortcuts::SHORTCUT_CTRL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_firstkey, L'K') ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_secondkey, 0) ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_command, "GetAndNext") ;
	}
	BOOST_AUTO_TEST_CASE(test_load_twice)
	{
		KeyMapperFake mapper ;
		shortcuts::KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		string text = "<shortcuts>"
			"<shortcut>"
			"<type>CTRL</type>"
			"<first>k</first>"
			"<second />"
			"<command>GetAndNext</command>"
			"</shortcut>"
			"</shortcuts>" ;
		keyboard_shortcuts.load(text) ;
		text = "<shortcuts>"
			"<shortcut>"
			"<type>ALT</type>"
			"<first>k</first>"
			"<second />"
			"<command>DoSomeFoo</command>"
			"</shortcut>"
			"</shortcuts>" ;
		keyboard_shortcuts.load(text) ;
		BOOST_CHECK_EQUAL(0u, keyboard_shortcuts.m_ctrl_shortcuts.size()) ;
		BOOST_CHECK_EQUAL(1u, keyboard_shortcuts.m_alt_shortcuts.size()) ;
		KeyboardShortcuts::shortcut_map_ptr cut = keyboard_shortcuts.m_alt_shortcuts[L'K'] ;
		shortcut_ptr keyboard_shortcut = (*cut)[0] ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_type, shortcuts::SHORTCUT_ALT) ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_firstkey, L'K') ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_secondkey, 0) ;
	}
	BOOST_AUTO_TEST_CASE(test_load_alt)
	{
		KeyMapperFake mapper ;
		shortcuts::KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		string text = "<shortcuts>"
			"<shortcut>"
			"<type>alt</type>"
			"<first>k</first>"
			"<second />"
			"<command>GetAndNext</command>"
			"</shortcut>"
			"</shortcuts>";
		keyboard_shortcuts.load(text) ;
		BOOST_CHECK_EQUAL(1u, keyboard_shortcuts.m_alt_shortcuts.size()) ;
		KeyboardShortcuts::shortcut_map_ptr cut = keyboard_shortcuts.m_alt_shortcuts[L'K'] ;
		shortcut_ptr keyboard_shortcut = (*cut)[0] ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_type, shortcuts::SHORTCUT_ALT) ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_firstkey, L'K') ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_secondkey, 0) ;
	}
	BOOST_AUTO_TEST_CASE(test_load_ctrl_alt)
	{
		KeyMapperFake mapper ;
		shortcuts::KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		string text = "<shortcuts>"
			"<shortcut>"
			"<type>CTRL+ALT</type>"
			"<first>k</first>"
			"<second />"
			"<command>GetAndNext</command>"
			"</shortcut>"
			"</shortcuts>" ;
		keyboard_shortcuts.load(text) ;
		BOOST_CHECK_EQUAL(1u, keyboard_shortcuts.m_ctrl_alt_shortcuts.size()) ;
		KeyboardShortcuts::shortcut_map_ptr cut = keyboard_shortcuts.m_ctrl_alt_shortcuts[L'K'] ;
		shortcut_ptr keyboard_shortcut = (*cut)[0] ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_type, shortcuts::SHORTCUT_CTRL_ALT) ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_firstkey, L'K') ;
		BOOST_CHECK_EQUAL(keyboard_shortcut->m_secondkey, 0) ;
	}

	BOOST_AUTO_TEST_CASE(test_load_two)
	{
		KeyMapperFake mapper ;
		shortcuts::KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		string text = "<?xml version=\"1.0\"?>"
			"<shortcuts>"
			"<shortcut>"
			"<type>CTRL</type>"
			"<first>k</first>"
			"<second />"
			"<command>GetAndNext</command>"
			"</shortcut>"
			"<shortcut>"
			"<type>CTRL</type>"
			"<first>p</first>"
			"<second />"
			"<command>SetAndNext</command>"
			"</shortcut>"
			"</shortcuts>" ;
		keyboard_shortcuts.load(text) ;
		BOOST_CHECK_EQUAL(2u, keyboard_shortcuts.m_ctrl_shortcuts.size()) ;
		KeyboardShortcuts::shortcut_map_ptr cut = keyboard_shortcuts.m_ctrl_shortcuts[L'K'] ;
		BOOST_CHECK_EQUAL((*cut)[0]->m_firstkey, L'K') ;
		cut = keyboard_shortcuts.m_ctrl_shortcuts[L'P'] ;
		BOOST_CHECK_EQUAL((*cut)[0]->m_firstkey, L'P') ;
	}

	BOOST_AUTO_TEST_CASE(test_load_secondkey)
	{
		KeyMapperFake mapper ;
		shortcuts::KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		string text = "<shortcuts>"
			"<shortcut>"
			"<type>CTRL</type>"
			"<first>k</first>"
			"<second>m</second>"
			"<command>GetAndNext</command>"
			"</shortcut>"
			"</shortcuts>" ;
		keyboard_shortcuts.load(text) ;
		BOOST_CHECK_EQUAL(1u, keyboard_shortcuts.m_ctrl_shortcuts.size()) ;
		KeyboardShortcuts::shortcut_map_ptr cut = keyboard_shortcuts.m_ctrl_shortcuts[L'K'] ;
		BOOST_CHECK_EQUAL((*cut)[L'M']->m_type, shortcuts::SHORTCUT_CTRL) ;
		BOOST_CHECK_EQUAL((*cut)[L'M']->m_firstkey, L'K') ;
		BOOST_CHECK_EQUAL((*cut)[L'M']->m_secondkey, L'M') ;
	}
BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE( KeyboardShortcutsMapperTest )

	using namespace shortcuts ;
	
	BOOST_AUTO_TEST_CASE(test_ctrl_m)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;

		keyboard_shortcuts.receive_keypress(true, false, L'M') ;

		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size());
		BOOST_CHECK_EQUAL("FooBar", mapper.m_sensing_variable[0]);
	}
	BOOST_AUTO_TEST_CASE(test_toggle)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;

		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, VK_F1, 0, "ToggleShortcuts"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, VK_F1)) ;
		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(true, false, L'M')) ;

		BOOST_CHECK_EQUAL(false, keyboard_shortcuts.m_shortcuts_enabled);
		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size());
	}
	BOOST_AUTO_TEST_CASE(test_toggle_back)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;

		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, VK_F1, 0, "ToggleShortcuts"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, VK_F1)) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, VK_F1)) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;

		BOOST_CHECK_EQUAL(true, keyboard_shortcuts.m_shortcuts_enabled);
		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size());
		BOOST_CHECK_EQUAL("FooBar", mapper.m_sensing_variable[0]);
	}
	BOOST_AUTO_TEST_CASE(test_toggle_chord)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', L'T', "ToggleShortcuts"))) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'K', 0, "FooBar"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'T')) ;
		BOOST_CHECK_EQUAL(false, keyboard_shortcuts.m_shortcuts_enabled) ;
		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(true, false, L'K')) ;
		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size()) ;

		// pressing the chord again turns shortcuts back on
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'T')) ;
		BOOST_CHECK_EQUAL(true, keyboard_shortcuts.m_shortcuts_enabled) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'K')) ;
		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size()) ;
	}
	BOOST_AUTO_TEST_CASE(test_toggle_chord_notifies)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', L'T', "ToggleShortcuts"))) ;
		std::vector<bool> seen ;
		keyboard_shortcuts.m_on_toggle_shortcuts = [&seen](bool enabled) { seen.push_back(enabled) ; } ;

		keyboard_shortcuts.receive_keypress(true, false, L'M') ;
		keyboard_shortcuts.receive_keypress(true, false, L'T') ;
		keyboard_shortcuts.receive_keypress(true, false, L'M') ;
		keyboard_shortcuts.receive_keypress(true, false, L'T') ;

		BOOST_REQUIRE_EQUAL(2u, seen.size()) ;
		BOOST_CHECK_EQUAL(false, seen[0]) ;
		BOOST_CHECK_EQUAL(true, seen[1]) ;
	}
	// Shortcuts saved as off: they must be off after a restart, as the menu
	// caption says, and the first toggle must turn them on.
	BOOST_AUTO_TEST_CASE(test_start_with_shortcuts_off)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, VK_F1, 0, "ToggleShortcuts"))) ;
		std::vector<bool> seen ;
		keyboard_shortcuts.m_on_toggle_shortcuts = [&seen](bool enabled) { seen.push_back(enabled) ; } ;

		keyboard_shortcuts.set_shortcuts_enabled(false) ;

		BOOST_CHECK(seen.empty()) ;
		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size()) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, VK_F1)) ;
		BOOST_REQUIRE_EQUAL(1u, seen.size()) ;
		BOOST_CHECK_EQUAL(true, seen[0]) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size()) ;
	}
	BOOST_AUTO_TEST_CASE(test_start_with_shortcuts_on)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;
		std::vector<bool> seen ;
		keyboard_shortcuts.m_on_toggle_shortcuts = [&seen](bool enabled) { seen.push_back(enabled) ; } ;

		keyboard_shortcuts.set_shortcuts_enabled(true) ;

		BOOST_CHECK(seen.empty()) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size()) ;
	}
	// Ctrl+Alt+F9 always toggles, even if the shortcuts file doesn't have it, and
	// it is the same state as the ToggleShortcuts command's: saved, and shown in
	// the menu caption.
	BOOST_AUTO_TEST_CASE(test_ctrl_alt_f9_toggles_without_a_mapping)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;
		std::vector<bool> seen ;
		keyboard_shortcuts.m_on_toggle_shortcuts = [&seen](bool enabled) { seen.push_back(enabled) ; } ;
		keyboard_shortcuts.set_shortcuts_enabled(false) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, true, VK_F9)) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, true, VK_F9)) ;
		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(true, false, L'M')) ;

		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size()) ;
		BOOST_REQUIRE_EQUAL(2u, seen.size()) ;
		BOOST_CHECK_EQUAL(true, seen[0]) ;
		BOOST_CHECK_EQUAL(false, seen[1]) ;
	}
	BOOST_AUTO_TEST_CASE(test_ctrl_alt_f9_toggles_once_with_the_default_mapping)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL_ALT, VK_F9, 0, "ToggleShortcuts"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, true, VK_F9)) ;
		BOOST_CHECK_EQUAL(false, keyboard_shortcuts.m_shortcuts_enabled) ;
	}
	// Alt+M, Ctrl+Alt+F9: the G typed next is text, not the end of Alt+M, G.
	BOOST_AUTO_TEST_CASE(test_ctrl_alt_f9_cancels_a_started_chord)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_ALT, L'M', L'G', "FooBar"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, true, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, true, VK_F9)) ;
		BOOST_CHECK_EQUAL(false, keyboard_shortcuts.m_shortcuts_enabled) ;
		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(false, false, L'G')) ;
		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size()) ;
	}
	BOOST_AUTO_TEST_CASE(test_chord_passed_on_when_shortcuts_off)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_ALT, L'M', L'G', "FooBar"))) ;
		keyboard_shortcuts.set_shortcuts_enabled(false) ;

		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(false, true, L'M')) ;
		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(false, false, L'G')) ;
		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size()) ;
	}
	// ToggleShortcuts can share its first key with other chords. While the
	// shortcuts are off, the others are eaten without running their command.
	BOOST_AUTO_TEST_CASE(test_chord_beside_toggle_chord_does_nothing_when_shortcuts_off)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_ALT, L'M', L'G', "FooBar"))) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_ALT, L'M', L'T', "ToggleShortcuts"))) ;
		keyboard_shortcuts.set_shortcuts_enabled(false) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, true, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, false, L'G')) ;
		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size()) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, true, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, false, L'T')) ;
		BOOST_CHECK_EQUAL(true, keyboard_shortcuts.m_shortcuts_enabled) ;
	}
	BOOST_AUTO_TEST_CASE(test_ctrl_m_missed)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'K', 0, "FooBar"))) ;

		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(true, false, L'M')) ;

		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size());
	}

	BOOST_AUTO_TEST_CASE(test_second_key_first_hit)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		shortcut_ptr cut(new KeyboardShortcut(SHORTCUT_CTRL, L'M', L'X', "FooBar")) ;
		keyboard_shortcuts.add_shortcut(cut) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;

		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size());
		BOOST_CHECK_EQUAL(L'M', keyboard_shortcuts.m_second_key);
	}
	BOOST_AUTO_TEST_CASE(test_second_key_second_hit)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', L'X', "FooBar"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(true, false, L'X')) ;

		BOOST_CHECK_EQUAL("FooBar", mapper.m_sensing_variable[0]);
		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size());
		BOOST_CHECK_EQUAL(0, keyboard_shortcuts.m_second_key);
	}
	BOOST_AUTO_TEST_CASE(test_second_key_second_miss)
	{
		KeyMapperFake mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		shortcut_ptr cut(new KeyboardShortcut(SHORTCUT_CTRL, L'M', L'X', "FooBar")) ;
		keyboard_shortcuts.add_shortcut(cut) ;

		keyboard_shortcuts.receive_keypress(true, false, L'M') ;
		keyboard_shortcuts.receive_keypress(false, false, L'K') ;

		BOOST_CHECK_EQUAL(0u, mapper.m_sensing_variable.size());
		BOOST_CHECK_EQUAL(0, keyboard_shortcuts.m_second_key);
	}

	// A mapper whose command runs but declines (e.g. concordance on an empty selection).
	class KeyMapperDeclines : public KeyMapper
	{
	public:
		DECLARE_SENSING_VAR ;
		bool map_command(string command)
		{
			SENSE(command) ;
			return false ;
		}
	};

	// Alt+M, C with nothing to look up: the first key was already eaten, so the
	// second key must be eaten too, or it gets typed into the document.
	BOOST_AUTO_TEST_CASE(test_second_key_consumed_when_command_declines)
	{
		KeyMapperDeclines mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_ALT, L'M', L'C', "Concordance"))) ;

		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, true, L'M')) ;
		BOOST_CHECK(keyboard_shortcuts.receive_keypress(false, false, L'C')) ;

		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size());
		BOOST_CHECK_EQUAL("Concordance", mapper.m_sensing_variable[0]);
		BOOST_CHECK_EQUAL(0, keyboard_shortcuts.m_second_key);
	}

	// A single-key shortcut whose command declines still passes the key on (unchanged behavior).
	BOOST_AUTO_TEST_CASE(test_single_key_passed_on_when_command_declines)
	{
		KeyMapperDeclines mapper ;
		KeyboardShortcuts keyboard_shortcuts(&mapper) ;
		keyboard_shortcuts.add_shortcut(shortcut_ptr(new KeyboardShortcut(SHORTCUT_CTRL, L'M', 0, "FooBar"))) ;

		BOOST_CHECK(! keyboard_shortcuts.receive_keypress(true, false, L'M')) ;

		BOOST_CHECK_EQUAL(1u, mapper.m_sensing_variable.size());
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( KeyboardShortcutTest )

	BOOST_AUTO_TEST_CASE(test_default)
	{
		string command("GetAndNext") ;
		shortcuts::KeyboardShortcut shortcut(shortcuts::SHORTCUT_CTRL, L'K', 0, command) ;
		BOOST_CHECK_EQUAL(shortcut.m_type, shortcuts::SHORTCUT_CTRL) ;
		BOOST_CHECK_EQUAL(shortcut.m_firstkey, L'K') ;
		BOOST_CHECK_EQUAL(shortcut.m_secondkey, 0) ;
		BOOST_CHECK_EQUAL(shortcut.m_command, command) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( test_get_shortcut_key )

	BOOST_AUTO_TEST_CASE(test_a)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_key("a"), L'A') ;
	}
	BOOST_AUTO_TEST_CASE(test_A)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_key("A"), L'A') ;
	}
	BOOST_AUTO_TEST_CASE(test_1)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_key("1"), L'1') ;
	}
	BOOST_AUTO_TEST_CASE(test_vk_right)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_key("RIGHT"), VK_RIGHT) ;
	}
	BOOST_AUTO_TEST_CASE(test_vk_delete)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_key("delete"), VK_DELETE) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( test_get_shortcut_type )

	BOOST_AUTO_TEST_CASE(test_ctrl)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_shortcut_type("ctrl"), shortcuts::SHORTCUT_CTRL) ;
	}
	BOOST_AUTO_TEST_CASE(test_alt)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_shortcut_type("alt"), shortcuts::SHORTCUT_ALT) ;
	}
	BOOST_AUTO_TEST_CASE(test_ctrl_alt)
	{
		shortcuts::KeyboardShortcuts keyboard_shortcuts(NULL) ;
		BOOST_CHECK_EQUAL(keyboard_shortcuts.get_shortcut_type("ctrl+alt"), shortcuts::SHORTCUT_CTRL_ALT) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif // #ifdef _DEBUG
