#include "stdafx.h"
#include "window_controls_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// #79, #162, #103: the add-ins' toolbar and menu with more than one window.
BOOST_AUTO_TEST_SUITE( window_controls_test )

	// The controls of the window that was active at start-up stop working
	// when it closes: find the active window's before showing anything.
	BOOST_AUTO_TEST_CASE( switch_mode_finds_the_active_windows_controls_first )
	{
		window_controls_fake controls ;
		switch_mode( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "find toggle show " ) ;
	}
	BOOST_AUTO_TEST_CASE( switch_mode_shows_the_new_mode )
	{
		window_controls_fake controls ;
		switch_mode( controls ) ;
		BOOST_CHECK( ! controls.translation_mode ) ;
		BOOST_CHECK( ! controls.shown_translation_mode ) ;
	}
	BOOST_AUTO_TEST_CASE( switch_mode_twice_is_back_in_translation_mode )
	{
		window_controls_fake controls ;
		switch_mode( controls ) ;
		switch_mode( controls ) ;
		BOOST_CHECK( controls.translation_mode ) ;
		BOOST_CHECK( controls.shown_translation_mode ) ;
	}

	// #79, #162: the mode changed although the menu still showed the old one.
	BOOST_AUTO_TEST_CASE( switch_mode_keeps_the_mode_when_it_cannot_be_shown )
	{
		window_controls_fake controls ;
		controls.show_fails = 1 ;
		BOOST_CHECK_THROW( switch_mode( controls ), std::runtime_error ) ;
		BOOST_CHECK( controls.translation_mode ) ;
		BOOST_CHECK( controls.shown_translation_mode ) ;
		BOOST_CHECK_EQUAL( controls.calls, "find toggle show toggle show " ) ;
	}
	BOOST_AUTO_TEST_CASE( switch_mode_reports_the_first_error_when_the_old_mode_cannot_be_shown_either )
	{
		window_controls_fake controls ;
		controls.show_fails = 2 ;
		BOOST_CHECK_THROW( switch_mode( controls ), std::runtime_error ) ;
		BOOST_CHECK( controls.translation_mode ) ;
	}
	BOOST_AUTO_TEST_CASE( switch_mode_does_not_switch_when_the_controls_cannot_be_found )
	{
		window_controls_fake controls ;
		controls.find_fails = true ;
		BOOST_CHECK_THROW( switch_mode( controls ), std::runtime_error ) ;
		BOOST_CHECK( controls.translation_mode ) ;
		BOOST_CHECK_EQUAL( controls.calls, "find " ) ;
	}

	BOOST_AUTO_TEST_CASE( show_mode_in_active_window_finds_then_shows )
	{
		window_controls_fake controls ;
		show_mode_in_active_window( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "find show " ) ;
	}

	// #103: a window still showing the old mode after a switch made in another.
	BOOST_AUTO_TEST_CASE( activated_window_showing_another_mode_is_updated )
	{
		window_controls_fake controls ;
		controls.translation_mode = false ;
		on_window_activated( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "find check show " ) ;
		BOOST_CHECK( ! controls.shown_translation_mode ) ;
	}
	BOOST_AUTO_TEST_CASE( activated_window_showing_the_current_mode_is_left_alone )
	{
		window_controls_fake controls ;
		on_window_activated( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "find check " ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
