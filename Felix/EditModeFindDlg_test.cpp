#include "stdafx.h"
#include "EditModeFindDlg.h"

#include <atlhost.h>
#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( test_emode_search_params )

	BOOST_AUTO_TEST_CASE(test_instantiate)
	{
		emode_search_params parameters ;
		BOOST_CHECK_EQUAL(parameters.m_ignore_case, false) ;
		BOOST_CHECK_EQUAL(parameters.m_whole_words, false) ;
		BOOST_CHECK_EQUAL(parameters.m_search_type, IDS_SEARCH_ALL) ;
		BOOST_CHECK_EQUAL(parameters.m_search_string, L"") ;
		BOOST_CHECK_EQUAL(parameters.m_replace_string, L"") ;

	}
	BOOST_AUTO_TEST_CASE(test_copy_constructor)
	{
		emode_search_params parameters ;
		parameters.m_ignore_case = true ;
		parameters.m_whole_words = true ;
		parameters.m_search_type = IDS_SEARCH_SOURCE ;
		parameters.m_search_string = L"search" ;
		parameters.m_replace_string = L"replace" ;

		emode_search_params parameters_copy(parameters) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_ignore_case, true) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_whole_words, true) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_search_type, IDS_SEARCH_SOURCE) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_search_string, L"search") ;
		BOOST_CHECK_EQUAL(parameters_copy.m_replace_string, L"replace") ;
	}

	BOOST_AUTO_TEST_CASE(test_assignment_operator)
	{
		emode_search_params parameters ;
		parameters.m_ignore_case = true ;
		parameters.m_whole_words = true ;
		parameters.m_search_type = IDS_SEARCH_SOURCE ;
		parameters.m_search_string = L"search" ;
		parameters.m_replace_string = L"replace" ;

		emode_search_params parameters_copy ;
		parameters_copy = parameters ;
		BOOST_CHECK_EQUAL(parameters_copy.m_ignore_case, true) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_whole_words, true) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_search_type, IDS_SEARCH_SOURCE) ;
		BOOST_CHECK_EQUAL(parameters_copy.m_search_string, L"search") ;
		BOOST_CHECK_EQUAL(parameters_copy.m_replace_string, L"replace") ;
	}
BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE( TestCEditModeFindDlg )

	BOOST_AUTO_TEST_CASE(test_instantiate)
	{
		CEditModeFindDlg dialog ;
		BOOST_CHECK_EQUAL(IDD_EDIT_FIND_DIALOG, CEditModeFindDlg::IDD) ;
	}

	BOOST_AUTO_TEST_CASE(test_OnInitDialog)
	{
		CEditModeFindDlg dialog ;
		dialog.OnInitDialog() ; 
		BOOST_CHECK_EQUAL(1u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(dialog.m_sensing_variable[0], "OnInitDialog") ;
	}

	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		CEditModeFindDlg dialog ;
		LRESULT lResult = 1 ;
		BOOL result = dialog.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK(! result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// CEditModeReplaceDlg message processing
BOOST_AUTO_TEST_SUITE( TestCEditModeReplaceDlg )

	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CEditModeReplaceDlg dialog ;
		BOOST_CHECK_EQUAL(IDD_EDIT_MODE_REPLACE_DIALOG, CEditModeReplaceDlg::IDD) ;
	}
	BOOST_AUTO_TEST_CASE(test_OnInitDialog)
	{
		CEditModeReplaceDlg dialog ;
		dialog.OnInitDialog() ; 
		BOOST_CHECK_EQUAL(1u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(dialog.m_sensing_variable[0], "OnInitDialog") ;
	}
	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		CEditModeReplaceDlg dialog ;
		LRESULT lResult = 1 ;
		BOOL result = dialog.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK(! result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// #110: Find starts at the top of the page if nobody has clicked in a field.
// Uses a real MSHTML document in memory, with an editable body.
BOOST_AUTO_TEST_SUITE( TestFindAfterEnteringEditMode )

	struct find_page
	{
		HWND window ;
		html::document_ptr doc ;
		find_page() : window(NULL)
		{
			::CoInitialize(NULL) ;
			BOOST_REQUIRE(AtlAxWinInit()) ;
			// off the screen, and not activated
			window = ::CreateWindowEx(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, CAxWindow::GetWndClassName(),
				_T("mshtml:<html><body><table><tr><td id=\"source\">Bet one</td></tr>")
				_T("<tr><td id=\"trans\">Bet two</td></tr></table><p>end</p></body></html>"),
				WS_POPUP, -1000, -1000, 400, 300, NULL, NULL, NULL, NULL) ;
			BOOST_REQUIRE(window != NULL) ;
			::ShowWindow(window, SW_SHOWNOACTIVATE) ;
			CComPtr<IUnknown> control ;
			BOOST_REQUIRE(SUCCEEDED(AtlAxGetControl(window, &control))) ;
			doc = CComQIPtr<MSHTML::IHTMLDocument2>(control) ;
			BOOST_REQUIRE(doc) ;
			wait_until_loaded() ;
			CComQIPtr<MSHTML::IHTMLElement3> body(body_element()) ;
			BOOST_REQUIRE(body) ;
			BOOST_REQUIRE(SUCCEEDED(body->put_contentEditable(_bstr_t(L"true")))) ;
			pump_messages() ;
		}
		~find_page()
		{
			doc.Release() ;
			::DestroyWindow(window) ;
			::CoUninitialize() ;
		}
		static void pump_messages()
		{
			MSG msg ;
			while (::PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
			{
				::TranslateMessage(&msg) ;
				::DispatchMessage(&msg) ;
			}
		}
		void wait_until_loaded()
		{
			for (int i = 0 ; i < 500 ; ++i)
			{
				pump_messages() ;
				_bstr_t state = doc->readyState ;
				if (state == _bstr_t(L"complete"))
				{
					return ;
				}
				::Sleep(10) ;
			}
			BOOST_FAIL("the page didn't load") ;
		}
		html::element_ptr body_element()
		{
			html::element_ptr body ;
			doc->get_body(&body) ;
			return body ;
		}
		html::CHtmlTextRange selection()
		{
			html::CHtmlDocument document(doc) ;
			html::CHtmlSelection current(document.get_selection()) ;
			return html::CHtmlTextRange(current.create_text_range()) ;
		}
		string caret_parent()
		{
			html::element_ptr parent = selection().get_parent() ;
			return string2string(BSTR2wstring(parent->tagName)) + "#" + string2string(BSTR2wstring(parent->id)) ;
		}
		// The caret at the start or end of the element with this ID, or of the body
		void put_caret(const wchar_t *id, bool at_start)
		{
			CComQIPtr<MSHTML::IHTMLBodyElement> body(body_element()) ;
			html::text_range_ptr range ;
			BOOST_REQUIRE(SUCCEEDED(body->raw_createTextRange(&range))) ;
			if (id)
			{
				CComQIPtr<MSHTML::IHTMLDocument3> doc3(doc) ;
				html::element_ptr element = doc3->getElementById(_bstr_t(id)) ;
				range->moveToElementText(element) ;
			}
			range->collapse(at_start ? VARIANT_TRUE : VARIANT_FALSE) ;
			BOOST_REQUIRE(SUCCEEDED(range->select())) ;
		}
	} ;

	struct find_dialog : public CEditModeFindDlg
	{
		find_dialog(find_page &page)
		{
			m_find_edit.Attach(::CreateWindow(_T("EDIT"), _T("Bet"), WS_POPUP, 0, 0, 0, 0, NULL, NULL, NULL, NULL)) ;
			BOOST_REQUIRE(m_find_edit.IsWindow()) ;
			set_document(html::CHtmlDocument(page.doc)) ;
		}
		~find_dialog()
		{
			::DestroyWindow(m_find_edit.Detach()) ;
		}
		// Finds the next match. The ID of the cell it's in, or "" if there's none.
		string find()
		{
			if (! find_from_caret())
			{
				return "" ;
			}
			BOOST_CHECK_EQUAL("Bet", string2string(get_range_text())) ;
			html::element_ptr parent ;
			get_range()->raw_parentElement(&parent) ;
			return string2string(BSTR2wstring(parent->id)) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( first_find_starts_at_top )
	{
		find_page page ;
		find_dialog dialog(page) ;
		page.put_caret(NULL, false) ;	// below the table

		BOOST_CHECK_EQUAL("source", dialog.find()) ;
		BOOST_CHECK_EQUAL("trans", dialog.find()) ;
		BOOST_CHECK_EQUAL("", dialog.find()) ;
	}

	// Also if the page has been scrolled past the first match
	BOOST_AUTO_TEST_CASE( first_find_starts_at_top_of_scrolled_page )
	{
		find_page page ;
		find_dialog dialog(page) ;
		wstring html = L"<table><tr><td id=\"source\">Bet one</td></tr></table>" ;
		for (int i = 0 ; i < 100 ; ++i)
		{
			html += L"<p>line</p>" ;
		}
		page.body_element()->innerHTML = _bstr_t(html.c_str()) ;
		page.put_caret(NULL, false) ;
		page.pump_messages() ;
		CComQIPtr<MSHTML::IHTMLElement2> body(page.body_element()) ;
		BOOST_REQUIRE(SUCCEEDED(body->put_scrollTop(500))) ;

		BOOST_CHECK_EQUAL("source", dialog.find()) ;
	}
	// Text found outside a field is a place to go on from, or Find would never get past it
	BOOST_AUTO_TEST_CASE( find_goes_on_after_a_match_outside_a_field )
	{
		find_page page ;
		find_dialog dialog(page) ;
		page.body_element()->innerHTML = _bstr_t(L"<div id=\"heading\">Bet</div><table><tr><td id=\"source\">Bet one</td></tr></table>") ;
		page.put_caret(NULL, false) ;

		BOOST_CHECK_EQUAL("heading", dialog.find()) ;
		BOOST_CHECK_EQUAL("source", dialog.find()) ;
		BOOST_CHECK_EQUAL("", dialog.find()) ;
	}

	// After a click in a field, or with text selected, Find starts there
	BOOST_AUTO_TEST_CASE( find_starts_at_clicked_place )
	{
		find_page page ;
		find_dialog dialog(page) ;
		page.put_caret(L"trans", true) ;

		BOOST_CHECK_EQUAL("trans", dialog.find()) ;
		BOOST_CHECK_EQUAL("", dialog.find()) ;
	}
	// Inside other text in the field, like bold
	BOOST_AUTO_TEST_CASE( find_starts_in_marked_text )
	{
		find_page page ;
		find_dialog dialog(page) ;
		page.body_element()->innerHTML = _bstr_t(L"<table><tr><td id=\"source\">Bet one</td><td id=\"note\"><b id=\"bold\">two</b> Bet</td></tr></table>") ;
		page.put_caret(L"bold", true) ;
		BOOST_CHECK_EQUAL("note", dialog.find()) ;
	}
	// In a customized template, fields don't have to be cells
	BOOST_AUTO_TEST_CASE( find_starts_in_field_outside_a_table )
	{
		find_page page ;
		find_dialog dialog(page) ;
		page.body_element()->innerHTML = _bstr_t(L"<div id=\"source\">Bet one</div><div id=\"trans\">Bet two</div>") ;
		page.put_caret(L"trans", true) ;
		BOOST_CHECK_EQUAL("trans", dialog.find()) ;
	}
	BOOST_AUTO_TEST_CASE( find_starts_at_selected_text )
	{
		find_page page ;
		find_dialog dialog(page) ;
		html::text_range_ptr range ;
		CComQIPtr<MSHTML::IHTMLBodyElement> body(page.body_element()) ;
		BOOST_REQUIRE(SUCCEEDED(body->raw_createTextRange(&range))) ;
		BOOST_REQUIRE(range->findText(_bstr_t(L"one"), 0, 0) != VARIANT_FALSE) ;
		BOOST_REQUIRE(SUCCEEDED(range->select())) ;

		BOOST_CHECK_EQUAL("trans", dialog.find()) ;
	}

	// Nobody has clicked in the page. These are the shipped layouts for more than one
	// match and for a new entry, which has text and links below its table.
	void check_not_clicked(const wchar_t *html)
	{
		find_page page ;
		find_dialog dialog(page) ;
		page.body_element()->innerHTML = _bstr_t(html) ;
		page.pump_messages() ;
		BOOST_CHECK_EQUAL("source", dialog.find()) ;
	}
	BOOST_AUTO_TEST_CASE( not_clicked )
	{
		check_not_clicked(L"<div><strong>Search Results:</strong></div><table class=\"base\">"
			L"<tr id=\"0\"><td rowspan=\"2\"><a href=\"142:0\">[E]</a></td><td id=\"source\">Bet one</td></tr>"
			L"<tr><td id=\"trans\">Bet two</td></tr></table>") ;
	}
	BOOST_AUTO_TEST_CASE( not_clicked_text_below )
	{
		check_not_clicked(L"<b>Added Glossary Entry</b><table class=\"added\" id=\"0\">"
			L"<tr><td><b>Source</b></td><td id=\"source\">Bet one</td></tr>"
			L"<tr><td><b>Trans</b></td><td id=\"trans\">Bet two</td></tr></table>"
			L"<p><hr /><a href=\"142:0\">Edit</a></p><p><a href=\"153:0\">Back</a></p>") ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif