#pragma once

#include "logging.h"

// Checks made before a PowerPoint command does anything.

/*!
 * Whether Felix can have a glossary match with this number (#96). For a number
 * past the end, Felix returns the first match.
 *
 * Matches are numbered from 0 or 1, as set in Felix's preferences. The add-in
 * can't read that setting, so both 0 and num_matches are accepted.
 */
inline bool is_gloss_entry_number( long number, long num_matches )
{
	return num_matches > 0 && number >= 0 && number <= num_matches ;
}

/*!
 * Returns is_active. If PowerPoint isn't the active application, the command
 * does nothing, so this logs its name (#216).
 */
inline bool check_active( bool is_active, const char *command )
{
	if ( ! is_active )
	{
		logging::log_warn( string(command) + " did nothing: PowerPoint isn't the active application" ) ;
	}
	return is_active ;
}
