#include "StdAfx.h"
#include "EditTransRecordDialog.h"
#include "record_local.h"

using namespace except ;
using namespace mem_engine ;

// Function name	: CEditTransRecordDialog::OnInitDialog
// Description	    : 
// Return type		: LRESULT 
LRESULT CEditTransRecordDialog::OnInitDialog( )
{
	initialize_dialog() ;

	// set focus to source edit
	m_source_edit.set_html_focus() ;

	return TRUE ;
}

LRESULT CEditTransRecordDialog::OnCancel( )
{
	SENSE("OnCancel") ;

	m_new_record = m_old_record ;
	::SendMessage( GetParent(), UWM_USER_MESSAGE, IDC_REPLACE_EDIT_RECORD, m_display_state ) ;
	ShowWindow( SW_HIDE ) ;
	return 0;
}


LRESULT CEditTransRecordDialog::OnOK( )
{
	SENSE("OnOK") ;

	try
	{
		fill_new_record() ;

		const UINT problem = empty_entry_message( m_new_record->get_source_plain(),
												  m_new_record->get_trans_plain(),
												  m_is_glossary ) ;
		if ( problem )
		{
			// keep the dialog open so the user can fill in the field
			warn_empty_entry( m_hWnd, problem ) ;
			return 0 ;
		}

		send_record() ;
	}
	catch( CException &e )
	{
		e.add_to_message( R2T( IDS_MSG_EDIT_REC_FAILED ) ) ;
		throw except::CException ( e ) ;
	}

	return 0;
}

void CEditTransRecordDialog::send_record()
{
	// if the edit is refused, the user keeps what they typed
	if (notify_calling_window())
	{
		hide_dialog() ;
	}
}

void CEditTransRecordDialog::hide_dialog()
{
	SENSE("hide_dialog") ;
#ifndef UNIT_TEST
	ShowWindow( SW_HIDE ) ;
#endif
}


void CEditTransRecordDialog::fill_new_record()
{
	m_new_record = record_type(new record_local) ;
	fill_rec_from_gui(m_new_record) ;
	fill_from_old_record();

	m_new_record->modify() ;
}



void CEditTransRecordDialog::set_old_record( record_type record )
{
	m_old_record = record ; 

	fill_from_record( record ) ;
}

CEditTransRecordDialog::CEditTransRecordDialog(): 
	m_display_state( 0 ),
	m_interface(NULL),
	m_is_add(false)
{
	m_new_record = record_type(new record_local) ;
}

void CEditTransRecordDialog::fill_from_old_record()
{
	m_new_record->set_created(m_old_record->get_created()) ;
	m_new_record->set_creator(m_old_record->get_creator()) ;
	m_new_record->set_refcount(m_old_record->get_refcount()) ;
	m_new_record->set_id(m_old_record->get_id()) ;
}

CEditTransRecordDialog::record_type CEditTransRecordDialog::get_old_record()
{
	return m_old_record ;
}

CEditTransRecordDialog::record_type CEditTransRecordDialog::get_new_record()
{
	return m_new_record ;
}

LRESULT CEditTransRecordDialog::OnEditStrings()
{
	edit_strings(m_new_record) ;
	return 0L ;
}

LRESULT CEditTransRecordDialog::OnAddString()
{
	add_string(m_new_record) ;
	return 0L ;
}

void CEditTransRecordDialog::set_new_record( record_type record )
{
	m_new_record = record ;
}

bool CEditTransRecordDialog::notify_calling_window()
{
	if (m_is_add)
	{
		return m_interface->add_edit_record(get_new_record(), m_display_state) ;
	}
	return m_interface->edit_edit_record(get_new_record(), m_display_state) ;
}

void CEditTransRecordDialog::set_display_state( LPARAM display_state )
{
	m_display_state = display_state ;
}
