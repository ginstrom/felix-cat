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

#endif
