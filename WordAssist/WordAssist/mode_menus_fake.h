#pragma once

#include "mode_display.h"

//! Records which menus were made, in order.
class mode_menus_fake : public mode_menus
{
public:
	std::string made ;

	void switch_to_classic_menu() { made += "classic " ; }
	void switch_to_translation_menu() { made += "translation " ; }
	void switch_to_review_menu() { made += "review " ; }
} ;
