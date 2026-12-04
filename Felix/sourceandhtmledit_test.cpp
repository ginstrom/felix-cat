#include "StdAfx.h"
#include ".\sourceandhtmledit.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include "string_logger.h"
#include <atlsafe.h>

BOOST_FIXTURE_TEST_SUITE( TestCSourceAndHtmlEdit, StringLoggerTester )

	BOOST_AUTO_TEST_CASE(instantiate)
	{
		BOOST_CHECK_NO_THROW(CSourceAndHtmlEdit()) ;
	}
	BOOST_AUTO_TEST_CASE(test_create)
	{
		CSourceAndHtmlEdit edit ;
		logging::set_logging_level(LOGGING_VERBOSE);
		edit.create(CWindow(), CWindow(), 0);
		BOOST_CHECK(has_text("Creating source and HTML edit window")) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #125: loading text into the editor leaves nothing of the text before it.
// Uses a real MSHTML document in memory, with an editable body, like the editor's.
BOOST_AUTO_TEST_SUITE( TestSetEditorHtml )

	struct editor_doc
	{
		html::document_ptr doc ;
		editor_doc()
		{
			::CoInitialize(NULL) ;
			CComPtr<IUnknown> unknown ;
			BOOST_REQUIRE(SUCCEEDED(unknown.CoCreateInstance(L"htmlfile"))) ;
			doc = CComQIPtr<MSHTML::IHTMLDocument2>(unknown) ;
			BOOST_REQUIRE(doc) ;
			CComSafeArray<VARIANT> strings ;
			strings.Add(CComVariant(L"<html><body></body></html>")) ;
			doc->raw_write(*strings.GetSafeArrayPtr()) ;
			doc->raw_close() ;
			CComQIPtr<MSHTML::IHTMLElement3> body(body_element()) ;
			BOOST_REQUIRE(body) ;
			BOOST_REQUIRE(SUCCEEDED(body->put_contentEditable(_bstr_t(L"true")))) ;
		}
		~editor_doc()
		{
			doc.Release() ;
			::CoUninitialize() ;
		}
		html::element_ptr body_element()
		{
			html::element_ptr body ;
			doc->get_body(&body) ;
			return body ;
		}
		// The body's HTML, in lower case (MSHTML writes tags in upper case).
		wstring body_html()
		{
			_bstr_t html = body_element()->innerHTML ;
			return boost::to_lower_copy(BSTR2wstring(html)) ;
		}
		void set(const wchar_t *text)
		{
			set_editor_html(doc, _bstr_t(text)) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( formatted_keeps_own_tags )
	{
		editor_doc editor ;
		editor.set(L"<b>bold</b> <i>it</i>") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"<b>bold</b> <i>it</i>") ;
	}
	BOOST_AUTO_TEST_CASE( formatted_then_plain )
	{
		editor_doc editor ;
		editor.set(L"<b>term</b>") ;
		editor.set(L"plain term") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"plain term") ;
	}
	BOOST_AUTO_TEST_CASE( formatted_three_times )
	{
		editor_doc editor ;
		editor.set(L"<b>one</b>") ;
		editor.set(L"<b>two</b>") ;
		editor.set(L"<b>three</b>") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"<b>three</b>") ;
	}
	BOOST_AUTO_TEST_CASE( formatted_then_empty_then_plain )
	{
		editor_doc editor ;
		editor.set(L"<i>mot</i>") ;
		editor.set(L"") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"") ;
		editor.set(L"simple") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"simple") ;
	}
	BOOST_AUTO_TEST_CASE( colour_then_plain )
	{
		editor_doc editor ;
		editor.set(L"<span style=\"color: red\">red</span>") ;
		editor.set(L"plain") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"plain") ;
	}
	BOOST_AUTO_TEST_CASE( formatted_then_other_formatting )
	{
		editor_doc editor ;
		editor.set(L"<b>bold</b>") ;
		editor.set(L"<i>italic</i>") ;
		BOOST_CHECK_EQUAL(editor.body_html(), L"<i>italic</i>") ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif