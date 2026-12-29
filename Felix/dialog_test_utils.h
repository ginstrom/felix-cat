/*!
	@brief Test helpers: dialogs created hidden from the templates in the language DLLs
 */
#pragma once

#include <boost/test/unit_test.hpp>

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

inline INT_PTR CALLBACK plain_dialog_proc(HWND, UINT, WPARAM, LPARAM) { return FALSE ; }

// The dialog, created hidden from its template, owned by a hidden window.
struct dialog_from_template
{
	HWND parent ;
	HWND page ;
	dialog_from_template(HMODULE module, int dialog_id) : parent(NULL), page(NULL)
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
	~dialog_from_template()
	{
		if (page) ::DestroyWindow(page) ;
		if (parent) ::DestroyWindow(parent) ;
	}
	// Types `typed` into `edit` as the keyboard would, over what is there.
	static wstring type_into(HWND edit, LPCWSTR typed)
	{
		BOOST_REQUIRE(edit != NULL) ;
		::SendMessageW(edit, EM_SETSEL, 0, -1) ;
		for (LPCWSTR c = typed ; *c ; ++c)
		{
			::SendMessageW(edit, WM_CHAR, *c, 1) ;
		}
		wchar_t text[64] = {0} ;
		::GetWindowTextW(edit, text, 64) ;
		return text ;
	}
} ;
