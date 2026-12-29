#include "StdAfx.h"
#include "PropertiesDlg.h"
#include "dialog_test_utils.h"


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

	// The page, with the typing checks
	struct page_from_template : public dialog_from_template
	{
		page_from_template(HMODULE module, int dialog_id) : dialog_from_template(module, dialog_id) {}
		// Puts `start` in the box, selects it, and types `typed` as the keyboard would.
		wstring type_over(int edit_id, LPCWSTR start, LPCWSTR typed)
		{
			HWND edit = ::GetDlgItem(page, edit_id) ;
			BOOST_REQUIRE(edit != NULL) ;
			::SetWindowTextW(edit, start) ;
			return type_into(edit, typed) ;
		}
		bool has_style(int edit_id, DWORD style)
		{
			return (::GetWindowLongW(::GetDlgItem(page, edit_id), GWL_STYLE) & style) == style ;
		}
		// How many pixels the box has to spare beside `text`, once the spin buttons
		// have taken their part of it.
		int spare_width(int edit_id, LPCWSTR text)
		{
			HWND edit = ::GetDlgItem(page, edit_id) ;
			BOOST_REQUIRE(edit != NULL) ;
			RECT formatting = {0} ;
			::SendMessageW(edit, EM_GETRECT, 0, reinterpret_cast<LPARAM>(&formatting)) ;
			HDC dc = ::GetDC(edit) ;
			HGDIOBJ old_font = ::SelectObject(dc, reinterpret_cast<HFONT>(::SendMessageW(edit, WM_GETFONT, 0, 0))) ;
			SIZE size = {0} ;
			::GetTextExtentPoint32W(dc, text, static_cast<int>(wcslen(text)), &size) ;
			::SelectObject(dc, old_font) ;
			::ReleaseDC(edit, dc) ;
			return formatting.right - formatting.left - size.cx ;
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


	// #177: at 150% display scale the third digit was cut off. Felix has no DPI
	// manifest but hosts MSHTML, which makes it system DPI aware, so the box is
	// checked scaled and unscaled. (On a display at 100% the two are the same.)
	// Two pixels to spare leave room for the caret.
	void check_three_digits_fit(LPCWSTR dll_name, int dialog_id, int edit_id)
	{
		typedef HANDLE (WINAPI *set_awareness_type)(HANDLE) ;
		set_awareness_type set_awareness = reinterpret_cast<set_awareness_type>(
			::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext")) ;
		BOOST_REQUIRE(set_awareness != NULL) ;
		language_dll dll(dll_name) ;
		for (int awareness = -1 ; awareness >= -2 ; --awareness)	// unaware, system aware
		{
			HANDLE previous = set_awareness(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(awareness))) ;
			{
				page_from_template page(dll.module, dialog_id) ;
				const int spare = page.spare_width(edit_id, L"100") ;
				BOOST_CHECK_MESSAGE(spare >= 2, "pixels to spare beside 100: " << spare << ", DPI awareness " << awareness) ;
			}
			set_awareness(previous) ;
		}
	}

	BOOST_AUTO_TEST_CASE( hundred_fits_min_match_english )
	{
		check_three_digits_fit(L"EngResource.dll", IDD_PROPPAGE_MEMORY, IDC_MIN_MATCH_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( hundred_fits_min_match_japanese )
	{
		check_three_digits_fit(L"JpnResource.dll", IDD_PROPPAGE_MEMORY, IDC_MIN_MATCH_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( hundred_fits_fuzzy_english )
	{
		check_three_digits_fit(L"EngResource.dll", IDD_PROPPAGE_GLOSSARY, IDC_FUZZY_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( hundred_fits_fuzzy_japanese )
	{
		check_three_digits_fit(L"JpnResource.dll", IDD_PROPPAGE_GLOSSARY, IDC_FUZZY_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( hundred_fits_max_add_english )
	{
		check_three_digits_fit(L"EngResource.dll", IDD_PROPPAGE_GLOSSARY, IDC_MAX_ADD_EDIT) ;
	}
	BOOST_AUTO_TEST_CASE( hundred_fits_max_add_japanese )
	{
		check_three_digits_fit(L"JpnResource.dll", IDD_PROPPAGE_GLOSSARY, IDC_MAX_ADD_EDIT) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif