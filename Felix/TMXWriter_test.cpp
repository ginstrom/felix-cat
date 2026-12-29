/*!
@brief Unit tests for CTMXWriter class
@author Ryan Ginstrom
*/

#include "StdAfx.h"
#include ".\tmxwriter.h"
#include "ResHtmlFile.h"
#include "record_local.h"
#include "output_device_fake.h"
#include "MockListener.h"
#include "TMXReader.h"
#include "memory_local.h"
#include "input_device_fake.h"
#include "input_device_file.h"
#include "test_temp_dir.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( CTMXWriterTestCase )

	using namespace app_props ;

	// write
	BOOST_AUTO_TEST_CASE( write_footer )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
				get_props(), 
				CUserName().as_wstring() ) ;
		OutputDeviceFake *device = new OutputDeviceFake ;
		tmx_writer.m_file = std::shared_ptr<OutputDevice>(device) ;

		tmx_writer.write_footer() ;
		string actual = string2string(device->m_value);
		string expected = "  </body>\n</tmx>" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK_EQUAL(1u, device->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(string("write_wstring"), device->m_sensing_variable[0]) ;
	}
	BOOST_AUTO_TEST_CASE( write_tu)
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		OutputDeviceFake *device = new OutputDeviceFake ;
		tmx_writer.m_file = std::shared_ptr<OutputDevice>(device) ;

		tmx_writer.tmplText = L"{$srcseg} {$transseg}" ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg");
		tmx_writer.write_tu(rec) ;
		string actual = string2string(device->m_value) ;
		string expected = "spam egg" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK_EQUAL(1u, device->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(string("write_wstring"), device->m_sensing_variable[0]) ;
	}
	BOOST_AUTO_TEST_CASE( write_header)
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		OutputDeviceFake *device = new OutputDeviceFake ;
		tmx_writer.m_file = std::shared_ptr<OutputDevice>(device) ;

		tmx_writer.m_src_lang = L"Pekinese" ;
		
		tmx_writer.write_header() ;
		const wstring text = device->m_value ;

		BOOST_CHECK(text.find(L"<!DOCTYPE tmx SYSTEM \"tmx14.dtd\">") != wstring::npos) ;
		BOOST_CHECK(text.find(L"<tmx version=\"1.4\">") != wstring::npos) ;
		BOOST_CHECK(text.find(L"<header") != wstring::npos) ;
		BOOST_CHECK(text.find(L"creationtool=\"Felix\"") != wstring::npos) ;
		BOOST_CHECK(text.find(L"srclang=\"Pekinese\"") != wstring::npos) ;
		BOOST_CHECK(text.find(L"o-tmf=\"Felix\"") != wstring::npos) ;
		BOOST_CHECK_EQUAL(1u, device->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(string("write_wstring"), device->m_sensing_variable[0]) ;
	}

	// make_tu
	BOOST_AUTO_TEST_CASE( make_tu_simple )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg");
		wstring text = tmx_writer.make_tu(rec, L"{$srcseg} {$transseg}") ;
		wstring expected = L"spam egg" ;
		BOOST_CHECK_EQUAL(expected, text) ;
	}
	BOOST_AUTO_TEST_CASE( make_tu_real_trans )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg");
		CResHtmlFile resFile( _T("TMX_TU") ) ;
		wstring tmplText = (LPCWSTR)resFile.text() ;
		wstring text = tmx_writer.make_tu(rec, tmplText) ;
		wstring expected = L"<seg>egg</seg>" ;
		BOOST_CHECK(text.find(expected) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( make_tu_real_trans_bad_amps )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg & spam");
		CResHtmlFile resFile( _T("TMX_TU") ) ;
		wstring tmplText = (LPCWSTR)resFile.text() ;
		wstring text = tmx_writer.make_tu(rec, tmplText) ;
		wstring expected = L"<seg>egg &amp; spam</seg>" ;
		BOOST_CHECK(text.find(expected) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( make_tu_real_source)
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg");
		CResHtmlFile resFile( _T("TMX_TU") ) ;
		wstring tmplText = (LPCWSTR)resFile.text() ;
		wstring text = tmx_writer.make_tu(rec, tmplText) ;
		wstring expected = L"<seg>spam</seg>" ;
		BOOST_CHECK(text.find(expected) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( make_tu_real_creationid)
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg");
		rec->set_creator(L"Elephant") ;
		CResHtmlFile resFile( _T("TMX_TU") ) ;
		wstring tmplText = (LPCWSTR)resFile.text() ;
		wstring text = tmx_writer.make_tu(rec, tmplText) ;
		wstring expected = L"creationid=\"Elephant\"" ;
		BOOST_CHECK(text.find(expected) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( make_tu_real_changeid)
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg");
		rec->set_modified_by(L"Snuffles") ;
		CResHtmlFile resFile( _T("TMX_TU") ) ;
		wstring tmplText = (LPCWSTR)resFile.text() ;
		wstring text = tmx_writer.make_tu(rec, tmplText) ;
		wstring expected = L"changeid=\"Snuffles\"" ;
		BOOST_CHECK(text.find(expected) != wstring::npos) ;
	}

	BOOST_AUTO_TEST_CASE( SetSourceAndTrans )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		tmx_writer.set_src_lang( L"jp" ) ;
		BOOST_CHECK_EQUAL ( L"JP", tmx_writer.m_src_lang ) ; 
		tmx_writer.set_target_lang( L"eN-US" ) ;
		BOOST_CHECK_EQUAL( L"EN-US", tmx_writer.m_target_lang) ;
	}
	BOOST_AUTO_TEST_CASE( cleanUpForTmx )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		// issue #84: tabs are valid in XML and stay in the segment
		wstring inStr = L"f\too hi!" ;
		wstring outStr = tmx_writer.cleanUpForTMX( inStr ) ;
		wstring expected = L"f\too hi!" ;
		BOOST_CHECK_EQUAL( outStr, expected) ;
	}
	namespace
	{
		wstring clean(const wstring &in)
		{
			CMockListener dummy ;
			CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy),
				get_props(),
				CUserName().as_wstring() ) ;
			wstring text(in) ;
			return tmx_writer.cleanUpForTMX( text ) ;
		}
	}
	BOOST_AUTO_TEST_CASE( cleanUpForTmx_removes_line_breaks )
	{
		BOOST_CHECK(L"abc" == clean(L"a\nb\rc")) ;
	}
	BOOST_AUTO_TEST_CASE( cleanUpForTmx_removes_characters_xml_forbids )
	{
		const wchar_t forbidden[] = { 0x01, 0x08, 0x0B, 0x0C, 0x0E, 0x13, 0x14, 0x18, 0x1F } ;
		for (size_t i = 0 ; i < sizeof(forbidden)/sizeof(forbidden[0]) ; ++i)
		{
			wstring in = L"a" ;
			in += forbidden[i] ;
			in += L"b" ;
			BOOST_CHECK_MESSAGE(L"ab" == clean(in), "control character " << (unsigned)forbidden[i] << " was kept") ;
		}
	}
	BOOST_AUTO_TEST_CASE( cleanUpForTmx_keeps_space_and_delete )
	{
		BOOST_CHECK(L"a b\x7f" L"c" == clean(L"a b\x7f" L"c")) ;
	}
	// issue #84: tab export and import round trip
	BOOST_AUTO_TEST_CASE( tab_survives_tmx_export_and_import )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy),
			get_props(),
			CUserName().as_wstring() ) ;
		tmx_writer.m_data[L"srclang"] = cpptempl::make_data(L"EN-US") ;
		tmx_writer.m_data[L"translang"] = cpptempl::make_data(L"FR-CA") ;

		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"one\ttwo") ;
		rec->set_trans(L"un\tdeux") ;
		CResHtmlFile resFile( _T("TMX_TU") ) ;
		wstring tu = tmx_writer.make_tu(rec, (LPCWSTR)resFile.text()) ;
		BOOST_CHECK(tu.find(L"<seg>one\ttwo</seg>") != wstring::npos) ;
		BOOST_CHECK(tu.find(L"<seg>un\tdeux</seg>") != wstring::npos) ;

		wstring tmx = L"<?xml version=\"1.0\" ?><!DOCTYPE tmx SYSTEM \"tmx14.dtd\"><tmx version=\"1.4\">"
			L"<header creationtoolversion=\"1.0.0\" datatype=\"winres\" segtype=\"sentence\" adminlang=\"EN-US\" srclang=\"EN-US\" o-tmf=\"abc\" creationtool=\"XYZTool\"></header><body>" ;
		tmx += tu ;
		tmx += L"</body></tmx>" ;
		InputDeviceFake *fake = new InputDeviceFake ;
		fake->set_view(string2string(tmx)) ;
		input_device_ptr input(fake) ;
		mem_engine::memory_pointer mem(new mem_engine::memory_local(get_props())) ;
		CTMXReader reader(mem, static_cast< CProgressListener* >(&dummy)) ;
		reader.load_tmx_memory(_T("C:\\test\\tabs.tmx"), input) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(L"one\ttwo" == mem->get_record_at(0)->get_source_plain()) ;
		BOOST_CHECK(L"un\tdeux" == mem->get_record_at(0)->get_trans_plain()) ;
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( CTmxWriterTestCaseSegments )

	using namespace app_props ;

	// get_segment
	BOOST_AUTO_TEST_CASE( getSegmentSimple )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		wstring inStr = L"foo" ;
		wstring outStr =tmx_writer.get_segment( inStr ) ;
		BOOST_CHECK_EQUAL( inStr, outStr ) ;
		// try it twice...
		outStr =tmx_writer.get_segment( inStr ) ;
		BOOST_CHECK_EQUAL( outStr, inStr) ;
	}
	BOOST_AUTO_TEST_CASE( getSegmentBr )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		wstring inStr = L"foo<br />" ;
		wstring outStr =tmx_writer.get_segment( inStr ) ;
		wstring expected = L"foo<it pos=\"begin\" x=\"1\">&lt;br /&gt;</it>" ;
		BOOST_CHECK_EQUAL( outStr, expected) ;
	}
	BOOST_AUTO_TEST_CASE( getSegmentP )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		wstring inStr = L"<p>foo</p>" ;
		wstring outStr =tmx_writer.get_segment( inStr ) ;
		wstring expected = L"<bpt i=\"1\" x=\"1\">&lt;p&gt;</bpt>foo<ept i=\"1\">&lt;/p&gt;</ept>" ;
		BOOST_CHECK_EQUAL( outStr, expected) ;
	}
	BOOST_AUTO_TEST_CASE( getSegmentDivSpan )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		wstring inStr = L"<div style=\"float:left;\"><span style=\"color:blue;\">foo</span></div>" ;
		wstring outStr =tmx_writer.get_segment( inStr ) ;
		wstring expected = L"<bpt i=\"1\" x=\"1\">&lt;div style=\"float:left;\"&gt;</bpt><bpt i=\"2\" x=\"2\">&lt;span style=\"color:blue;\"&gt;</bpt>foo<ept i=\"2\">&lt;/span&gt;</ept><ept i=\"1\">&lt;/div&gt;</ept>" ;
		BOOST_CHECK_EQUAL( outStr, expected) ;
	}

	BOOST_AUTO_TEST_CASE( get_segment_bad_html )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		wstring inStr = L"This is < & > not cool..." ;
		wstring outStr =tmx_writer.get_segment( inStr ) ;
		wstring expected = L"This is &lt; &amp; &gt; not cool..." ;
		BOOST_CHECK_EQUAL( outStr, expected) ;
	}
	BOOST_AUTO_TEST_CASE( get_segment_bad_html_with_tag )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), 
			get_props(), 
			CUserName().as_wstring() ) ;
		wstring inStr = L"This is < & > not cool...<div style=\"float:left;\"><span style=\"color:blue;\">foo</span></div>" ;
		wstring outStr =tmx_writer.get_segment( inStr ) ;
		wstring expected = L"This is &lt; &amp; &gt; not cool...<bpt i=\"1\" x=\"1\">&lt;div style=\"float:left;\"&gt;</bpt><bpt i=\"2\" x=\"2\">&lt;span style=\"color:blue;\"&gt;</bpt>foo<ept i=\"2\">&lt;/span&gt;</ept><ept i=\"1\">&lt;/div&gt;</ept>" ;
		BOOST_CHECK_EQUAL( outStr, expected) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Issue #160: characters outside the BMP (U+1F600, U+20B9F) in TMX export and import
BOOST_AUTO_TEST_SUITE( test_tmx_supplementary_chars )

	using namespace app_props ;

	const wstring GRIN = L"\xD83D\xDE00" ;
	const wstring KANJI = L"\xD842\xDF9F" ;

	string units(const wstring &w)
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

	mem_engine::memory_pointer import_tmx(const CString &path)
	{
		CMockListener dummy ;
		mem_engine::memory_pointer mem(new mem_engine::memory_local(get_props())) ;
		CTMXReader reader(mem, static_cast< CProgressListener* >(&dummy)) ;
		input_device_ptr input(new InputDeviceFile) ;
		reader.load_tmx_memory(path, input) ;
		return mem ;
	}

	// Exports through the real TMX writer to a file, then imports that file
	// through the real TMX reader.
	BOOST_AUTO_TEST_CASE( tmx_export_then_import_keeps_supplementary_chars )
	{
		TestTempDir temp ;
		mem_engine::memory_pointer mem(new mem_engine::memory_local(get_props())) ;
		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"src " + GRIN + L" " + KANJI + L" end") ;
		rec->set_trans(L"trn " + KANJI + GRIN + L" end") ;
		mem->add_record(rec) ;
		const CString path = temp.path(_T("emoji.tmx")) ;
		mem->set_location(path) ;

		CMockListener dummy ;
		CTMXWriter writer(static_cast< CProgressListener* >(&dummy), get_props(), L"tester") ;
		writer.set_src_lang(L"EN-US") ;
		writer.set_target_lang(L"JA") ;
		writer.write_memory(mem, path) ;

		mem_engine::memory_pointer imported = import_tmx(path) ;
		BOOST_REQUIRE_EQUAL(1u, imported->size()) ;
		BOOST_CHECK_EQUAL(units(L"src " + GRIN + L" " + KANJI + L" end"), units(imported->get_record_at(0)->get_source_plain())) ;
		BOOST_CHECK_EQUAL(units(L"trn " + KANJI + GRIN + L" end"), units(imported->get_record_at(0)->get_trans_plain())) ;
	}

	// A UTF-8 TMX file, as other tools write it
	const char UTF8_TMX[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
		"<tmx version=\"1.4\">\n"
		"<header creationtool=\"test\" creationtoolversion=\"1\" segtype=\"sentence\""
		" o-tmf=\"test\" adminlang=\"EN-US\" srclang=\"EN-US\" datatype=\"plaintext\"></header>\n"
		"<body>\n"
		"<tu><tuv xml:lang=\"EN-US\"><seg>src \xF0\x9F\x98\x80 \xF0\xA0\xAE\x9F end</seg></tuv>"
		"<tuv xml:lang=\"JA\"><seg>trn \xF0\xA0\xAE\x9F\xF0\x9F\x98\x80 end</seg></tuv></tu>\n"
		"</body>\n"
		"</tmx>\n" ;

	void check_utf8_import(const CString &path)
	{
		mem_engine::memory_pointer imported = import_tmx(path) ;
		BOOST_REQUIRE_EQUAL(1u, imported->size()) ;
		BOOST_CHECK_EQUAL(units(L"src " + GRIN + L" " + KANJI + L" end"), units(imported->get_record_at(0)->get_source_plain())) ;
		BOOST_CHECK_EQUAL(units(L"trn " + KANJI + GRIN + L" end"), units(imported->get_record_at(0)->get_trans_plain())) ;
	}
	BOOST_AUTO_TEST_CASE( utf8_tmx_import_keeps_supplementary_chars )
	{
		TestTempDir temp ;
		check_utf8_import(temp.write_file(_T("utf8.tmx"), UTF8_TMX, sizeof(UTF8_TMX) - 1)) ;
	}
	BOOST_AUTO_TEST_CASE( utf8_tmx_with_bom_import_keeps_supplementary_chars )
	{
		TestTempDir temp ;
		const string bytes = string("\xEF\xBB\xBF") + UTF8_TMX ;
		check_utf8_import(temp.write_file(_T("utf8bom.tmx"), bytes.data(), bytes.size())) ;
	}

	// Felix reads a TMX file with no byte order mark as UTF-8, whatever encoding it
	// declares. One in another encoding is refused: loading it would lose characters,
	// and saving it would then lose them in the file too.
	void import_tmx_with_source(const string &source)
	{
		const string bytes = string("<?xml version=\"1.0\" encoding=\"windows-1252\"?>\n"
			"<tmx version=\"1.4\">\n"
			"<header creationtool=\"test\" creationtoolversion=\"1\" segtype=\"sentence\""
			" o-tmf=\"test\" adminlang=\"EN-US\" srclang=\"EN-US\" datatype=\"plaintext\"></header>\n"
			"<body>\n<tu><tuv xml:lang=\"EN-US\"><seg>") + source + "</seg></tuv>"
			"<tuv xml:lang=\"JA\"><seg>trans</seg></tuv></tu>\n</body>\n</tmx>\n" ;
		TestTempDir temp ;
		const CString path = temp.write_file(_T("text.tmx"), bytes.data(), bytes.size()) ;
		CMockListener dummy ;
		mem_engine::memory_pointer mem(new mem_engine::memory_local(get_props())) ;
		CTMXReader reader(mem, static_cast< CProgressListener* >(&dummy)) ;
		input_device_ptr input(new InputDeviceFile) ;
		reader.load_tmx_memory(path, input) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE( windows_1252_tmx_is_refused )
	{
		BOOST_CHECK_THROW(import_tmx_with_source("caf\xE9 au lait"), std::range_error) ;
	}
	BOOST_AUTO_TEST_CASE( shift_jis_tmx_is_refused )
	{
		BOOST_CHECK_THROW(import_tmx_with_source("\x93\xFA\x96\x7B\x8C\xEA"), std::range_error) ;
	}
	// Felix 3.1.0 and earlier could export half of a character. One lost character
	// mustn't make the whole file unreadable.
	BOOST_AUTO_TEST_CASE( tmx_with_an_unpaired_surrogate_half_is_not_refused )
	{
		import_tmx_with_source("src \xED\xA0\xBD end") ;
		import_tmx_with_source("src \xED\xB8\x80 end") ;
	}
	BOOST_AUTO_TEST_CASE( tmx_with_an_unpaired_surrogate_half_and_a_bad_byte_is_refused )
	{
		BOOST_CHECK_THROW(import_tmx_with_source("src \xED\xA0\xBD \xFF end"), std::range_error) ;
	}
	// surrogate halves are recovered, so they don't count as another encoding
	BOOST_AUTO_TEST_CASE( tmx_with_surrogate_halves_is_not_refused )
	{
		import_tmx_with_source("src \xED\xA0\xBD\xED\xB8\x80") ;
	}


BOOST_AUTO_TEST_SUITE_END()


// #226: names in TMX attributes
BOOST_AUTO_TEST_SUITE( test_tmx_names_with_markup )

	using namespace app_props ;

	BOOST_AUTO_TEST_CASE( export_escapes_names )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), get_props(), L"me") ;
		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg") ;
		rec->set_creator(L"Smith & Co <x> \"Q\"") ;
		rec->set_modified_by(L"O'Brien &amp;") ;

		const wstring text = tmx_writer.make_tu(rec, L"{$creationid}|{$changeid}") ;

		BOOST_CHECK_EQUAL("Smith &amp; Co &lt;x&gt; &quot;Q&quot;|O&apos;Brien &amp;amp;", string2string(text)) ;
	}

	namespace
	{
		mem_engine::record_pointer reflect_names(const wstring &creationid, const wstring &changeid)
		{
			std::map< wstring, wstring > attributes ;
			attributes[L"creationid"] = creationid ;
			attributes[L"changeid"] = changeid ;
			tmx_reader::CTU tu ;
			tu.set_attributes(attributes) ;
			mem_engine::record_pointer record(new mem_engine::record_local()) ;
			tu.reflect_attributes(record) ;
			return record ;
		}
	}
	BOOST_AUTO_TEST_CASE( import_decodes_names )
	{
		mem_engine::record_pointer record = reflect_names(L"Smith &amp; Co &lt;x&gt; &quot;Q&quot;", L"O&apos;Brien &amp;amp; &#233;&#x1F600;") ;
		BOOST_CHECK_EQUAL("Smith & Co <x> \"Q\"", string2string(record->get_creator())) ;
		BOOST_CHECK(record->get_modified_by() == L"O'Brien &amp; \x00E9\xD83D\xDE00") ;
	}
	// TMX files from earlier versions of Felix have names that aren't escaped
	BOOST_AUTO_TEST_CASE( import_keeps_unescaped_names )
	{
		mem_engine::record_pointer record = reflect_names(L"AT&T & Sons;", L"R&D &copy; &#; &amp") ;
		BOOST_CHECK_EQUAL("AT&T & Sons;", string2string(record->get_creator())) ;
		BOOST_CHECK_EQUAL("R&D &copy; &#; &amp", string2string(record->get_modified_by())) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #141: a NUL in a record is removed, not treated as the end of the text
BOOST_AUTO_TEST_SUITE( test_tmx_embedded_nul )

	using namespace app_props ;

	BOOST_AUTO_TEST_CASE( text_after_a_nul_is_kept )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), get_props(), L"me") ;
		const wstring text(L"abc\0def &amp; g\0", 16) ;
		BOOST_CHECK_EQUAL("abcdef &amp; g", string2string(tmx_writer.get_segment(text))) ;
	}
	BOOST_AUTO_TEST_CASE( text_after_a_nul_between_tags_is_kept )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), get_props(), L"me") ;
		const wstring text(L"<b>a\0b</b>c\0d", 13) ;
		BOOST_CHECK_EQUAL("<bpt i=\"1\" x=\"1\">&lt;b&gt;</bpt>ab<ept i=\"1\">&lt;/b&gt;</ept>cd",
			string2string(tmx_writer.get_segment(text))) ;
	}
	BOOST_AUTO_TEST_CASE( record_with_a_nul )
	{
		CMockListener dummy ;
		CTMXWriter tmx_writer(static_cast< CProgressListener* >(&dummy), get_props(), L"me") ;
		mem_engine::record_pointer rec(new mem_engine::record_local()) ;
		rec->set_source(wstring(L"sp\0am", 5)) ;
		rec->set_trans(wstring(L"e\0gg", 4)) ;
		BOOST_CHECK_EQUAL("spam|egg", string2string(tmx_writer.make_tu(rec, L"{$srcseg}|{$transseg}"))) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif
