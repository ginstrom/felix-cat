#include "stdafx.h"
#include "menu_text_target_fake.h"
#include "window_controls_fake.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

// The text of the Excel Felix menu's items.
BOOST_AUTO_TEST_SUITE( menu_text_test )

	// Shows the mode as CConnect::show_current_mode does: a new menu gets its
	// text, and shows the current mode if it has the state tag.
	class excel_controls_fake : public window_controls_fake
	{
	public:
		menu_text_target_fake menu ;

		bool shows_current_mode()
		{
			return window_controls_fake::shows_current_mode() && menu.tagged ;
		}
		void show_current_mode()
		{
			window_controls_fake::show_current_mode() ;
			menu.tagged = false ;
			set_menu_text( menu ) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( sets_every_item_once_then_the_state_tag )
	{
		menu_text_target_fake menu ;
		set_menu_text( menu ) ;
		BOOST_CHECK_EQUAL( menu.times_set.size(), static_cast< size_t >( menu_text_item_count ) ) ;
		for ( int item = 0 ; item < menu_text_item_count ; ++item )
		{
			BOOST_CHECK_EQUAL( menu.times_set[ item ], 1 ) ;
		}
		BOOST_CHECK( menu.tagged ) ;
	}

	// Review finding: a failure was caught and shown in a message box, so the
	// callers never knew of it.
	BOOST_AUTO_TEST_CASE( failure_is_passed_on )
	{
		menu_text_target_fake menu ;
		menu.failing_item = menu_preferences ;
		menu.failures = 1 ;
		BOOST_CHECK_THROW( set_menu_text( menu ), std::runtime_error ) ;
		BOOST_CHECK( ! menu.tagged ) ;
	}
	BOOST_AUTO_TEST_CASE( switch_mode_keeps_the_mode_when_the_menu_text_cannot_be_set )
	{
		excel_controls_fake controls ;
		controls.menu.failures = 1 ;
		BOOST_CHECK_THROW( switch_mode( controls ), std::runtime_error ) ;
		BOOST_CHECK( controls.translation_mode ) ;
		BOOST_CHECK( controls.shown_translation_mode ) ;
		BOOST_CHECK( controls.menu.tagged ) ;
	}
	// The error reaches OnWindowActivate, which logs it. The menu isn't marked
	// as up to date, so the next activation tries again.
	BOOST_AUTO_TEST_CASE( window_activation_passes_the_failure_on_and_the_next_one_tries_again )
	{
		excel_controls_fake controls ;
		controls.menu.failures = 1 ;
		BOOST_CHECK_THROW( on_window_activated( controls ), std::runtime_error ) ;
		BOOST_CHECK( ! controls.menu.tagged ) ;
		on_window_activated( controls ) ;
		BOOST_CHECK( controls.menu.tagged ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
