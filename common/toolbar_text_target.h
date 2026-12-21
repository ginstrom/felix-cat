#pragma once

/*!
 * The Felix toolbar's buttons, and something that can show their text.
 *
 * Each add-in chooses the text for its mode and language in its own
 * toolbar_text.h, kept apart from Office so it can be tested. A small adapter
 * class in its Connect.cpp implements toolbar_text_target with Office command
 * bar buttons; the tests use toolbar_text_target_fake.
 */

//! The toolbar's buttons, in the order the add-ins add them.
enum toolbar_button
{
	toolbar_lookup,
	toolbar_lookup_next,
	toolbar_get,
	toolbar_get_and_next,
	toolbar_set,
	toolbar_set_and_next,
	toolbar_switch_mode,
	toolbar_help,
	toolbar_button_count
} ;

class toolbar_text_target
{
public:
	virtual ~toolbar_text_target() {}
	//! Puts the text of the string string_id on the button. What the add-in
	//! makes of it (caption, tooltip) is its own.
	virtual void set_button_text( toolbar_button button, int string_id ) = 0 ;
} ;
