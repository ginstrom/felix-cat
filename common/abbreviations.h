#pragma once
#include "config_file.h"

// Holds a list of abbreviations that do not
// signify segment-end
struct Abbreviations 
{
	std::set<wstring> m_abbreviations ;
	Abbreviations();
	void load(const wstring &text);
};

// The text of a new abbreviations.txt: the defaults above, one per line.
extern const char * const DEFAULT_ABBREVIATIONS_TEXT ;

// Returns the path of prefs\abbreviations.txt, creating the file
// with DEFAULT_ABBREVIATIONS_TEXT if it doesn't exist.
CString prepare_abbreviations_file( output_device_ptr output, input_device_ptr input ) ;

// Opens prefs\abbreviations.txt in Notepad and waits until Notepad closes,
// keeping the parent window disabled meanwhile. (#144: this replaces the
// Felix.Preferences COM server, which is no longer installed.)
void edit_abbreviations( HWND parent ) ;
