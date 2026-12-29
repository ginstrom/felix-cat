#include "StdAfx.h"
#include "RegisterGlossDlg.h"
#include "CommonWindowFunctionality.h"


#include "felix_factory.h"
#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( TestCRegisterGlossDlg )


	BOOST_AUTO_TEST_CASE( instantiate)
	{
		CRegisterGlossDlg dialog ;
		BOOST_CHECK_EQUAL(IDD_ADD_GLOSS, CRegisterGlossDlg::IDD) ;
	}
	// trim_and_normalize
	BOOST_AUTO_TEST_CASE( trim_and_normalize_empty)
	{
		_bstr_t before = L"" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_one_letter)
	{
		_bstr_t before = L"a" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"a" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_only_spaces)
	{
		_bstr_t before = L"  " ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_no_spaces)
	{
		_bstr_t before = L"spam" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_simple)
	{
		_bstr_t before = L"spam " ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_middle)
	{
		_bstr_t before = L"spam egg" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam egg" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_tag)
	{
		_bstr_t before = L"spam </B>" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam</B>" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_two_tags)
	{
		_bstr_t before = L"spam </B></I>" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam</B></I>" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_two_tags_spaces_between)
	{
		_bstr_t before = L"spam </B> </I>" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam</B></I>" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_tag_no_space)
	{
		_bstr_t before = L"spam</B>" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam</B>" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_starting_spaces)
	{
		_bstr_t before = L" spam" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_both)
	{
		_bstr_t before = L" spam " ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_nl)
	{
		_bstr_t before = L"spam\negg" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam egg" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( trim_and_normalize_cr_nl)
	{
		_bstr_t before = L"spam\r\negg" ;
		wstring actual = trim_and_normalize(before) ;
		wstring expected = L"spam egg" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}

	// trim_text
	BOOST_AUTO_TEST_CASE( trim_text_tags_before)
	{
		wstring before = L" <b> spam" ;
		wstring actual = trim_text(before) ;
		wstring expected = L"<b>spam" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}	



BOOST_AUTO_TEST_SUITE_END()

// #41: the labels of the Add Glossary Entry dialog (IDD_ADD_GLOSS), read from
// the dialog templates in the language DLLs (lang\EngResource.dll, lang\JpnResource.dll).
BOOST_AUTO_TEST_SUITE( TestAddGlossaryEntryLabels )

	// Reads one control's text from a DIALOGEX template, without creating the dialog.
	struct dialog_template_reader
	{
		const BYTE *p ;
		explicit dialog_template_reader(const void *start) : p(static_cast<const BYTE*>(start)) {}

		WORD word() { WORD w = *reinterpret_cast<const WORD*>(p) ; p += sizeof(WORD) ; return w ; }
		DWORD dword() { DWORD d = *reinterpret_cast<const DWORD*>(p) ; p += sizeof(DWORD) ; return d ; }
		void align(size_t n) { p = reinterpret_cast<const BYTE*>((reinterpret_cast<ULONG_PTR>(p) + n - 1) & ~(ULONG_PTR)(n - 1)) ; }
		wstring sz()
		{
			const wchar_t *s = reinterpret_cast<const wchar_t*>(p) ;
			wstring text(s) ;
			p += (text.size() + 1) * sizeof(wchar_t) ;
			return text ;
		}
		// A name or an ordinal (0xFFFF then a WORD); returns the name, or "" for an ordinal.
		wstring sz_or_ord()
		{
			if (*reinterpret_cast<const WORD*>(p) == 0xFFFF)
			{
				p += 2 * sizeof(WORD) ;
				return wstring() ;
			}
			return sz() ;
		}
	} ;

	wstring control_text(LPCWSTR dll_name, int dialog_id, DWORD control_id)
	{
		wchar_t path[MAX_PATH] = {0} ;
		::GetModuleFileNameW(NULL, path, MAX_PATH) ;
		::PathRemoveFileSpecW(path) ;
		::PathAppendW(path, L"lang") ;
		::PathAppendW(path, dll_name) ;
		HMODULE module = ::LoadLibraryExW(path, NULL, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE) ;
		BOOST_REQUIRE(module != NULL) ;
		HRSRC res = ::FindResourceW(module, MAKEINTRESOURCEW(dialog_id), MAKEINTRESOURCEW(5)) ;	// RT_DIALOG
		BOOST_REQUIRE(res != NULL) ;
		dialog_template_reader in(::LockResource(::LoadResource(module, res))) ;

		wstring found = L"(control not found)" ;
		BOOST_REQUIRE_EQUAL(in.word(), 1) ;			// dlgVer
		BOOST_REQUIRE_EQUAL(in.word(), 0xFFFF) ;	// signature: DLGTEMPLATEEX
		in.dword() ;								// helpID
		in.dword() ;								// exStyle
		const DWORD style = in.dword() ;
		const WORD count = in.word() ;
		in.p += 4 * sizeof(short) ;					// x, y, cx, cy
		in.sz_or_ord() ;							// menu
		in.sz_or_ord() ;							// class
		in.sz() ;									// title
		if (style & (DS_SETFONT | DS_SHELLFONT))
		{
			in.word() ;								// point size
			in.word() ;								// weight
			in.p += 2 ;								// italic, charset
			in.sz() ;								// typeface
		}
		for (WORD i = 0 ; i < count ; ++i)
		{
			in.align(sizeof(DWORD)) ;
			in.p += 3 * sizeof(DWORD) ;				// helpID, exStyle, style
			in.p += 4 * sizeof(short) ;				// x, y, cx, cy
			const DWORD id = in.dword() ;
			in.sz_or_ord() ;						// class
			const wstring text = in.sz_or_ord() ;
			const WORD extra = in.word() ;
			in.p += extra ;
			if (id == control_id)
			{
				found = text ;
				break ;
			}
		}
		::FreeLibrary(module) ;
		return found ;
	}

	// The dialog, created hidden from the language DLL, so that the label's
	// text can be measured with its own font.
	INT_PTR CALLBACK add_gloss_dialog_proc(HWND, UINT, WPARAM, LPARAM) { return FALSE ; }

	// The label's text width, minus the width of its box, in pixels (> 0: doesn't fit on one line).
	int label_overflow(LPCWSTR dll_name, int control_id)
	{
		wchar_t path[MAX_PATH] = {0} ;
		::GetModuleFileNameW(NULL, path, MAX_PATH) ;
		::PathRemoveFileSpecW(path) ;
		::PathAppendW(path, L"lang") ;
		::PathAppendW(path, dll_name) ;
		HMODULE module = ::LoadLibraryExW(path, NULL, LOAD_LIBRARY_AS_DATAFILE) ;
		BOOST_REQUIRE(module != NULL) ;
		HWND dialog = ::CreateDialogParamW(module, MAKEINTRESOURCEW(IDD_ADD_GLOSS), NULL, add_gloss_dialog_proc, 0) ;
		BOOST_REQUIRE(dialog != NULL) ;
		BOOST_CHECK(! ::IsWindowVisible(dialog)) ;
		HWND label = ::GetDlgItem(dialog, control_id) ;
		BOOST_REQUIRE(label != NULL) ;
		wchar_t text[256] = {0} ;
		::GetWindowTextW(label, text, 256) ;
		RECT box = {0} ;
		::GetClientRect(label, &box) ;
		HDC dc = ::GetDC(label) ;
		HGDIOBJ old_font = ::SelectObject(dc, reinterpret_cast<HFONT>(::SendMessageW(label, WM_GETFONT, 0, 0))) ;
		SIZE size = {0} ;
		::GetTextExtentPoint32W(dc, text, static_cast<int>(wcslen(text)), &size) ;
		::SelectObject(dc, old_font) ;
		::ReleaseDC(label, dc) ;
		::DestroyWindow(dialog) ;
		::FreeLibrary(module) ;
		return size.cx - (box.right - box.left) ;
	}

	// The label wraps rather than clipping, and its box is one line high, so
	// text wider than the box would lose its last word.
	BOOST_AUTO_TEST_CASE( english_glossary_translation_label_fits )
	{
		BOOST_CHECK_LE(label_overflow(L"EngResource.dll", IDC_TRANS_GLOSS_STATIC), 0) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_glossary_translation_label_fits )
	{
		BOOST_CHECK_LE(label_overflow(L"JpnResource.dll", IDC_TRANS_GLOSS_STATIC), 0) ;
	}

	BOOST_AUTO_TEST_CASE( english_glossary_translation_label )
	{
		BOOST_CHECK_EQUAL(control_text(L"EngResource.dll", IDD_ADD_GLOSS, IDC_TRANS_GLOSS_STATIC), L"GLOSSARY TRANSLATION") ;
	}
	BOOST_AUTO_TEST_CASE( english_glossary_source_label )
	{
		BOOST_CHECK_EQUAL(control_text(L"EngResource.dll", IDD_ADD_GLOSS, IDC_SOURCE_GLOSS_STATIC), L"GLOSSARY SOURCE") ;
	}
	BOOST_AUTO_TEST_CASE( japanese_glossary_translation_label_unchanged )
	{
		BOOST_CHECK_EQUAL(control_text(L"JpnResource.dll", IDD_ADD_GLOSS, IDC_TRANS_GLOSS_STATIC), L"\x8A33\x8A9E") ;	// 訳語
	}

	// #154: Register to Glossary was created as an ANSI window, so if the system locale
	// wasn't Japanese, Japanese text in it became "??"
	BOOST_AUTO_TEST_CASE( register_dialog_keeps_japanese_in_any_locale )
	{
		wchar_t path[MAX_PATH] = {0} ;
		::GetModuleFileNameW(NULL, path, MAX_PATH) ;
		::PathRemoveFileSpecW(path) ;
		::PathAppendW(path, L"lang\\JpnResource.dll") ;
		HMODULE module = ::LoadLibraryExW(path, NULL, LOAD_LIBRARY_AS_DATAFILE) ;
		BOOST_REQUIRE(module != NULL) ;
		HRSRC res = ::FindResourceW(module, MAKEINTRESOURCEW(IDD_ADD_GLOSS), MAKEINTRESOURCEW(5)) ;	// RT_DIALOG
		BOOST_REQUIRE(res != NULL) ;
		LPCDLGTEMPLATE dialog_template = static_cast<LPCDLGTEMPLATE>(::LockResource(::LoadResource(module, res))) ;

		HWND dialog = create_dialog_from_template(module, dialog_template, NULL, add_gloss_dialog_proc) ;
		BOOST_REQUIRE(dialog != NULL) ;
		// the same in every locale, so this fails on a Japanese system too
		BOOST_CHECK(::IsWindowUnicode(dialog)) ;
		HWND label = ::GetDlgItem(dialog, IDC_TRANS_GLOSS_STATIC) ;
		wchar_t text[256] = {0} ;
		::GetWindowTextW(label, text, 256) ;
		BOOST_CHECK_EQUAL(wstring(text), wstring(L"\x8A33\x8A9E")) ;
		// text set later, such as a term from the document
		::SetWindowTextW(label, L"\x7FFB\x8A33") ;
		::GetWindowTextW(label, text, 256) ;
		BOOST_CHECK_EQUAL(wstring(text), wstring(L"\x7FFB\x8A33")) ;

		::DestroyWindow(dialog) ;
		::FreeLibrary(module) ;
	}

BOOST_AUTO_TEST_SUITE_END()
// #167: the Register Glossary Entry window is kept after it is closed, and stayed
// in the interface language it was first opened in.
BOOST_AUTO_TEST_SUITE( TestRegisterGlossWindowLanguage )

	const wchar_t *JAPANESE_CAPTION = L"\x7528\x8A9E\x306E\x767B\x9332" ;	// 用語の登録

	// A memory window with a real (hidden) window to own the dialog
	struct frame_with_window
	{
		frame_ptr frame ;
		HWND window ;
		frame_with_window() : frame(make_frame()),
			window(::CreateWindowW(L"STATIC", L"", WS_POPUP, -2000, -2000, 600, 600, NULL, NULL, NULL, NULL))
		{
			frame->m_hWnd = window ;
			switch_to(LANG_ENGLISH) ;
		}
		~frame_with_window()
		{
			if (frame->m_reg_gloss_dlg.IsWindow()) frame->m_reg_gloss_dlg.DestroyWindow() ;
			frame->m_hWnd = NULL ;
			::DestroyWindow(window) ;
			switch_to(LANG_ENGLISH) ;
		}
		void switch_to(WORD language)
		{
			frame->set_module_library(language) ;
			frame->m_appstate.m_preferred_gui_lang = language ;
		}
		wstring open_caption()
		{
			frame->ensure_reg_gloss_window() ;
			wchar_t text[100] = {0} ;
			::GetWindowTextW(frame->m_reg_gloss_dlg, text, 100) ;
			return text ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( closed_window_follows_the_language )
	{
		frame_with_window test ;
		const wstring english = test.open_caption() ;

		test.switch_to(LANG_JAPANESE) ;
		BOOST_CHECK(test.open_caption() == JAPANESE_CAPTION) ;

		test.switch_to(LANG_ENGLISH) ;
		BOOST_CHECK(test.open_caption() == english) ;
	}
	BOOST_AUTO_TEST_CASE( open_window_is_left_alone_until_closed )
	{
		frame_with_window test ;
		const wstring english = test.open_caption() ;
		const HWND first = test.frame->m_reg_gloss_dlg ;
		test.frame->m_reg_gloss_dlg.ModifyStyle(0, WS_VISIBLE) ;

		test.switch_to(LANG_JAPANESE) ;
		BOOST_CHECK(test.open_caption() == english) ;
		BOOST_CHECK(first == test.frame->m_reg_gloss_dlg.m_hWnd) ;

		test.frame->m_reg_gloss_dlg.ModifyStyle(WS_VISIBLE, 0) ;
		BOOST_CHECK(test.open_caption() == JAPANESE_CAPTION) ;
	}
	BOOST_AUTO_TEST_CASE( window_is_kept_while_the_language_stays )
	{
		frame_with_window test ;
		test.open_caption() ;
		const HWND first = test.frame->m_reg_gloss_dlg ;
		test.open_caption() ;
		BOOST_CHECK(first == test.frame->m_reg_gloss_dlg.m_hWnd) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif