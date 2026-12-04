#include "stdafx.h"
#include "ImportDialog.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( TestCImportDialog )

	// CImportDialog
	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CImportDialog dialog ;
		BOOST_CHECK_EQUAL(IDD_IMPORT_DIALOG, CImportDialog::IDD) ;
	}

	// CImportDialog message processing
	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		CImportDialog dialog ;
		LRESULT lResult = 1 ;
		BOOL result = dialog.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK(! result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestCExportDialog )

	// CExportDialog
	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CExportDialog dialog ;
		BOOST_CHECK_EQUAL(IDD_IMPORT_DIALOG, CExportDialog::IDD) ;
	}
	// CExportDialog message processing
	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		CExportDialog dialog ;
		LRESULT lResult = 1 ;
		BOOL result = dialog.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK(! result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}

	// issues #70, #77: names typed into the combo boxes
	BOOST_AUTO_TEST_CASE( listed_names_give_codes )
	{
		CExportDialog dialog ;
		dialog.set_languages_from_text(_T("Japanese"), _T("English")) ;
		BOOST_CHECK(tstring(_T("JA")) == dialog.get_source_plain()) ;
		BOOST_CHECK(tstring(_T("EN")) == dialog.get_trans_plain()) ;
		BOOST_CHECK(tstring(_T("Japanese")) == dialog.get_source_full()) ;
		BOOST_CHECK(tstring(_T("English")) == dialog.get_trans_full()) ;
	}
	BOOST_AUTO_TEST_CASE( names_in_other_case_give_the_lists_spelling )
	{
		CExportDialog dialog ;
		dialog.set_languages_from_text(_T("japanese"), _T("ENGLISH (UNITED STATES)")) ;
		BOOST_CHECK(tstring(_T("JA")) == dialog.get_source_plain()) ;
		BOOST_CHECK(tstring(_T("EN-US")) == dialog.get_trans_plain()) ;
		BOOST_CHECK(tstring(_T("Japanese")) == dialog.get_source_full()) ;
		BOOST_CHECK(tstring(_T("English (United States)")) == dialog.get_trans_full()) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_source_name_throws_and_changes_nothing )
	{
		CExportDialog dialog ;
		dialog.set_languages_from_text(_T("French"), _T("German")) ;
		BOOST_CHECK_THROW(dialog.set_languages_from_text(_T("Klingon"), _T("Japanese")), except::CException) ;
		BOOST_CHECK(tstring(_T("FR")) == dialog.get_source_plain()) ;
		BOOST_CHECK(tstring(_T("DE")) == dialog.get_trans_plain()) ;
		BOOST_CHECK(tstring(_T("French")) == dialog.get_source_full()) ;
		BOOST_CHECK(tstring(_T("German")) == dialog.get_trans_full()) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_trans_name_throws_and_changes_nothing )
	{
		CExportDialog dialog ;
		dialog.set_languages_from_text(_T("French"), _T("German")) ;
		BOOST_CHECK_THROW(dialog.set_languages_from_text(_T("Japanese"), _T("Klingon")), except::CException) ;
		BOOST_CHECK(tstring(_T("FR")) == dialog.get_source_plain()) ;
		BOOST_CHECK(tstring(_T("German")) == dialog.get_trans_full()) ;
	}
	BOOST_AUTO_TEST_CASE( empty_names_throw )
	{
		CExportDialog dialog ;
		BOOST_CHECK_THROW(dialog.set_languages_from_text(_T(""), _T("Japanese")), except::CException) ;
		BOOST_CHECK_THROW(dialog.set_languages_from_text(_T("Japanese"), _T("")), except::CException) ;
		BOOST_CHECK(dialog.get_source_plain().empty()) ;
		BOOST_CHECK(dialog.get_trans_plain().empty()) ;
	}
	namespace
	{
		bool is_unknown_language_message(const except::CException &e)
		{
			return e.what() == CString(R2TS(IDS_MSG_UNKNOWN_LANGUAGE)) ;
		}
	}
	// A resource DLL built before the string was added returns "" for it
	BOOST_AUTO_TEST_CASE( unknown_language_message_is_in_the_resource_dll )
	{
		BOOST_CHECK(! CString(R2TS(IDS_MSG_UNKNOWN_LANGUAGE)).IsEmpty()) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_name_gives_the_unknown_language_message )
	{
		CExportDialog dialog ;
		BOOST_CHECK_EXCEPTION(dialog.set_languages_from_text(_T("Klingon"), _T("Japanese")), except::CException, is_unknown_language_message) ;
		BOOST_CHECK_EXCEPTION(dialog.set_languages_from_text(_T("Japanese"), _T("")), except::CException, is_unknown_language_message) ;
	}
	BOOST_AUTO_TEST_CASE( rejected_names_are_not_added_to_the_list )
	{
		CExportDialog dialog ;
		const size_t before = dialog.m_languages.size() ;
		BOOST_CHECK_THROW(dialog.set_languages_from_text(_T(""), _T("Klingon")), except::CException) ;
		BOOST_CHECK_THROW(dialog.set_languages_from_text(_T("Klingon"), _T("Japanese")), except::CException) ;
		BOOST_CHECK_EQUAL(before, dialog.m_languages.size()) ;
	}
BOOST_AUTO_TEST_SUITE_END()

#endif