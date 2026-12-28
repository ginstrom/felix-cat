#include "StdAfx.h"
#include "data_importer.h"
#include "data_exporter.h"
#include "memory_local.h"
#include "ProgressListener.h"
#include "MockListener.h"
#include "felix_factory.h"
#include "test_temp_dir.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( test_trados_data_importer )


	using namespace mem_engine;

	BOOST_AUTO_TEST_CASE( load )
	{
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;

		// A one-sentence Trados Workbench text export (was on L:\dev\Test Files).
		TestTempDir temp ;
		const char trados[] =
			"<TrU>\r\n"
			"<CrD>13122002, 01:55:01\r\n"
			"<CrU>TANAKA\r\n"
			"<Seg L=JA>Kore wa tesuto desu.\r\n"
			"<Seg L=EN-US>This is a test.\r\n"
			"</TrU>\r\n" ;
		const CString filename = temp.write_file(_T("TEST_ONE_SENTENCE_SIMPLE.txt"), trados, sizeof(trados) - 1) ;

		importer.open_data_source( filename ) ;

		importer.set_source_language( _T("JA") ) ;
		importer.set_target_language( _T("EN-US") ) ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		bool LoadSuccess = importer.load(filename, mem ) ;

		BOOST_CHECK( LoadSuccess ) ;

		CStringA expected = "1" ;
		CStringA actual ;
		actual.Format( "%d", mem->size() ) ;
		BOOST_CHECK_EQUAL( expected, actual ) ;		
	}

	// issue #72: a zero-byte Trados file is reported as empty or corrupt
	BOOST_AUTO_TEST_CASE( zero_byte_file_is_corrupt )
	{
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;
		TestTempDir temp ;
		const CString filename = temp.write_file(_T("empty.txt"), "", 0) ;

		BOOST_CHECK_EXCEPTION(importer.open_data_source( filename ), except::CException,
			[](const except::CException &e) { return e.what() == CString(resource_string(IDS_CORRUPT_FILE)) ; }) ;
	}

	/*
	process lines:
	<CrD>13122002, 01:55:01
	<CrU>TANAKA
	<Seg L=EN-US>The{\cs6\f1\cf6 <:cs "Function" 1>} Argus{\cs6\f1\cf6 <:/cs>} program has been specially designed for viewing and analyzing these images.
	*/
	BOOST_AUTO_TEST_CASE( process_line_Seg )
	{
		string line = "<Seg L=EN-US>The{\\cs6\\f1\\cf6 <:cs \"Function\" 1>} Argus{\\cs6\\f1\\cf6 <:/cs>} program has been specially designed for viewing and analyzing these images." ;
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;
		importer.clear_record() ;
		importer.m_source_language = "EN-US" ;
		importer.load_font_table() ;

		importer.process_line(line) ;
		record_pointer rec = importer.m_current_record ;

		string actual = string2string(rec->get_source_rich());
		string expected = "The<font face=\"MS UI Gothic\"><font color=\"#ff0000\">&#60;:cs \"Function\" 1></font></font> Argus<font face=\"MS UI Gothic\"><font color=\"#ff0000\">&#60;:/cs></font></font> program has been specially designed for viewing and analyzing these images." ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( process_line_Seg_new_type )
	{
		string line = "<Seg L=EN-US>The{\\cs6\\f1\\cf6 <:cs \"Function\" 1>} Argus{\\cs6\\f1\\cf6 <:/cs>} program has been specially designed for viewing and analyzing these images." ;
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;
		importer.clear_record() ;
		importer.m_source_language = "EN-US" ;
		importer.m_is_new_type = true ;
		importer.load_font_table() ;

		importer.process_line(line) ;
		record_pointer rec = importer.m_current_record ;

		string actual = string2string(rec->get_source_rich()).c_str() ;

		string expected = "The Argus program has been specially designed for viewing and analyzing these images." ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}

	// #160: segments in the new format are read as UTF-8. Text in another encoding is
	// refused, not imported with its characters lost.
	BOOST_AUTO_TEST_CASE( process_line_Seg_new_type_in_windows_1252_is_refused )
	{
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;
		importer.clear_record() ;
		importer.m_source_language = "EN-US" ;
		importer.m_is_new_type = true ;
		importer.load_font_table() ;

		BOOST_CHECK_THROW(importer.process_line("<Seg L=EN-US>caf\xE9 au lait"), std::range_error) ;
	}

	BOOST_AUTO_TEST_CASE( process_line_CrD )
	{
		string line = "<CrD>13122002, 01:55:01" ;
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;
		importer.clear_record() ;

		importer.process_line(line) ;
		record_pointer rec = importer.m_current_record ;

		misc_wrappers::date created = rec->get_created() ;

		BOOST_CHECK_EQUAL(2002, (int)created.wYear) ;
		BOOST_CHECK_EQUAL(12, (int)created.wMonth) ;
		BOOST_CHECK_EQUAL(13, (int)created.wDay) ;
		BOOST_CHECK_EQUAL(1u, created.wHour) ;
		BOOST_CHECK_EQUAL(55, (int)created.wMinute) ;
		BOOST_CHECK_EQUAL(1u, created.wSecond) ;
	}
	BOOST_AUTO_TEST_CASE( process_line_CrU )
	{
		string line = "<CrU>TANAKA" ;
		CMockListener dummy ;
		trados_data_importer importer(&dummy) ;
		importer.clear_record() ;

		importer.process_line(line) ;
		record_pointer rec = importer.m_current_record ;

		string actual = string2string(rec->get_creator()).c_str() ;

		BOOST_CHECK_EQUAL("TANAKA", actual) ;
	}

	// issue #77: a memory exported as Trados text must import back whole
	namespace
	{
		struct TradosRoundTrip
		{
			CMockListener m_listener ;
			TestTempDir m_temp ;
			std::set< wstring > m_fonts ;

			memory_pointer make_memory(const std::vector<std::pair<wstring, wstring>> &pairs)
			{
				memory_pointer mem = FelixFactory().make_memory() ;
				for (const auto &pair : pairs)
				{
					record_pointer rec(new record_local()) ;
					rec->set_source(pair.first) ;
					rec->set_trans(pair.second) ;
					mem->add_record(rec) ;
				}
				return mem ;
			}
			CString export_memory(memory_pointer mem, LPCTSTR source, LPCTSTR target)
			{
				const CString path = m_temp.path(_T("round_trip.txt")) ;
				TradosDataExporter exporter(m_fonts, &m_listener, app_props::get_props()) ;
				exporter.open_destination(path) ;
				exporter.set_source(source) ;
				exporter.set_target(target) ;
				exporter.export_trados(mem) ;
				return path ;
			}
			memory_pointer import_memory(const CString &path, LPCTSTR source, LPCTSTR target)
			{
				trados_data_importer importer(&m_listener) ;
				importer.open_data_source(path) ;
				// as MemoryWindowFrame::import_trados does before it shows the languages
				trados_data_importer::language_code_set languages ;
				while (importer.get_language_code(languages)) {}
				BOOST_CHECK_EQUAL(1u, languages.count(source)) ;
				BOOST_CHECK_EQUAL(1u, languages.count(target)) ;
				importer.set_source_language(source) ;
				importer.set_target_language(target) ;
				memory_pointer mem = FelixFactory().make_memory() ;
				BOOST_CHECK(importer.load(path, mem)) ;
				return mem ;
			}
			std::set<string> texts(memory_pointer mem)
			{
				std::set<string> out ;
				for (const auto &item : mem->get_records())
				{
					out.insert(string2string(item.second->get_source_rich()) + " | " + string2string(item.second->get_trans_rich())) ;
				}
				return out ;
			}
			void check(const std::vector<std::pair<wstring, wstring>> &pairs, LPCTSTR source, LPCTSTR target)
			{
				memory_pointer before = make_memory(pairs) ;
				memory_pointer after = import_memory(export_memory(before, source, target), source, target) ;
				BOOST_CHECK_EQUAL(pairs.size(), after->size()) ;
				const std::set<string> expected = texts(before) ;
				const std::set<string> actual = texts(after) ;
				BOOST_CHECK_EQUAL_COLLECTIONS(expected.begin(), expected.end(), actual.begin(), actual.end()) ;
			}
		} ;
	}
	// #228: a record keeps the dates and names in the Trados file, wherever they come in the record
	namespace
	{
		record_pointer import_one_record(const string &fields)
		{
			CMockListener listener ;
			TestTempDir temp ;
			const string trados = "<TrU>\r\n" + fields + "</TrU>\r\n" ;
			const CString filename = temp.write_file(_T("one_record.txt"), trados.c_str(), trados.size()) ;

			trados_data_importer importer(&listener) ;
			importer.open_data_source(filename) ;
			importer.set_source_language(_T("JA")) ;
			importer.set_target_language(_T("EN-US")) ;
			memory_pointer mem = FelixFactory().make_memory() ;
			BOOST_REQUIRE(importer.load(filename, mem)) ;
			BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
			return mem->get_records().begin()->second ;
		}
		const string trados_segments =
			"<Seg L=JA>Kore wa tesuto desu.\r\n"
			"<Seg L=EN-US>This is a test.\r\n" ;
		const string trados_history =
			"<CrD>13122002, 01:55:01\r\n"
			"<CrU>TANAKA\r\n"
			"<ChD>14012003, 02:56:03\r\n"
			"<ChU>SUZUKI\r\n" ;
	}
	BOOST_AUTO_TEST_CASE( load_keeps_creator_and_created )
	{
		record_pointer rec = import_one_record(trados_history + trados_segments) ;
		BOOST_CHECK_EQUAL("TANAKA", string2string(rec->get_creator())) ;
		BOOST_CHECK_EQUAL(2002, (int)rec->get_created().wYear) ;
	}
	BOOST_AUTO_TEST_CASE( load_keeps_modified_by )
	{
		record_pointer rec = import_one_record(trados_history + trados_segments) ;
		BOOST_CHECK_EQUAL("SUZUKI", string2string(rec->get_modified_by())) ;
	}
	BOOST_AUTO_TEST_CASE( load_keeps_modified_date )
	{
		record_pointer rec = import_one_record(trados_history + trados_segments) ;
		BOOST_CHECK_EQUAL(2003, (int)rec->get_modified().wYear) ;
		BOOST_CHECK_EQUAL(1, (int)rec->get_modified().wMonth) ;
		BOOST_CHECK_EQUAL(14, (int)rec->get_modified().wDay) ;
	}
	// the segments come first, so only the extra field can change the name and date
	BOOST_AUTO_TEST_CASE( load_extra_field_keeps_modified_by_and_date )
	{
		record_pointer rec = import_one_record(trados_segments + trados_history + "<UsC>3\r\n") ;
		BOOST_CHECK_EQUAL("SUZUKI", string2string(rec->get_modified_by())) ;
		BOOST_CHECK_EQUAL(2003, (int)rec->get_modified().wYear) ;
		BOOST_CHECK_EQUAL("3", string2string(rec->get_item(L"UsC"))) ;
	}
	// control: nothing comes after the names and dates
	BOOST_AUTO_TEST_CASE( load_history_last_keeps_modified_by_and_date )
	{
		record_pointer rec = import_one_record(trados_segments + trados_history) ;
		BOOST_CHECK_EQUAL("SUZUKI", string2string(rec->get_modified_by())) ;
		BOOST_CHECK_EQUAL(2003, (int)rec->get_modified().wYear) ;
	}
	BOOST_AUTO_TEST_CASE( load_modified_by_without_modified_date )
	{
		record_pointer rec = import_one_record("<ChU>SUZUKI\r\n" + trados_segments) ;
		BOOST_CHECK_EQUAL("SUZUKI", string2string(rec->get_modified_by())) ;
	}
	BOOST_AUTO_TEST_CASE( load_modified_date_without_modified_by )
	{
		record_pointer rec = import_one_record("<ChD>14012003, 02:56:03\r\n" + trados_segments) ;
		BOOST_CHECK_EQUAL(2003, (int)rec->get_modified().wYear) ;
	}
	// an unreadable modified date becomes the time of the import, and leaves the created date alone
	BOOST_AUTO_TEST_CASE( load_unreadable_modified_date )
	{
		record_pointer rec = import_one_record(
			"<CrD>13122002, 01:55:01\r\n<ChD>00000000, 00:00:00\r\n<ChU>SUZUKI\r\n" + trados_segments) ;
		BOOST_CHECK_GT((int)rec->get_modified().wYear, 2003) ;
		BOOST_CHECK_EQUAL(2002, (int)rec->get_created().wYear) ;
		BOOST_CHECK_EQUAL("SUZUKI", string2string(rec->get_modified_by())) ;
	}
	// one record's name and date must not carry over to the next record that has none
	BOOST_AUTO_TEST_CASE( next_record_does_not_get_the_previous_modified_by_and_date )
	{
		CMockListener listener ;
		TestTempDir temp ;
		const string trados =
			"<TrU>\r\n" + trados_history + trados_segments + "</TrU>\r\n"
			"<TrU>\r\n" + trados_segments + "</TrU>\r\n" ;
		const CString filename = temp.write_file(_T("two_records.txt"), trados.c_str(), trados.size()) ;
		trados_data_importer importer(&listener) ;
		importer.open_data_source(filename) ;
		importer.set_source_language(_T("JA")) ;
		importer.set_target_language(_T("EN-US")) ;

		BOOST_REQUIRE(importer.get_next_record()) ;
		BOOST_CHECK_EQUAL("SUZUKI", string2string(importer.get_current_record()->get_modified_by())) ;
		BOOST_REQUIRE(importer.get_next_record()) ;
		BOOST_CHECK("SUZUKI" != string2string(importer.get_current_record()->get_modified_by())) ;
		BOOST_CHECK(2003 != (int)importer.get_current_record()->get_modified().wYear) ;
	}
	BOOST_AUTO_TEST_CASE( round_trip_english_french )
	{
		TradosRoundTrip().check({{L"source 1", L"trans 1"}, {L"source 2", L"trans 2"}}, _T("EN-US"), _T("FR-FR")) ;
	}
	BOOST_AUTO_TEST_CASE( round_trip_english_french_plain_code )
	{
		TradosRoundTrip().check({{L"source 1", L"trans 1"}, {L"source 2", L"trans 2"}}, _T("EN-US"), _T("FR")) ;
	}
	BOOST_AUTO_TEST_CASE( round_trip_japanese )
	{
		TradosRoundTrip().check({{L"\x65E5\x672C\x8A9E", L"Japanese"}, {L"\x8868\x793A", L"display"}}, _T("JA"), _T("EN-US")) ;
	}

	// #204: RTF writes code units above 32767 as negative numbers
	namespace
	{
		wstring import_segment(const string &segment)
		{
			CMockListener listener ;
			trados_data_importer importer(&listener) ;
			importer.clear_record() ;
			importer.m_source_language = "EN-US" ;
			importer.load_font_table() ;
			importer.process_line("<Seg L=EN-US>" + segment) ;
			return importer.m_current_record->get_source_rich() ;
		}
		string units_text(const wstring &text)
		{
			return string2string(text) ;
		}
	}
	BOOST_AUTO_TEST_CASE( unicode_signed )
	{
		BOOST_CHECK_EQUAL("&#38391;", units_text(import_segment("\\uc1\\u-27145 ?"))) ;
		BOOST_CHECK_EQUAL("a &#38391; b", units_text(import_segment("a \\uc1\\u-27145 ? b"))) ;
	}
	BOOST_AUTO_TEST_CASE( unicode_unsigned )
	{
		BOOST_CHECK_EQUAL("&#38391;", units_text(import_segment("\\uc1\\u38391 ?"))) ;
		BOOST_CHECK_EQUAL("&#26085;x", units_text(import_segment("\\uc1\\u26085 ?x"))) ;
	}
	BOOST_AUTO_TEST_CASE( unicode_surrogate_pairs )
	{
		BOOST_CHECK(import_segment("a\\uc1\\u-10179 ?\\uc1\\u-8704 ?b") == L"a\xD83D\xDE00" L"b") ;
		BOOST_CHECK(import_segment("\\uc1\\u55357 ?\\uc1\\u56832 ?") == L"\xD83D\xDE00") ;
	}
	BOOST_AUTO_TEST_CASE( unicode_fallback_is_skipped )
	{
		BOOST_CHECK_EQUAL("&#38391; x", units_text(import_segment("\\uc2\\u-27145 \\'96\\'df x"))) ;
		BOOST_CHECK_EQUAL("&#38391;x", units_text(import_segment("\\uc0\\u-27145 x"))) ;
		BOOST_CHECK_EQUAL("&#38391;x", units_text(import_segment("\\uc1\\u-27145?x"))) ;
	}
	// A brace is never the fallback character: it starts or ends a group
	BOOST_AUTO_TEST_CASE( unicode_fallback_does_not_take_a_brace )
	{
		BOOST_CHECK_EQUAL("<b>&#38391;</b>x", units_text(import_segment("{\\b \\uc1\\u-27145 }x"))) ;
		BOOST_CHECK_EQUAL("&#38391;<b>y</b>", units_text(import_segment("\\uc1\\u-27145 {\\b y}"))) ;
	}
	// \\ucN lasts to the end of its group
	BOOST_AUTO_TEST_CASE( unicode_fallback_count_ends_with_the_group )
	{
		const wstring kanji_dash = L"\x95F7\x2013xy" ;
		BOOST_CHECK_EQUAL(units_text(kanji_dash), units_text(strip_tags(import_segment("{\\uc2\\u-27145 \\'96\\'df}\\u8211 ?xy")))) ;
		BOOST_CHECK_EQUAL(units_text(kanji_dash), units_text(strip_tags(import_segment("{\\uc0\\u-27145 }\\u8211 ?xy")))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL(units_text(kanji_dash), units_text(strip_tags(importer.seg2html(L"{\\uc2\\u-27145 \\'96\\'df}\\u8211 ?xy")))) ;
		BOOST_CHECK_EQUAL(units_text(kanji_dash), units_text(strip_tags(importer.seg2html(L"{\\uc0\\u-27145 }\\u8211 ?xy")))) ;
	}
	BOOST_AUTO_TEST_CASE( unicode_fallback_count_in_nested_and_unbalanced_groups )
	{
		const wstring nested = L"\x95F7\x95F7\x2013x" ;
		BOOST_CHECK_EQUAL(units_text(nested), units_text(strip_tags(import_segment("{\\uc2{\\uc0\\u-27145 }\\u-27145 ??}\\u8211 ?x")))) ;
		BOOST_CHECK_EQUAL(units_text(L"}}\x2013x"), units_text(strip_tags(import_segment("}}\\u8211 ?x")))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL(units_text(nested), units_text(strip_tags(importer.seg2html(L"{\\uc2{\\uc0\\u-27145 }\\u-27145 ??}\\u8211 ?x")))) ;
		BOOST_CHECK_EQUAL(units_text(L"}}\x2013x"), units_text(strip_tags(importer.seg2html(L"}}\\u8211 ?x")))) ;
		// a group left open doesn't carry over to the next segment
		importer.seg2html(L"{\\uc0 a") ;
		BOOST_CHECK_EQUAL(units_text(L"\x2013x"), units_text(strip_tags(importer.seg2html(L"\\u8211 ?x")))) ;
	}
	BOOST_AUTO_TEST_CASE( unicode_after_the_control_words_of_a_group )
	{
		BOOST_CHECK_EQUAL(units_text(L"\x95F7x"), units_text(strip_tags(import_segment("{\\f2\\uc1\\u-27145 ?}x")))) ;
		BOOST_CHECK_EQUAL(units_text(L"\x95F7x"), units_text(strip_tags(import_segment("{\\f2\\uc1\\u38391 ?}x")))) ;
		BOOST_CHECK_EQUAL(units_text(L"\x95F7x"), units_text(strip_tags(import_segment("{\\u-27145 ?}x")))) ;
		BOOST_CHECK_EQUAL(units_text(L"\x95F7x"), units_text(strip_tags(import_segment("{\\uc2\\u-27145 \\'96\\'df}x")))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL(units_text(L"\x95F7x"), units_text(strip_tags(importer.seg2html(L"{\\f2\\uc1\\u-27145 ?}x")))) ;
		BOOST_CHECK_EQUAL(units_text(L"\x95F7x"), units_text(strip_tags(importer.seg2html(L"{\\f2\\uc1\\u38391 ?}x")))) ;
	}
	BOOST_AUTO_TEST_CASE( unicode_at_the_ends_of_the_text )
	{
		BOOST_CHECK_EQUAL("&#38391;x", units_text(import_segment("\\uc1\\u-27145 ?x"))) ;
		BOOST_CHECK_EQUAL("x&#38391;", units_text(import_segment("x\\uc1\\u-27145 ?"))) ;
		BOOST_CHECK_EQUAL("x&#38391;", units_text(import_segment("x\\uc1\\u-27145"))) ;
		BOOST_CHECK_EQUAL("x&#38391;", units_text(import_segment("x\\uc2\\u-27145 ?"))) ;
	}
	// RTF segments in TMX files have the same codes
	BOOST_AUTO_TEST_CASE( unicode_in_tmx_rtf_segments )
	{
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL("&#38391;x", units_text(importer.seg2html(L"\\uc1\\u-27145 ?x"))) ;
		BOOST_CHECK_EQUAL("&#38391;x", units_text(importer.seg2html(L"\\u38391 ?x"))) ;
		BOOST_CHECK(importer.seg2html(L"\\u-10179 ?\\u-8704 ?") == L"\xD83D\xDE00") ;
		BOOST_CHECK_EQUAL("x&#38391;", units_text(importer.seg2html(L"x\\u-27145"))) ;
	}
	// Felix's own export still reads back
	BOOST_AUTO_TEST_CASE( round_trip_emoji_and_high_kanji )
	{
		TradosRoundTrip trip ;
		memory_pointer before = trip.make_memory({{L"a \xD83D\xDE00 b", L"\x95F7"}}) ;
		memory_pointer after = trip.import_memory(trip.export_memory(before, _T("EN-US"), _T("JA")), _T("EN-US"), _T("JA")) ;
		BOOST_REQUIRE_EQUAL(1u, after->size()) ;
		// plain text: the importer may keep a character as an HTML entity
		record_pointer rec = after->get_records().begin()->second ;
		BOOST_CHECK(rec->get_source_plain() == L"a \xD83D\xDE00 b") ;
		BOOST_CHECK(rec->get_trans_plain() == L"\x95F7") ;
	}

	// The delimiter lists of the \c and \s words lacked their final 0, so the search read
	// on into the debug build's 0xCC bytes after the array: a word with such a character
	// in it was cut there. 0xCC is the byte of a narrow file, U+CCCC the wide character.
	BOOST_AUTO_TEST_CASE( c_control_word_ends_only_at_a_delimiter )
	{
		BOOST_CHECK_EQUAL("text", units_text(import_segment("{\\cs6\xCC text}"))) ;
		BOOST_CHECK_EQUAL("text", units_text(import_segment("{\\ca\xCCps text}"))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL("text", units_text(importer.seg2html(L"{\\cs6\xCCCC text}"))) ;
		BOOST_CHECK_EQUAL("text", units_text(importer.seg2html(L"{\\ca\xCCCCps text}"))) ;
	}
	BOOST_AUTO_TEST_CASE( s_control_word_ends_only_at_a_delimiter )
	{
		// not \super, so it is ignored
		BOOST_CHECK_EQUAL("2", units_text(import_segment("{\\super\xCC 2}"))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL("2", units_text(importer.seg2html(L"{\\super\xCCCC 2}"))) ;
	}
	BOOST_AUTO_TEST_CASE( ordinary_c_control_word )
	{
		const string expected = "<font face=\"MS UI Gothic\">text</font>" ;
		BOOST_CHECK_EQUAL(expected, units_text(import_segment("{\\cs6\\f1 text}"))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL(expected, units_text(importer.seg2html(L"{\\cs6\\f1 text}"))) ;
	}
	BOOST_AUTO_TEST_CASE( ordinary_s_control_word )
	{
		BOOST_CHECK_EQUAL("<sup>2</sup>", units_text(import_segment("{\\super 2}"))) ;
		tmx_data_importer importer ;
		BOOST_CHECK_EQUAL("<sup>2</sup>", units_text(importer.seg2html(L"{\\super 2}"))) ;
	}
BOOST_AUTO_TEST_SUITE_END()

#endif
