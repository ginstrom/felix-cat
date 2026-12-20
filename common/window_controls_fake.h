#pragma once

#include "window_controls.h"
#include <string>
#include <stdexcept>

//! Records the calls made to it, as a string such as "find toggle show ".
//! show_current_mode fails while show_fails is more than 0, counting down.
class window_controls_fake : public window_controls
{
public:
	std::string calls ;
	bool translation_mode ;
	bool shown_translation_mode ;
	bool find_fails ;
	int show_fails ;

	window_controls_fake() :
		translation_mode( true ),
		shown_translation_mode( true ),
		find_fails( false ),
		show_fails( 0 )
	{
	}

	void find_active_window_controls()
	{
		calls += "find " ;
		if ( find_fails )
		{
			throw std::runtime_error( "find failed" ) ;
		}
	}
	bool shows_current_mode()
	{
		calls += "check " ;
		return shown_translation_mode == translation_mode ;
	}
	void show_current_mode()
	{
		calls += "show " ;
		if ( show_fails > 0 )
		{
			--show_fails ;
			throw std::runtime_error( "show failed" ) ;
		}
		shown_translation_mode = translation_mode ;
	}
	void toggle_mode()
	{
		calls += "toggle " ;
		translation_mode = ! translation_mode ;
	}
} ;
