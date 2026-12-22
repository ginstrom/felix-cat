#include "StdAfx.h"
#include "rtf.h"


#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( rich_text_font_test )


	// rtf::my_font
	BOOST_AUTO_TEST_CASE( font_default_ctor)
	{
		rtf::my_font font ;
		BOOST_CHECK_EQUAL((int)font.get_charset(), (int)DEFAULT_CHARSET) ;
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( font_table_entry_test )

	// rtf::font_table_entry
	BOOST_AUTO_TEST_CASE( font_table_entry_default_ctor)
	{
		rtf::font_table_entry  entry;

		BOOST_CHECK(entry.m_family.empty()) ;
		BOOST_CHECK(entry.m_charset.empty()) ;
		BOOST_CHECK(entry.m_pitch.empty()) ;
		BOOST_CHECK(entry.m_name.empty()) ;
		BOOST_CHECK(entry.m_code.empty()) ;
		BOOST_CHECK_EQUAL((int)entry.m_font.get_charset(), (int)DEFAULT_CHARSET) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( font_table_test )

	// rtf::font_table
	BOOST_AUTO_TEST_CASE( font_table_default_ctor)
	{
		rtf::font_table table ;
		BOOST_CHECK_EQUAL(0u, table.size()) ;
	}

	// issue #77: font names were decoded and written in the wrong code page
	namespace
	{
		const wchar_t *MS_MINCHO = L"\xFF2D\xFF33 \x660E\x671D" ;

		wstring read_name(const char *font_info, UINT other_codepage = CP_ACP)
		{
			c_reader reader(font_info) ;
			rtf::my_font font ;
			rtf::font_table().readFontInfo(font, reader, other_codepage) ;
			return font.get_name() ;
		}
		string written_table(const wstring &name, BYTE charset)
		{
			rtf::my_font font ;
			font.set_name(name.c_str()) ;
			font.set_charset(charset) ;
			rtf::font_table table ;
			table.add_font(font) ;
			return table.get_table() ;
		}
	}
	BOOST_AUTO_TEST_CASE( japanese_font_name_is_read_as_shift_jis )
	{
		BOOST_CHECK(read_name("\\froman\\fprq1 \\fcharset128 \\'82\\'6c\\'82\\'72 \\'96\\'be\\'92\\'a9;}") == MS_MINCHO) ;
	}
	BOOST_AUTO_TEST_CASE( other_charset_name_uses_given_code_page )
	{
		BOOST_CHECK(read_name("\\froman\\fprq1 \\fcharset238 \\'82\\'6c\\'82\\'72 \\'96\\'be\\'92\\'a9 CE;}", 932) == wstring(MS_MINCHO) + L" CE") ;
	}
	BOOST_AUTO_TEST_CASE( symbol_font_name_is_unchanged )
	{
		BOOST_CHECK(read_name("\\froman\\fprq2 \\fcharset2 Symbol;}") == L"Symbol") ;
	}
	BOOST_AUTO_TEST_CASE( japanese_font_name_is_written_as_shift_jis )
	{
		const string table = written_table(MS_MINCHO, SHIFTJIS_CHARSET) ;
		BOOST_CHECK_MESSAGE(table.find("\\charset128 \\'82\\'6c\\'82\\'72 \\'96\\'be\\'92\\'a9;}") != string::npos, table) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_name_with_western_charset_is_written_as_shift_jis )
	{
		const string table = written_table(wstring(MS_MINCHO) + L" Western", ANSI_CHARSET) ;
		BOOST_CHECK_MESSAGE(table.find("\\'82\\'6c\\'82\\'72 \\'96\\'be\\'92\\'a9 Western;}") != string::npos, table) ;
	}
	BOOST_AUTO_TEST_CASE( korean_font_name_is_written_in_its_code_page )
	{
		// Batang
		const string table = written_table(L"\xBC14\xD0D5", HANGUL_CHARSET) ;
		BOOST_CHECK_MESSAGE(table.find("\\charset129 \\'b9\\'d9\\'c5\\'c1;}") != string::npos, table) ;
	}
	BOOST_AUTO_TEST_CASE( plain_font_names_are_written_as_they_are )
	{
		BOOST_CHECK(written_table(L"Arial", ANSI_CHARSET).find("\\charset0 Arial;}") != string::npos) ;
		BOOST_CHECK(written_table(L"Symbol", SYMBOL_CHARSET).find("\\charset2 Symbol;}") != string::npos) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( rich_text_formatter_test )

	BOOST_AUTO_TEST_CASE( rich_text_formatter_init)
	{
		rtf::rich_text_formatter formatter ;
		BOOST_CHECK(formatter.m_package->mText.empty()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( format_package_test )

	BOOST_AUTO_TEST_CASE( format_packager_init)
	{
		rtf::format_package package ;
		BOOST_CHECK(! package.HasText()) ;
	}
	BOOST_AUTO_TEST_CASE( format_packager_copy_ctor )
	{
		rtf::format_package package1 ;
		package1.mText = L"text" ;
		rtf::format_package package2(package1) ;
		BOOST_CHECK(package2.HasText()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif