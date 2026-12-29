/*!
	@brief Matching COM server switches (/RegServer etc.) on Felix's command line.
 */
#pragma once

#include <tchar.h>

/*!
	True if the command-line token starting at `token` is `word`
	(case-insensitive). The token ends at the end of the string, whitespace or
	a quote, so "/RegServer " (Start-Process adds a trailing space) and
	"/RegServer /foo" still match. Felix used to compare against the whole rest
	of the command line, so a trailing space made it ignore /RegServer and
	start normally instead of registering.
*/
inline bool command_line_token_is(LPCTSTR token, LPCTSTR word)
{
	const size_t len = _tcslen(word) ;
	if (_tcsnicmp(token, word, len) != 0)
	{
		return false ;
	}
	const TCHAR next = token[len] ;
	return next == _T('\0') || next == _T(' ') || next == _T('\t') || next == _T('"') ;
}

enum startup_switch
{
	SWITCH_NONE,
	SWITCH_REGISTER,
	SWITCH_UNREGISTER,
	SWITCH_AUTOMATION
} ;

//! The first of the COM server switches on the command line.
inline startup_switch find_startup_switch(LPCTSTR command_line)
{
	const TCHAR delimiters[] = _T("-/") ;
	for (LPCTSTR token = _tcspbrk(command_line, delimiters) ; token ; token = _tcspbrk(token, delimiters))
	{
		++token ;
		if (command_line_token_is(token, _T("UnregServer")))
		{
			return SWITCH_UNREGISTER ;
		}
		if (command_line_token_is(token, _T("RegServer")))
		{
			return SWITCH_REGISTER ;
		}
		if (command_line_token_is(token, _T("Automation")) ||
			command_line_token_is(token, _T("Embedding")))
		{
			return SWITCH_AUTOMATION ;
		}
	}
	return SWITCH_NONE ;
}

/*!
	The name of the log file that a run with this command line opens. Setup and
	the uninstaller run Felix to register and unregister it, and opening a log
	replaces it: those runs leave the log of the user's last session alone (#92).
*/
inline LPCTSTR startup_log_name(LPCTSTR command_line)
{
	const startup_switch found = find_startup_switch(command_line) ;
	if (found == SWITCH_REGISTER || found == SWITCH_UNREGISTER)
	{
		return _T("felix-setup.log") ;
	}
	return LOGFILE_NAME ;
}
