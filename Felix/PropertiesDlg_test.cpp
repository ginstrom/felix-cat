#include "StdAfx.h"
#include "PropertiesDlg.h"


#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( TestCPropertiesDlg )

	BOOST_AUTO_TEST_CASE(instantiate)
	{
		CPropertiesDlg dialog ;
		BOOST_CHECK_EQUAL(IDD_PROPSHEET, CPropertiesDlg::IDD) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// issue #34: an out-of-range spin value is clamped, not reset to 0
BOOST_AUTO_TEST_SUITE( TestSpinValueFromText )

	BOOST_AUTO_TEST_CASE( above_range_is_clamped_to_max )
	{
		BOOST_CHECK_EQUAL( 50, spin_value_from_text( L"99150", 0, 50, 7 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( thousands_separator_above_range )
	{
		BOOST_CHECK_EQUAL( 50, spin_value_from_text( L"99,150", 0, 50, 7 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( huge_number_is_clamped_to_max )
	{
		BOOST_CHECK_EQUAL( 100, spin_value_from_text( L"123456789012345", 0, 100, 7 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( in_range_is_kept )
	{
		BOOST_CHECK_EQUAL( 25, spin_value_from_text( L"25", 0, 50, 7 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( text_keeps_fallback )
	{
		BOOST_CHECK_EQUAL( 7, spin_value_from_text( L"abc", 0, 50, 7 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( empty_keeps_fallback )
	{
		BOOST_CHECK_EQUAL( 7, spin_value_from_text( L"", 0, 50, 7 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( negative_keeps_fallback )
	{
		BOOST_CHECK_EQUAL( 7, spin_value_from_text( L"-5", 0, 50, 7 ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestCMemoryPage )

	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CMemoryPage dialog ;
		BOOST_CHECK_EQUAL(IDD_PROPPAGE_MEMORY, CMemoryPage::IDD) ;
	}
	// message processing

BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE( TestCGeneralPage )
	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CGeneralPage dialog ;
		BOOST_CHECK_EQUAL(IDD_PROPPAGE_GENERAL, CGeneralPage::IDD) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestCAlgorithmPage )
	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CAlgorithmPage dialog ;
		BOOST_CHECK_EQUAL(IDD_PROPPAGE_ALGORITHM, CAlgorithmPage::IDD) ;
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestCGlossaryPage )

	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CGlossaryPage dialog ;
		BOOST_CHECK_EQUAL(IDD_PROPPAGE_GLOSSARY, CGlossaryPage::IDD) ;
	}

	// CViewPage
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestCViewPage )
	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CViewPage dialog ;
		BOOST_CHECK_EQUAL(IDD_PROPPAGE_VIEW, CViewPage::IDD) ;
	}

	BOOST_AUTO_TEST_CASE( Rect2Points)
	{
		CViewPage dialog ;
		RECT rc ;
		rc.top = 100 ;
		rc.bottom = 200 ;
		rc.left = 100 ;
		rc.right = 200 ;
		const size_t POINTS_IN_RECT = 5;
		POINT points[POINTS_IN_RECT] = {0};
		dialog.Rect2Points(rc, points) ;
		
		BOOST_CHECK_EQUAL(points[0].y, 100) ;
		BOOST_CHECK_EQUAL(points[0].x, 100) ;

		BOOST_CHECK_EQUAL(points[1].y, 100) ;
		BOOST_CHECK_EQUAL(points[1].x, 200) ;

		BOOST_CHECK_EQUAL(points[2].y, 200) ;
		BOOST_CHECK_EQUAL(points[2].x, 200) ;

		BOOST_CHECK_EQUAL(points[3].y, 200) ;
		BOOST_CHECK_EQUAL(points[3].x, 100) ;

		BOOST_CHECK_EQUAL(points[4].y, 100) ;
		BOOST_CHECK_EQUAL(points[4].x, 100) ;

		BOOST_CHECK_EQUAL(points[0].x, points[4].x) ;
		BOOST_CHECK_EQUAL(points[0].y, points[4].y) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #102: the score boxes on the Preferences pages take three typed digits.
// Uses the real dialog templates from the language DLLs.
BOOST_AUTO_TEST_SUITE( TestScoreBoxTyping )

	// A language DLL beside the test program (lang\EngResource.dll, lang\JpnResource.dll).
	struct language_dll
	{
		HMODULE module ;
		explicit language_dll(LPCWSTR name) : module(NULL)
		{
			wchar_t path[MAX_PATH] = {0} ;
			::GetModuleFileNameW(NULL, path, MAX_PATH) ;
			::PathRemoveFileSpecW(path) ;
			::PathAppendW(path, L"lang") ;
			::PathAppendW(path, name) ;
			module = ::LoadLibraryExW(path, NULL, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE) ;
			BOOST_REQUIRE(module != NULL) ;
		}
		~language_dll() { ::FreeLibrary(module) ; }
	} ;

	INT_PTR CALLBACK plain_dialog_proc(HWND, UINT, WPARAM, LPARAM) { return FALSE ; }

	// The page, created hidden from its template, as a child of a hidden window.
	struct page_from_template
	{
		HWND parent ;
		HWND page ;
		page_from_template(HMODULE module, int dialog_id) : parent(NULL), page(NULL)
		{
			parent = ::CreateWindowW(L"STATIC", L"", WS_POPUP, -2000, -2000, 600, 600, NULL, NULL, NULL, NULL) ;
			BOOST_REQUIRE(parent != NULL) ;
			HRSRC res = ::FindResourceW(module, MAKEINTRESOURCEW(dialog_id), MAKEINTRESOURCEW(5)) ;	// RT_DIALOG
			BOOST_REQUIRE(res != NULL) ;
			HGLOBAL loaded = ::LoadResource(module, res) ;
			BOOST_REQUIRE(loaded != NULL) ;
			LPCDLGTEMPLATEW tmpl = static_cast<LPCDLGTEMPLATEW>(::LockResource(loaded)) ;
			page = ::CreateDialogIndirectParamW(::GetModuleHandle(NULL), tmpl, parent, plain_dialog_proc, 0) ;
			BOOST_REQUIRE(page != NULL) ;
		}
		~page_from_template()
		{
			if (page) ::DestroyWindow(page) ;
			if (parent) ::DestroyWindow(parent) ;
		}
		// Puts `start` in the box, selects it, and types `typed` as the keyboard would.
		wstring type_over(int edit_id, LPCWSTR start, LPCWSTR typed)
		{
			HWND edit = ::GetDlgItem(page, edit_id) ;
			BOOST_REQUIRE(edit != NULL) ;
			::SetWindowTextW(edit, start) ;
			::SendMessageW(edit, EM_SETSEL, 0, -1) ;
			for (LPCWSTR c = typed ; *c ; ++c)
			{
				::SendMessageW(edit, WM_CHAR, *c, 1) ;
			}
			wchar_t text[32] = {0} ;
			::GetWindowTextW(edit, text, 32) ;
			return text ;
		}
		bool has_style(int edit_id, DWORD style)
		{
			return (::GetWindowLongW(::GetDlgItem(page, edit_id), GWL_STYLE) & style) == style ;
		}
	} ;

	void check_box(LPCWSTR dll_name, int dialog_id, int edit_id)
	{
		language_dll dll(dll_name) ;
		page_from_template page(dll.module, dialog_id) ;
		BOOST_CHECK_EQUAL(page.type_over(edit_id, L"84", L"100"), L"100") ;
		BOOST_CHECK(page.has_style(edit_id, ES_AUTOHSCROLL)) ;
	}

	BOOST_AUTO_TEST_CASE( fuzzy_score_english )
	{
		check_box(L"EngResource.dll", IDD_PROPPAGE_GLOSSARY, IDC_FUZZY_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( fuzzy_score_japanese )
	{
		check_box(L"JpnResource.dll", IDD_PROPPAGE_GLOSSARY, IDC_FUZZY_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( min_match_score_english )
	{
		check_box(L"EngResource.dll", IDD_PROPPAGE_MEMORY, IDC_MIN_MATCH_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( min_match_score_japanese )
	{
		check_box(L"JpnResource.dll", IDD_PROPPAGE_MEMORY, IDC_MIN_MATCH_EDIT) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif