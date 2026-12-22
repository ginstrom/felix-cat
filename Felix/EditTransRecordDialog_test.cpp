#include "stdafx.h"
#include "EditTransRecordDialog.h"

#include <boost/test/unit_test.hpp>
#include "window_listener.h"

#ifdef UNIT_TEST
// issue #33: empty fields give a plain message, not an exception
BOOST_AUTO_TEST_SUITE( TestEmptyEntryMessage )

	BOOST_AUTO_TEST_CASE( both_filled )
	{
		BOOST_CHECK_EQUAL( 0u, empty_entry_message( L"s", L"t", false ) ) ;
	}
	BOOST_AUTO_TEST_CASE( empty_source_memory )
	{
		BOOST_CHECK_EQUAL( (UINT)IDS_MSG_NO_EMPTY_S, empty_entry_message( L"", L"t", false ) ) ;
	}
	BOOST_AUTO_TEST_CASE( empty_trans_memory )
	{
		BOOST_CHECK_EQUAL( (UINT)IDS_MSG_NO_EMPTY_T, empty_entry_message( L"s", L"", false ) ) ;
	}
	BOOST_AUTO_TEST_CASE( empty_source_glossary )
	{
		BOOST_CHECK_EQUAL( (UINT)IDS_MSG_NO_EMPTY_S_GLOSS, empty_entry_message( L"", L"", true ) ) ;
	}
	BOOST_AUTO_TEST_CASE( empty_trans_glossary )
	{
		BOOST_CHECK_EQUAL( (UINT)IDS_MSG_NO_EMPTY_T_GLOSS, empty_entry_message( L"s", L"", true ) ) ;
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestCEditTransRecordDialog )

	BOOST_AUTO_TEST_CASE(test_instantiate)
	{
		CEditTransRecordDialog dialog ;
		BOOST_CHECK_EQUAL(IDD_EDIT_RECORD, CEditTransRecordDialog::IDD) ;
	}
	BOOST_AUTO_TEST_CASE(test_is_gloss_mem)
	{
		CEditTransRecordDialog dialog ;
		BOOST_CHECK(! dialog.m_is_glossary) ;
	}
	BOOST_AUTO_TEST_CASE(test_set_display_state)
	{
		CEditTransRecordDialog dialog ;
		BOOST_CHECK_EQUAL(dialog.m_display_state, 0) ;
		dialog.set_display_state(WindowListener::NEW_RECORD_DISPLAY_STATE) ;
		BOOST_CHECK_EQUAL(dialog.m_display_state, WindowListener::NEW_RECORD_DISPLAY_STATE) ;
	}
	BOOST_AUTO_TEST_CASE( fill_from_old_record)
	{
		CEditTransRecordDialog dialog ;
		dialog.m_new_record->set_id(10) ;
		dialog.m_new_record->set_refcount(10) ;
		dialog.m_old_record->set_id(5) ;
		dialog.m_old_record->set_refcount(5) ;
		dialog.fill_from_old_record() ;
		BOOST_CHECK_EQUAL((int)dialog.m_new_record->get_id(), (int)dialog.m_old_record->get_id()) ;
		BOOST_CHECK_EQUAL((int)dialog.m_new_record->get_refcount(), (int)dialog.m_old_record->get_refcount()) ;
	}

	// CEditTransRecordDialog message processing

BOOST_AUTO_TEST_SUITE_END()

// The line over a save failure: "add" for Add Entry, "edit" for Edit Record,
// and none when a remote memory's error already says what it couldn't do.
BOOST_AUTO_TEST_SUITE( TestSaveFailedPrefix )

	BOOST_AUTO_TEST_CASE( add_entry_says_add )
	{
		except::CException e( _T("The cause.") ) ;
		add_save_failed_prefix( e, true ) ;
		BOOST_CHECK( CString( _T("Failed to add record.") ) == e.what().Left( 21 ) ) ;
		BOOST_CHECK( e.what().Find( _T("The cause.") ) > 0 ) ;
	}
	BOOST_AUTO_TEST_CASE( edit_record_says_edit )
	{
		except::CException e( _T("The cause.") ) ;
		add_save_failed_prefix( e, false ) ;
		BOOST_CHECK( CString( _T("Failed to edit record.") ) == e.what().Left( 22 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( a_remote_write_error_is_left_as_it_is )
	{
		mem_engine::remote_write_error e( mem_engine::remote_write_error::unreachable, _T("Felix couldn't add this record.") ) ;
		add_save_failed_prefix( e, true ) ;
		BOOST_CHECK( CString( _T("Felix couldn't add this record.") ) == e.what() ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// The dialog stays open, with what the user typed, because a failed write
// comes out of send_record before hide_dialog.
BOOST_AUTO_TEST_SUITE( TestSendRecordFailure )

	namespace
	{
		struct failing_listener : public EditRecordInterface
		{
			int adds ;
			failing_listener() : adds( 0 ) {}
			bool add_edit_record( mem_engine::record_pointer, LPARAM )
			{
				++adds ;
				throw mem_engine::remote_write_error( mem_engine::remote_write_error::unreachable, _T("down") ) ;
			}
			bool edit_edit_record( mem_engine::record_pointer, LPARAM )
			{
				throw mem_engine::remote_write_error( mem_engine::remote_write_error::unreachable, _T("down") ) ;
			}
		} ;
	}

	BOOST_AUTO_TEST_CASE( a_failed_add_comes_out_of_send_record_and_keeps_the_new_record )
	{
		CEditTransRecordDialog dialog ;
		failing_listener listener ;
		dialog.m_interface = &listener ;
		dialog.m_is_add = true ;
		mem_engine::record_pointer typed( new mem_engine::record_local ) ;
		typed->set_source( L"spam" ) ;
		typed->set_trans( L"eggs" ) ;
		dialog.set_new_record( typed ) ;

		BOOST_CHECK_THROW( dialog.send_record(), mem_engine::remote_write_error ) ;
		BOOST_CHECK_EQUAL( 1, listener.adds ) ;
		BOOST_CHECK( dialog.get_new_record() == typed ) ;
		BOOST_CHECK( dialog.get_new_record()->get_source_plain() == L"spam" ) ;
	}
	BOOST_AUTO_TEST_CASE( a_failed_edit_comes_out_of_send_record )
	{
		CEditTransRecordDialog dialog ;
		failing_listener listener ;
		dialog.m_interface = &listener ;
		dialog.m_is_add = false ;
		BOOST_CHECK_THROW( dialog.send_record(), mem_engine::remote_write_error ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif