#include "stdafx.h"
#include ".\languageholder.h"
#include "Exceptions.h"
#include "resource.h"


#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( TestlanguageHolder )

	BOOST_AUTO_TEST_CASE( languages )
	{
		CLanguageHolder holder ;
		std::set<tstring> langs ;
		langs.insert(tstring(_T("English"))) ;
		langs.insert(tstring(_T("Japanese"))) ;
		holder.set_languages(langs) ;

		CComboBox combo ;
		holder.put_langs_into_combo(combo) ;

		BOOST_CHECK_EQUAL(2u, holder.m_languages.size()) ;
	}
	BOOST_AUTO_TEST_CASE( set_source )
	{
		CLanguageHolder holder ;
		holder.set_source(_T("Japanese")) ;
		string source = string2string(holder.get_source_plain()) ;
		BOOST_CHECK_EQUAL("Japanese", string(source.c_str())) ;
	}
	BOOST_AUTO_TEST_CASE( set_trans )
	{
		CLanguageHolder holder ;
		holder.set_trans(_T("Japanese")) ;
		string trans = string2string(holder.get_trans_plain()) ;
		BOOST_CHECK_EQUAL("Japanese", string(trans.c_str())) ;
	}

	// issue #77: a language typed into an import dialog came back empty, so
	// every record was dropped and "Loaded 0 records" was shown
	namespace
	{
		struct LanguageCombo
		{
			CLanguageHolder m_holder ;
			CComboBox m_combo ;
			LanguageCombo()
			{
				std::set<tstring> langs ;
				langs.insert(tstring(_T("EN-US"))) ;
				langs.insert(tstring(_T("FR-FR"))) ;
				m_holder.set_languages(langs) ;
				// the import dialogs' style
				m_combo.Create(HWND_MESSAGE, NULL, NULL, WS_CHILD | CBS_DROPDOWN | CBS_SORT) ;
				BOOST_REQUIRE(m_combo.IsWindow()) ;
				m_combo.AddString(_T("EN-US")) ;
				m_combo.AddString(_T("FR-FR")) ;
				m_combo.SetCurSel(0) ;
			}
			~LanguageCombo() { m_combo.DestroyWindow() ; }
			// Replaces the text one key at a time, as a user does
			void type(LPCTSTR text)
			{
				HWND edit = ::FindWindowEx(m_combo, NULL, _T("Edit"), NULL) ;
				BOOST_REQUIRE(edit != NULL) ;
				::SendMessage(edit, EM_SETSEL, 0, -1) ;
				if (! *text)
				{
					::SendMessage(edit, WM_CLEAR, 0, 0) ;
				}
				for ( ; *text ; ++text)
				{
					::SendMessage(edit, WM_CHAR, *text, 0) ;
				}
			}
			string trans()
			{
				m_holder.set_trans(m_combo) ;
				return string2string(m_holder.get_trans_plain()) ;
			}
		} ;
		bool is_unknown_language(const except::CException &e)
		{
			return e.what() == CString(R2TS(IDS_MSG_UNKNOWN_LANGUAGE)) ;
		}
	}
	BOOST_AUTO_TEST_CASE( selected_language_is_used )
	{
		LanguageCombo combo ;
		BOOST_CHECK_EQUAL("EN-US", combo.trans()) ;
		combo.m_combo.SetCurSel(1) ;
		BOOST_CHECK_EQUAL("FR-FR", combo.trans()) ;
	}
	BOOST_AUTO_TEST_CASE( typed_language_is_used )
	{
		LanguageCombo combo ;
		combo.type(_T("FR-FR")) ;
		BOOST_CHECK_EQUAL("FR-FR", combo.trans()) ;
	}
	BOOST_AUTO_TEST_CASE( typed_language_in_other_case_gives_the_files_spelling )
	{
		LanguageCombo combo ;
		combo.type(_T("fr-fr")) ;
		BOOST_CHECK_EQUAL("FR-FR", combo.trans()) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_language_is_refused )
	{
		LanguageCombo combo ;
		combo.type(_T("French")) ;
		BOOST_CHECK_EXCEPTION(combo.trans(), except::CException, is_unknown_language) ;
		combo.type(_T("")) ;
		BOOST_CHECK_EXCEPTION(combo.trans(), except::CException, is_unknown_language) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif