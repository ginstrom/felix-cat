#pragma once

#include <map>
#include "toolbar_text_target.h"

//! Records the string put on each toolbar button, and how many times each was set.
class toolbar_text_target_fake : public toolbar_text_target
{
public:
	std::map< int, int > text ;
	std::map< int, int > times_set ;

	void set_button_text( toolbar_button button, int string_id )
	{
		text[ button ] = string_id ;
		++times_set[ button ] ;
	}

	//! The string last put on the button; 0 if none was.
	int text_of( toolbar_button button ) const
	{
		const std::map< int, int >::const_iterator pos = text.find( button ) ;
		return pos == text.end() ? 0 : pos->second ;
	}
} ;
