#include "stdafx.h"
#include "window_controls_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// #79, #162, #103: the add-ins' toolbar and menu with more than one window.
BOOST_AUTO_TEST_SUITE( window_controls_test )

	// Finding the active window's controls replaces the ones in use: our
	// events move from the old controls to the new.
	BOOST_AUTO_TEST_CASE( find_active_window_controls_disconnects_finds_and_connects )
	{
		window_controls_fake controls ;
		find_active_window_controls( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect " ) ;
		BOOST_CHECK( controls.connected ) ;
	}
	// Review finding: Excel and Word left the toolbar disconnected when the
	// find failed. Office sends a click to the connected buttons with the
	// clicked button's Tag, so the toolbar stopped working in every window.
	BOOST_AUTO_TEST_CASE( failed_find_connects_the_controls_in_use_again )
	{
		window_controls_fake controls ;
		controls.find_fails = true ;
		BOOST_CHECK_THROW( find_active_window_controls( controls ), std::runtime_error ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect " ) ;
		BOOST_CHECK( controls.connected ) ;
	}
	BOOST_AUTO_TEST_CASE( failed_find_reports_the_find_error_when_connecting_again_fails_too )
	{
		window_controls_fake controls ;
		controls.find_fails = true ;
		controls.connect_fails = 1 ;
		try
		{
			find_active_window_controls( controls ) ;
			BOOST_FAIL( "find_active_window_controls didn't throw" ) ;
		}
		catch ( std::runtime_error &e )
		{
			BOOST_CHECK_EQUAL( std::string( e.what() ), "find failed" ) ;
		}
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect " ) ;
	}
	BOOST_AUTO_TEST_CASE( failed_connect_after_a_find_is_reported )
	{
		window_controls_fake controls ;
		controls.connect_fails = 1 ;
		BOOST_CHECK_THROW( find_active_window_controls( controls ), std::runtime_error ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect " ) ;
	}

	// The controls of the window that was active at start-up stop working
	// when it closes: find the active window's before showing anything.
	BOOST_AUTO_TEST_CASE( switch_mode_finds_the_active_windows_controls_first )
	{
		window_controls_fake controls ;
		switch_mode( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect toggle show " ) ;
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
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect toggle show toggle show " ) ;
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
		BOOST_CHECK( controls.connected ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect " ) ;
	}

	BOOST_AUTO_TEST_CASE( show_mode_in_active_window_finds_then_shows )
	{
		window_controls_fake controls ;
		show_mode_in_active_window( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect show " ) ;
	}

	// #103: a window still showing the old mode after a switch made in another.
	BOOST_AUTO_TEST_CASE( activated_window_showing_another_mode_is_updated )
	{
		window_controls_fake controls ;
		controls.translation_mode = false ;
		on_window_activated( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect check show " ) ;
		BOOST_CHECK( ! controls.shown_translation_mode ) ;
	}
	BOOST_AUTO_TEST_CASE( activated_window_showing_the_current_mode_is_left_alone )
	{
		window_controls_fake controls ;
		on_window_activated( controls ) ;
		BOOST_CHECK_EQUAL( controls.calls, "disconnect find connect check " ) ;
	}
	BOOST_AUTO_TEST_CASE( activated_window_keeps_the_controls_connected_when_they_cannot_be_found )
	{
		window_controls_fake controls ;
		controls.find_fails = true ;
		BOOST_CHECK_THROW( on_window_activated( controls ), std::runtime_error ) ;
		BOOST_CHECK( controls.connected ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
