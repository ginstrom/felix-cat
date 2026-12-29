#include "stdafx.h"
#include "ImportDialog.h"

#include "TMXImportDlg.h"
#include "TmxImportLangsDlg.h"
#include "dialog_test_utils.h"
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

// #178: typed language names stopped at the width of the box, and the messages
// about them were titled "Exception".
BOOST_AUTO_TEST_SUITE( TestLanguageDialogs )

	// The combo's edit control takes `name` whole when it is typed
	void check_typed_name_is_kept(LPCWSTR dll_name, int dialog_id, int combo_id)
	{
		LPCWSTR name = L"English (United Kingdom)" ;
		language_dll dll(dll_name) ;
		dialog_from_template dialog(dll.module, dialog_id) ;
		HWND combo = ::GetDlgItem(dialog.page, combo_id) ;
		BOOST_REQUIRE(combo != NULL) ;
		const wstring typed = dialog_from_template::type_into(::GetWindow(combo, GW_CHILD), name) ;
		BOOST_CHECK_MESSAGE(typed == name, "combo " << combo_id << " kept " << typed.size() << " characters") ;
	}
	void check_all_language_boxes(LPCWSTR dll_name)
	{
		check_typed_name_is_kept(dll_name, IDD_IMPORT_DIALOG, IDC_SOURCE_COMBO) ;
		check_typed_name_is_kept(dll_name, IDD_IMPORT_DIALOG, IDC_TRANS_COMBO) ;
		check_typed_name_is_kept(dll_name, IDD_SELECT_LANGS_DLG, IDC_LANG_SOURCE_COMBO) ;
		check_typed_name_is_kept(dll_name, IDD_SELECT_LANGS_DLG, IDC_LANG_TRANS_COMBO) ;
		check_typed_name_is_kept(dll_name, IDD_SELECT_LANG_DLG, IDC_LANG_COMBO_TRANS) ;
	}
	BOOST_AUTO_TEST_CASE( english_language_boxes_keep_long_names )
	{
		check_all_language_boxes(L"EngResource.dll") ;
	}
	BOOST_AUTO_TEST_CASE( japanese_language_boxes_keep_long_names )
	{
		check_all_language_boxes(L"JpnResource.dll") ;
	}

	// The real dialog, hidden, with its message about the input recorded instead of shown
	template <class TDialog>
	struct recording_dialog : public TDialog
	{
		CString title ;
		CString message ;
		void show_validation_message(except::CException &e, const CString &, const CString &message_title) override
		{
			title = message_title ;
			message = e.what() ;
		}
		// Presses OK and checks that the message is titled like the dialog
		void check_refusal(UINT message_id)
		{
			::SendMessage(*this, WM_COMMAND, IDOK, 0) ;
			BOOST_CHECK(message == CString(R2TS(message_id))) ;
			CString caption ;
			this->GetWindowText(caption) ;
			BOOST_CHECK(! caption.IsEmpty()) ;
			BOOST_CHECK_EQUAL(string(CStringA(title)), string(CStringA(caption))) ;
		}
		~recording_dialog()
		{
			if (this->IsWindow()) this->DestroyWindow() ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( import_unknown_language_is_titled_like_the_dialog )
	{
		recording_dialog<CImportDialog> dialog ;
		BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
		dialog.check_refusal(IDS_MSG_UNKNOWN_LANGUAGE) ;
	}
	BOOST_AUTO_TEST_CASE( import_same_languages_is_titled_like_the_dialog )
	{
		recording_dialog<CImportDialog> dialog ;
		BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
		dialog.m_languages.push_back(_T("Japanese")) ;
		::SetDlgItemText(dialog, IDC_SOURCE_COMBO, _T("Japanese")) ;
		::SetDlgItemText(dialog, IDC_TRANS_COMBO, _T("Japanese")) ;
		dialog.check_refusal(IDS_MSG_S_T_MUST_DIFFER) ;
	}
	BOOST_AUTO_TEST_CASE( export_unknown_language_is_titled_like_the_dialog )
	{
		recording_dialog<CExportDialog> dialog ;
		BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
		::SetDlgItemText(dialog, IDC_SOURCE_COMBO, _T("Klingon")) ;
		dialog.check_refusal(IDS_MSG_UNKNOWN_LANGUAGE) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_language_is_titled_like_the_dialog )
	{
		recording_dialog<CTMXImportDlg> dialog ;
		BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
		// the unit test build doesn't attach the combo itself
		dialog.m_trans_combo.Attach(dialog.GetDlgItem(IDC_LANG_COMBO_TRANS)) ;
		dialog.check_refusal(IDS_MSG_UNKNOWN_LANGUAGE) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_languages_are_titled_like_the_dialog )
	{
		recording_dialog<CTMXImportLangsDlg> dialog ;
		BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
		dialog.init_combo() ;	// OnInitDialog leaves this out in unit tests
		dialog.check_refusal(IDS_MSG_UNKNOWN_LANGUAGE) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif