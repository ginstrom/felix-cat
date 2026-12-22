#include "StdAfx.h"
#include ".\languageholder.h"
#include "logging.h"
#include "Exceptions.h"
#include "resource.h"

CLanguageHolder::CLanguageHolder(void)
{
}

CLanguageHolder::~CLanguageHolder(void)
{
}

void CLanguageHolder::put_langs_into_combo(CComboBox & combo)
{
	FOREACH(tstring lang, m_languages)
	{
#ifndef UNIT_TEST
		combo.AddString( lang.c_str() ) ;
#else
		combo;
		logging::log_debug(string2string(lang));
#endif
	}
}

bool CLanguageHolder::set_languages( std::set<tstring> &languages )
{
	m_languages.assign(languages.begin(), languages.end()) ;
	return true ;
}

// Extract the current selection from the combo box and set the source to that
void CLanguageHolder::set_source(CComboBox & combo)
{
	m_source = combo_sel_as_str( combo ) ;
}

void CLanguageHolder::set_source( const tstring &source )
{
	m_source = source ;
}
// Extract the current selection from the combo box and set the source to that
void CLanguageHolder::set_trans(CComboBox & combo)
{
	m_trans = combo_sel_as_str( combo ) ;
}

void CLanguageHolder::set_trans( const tstring &trans )
{
	m_trans = trans ;
}

// The combo's text is the selected item or whatever the user typed (#77). There is no
// selected item after typing, so the text has to match the list, in any case. Anything
// else is refused with a message, and the dialog stays open.
const tstring CLanguageHolder::combo_sel_as_str(CComboBox & combo) const
{
	CString combo_text ;
#ifdef UNIT_TEST
	if ( ! combo.IsWindow() )
	{
		return tstring() ;
	}
#endif
	combo.GetWindowText( combo_text ) ;
	for ( const tstring &language : m_languages )
	{
		if ( 0 == combo_text.CompareNoCase( language.c_str() ) )
		{
			return language ;
		}
	}
	throw except::CException( IDS_MSG_UNKNOWN_LANGUAGE ) ;
}

const tstring CLanguageHolder::get_source_plain() const
{
	return m_source ;
}

const tstring CLanguageHolder::get_trans_plain() const
{
	return m_trans ;
}
