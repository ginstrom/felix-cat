#include "StdAfx.h"
#include "StringConversions.h"
#include "string_logger.h"

#include <boost/test/unit_test.hpp>
BOOST_AUTO_TEST_SUITE( test_StringConversions )


// file_size2string
BOOST_AUTO_TEST_CASE( file_size2string_6_Bytes)
{
	string actual = file_size2string(6).c_str() ;
	string expected = "6 Bytes" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE( file_size2string_64_KBytes)
{
	string actual = file_size2string(64 * ONEK).c_str() ;
	string expected = "64 KBytes" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE( file_size2string_6_MBytes)
{
	string actual = file_size2string(6*ONEM).c_str() ;
	string expected = "6 MBytes" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE( file_size2string_3_5_GBytes)
{
	double oneg = static_cast<double>(ONEG) ;
	double mult = 3.5 ;
	size_t file_size = static_cast<size_t>(oneg * mult) ;
	string actual = file_size2string(file_size).c_str() ;
	string expected = "3.5 GBytes" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}

// BSTR2wstring
BOOST_AUTO_TEST_CASE( TestBSTR2wstring_bstr_t )
{
	wstring w = BSTR2wstring( _bstr_t(L"foo") ) ;
	CStringA actual = CW2A(w.c_str()) ;
	BOOST_CHECK_EQUAL("foo", actual) ;
}
BOOST_AUTO_TEST_CASE( TestBSTR2wstring_CComBSTR )
{
	wstring w = BSTR2wstring( CComBSTR(L"bar") ) ;
	CStringA actual = CW2A(w.c_str()) ;
	BOOST_CHECK_EQUAL("bar", actual) ;
}

BOOST_AUTO_TEST_CASE( TestStreamOperator_bstr)
{
	_bstr_t bstr = L"foo" ;
	wstring w ;
	w << static_cast<BSTR>(bstr) ;
	BOOST_CHECK_EQUAL( w, L"foo") ;

	w << L"bar" ;
	BOOST_CHECK_EQUAL( w, L"foobar") ;
}
BOOST_AUTO_TEST_CASE( string2string_from_wstring )
{
	wstring w = L"Hello, world!" ;
	string s = string2string( w ) ;
	BOOST_CHECK_EQUAL( s, "Hello, world!") ;
}
BOOST_AUTO_TEST_CASE( string2string_from_string )
{
	string s = "Goodbye!" ;
	string s2 = string2string( s ) ;
	BOOST_CHECK_EQUAL( s2, "Goodbye!") ;
}
BOOST_AUTO_TEST_CASE( string2wstring_from_string )
{
	string s = "Hello, world!" ;
	wstring w = string2wstring( s ) ;
	BOOST_CHECK_EQUAL( w, L"Hello, world!") ;

	s = "Goodbye!" ;
	w = string2wstring( s ) ;
	BOOST_CHECK_EQUAL( w, L"Goodbye!") ;
}
BOOST_AUTO_TEST_CASE( string2wstring_from_japanese )
{
	wstring original = L"日本語" ;
	string s = string2string(original) ;
	wstring w = string2wstring( s ) ;
	BOOST_CHECK_EQUAL( w, L"日本語") ;
}
BOOST_AUTO_TEST_CASE( string2wstring_from_wstring )
{
	wstring w = L"Goodbye!" ;
	wstring w2 = string2wstring(w) ;
	BOOST_CHECK_EQUAL( w2, L"Goodbye!") ;
}
BOOST_AUTO_TEST_CASE( string2double_wstring_ok)
{
	wstring inval = L"2.5" ;
	double outval = string2double(inval) ;
	BOOST_CHECK_CLOSE(outval, (double)2.5, 0.000001) ;
}
BOOST_AUTO_TEST_CASE( string2double_wstring_bad)
{
	wstring inval = L"foo" ;
	BOOST_CHECK_THROW(string2double(inval), std::exception) ;
}
BOOST_AUTO_TEST_CASE( double2string_prec_3)
{
	CStringA actual = double2string(101.3, 3).c_str() ;
	CStringA expected = "101.300" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE( double2string_prec_1)
{
	CStringA actual = double2string(101.35, 1).c_str() ;
	CStringA expected = "101.3" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE( double2percent_string_ok)
{
	double val = 0.9 ;
	CStringA outval = double2percent_string(val).c_str() ;
	BOOST_CHECK_EQUAL("90%", outval) ;
}

BOOST_AUTO_TEST_SUITE_END()

#ifdef UNIT_TEST

// Issue #160: UTF-8 conversions of characters outside the Basic Multilingual
// Plane (U+10000 and up), which a std::wstring holds as a surrogate pair.
BOOST_FIXTURE_TEST_SUITE( test_StringConversions_utf8, StringLoggerTester )

	// U+1F600 GRINNING FACE and U+20B9F (CJK Extension B)
	const wstring GRIN_W = L"\xD83D\xDE00" ;
	const wstring KANJI_W = L"\xD842\xDF9F" ;
	const string GRIN_UTF8 = "\xF0\x9F\x98\x80" ;
	const string KANJI_UTF8 = "\xF0\xA0\xAE\x9F" ;
	// How Felix 3.1.0 and earlier wrote them: each surrogate half as its own
	// three-byte sequence (CESU-8 style).
	const string GRIN_HALVES = "\xED\xA0\xBD" "\xED\xB8\x80" ;
	const string KANJI_HALVES = "\xED\xA1\x82" "\xED\xBE\x9F" ;

	// Hex dumps, so a failure shows the actual bytes or code units.
	string hex_bytes(const string &s)
	{
		string out ;
		for ( const char c : s )
		{
			char buf[4] = {0} ;
			sprintf_s(buf, "%02X ", static_cast<unsigned char>(c)) ;
			out += buf ;
		}
		return out ;
	}
	string hex_units(const wstring &w)
	{
		string out ;
		for ( const wchar_t c : w )
		{
			char buf[6] = {0} ;
			sprintf_s(buf, "%04X ", static_cast<unsigned int>(c)) ;
			out += buf ;
		}
		return out ;
	}

	// Malformed input decodes to the text around it, with one or more
	// U+FFFD in its place (how many is up to Windows).
	void check_replaced(const wstring &actual, const wstring &before, const wstring &after)
	{
		BOOST_TEST_MESSAGE(hex_units(actual)) ;
		BOOST_REQUIRE(actual.size() > before.size() + after.size()) ;
		BOOST_CHECK_EQUAL(hex_units(before), hex_units(actual.substr(0, before.size()))) ;
		BOOST_CHECK_EQUAL(hex_units(after), hex_units(actual.substr(actual.size() - after.size()))) ;
		const wstring middle = actual.substr(before.size(), actual.size() - before.size() - after.size()) ;
		BOOST_CHECK_EQUAL(hex_units(wstring(middle.size(), L'\xFFFD')), hex_units(middle)) ;
	}

	// wide -> UTF-8
	BOOST_AUTO_TEST_CASE( emoji_encodes_as_one_four_byte_sequence )
	{
		BOOST_CHECK_EQUAL(hex_bytes("a" + GRIN_UTF8 + "b"), hex_bytes(string2string(L"a" + GRIN_W + L"b"))) ;
	}
	BOOST_AUTO_TEST_CASE( ext_b_kanji_encodes_as_one_four_byte_sequence )
	{
		BOOST_CHECK_EQUAL(hex_bytes("a" + KANJI_UTF8 + "b"), hex_bytes(string2string(L"a" + KANJI_W + L"b"))) ;
	}
	BOOST_AUTO_TEST_CASE( lone_high_surrogate_encodes_as_replacement_character )
	{
		BOOST_CHECK_EQUAL(hex_bytes("a\xEF\xBF\xBD" "b"), hex_bytes(string2string(wstring(L"a\xD83D" L"b")))) ;
	}
	BOOST_AUTO_TEST_CASE( lone_low_surrogate_encodes_as_replacement_character )
	{
		BOOST_CHECK_EQUAL(hex_bytes("a\xEF\xBF\xBD" "b"), hex_bytes(string2string(wstring(L"a\xDE00" L"b")))) ;
	}
	BOOST_AUTO_TEST_CASE( lone_surrogate_is_logged_as_a_warning )
	{
		string2string(wstring(L"a\xD83D" L"b")) ;
		BOOST_CHECK_MESSAGE(has_text("WARN"), get_log()) ;
	}
	BOOST_AUTO_TEST_CASE( valid_text_logs_nothing )
	{
		string2string(L"a" + GRIN_W + KANJI_W) ;
		string2wstring("a" + GRIN_UTF8 + KANJI_UTF8) ;
		BOOST_CHECK_EQUAL("", get_log()) ;
	}
	BOOST_AUTO_TEST_CASE( embedded_null_is_kept_both_ways )
	{
		const wstring w(L"a\0b", 3) ;
		const string s("a\0b", 3) ;
		BOOST_CHECK_EQUAL(hex_bytes(s), hex_bytes(string2string(w))) ;
		BOOST_CHECK_EQUAL(hex_units(w), hex_units(string2wstring(s))) ;
	}
	BOOST_AUTO_TEST_CASE( empty_converts_to_empty_both_ways )
	{
		BOOST_CHECK(string2string(wstring()).empty()) ;
		BOOST_CHECK(string2wstring(string()).empty()) ;
	}

	// UTF-8 -> wide
	BOOST_AUTO_TEST_CASE( four_byte_sequence_decodes_to_one_surrogate_pair )
	{
		const wstring actual = string2wstring(GRIN_UTF8) ;
		BOOST_CHECK_EQUAL(2u, actual.size()) ;
		BOOST_CHECK_EQUAL(hex_units(GRIN_W), hex_units(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( ext_b_kanji_decodes_to_one_surrogate_pair )
	{
		BOOST_CHECK_EQUAL(hex_units(L"a" + KANJI_W + L"b"), hex_units(string2wstring("a" + KANJI_UTF8 + "b"))) ;
	}
	BOOST_AUTO_TEST_CASE( supplementary_characters_round_trip_from_wide )
	{
		const wstring original = L"\x65E5\x672C " + GRIN_W + L" x " + KANJI_W + L" \x00E9" ;
		BOOST_CHECK_EQUAL(hex_units(original), hex_units(string2wstring(string2string(original)))) ;
	}
	BOOST_AUTO_TEST_CASE( supplementary_characters_round_trip_from_utf8 )
	{
		const string original = "\xE6\x97\xA5 " + GRIN_UTF8 + " x " + KANJI_UTF8 + " \xC3\xA9" ;
		BOOST_CHECK_EQUAL(hex_bytes(original), hex_bytes(string2string(string2wstring(original)))) ;
	}
	BOOST_AUTO_TEST_CASE( truncated_sequence_decodes_as_replacement_character )
	{
		check_replaced(string2wstring("a\xF0\x9F\x98" "b"), L"a", L"b") ;
	}
	BOOST_AUTO_TEST_CASE( truncated_sequence_at_end_decodes_as_replacement_character )
	{
		check_replaced(string2wstring("a\xF0\x9F\x98"), L"a", L"") ;
	}
	BOOST_AUTO_TEST_CASE( invalid_lead_byte_decodes_as_replacement_character )
	{
		check_replaced(string2wstring("a\xFF" "b"), L"a", L"b") ;
	}
	BOOST_AUTO_TEST_CASE( overlong_sequence_decodes_as_replacement_character )
	{
		// C0 AF is an overlong '/'
		check_replaced(string2wstring("a\xC0\xAF" "b"), L"a", L"b") ;
	}
	BOOST_AUTO_TEST_CASE( malformed_utf8_is_logged_as_a_warning )
	{
		string2wstring("a\xFF" "b") ;
		BOOST_CHECK_MESSAGE(has_text("WARN"), get_log()) ;
	}

	// Files saved by Felix 3.1.0 and earlier: a high and a low surrogate
	// half, each as a three-byte sequence, decode to the real character.
	BOOST_AUTO_TEST_CASE( surrogate_halves_from_old_felix_decode_to_the_character )
	{
		BOOST_CHECK_EQUAL(hex_units(L"a" + GRIN_W + L"b" + KANJI_W),
			hex_units(string2wstring("a" + GRIN_HALVES + "b" + KANJI_HALVES))) ;
	}
	BOOST_AUTO_TEST_CASE( recovered_surrogate_halves_log_nothing )
	{
		string2wstring("a" + GRIN_HALVES + "b" + KANJI_HALVES) ;
		BOOST_CHECK_EQUAL("", get_log()) ;
	}
	BOOST_AUTO_TEST_CASE( surrogate_halves_next_to_malformed_utf8 )
	{
		check_replaced(string2wstring("a" + GRIN_HALVES + "\xFF"), L"a" + GRIN_W, L"") ;
	}
	BOOST_AUTO_TEST_CASE( lone_high_surrogate_half_decodes_as_replacement_character )
	{
		check_replaced(string2wstring("a\xED\xA0\xBD" "b"), L"a", L"b") ;
	}
	BOOST_AUTO_TEST_CASE( lone_low_surrogate_half_decodes_as_replacement_character )
	{
		check_replaced(string2wstring("a\xED\xB8\x80" "b"), L"a", L"b") ;
	}
	BOOST_AUTO_TEST_CASE( swapped_surrogate_halves_decode_as_replacement_characters )
	{
		check_replaced(string2wstring("a\xED\xB8\x80\xED\xA0\xBD" "b"), L"a", L"b") ;
	}

	// Other code pages go through MultiByteToWideChar as before (not in scope
	// of #160); BMP text round-trips.
	BOOST_AUTO_TEST_CASE( shift_jis_decodes_as_before )
	{
		// 日本語 in Shift-JIS (CP 932)
		const string sjis = "\x93\xFA\x96\x7B\x8C\xEA" ;
		BOOST_CHECK_EQUAL(hex_units(L"\x65E5\x672C\x8A9E"), hex_units(string2wstring(sjis, 932))) ;
	}
	BOOST_AUTO_TEST_CASE( windows_1252_decodes_as_before )
	{
		// café €
		const string cp1252 = "caf\xE9 \x80" ;
		BOOST_CHECK_EQUAL(hex_units(L"caf\x00E9 \x20AC"), hex_units(string2wstring(cp1252, 1252))) ;
	}
	BOOST_AUTO_TEST_CASE( code_page_text_round_trips_through_utf8 )
	{
		const string sjis = "\x93\xFA\x96\x7B\x8C\xEA" ;
		const string utf8 = string2string(string2wstring(sjis, 932)) ;
		BOOST_CHECK_EQUAL(hex_bytes("\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E"), hex_bytes(utf8)) ;
		BOOST_CHECK_EQUAL(hex_units(L"\x65E5\x672C\x8A9E"), hex_units(string2wstring(utf8))) ;
	}
	BOOST_AUTO_TEST_CASE( empty_code_page_text_converts_to_empty )
	{
		BOOST_CHECK(string2wstring(string(), 932).empty()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif // UNIT_TEST
