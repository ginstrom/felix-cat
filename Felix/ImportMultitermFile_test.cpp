#include "StdAfx.h"
#include "ImportMultitermFile.h"
#include "MockListener.h"
#include "memory_local.h"
#include "felix_factory.h"
#include "GlossaryWindowFrame.h"
#include "record_local.h"
#include "test_temp_dir.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include "input_device_fake.h"

BOOST_AUTO_TEST_SUITE( TestCImportMultitermFile )

	using namespace mem_engine ;

	BOOST_AUTO_TEST_CASE( instantiate )
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		BOOST_CHECK(true) ;
	}

	BOOST_AUTO_TEST_CASE( get_multiterm55_line)
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		string text = "<English>Foo\r\n" ;
		c_reader reader ;
		reader.set_buffer(text.c_str()) ;
		const strcols cols = importer.get_multiterm55_line(reader) ;
		BOOST_CHECK_EQUAL("English", string(cols.get<0>().c_str())) ;
		BOOST_CHECK_EQUAL("Foo", string(cols.get<1>().c_str())) ;
	}
	BOOST_AUTO_TEST_CASE( import_multiterm_55_text)
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		string text = "<English>Foo\r\n" ;
		text += "<Japanese>Japanese\r\n" ;
		text += "<Notes>Context\r\n" ;
		text += "**" ;
		text += "<English>Bar\r\n" ;
		text += "<Japanese>Chinese\r\n" ;
		text += "<Notes>Context\r\n" ;
		text += "**" ;
		c_reader reader ;
		reader.set_buffer(text.c_str()) ;
		string source_lang = "English" ;
		string trans_lang = "Japanese" ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;

		importer.import_multiterm_55_text(reader, source_lang, trans_lang, mem) ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		//BOOST_CHECK_EQUAL(L"English", mem->get_memory_info()->get_source_language()) ;
	}
	namespace
	{
		// Records of a memory keyed by plain source text -> plain context
		std::map<wstring, wstring> contexts_by_source(mem_engine::memory_pointer mem)
		{
			std::map<wstring, wstring> out ;
			for (const auto &kv : mem->get_records())
			{
				record_pointer rec = kv.second ;
				out[rec->get_source_plain()] = rec->get_context_plain() ;
			}
			return out ;
		}
		wstring context_of(mem_engine::memory_pointer mem, const wstring &source)
		{
			std::map<wstring, wstring> m = contexts_by_source(mem) ;
			BOOST_REQUIRE(m.find(source) != m.end()) ;
			return m[source] ;
		}
		size_t import55(const string &text, mem_engine::memory_pointer mem)
		{
			CMockListener listener ;
			CImportMultitermFile importer(&listener, app_props::get_props()) ;
			c_reader reader ;
			reader.set_buffer(text.c_str()) ;
			importer.import_multiterm_55_text(reader, "English", "Japanese", mem) ;
			return mem->size() ;
		}
		const char *rec55(const char *src, const char *trn, const char *notes)
		{
			static string s ;
			s = string("<English>") + src + "\r\n<Japanese>" + trn + "\r\n<Notes>" + notes + "\r\n***\r\n" ;
			return s.c_str() ;
		}
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_notes_stay_on_their_record )
	{
		string text ;
		text += rec55("Hinge", "a", "ctx A") ;
		text += rec55("Latch", "b", "ctx B") ;
		text += rec55("Shutter", "c", "ctx C") ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(3u, import55(text, mem)) ;
		BOOST_CHECK(L"ctx A" == context_of(mem, L"Hinge")) ;
		BOOST_CHECK(L"ctx B" == context_of(mem, L"Latch")) ;
		BOOST_CHECK(L"ctx C" == context_of(mem, L"Shutter")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_last_record_notes_kept_with_trailing_separator )
	{
		string text = rec55("Hinge", "a", "ctx A") ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(1u, import55(text, mem)) ;
		BOOST_CHECK(L"ctx A" == context_of(mem, L"Hinge")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_last_record_notes_kept_without_trailing_separator )
	{
		string text = rec55("Hinge", "a", "ctx A") ;
		text += "<English>Latch\r\n<Japanese>b\r\n<Notes>ctx B\r\n" ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(2u, import55(text, mem)) ;
		BOOST_CHECK(L"ctx A" == context_of(mem, L"Hinge")) ;
		BOOST_CHECK(L"ctx B" == context_of(mem, L"Latch")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_notes_without_separators )
	{
		string text = "<English>Hinge\r\n<Japanese>a\r\n<Notes>ctx A\r\n" ;
		text += "<English>Latch\r\n<Japanese>b\r\n<Notes>ctx B\r\n" ;
		text += "<English>Shutter\r\n<Japanese>c\r\n<Notes>ctx C\r\n" ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(3u, import55(text, mem)) ;
		BOOST_CHECK(L"ctx A" == context_of(mem, L"Hinge")) ;
		BOOST_CHECK(L"ctx B" == context_of(mem, L"Latch")) ;
		BOOST_CHECK(L"ctx C" == context_of(mem, L"Shutter")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_record_without_notes_then_record_with_notes )
	{
		string text = "<English>Hinge\r\n<Japanese>a\r\n***\r\n" ;
		text += rec55("Latch", "b", "ctx B") ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(2u, import55(text, mem)) ;
		BOOST_CHECK(L"" == context_of(mem, L"Hinge")) ;
		BOOST_CHECK(L"ctx B" == context_of(mem, L"Latch")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_record_without_notes_or_separator_then_record_with_notes )
	{
		string text = "<English>Hinge\r\n<Japanese>a\r\n" ;
		text += "<English>Latch\r\n<Japanese>b\r\n<Notes>ctx B\r\n" ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(2u, import55(text, mem)) ;
		BOOST_CHECK(L"" == context_of(mem, L"Hinge")) ;
		BOOST_CHECK(L"ctx B" == context_of(mem, L"Latch")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_dash_notes_is_empty_context )
	{
		string text = rec55("Hinge", "a", "-") ;
		text += rec55("Latch", "b", "ctx B") ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(2u, import55(text, mem)) ;
		BOOST_CHECK(L"" == context_of(mem, L"Hinge")) ;
		BOOST_CHECK(L"ctx B" == context_of(mem, L"Latch")) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_export_import_round_trip )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		TestTempDir temp ;
		CString filename = temp.path(_T("mt55.roundtrip.txt")) ;

		mem_engine::memory_pointer src_mem = FelixFactory().make_memory() ;
		const wchar_t *entries[][3] = {
			{ L"Hinge", L"hinge-j", L"door part" },
			{ L"Latch", L"latch-j", L"door part" },
			{ L"Shutter", L"shutter-j", L"window part" },
			{ L"Plain", L"plain-j", L"" },
		} ;
		for (size_t i = 0 ; i < 4 ; ++i)
		{
			record_pointer rec(new record_local) ;
			rec->set_source(entries[i][0]) ;
			rec->set_trans(entries[i][1]) ;
			rec->set_context(entries[i][2]) ;
			src_mem->add_record(rec) ;
		}
		gloss_dlg.export_multiterm_55_sub("English", "Japanese", filename, src_mem) ;

		file::view fview ;
		string text = (LPSTR)fview.create_view(filename) ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_EQUAL(4u, import55(text, mem)) ;
		for (size_t i = 0 ; i < 4 ; ++i)
		{
			BOOST_CHECK(wstring(entries[i][2]) == context_of(mem, entries[i][0])) ;
		}
		for (const auto &kv : mem->get_records())
		{
			record_pointer rec = kv.second ;
			if (rec->get_source_plain() == L"Shutter")
			{
				BOOST_CHECK(L"shutter-j" == rec->get_trans_plain()) ;
			}
		}
	}
	BOOST_AUTO_TEST_CASE( import_multiterm_6_text)
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		wstring text = L"Japanese\tEnglish\tNotes\r\n" ;
		text += L"適用\tApply\tsyngo Basic\r\n" ;
		text += L"スキャン数\tNumber of Scans\tsyngo Basic\r\n" ;

		importer.import_multiterm_6_text(text.c_str()) ;
		BOOST_CHECK_EQUAL(2u, importer.m_memory->size()) ;
		BOOST_CHECK_EQUAL(L"English", importer.m_memory->get_memory_info()->get_source_language()) ;
	}
	BOOST_AUTO_TEST_CASE( get_multiterm6_line)
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		wstring text = L"spam\teggs\tcontext\r\n" ;
		textstream_reader<wchar_t> reader ;
		reader.set_buffer(text.c_str()) ;
		const wstrcols cols = importer.get_multiterm6_line(reader) ;
		BOOST_CHECK_EQUAL("spam", string(string2string(cols.get<0>()).c_str())) ;
		BOOST_CHECK_EQUAL("eggs", string(string2string(cols.get<1>()).c_str())) ;
		BOOST_CHECK_EQUAL("context", string(string2string(cols.get<2>()).c_str())) ;
	}
	// issue #72: a zero-byte Multiterm file is reported as empty or corrupt
	namespace
	{
		bool is_corrupt_file_message(const except::CException &e)
		{
			return e.what() == CString(resource_string(IDS_CORRUPT_FILE)) ;
		}
		void import_zero_byte_file(file::BYTE_ORDER_MARK bom)
		{
			CMockListener listener ;
			CImportMultitermFile importer(&listener, app_props::get_props()) ;
			InputDeviceFake *fake = new InputDeviceFake ; // size 0
			fake->m_bom = bom ;
			input_device_ptr input(fake) ;
			importer.import(CString(_T("C:/test/empty.txt")), input) ;
		}
	}
	BOOST_AUTO_TEST_CASE( multiterm_zero_byte_file_is_corrupt )
	{
		BOOST_CHECK_EXCEPTION(import_zero_byte_file(file::BOM_UNKNOWN), except::CException, is_corrupt_file_message) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_zero_byte_file_with_utf16_marker_type_is_corrupt )
	{
		BOOST_CHECK_EXCEPTION(import_zero_byte_file(file::BOM_LE), except::CException, is_corrupt_file_message) ;
	}

	// #160: Multiterm 5.5 text is read as UTF-8. Text in another encoding is refused,
	// not imported with its characters lost.
	BOOST_AUTO_TEST_CASE( multiterm_55_text_in_shift_jis_is_refused )
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		BOOST_CHECK_THROW(importer.massage_line(string("\x93\xFA\x96\x7B")), std::range_error) ;
		BOOST_CHECK(importer.massage_line(string("caf\xC3\xA9")) == L"caf\xE9") ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_language_name_in_shift_jis_is_refused )
	{
		CMockListener listener ;
		CImportMultitermFile importer(&listener, app_props::get_props()) ;
		c_reader reader ;
		const string text = "<English>Hinge\r\n<\x93\xFA\x96\x7B\x8C\xEA>a\r\n***\r\n" ;
		reader.set_buffer(text.c_str()) ;
		BOOST_CHECK_THROW(importer.get_multiterm55_languages(reader), std::range_error) ;
	}

	// issue #112: the language list never offers the "***" record separator
	namespace
	{
		std::set<tstring> languages_of(const string &text)
		{
			CMockListener listener ;
			CImportMultitermFile importer(&listener, app_props::get_props()) ;
			c_reader reader ;
			reader.set_buffer(text.c_str()) ;
			return importer.get_multiterm55_languages(reader) ;
		}
		std::set<tstring> english_japanese()
		{
			std::set<tstring> expected ;
			expected.insert(_T("English")) ;
			expected.insert(_T("Japanese")) ;
			return expected ;
		}
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_languages_with_final_separator )
	{
		string text = string(rec55("Hinge", "a", "ctx A")) ;
		text += rec55("Latch", "b", "ctx B") ;
		BOOST_CHECK(english_japanese() == languages_of(text)) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_languages_without_final_separator )
	{
		string text = string(rec55("Hinge", "a", "ctx A")) ;
		text += "<English>Latch\r\n<Japanese>b\r\n<Notes>ctx B\r\n" ;
		BOOST_CHECK(english_japanese() == languages_of(text)) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_languages_separator_on_the_last_line_only )
	{
		string text = "<English>Hinge\r\n<Japanese>a\r\n<Notes>-\r\n<English>Latch\r\n<Japanese>b\r\n***" ;
		BOOST_CHECK(english_japanese() == languages_of(text)) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_languages_lists_a_third_language )
	{
		string text = string(rec55("Hinge", "a", "ctx A")) ;
		text += "<French>Charniere\r\n***\r\n" ;
		std::set<tstring> expected = english_japanese() ;
		expected.insert(_T("French")) ;
		BOOST_CHECK(expected == languages_of(text)) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_languages_of_empty_text )
	{
		BOOST_CHECK(languages_of("").empty()) ;
	}
BOOST_AUTO_TEST_SUITE_END()


#endif // #ifdef UNIT_TEST
