#pragma once

#include "window_controls.h"
#include <string>
#include <stdexcept>

//! Records the calls made to it, as a string such as
//! "disconnect find connect toggle show ".
//! find_controls fails while find_fails is set; connect_controls and
//! show_current_mode fail while connect_fails and show_fails are more than 0,
//! counting down.
class window_controls_fake : public window_controls
{
public:
	std::string calls ;
	bool translation_mode ;
	bool shown_translation_mode ;
	bool connected ;
	bool find_fails ;
	int connect_fails ;
	int show_fails ;

	window_controls_fake() :
		translation_mode( true ),
		shown_translation_mode( true ),
		connected( true ),
		find_fails( false ),
		connect_fails( 0 ),
		show_fails( 0 )
	{
	}

	void disconnect_controls()
	{
		calls += "disconnect " ;
		connected = false ;
	}
	void find_controls()
	{
		calls += "find " ;
		if ( find_fails )
		{
			throw std::runtime_error( "find failed" ) ;
		}
	}
	void connect_controls()
	{
		calls += "connect " ;
		if ( connect_fails > 0 )
		{
			--connect_fails ;
			throw std::runtime_error( "connect failed" ) ;
		}
		connected = true ;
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
