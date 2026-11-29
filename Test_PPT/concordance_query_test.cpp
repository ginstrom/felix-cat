#include "stdafx.h"
#include "word_boundary_marks.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>

// PowerPoint concordance queries are plain text: paragraph marks and line
// breaks are dropped from the ends, and nothing is treated as a tag.
BOOST_AUTO_TEST_SUITE( TrimPlainConcordanceQueryTest )

	BOOST_AUTO_TEST_CASE( drops_trailing_paragraph_mark )
	{
		BOOST_CHECK( trim_plain_concordance_query( L"spam\r" ) == L"spam" ) ;
	}

	BOOST_AUTO_TEST_CASE( drops_marks_at_both_ends )
	{
		BOOST_CHECK( trim_plain_concordance_query( L"\r\x0Bspam eggs\x0B\r" ) == L"spam eggs" ) ;
	}

	BOOST_AUTO_TEST_CASE( keeps_inner_marks_and_spaces )
	{
		BOOST_CHECK( trim_plain_concordance_query( L" spam\reggs " ) == L" spam\reggs " ) ;
	}

	BOOST_AUTO_TEST_CASE( only_marks_becomes_empty )
	{
		BOOST_CHECK( trim_plain_concordance_query( L"\r" ).empty() ) ;
		BOOST_CHECK( trim_plain_concordance_query( L"" ).empty() ) ;
	}

	BOOST_AUTO_TEST_CASE( tag_like_text_is_kept )
	{
		BOOST_CHECK( trim_plain_concordance_query( L"<b>\r" ) == L"<b>" ) ;
	}

BOOST_AUTO_TEST_SUITE_END()


// PowerPoint's plain lookup text is escaped ("&amp;", "&lt;"); paragraph ends
// are \r and line breaks \x0B. The lookup uses trim_concordance_query (#51):
// it must agree with the plain trim on that text, and also handle the formatted
// (HTML) form, where the mark can sit inside a closing tag.
BOOST_AUTO_TEST_SUITE( PptLookupQueryTest )

	BOOST_AUTO_TEST_CASE( agrees_with_plain_trim_on_escaped_plain_text )
	{
		const wchar_t *samples[] = { L"spam\r", L"a &lt; b > c\r", L"\x0Bspam\r", L"\r" } ;
		for ( size_t i = 0 ; i < sizeof(samples)/sizeof(samples[0]) ; ++i )
		{
			BOOST_CHECK( trim_concordance_query( samples[i] ) == trim_plain_concordance_query( samples[i] ) ) ;
		}
	}

	BOOST_AUTO_TEST_CASE( trims_formatted_query_with_mark_inside_tag )
	{
		BOOST_CHECK( trim_concordance_query( L"<b>spam\r</b>" ) == L"<b>spam</b>" ) ;
	}

	BOOST_AUTO_TEST_CASE( only_marks_helper )
	{
		BOOST_CHECK( is_only_word_boundary_marks( L"\r" ) ) ;
		BOOST_CHECK( ! is_only_word_boundary_marks( L"spam" ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif
