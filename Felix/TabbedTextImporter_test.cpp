#include "stdafx.h"
#include "TabbedTextImporter.h"
#include "MockListener.h"
#include "input_device_fake.h"
#include "ScintillaEdit.h"
#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( TestCTabbedTextImporter )

	using namespace mem_engine ;

	BOOST_AUTO_TEST_CASE( intialize )
	{
		BOOST_CHECK_NO_THROW( CTabbedTextImporter(NULL, app_props::get_props()) ) ;
	}

	BOOST_AUTO_TEST_CASE( add_line_no_context )
	{
		// create a local memory
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		wstring line = L"source\ttrans" ;
		importer.add_record(line) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 1u) ;
	}

	BOOST_AUTO_TEST_CASE( add_line_with_context )
	{
		// create a local memory
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		wstring line = L"source\ttrans\tcontext" ;
		importer.add_record(line) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 1u) ;
		record_pointer rec = importer.m_memory->get_record_at(0) ;
		BOOST_CHECK_EQUAL(L"context", rec->get_context_rich()) ;
	}

	BOOST_AUTO_TEST_CASE( add_records )
	{
		CMockListener listener ;
		// create a local memory
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		wstring text = L"source 1\ttrans 1\r\nsource 2\ttrans 2" ;
		importer.add_records(text) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 2u) ;
	}

	BOOST_AUTO_TEST_CASE( add_file )
	{
		CMockListener listener ;
		// create a local memory
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		CString filename = _T("C:\\test\\tab_delim_gloss.txt") ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->set_view(string2string(wstring(L"日本語\tJapanese\n英語\tEnglish\n"))) ;
		input_device_ptr input(device) ;
		importer.load_file(filename, input) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 2u) ;
		record_pointer rec1 = importer.m_memory->get_record_at(1) ;
		BOOST_CHECK_EQUAL(L"英語", rec1->get_source_rich()) ;

		record_pointer rec0 = importer.m_memory->get_record_at(0) ;
		BOOST_CHECK_EQUAL(L"日本語", rec0->get_source_rich()) ;

	}
	// #160: Felix 3.1.0 and earlier exported U+1F600 as two surrogate halves
	BOOST_AUTO_TEST_CASE( add_file_surrogate_halves_from_old_felix )
	{
		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->m_bom = file::BOM_UTF8 ;
		device->set_view(string("\xEF\xBB\xBF" "src \xED\xA0\xBD\xED\xB8\x80\ttrans\n")) ;
		input_device_ptr input(device) ;
		importer.load_file(_T("C:\\test\\old.txt"), input) ;

		BOOST_REQUIRE_EQUAL(1u, importer.m_memory->size()) ;
		BOOST_CHECK(importer.m_memory->get_record_at(0)->get_source_rich() == L"src \xD83D\xDE00") ;
	}
	// A NUL saved in a memory would end it there when it's reopened
	BOOST_AUTO_TEST_CASE( add_file_utf8_stops_at_a_nul )
	{
		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->m_bom = file::BOM_UTF8 ;
		device->set_view(string("\xEF\xBB\xBF" "source\ttrans\0tail\nsecond\tline\n", 33)) ;
		input_device_ptr input(device) ;
		importer.load_file(_T("C:\\test\\nul.txt"), input) ;

		BOOST_REQUIRE_EQUAL(1u, importer.m_memory->size()) ;
		BOOST_CHECK(importer.m_memory->get_record_at(0)->get_trans_rich() == L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( add_file_empty )
	{
		CMockListener listener ;
		// create a local memory
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		CString filename = _T("C:\\test\\tab_delim_gloss.txt") ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->set_view(string("")) ;
		input_device_ptr input(device) ;
		// issue #35: a zero-byte file is reported as empty, not mapped
		BOOST_CHECK_THROW(importer.load_file(filename, input), except::CException) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 0u) ;
	}
	BOOST_AUTO_TEST_CASE( add_file_broken )
	{
		CMockListener listener ;
		// create a local memory
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		CString filename = _T("C:\\test\\tab_delim_gloss.txt") ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->set_view(string2string(wstring(L"日本語\tJapanese\n英語\n"))) ;
		input_device_ptr input(device) ;
		importer.load_file(filename, input) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 1u) ;
		record_pointer rec = importer.m_memory->get_record_at(0) ;
		BOOST_CHECK_EQUAL(L"日本語", rec->get_source_rich()) ;
	}

	// issue #36: lines without a tab are counted so the caller can report them
	BOOST_AUTO_TEST_CASE( skipped_lines_initially_zero )
	{
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_add_records_crlf )
	{
		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		wstring text = L"source 1\ttrans 1\r\nno tab here\r\nsource 2\ttrans 2\r\nnor here" ;
		importer.add_records(text) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 2u) ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 2u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_load_file )
	{
		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		CString filename = _T("C:\\test\\tab_delim_gloss.txt") ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->set_view(string2string(wstring(L"日本語\tJapanese\r\nno tab\r\n英語\tEnglish\r\nalso no tab\r\n"))) ;
		input_device_ptr input(device) ;
		importer.load_file(filename, input) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 2u) ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 2u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_blank_lines_not_counted_crlf )
	{
		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		wstring text = L"a\tb\r\n\r\nc\td\r\n" ;
		importer.add_records(text) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 2u) ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_blank_lines_not_counted_lf )
	{
		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		wstring text = L"a\tb\n\nc\td\n" ;
		importer.add_records(text) ;

		BOOST_CHECK_EQUAL(importer.m_memory->size(), 2u) ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_whitespace_only_not_counted )
	{
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		importer.add_record(L"   ") ;
		importer.add_record(L" \x3000 ") ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_bom_only_not_counted )
	{
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		importer.add_record(L"\xFEFF") ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_bom_and_no_tab_counted_once )
	{
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		importer.add_record(L"\xFEFF" L"no tab here") ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 1u) ;
		BOOST_CHECK_EQUAL(importer.m_memory->size(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE( skipped_lines_line_with_tab_not_counted )
	{
		CTabbedTextImporter importer(NULL, app_props::get_props()) ;
		importer.add_record(L"source\ttrans") ;
		BOOST_CHECK_EQUAL(importer.skipped_lines(), 0u) ;
		BOOST_CHECK_EQUAL(importer.m_memory->size(), 1u) ;
	}

	// issue #78: the byte order mark must not end up in the first term
	namespace
	{
		// Load `bytes` (a whole file) through the importer with the given byte order mark.
		memory_pointer import_bytes(const string &bytes, file::BYTE_ORDER_MARK bom)
		{
			CMockListener listener ;
			CTabbedTextImporter importer(&listener, app_props::get_props()) ;
			InputDeviceFake *device = new InputDeviceFake ;
			device->m_bom = bom ;
			device->m_view_char = boost::shared_array<char>(new char[bytes.size()+2]) ;
			memcpy(device->m_view_char.get(), bytes.data(), bytes.size()) ;
			device->m_view_char[bytes.size()] = 0 ;
			device->m_view_char[bytes.size()+1] = 0 ;
			device->m_size = static_cast<unsigned int>(bytes.size()) ;
			input_device_ptr input(device) ;
			importer.load_file(CString(_T("C:/test/bom.txt")), input) ;
			return importer.m_memory ;
		}
		// The bytes of a UTF-16 LE file holding `text`
		string utf16_bytes(const wstring &text)
		{
			return string(reinterpret_cast<const char*>(text.data()), text.size() * 2) ;
		}
		wstring first_source(memory_pointer mem)
		{
			return mem->get_record_at(0)->get_source_plain() ;
		}
		const char UTF8_BOM[] = "\xEF\xBB\xBF" ;
	}
	BOOST_AUTO_TEST_CASE( bom_utf8_first_source_has_no_bom )
	{
		memory_pointer mem = import_bytes(string(UTF8_BOM) + "Hinge\tdoor part\r\nLatch\tcatch\r\n", file::BOM_UTF8) ;
		BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
		BOOST_CHECK(L"Hinge" == first_source(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( bom_utf16_first_source_has_no_bom )
	{
		memory_pointer mem = import_bytes(utf16_bytes(L"\xFEFF" L"Hinge\tdoor part\r\nLatch\tcatch\r\n"), file::BOM_LE) ;
		BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
		BOOST_CHECK(L"Hinge" == first_source(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( bom_utf8_without_bom_first_source_unchanged )
	{
		memory_pointer mem = import_bytes("Hinge\tdoor part\r\nLatch\tcatch\r\n", file::BOM_UNKNOWN) ;
		BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
		BOOST_CHECK(L"Hinge" == first_source(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( bom_only_one_leading_mark_removed )
	{
		memory_pointer mem = import_bytes(utf16_bytes(L"\xFEFF\xFEFF" L"Hinge\tdoor part\r\n"), file::BOM_LE) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(L"\xFEFF" L"Hinge" == first_source(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( bom_in_later_text_is_kept )
	{
		memory_pointer mem = import_bytes(utf16_bytes(L"\xFEFF" L"Hin\xFEFF" L"ge\tdoor part\r\n\xFEFF" L"Latch\tcatch\r\n"), file::BOM_LE) ;
		BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
		std::set<wstring> sources ;
		for (size_t i = 0 ; i < 2 ; ++i) sources.insert(mem->get_record_at(i)->get_source_plain()) ;
		BOOST_CHECK(sources.count(L"Hin\xFEFF" L"ge") == 1u) ;
		BOOST_CHECK(sources.count(L"\xFEFF" L"Latch") == 1u) ;
	}

	// #142: a short UTF-16 file has too few NULs to reach a fixed count
	BOOST_AUTO_TEST_CASE( utf16_without_bom_short_file )
	{
		memory_pointer mem = import_bytes(utf16_bytes(L"Hinge\tdoor part\r\nLatch\tcatch\r\n"), file::BOM_UNKNOWN) ;
		BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
		std::set<wstring> sources ;
		for (size_t i = 0 ; i < 2 ; ++i) sources.insert(mem->get_record_at(i)->get_source_plain()) ;
		BOOST_CHECK(sources.count(L"Hinge") == 1u) ;
		BOOST_CHECK(sources.count(L"Latch") == 1u) ;
	}
	// Japanese text has few NULs, but its tab is still a UTF-16 tab
	BOOST_AUTO_TEST_CASE( utf16_without_bom_short_japanese_file )
	{
		memory_pointer mem = import_bytes(utf16_bytes(L"\x8776\x756A\t\x30C9\x30A2\x90E8\x54C1\r\n"), file::BOM_UNKNOWN) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(L"\x8776\x756A" == first_source(mem)) ;
		BOOST_CHECK(L"\x30C9\x30A2\x90E8\x54C1" == mem->get_record_at(0)->get_trans_plain()) ;
	}
	BOOST_AUTO_TEST_CASE( short_8_bit_file_is_not_read_as_utf16 )
	{
		memory_pointer mem = import_bytes("cafe\tcoffee\r\n", file::BOM_UNKNOWN) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(L"cafe" == first_source(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( textfile_encoding_is_utf16_only_with_many_nuls )
	{
		string utf16 = utf16_bytes(L"a\tb\r\n") ;
		BOOST_CHECK_EQUAL(1200u, get_textfile_encoding(file::BOM_UNKNOWN, &utf16[0], utf16.size())) ;
		// UTF-8, Shift-JIS and Windows-1252
		string others[] = {
			"\xE8\x9D\xB6\xE7\x95\xAA\t\xE3\x83\x89\xE3\x82\xA2\r\n",
			"\x92\xB1\x94\xD4\t\x83h\x83" "A\r\n",
			"caf\xE9\tcoffee\r\n"
		} ;
		for (string &text : others)
		{
			BOOST_CHECK(1200u != get_textfile_encoding(file::BOM_UNKNOWN, &text[0], text.size())) ;
		}
		// one NUL in a long 8-bit line doesn't make it UTF-16
		string one_nul("source text\ttranslated text\0\r\n", 30) ;
		BOOST_CHECK(1200u != get_textfile_encoding(file::BOM_UNKNOWN, &one_nul[0], one_nul.size())) ;
	}
BOOST_AUTO_TEST_SUITE_END()
#endif
