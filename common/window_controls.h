#pragma once

/*!
 * Keeps an Office add-in's toolbar and menu in step with the document windows.
 *
 * Office keeps one copy of the add-in's toolbar and menu for each document
 * window, and Application.CommandBars returns the active window's copy. So an
 * add-in must not keep using the control objects it found at start-up:
 * - they stop working when their window closes, and every update then fails
 *   with 0x800A01A8 (#79, #162);
 * - updating them changes only that window, so the window the user is
 *   working in keeps showing the other mode (#103).
 *
 * Each add-in's CConnect implements window_controls with Office command bars;
 * the tests use a fake.
 */
class window_controls
{
public:
	virtual ~window_controls() {}

	//! Finds the active window's copy of the toolbar and menu, and uses it
	//! from now on.
	virtual void find_active_window_controls() = 0 ;
	//! True if the controls already show the current mode and language.
	virtual bool shows_current_mode() = 0 ;
	//! Shows the current mode and language on the controls: icons and text.
	virtual void show_current_mode() = 0 ;
	//! Switches between Translation Mode and Review Mode.
	virtual void toggle_mode() = 0 ;
} ;

/*!
 * Switches between Translation Mode and Review Mode, and shows the new mode
 * on the active window's controls.
 *
 * If the controls can't show the new mode, the mode is switched back, so that
 * Get, Set and Lookup never act in a mode the user can't see (#79, #162),
 * and the error is passed on.
 */
inline void switch_mode( window_controls &controls )
{
	controls.find_active_window_controls() ;
	controls.toggle_mode() ;
	try
	{
		controls.show_current_mode() ;
	}
	catch ( ... )
	{
		controls.toggle_mode() ;
		try
		{
			controls.show_current_mode() ;
		}
		catch ( ... )
		{
			// The first error is the one to report.
		}
		throw ;
	}
}

/*!
 * Shows the current mode and language on the active window's controls, for
 * example after the language was changed.
 */
inline void show_mode_in_active_window( window_controls &controls )
{
	controls.find_active_window_controls() ;
	controls.show_current_mode() ;
}

/*!
 * Call when a document window is activated: its controls may still show the
 * mode or language from before a switch made in another window (#103).
 */
inline void on_window_activated( window_controls &controls )
{
	controls.find_active_window_controls() ;
	if ( ! controls.shows_current_mode() )
	{
		controls.show_current_mode() ;
	}
}
