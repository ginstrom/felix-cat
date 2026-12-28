#include "StdAfx.h"
#include "data_exporter.h"
#include "record_local.h"
#include "memory_local.h"
#include "ProgressListener.h"
#include "output_device_fake.h"
#include "MockListener.h"
#include "felix_factory.h"
#include "test_temp_dir.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

	using namespace mem_engine ;
	using namespace app_props ;
	//////////////////////////////////////////////////////////////////////////
	// TradosDataExporter
	//////////////////////////////////////////////////////////////////////////


struct CTradosDataExporterFixture
{
	std::set< wstring > fonts ;
	CMockListener listener ;

	TradosDataExporter exporter ;
	OutputDeviceFake *device ;

	CTradosDataExporterFixture():
		exporter(fonts, &listener, get_props()),
		device (new OutputDeviceFake)
	{
		exporter.m_file = output_device_ptr (device) ;
	}
};

BOOST_AUTO_TEST_SUITE( test_TestTradosDataExporter )

	BOOST_FIXTURE_TEST_CASE( internal_date_to_trados_date, CTradosDataExporterFixture )
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 1 ;
		thedate.wDay = 17 ;
		thedate.wHour = 12; 
		thedate.wMinute = 0 ;
		thedate.wSecond = 0 ;
		thedate.wMilliseconds = 0 ;

		string actual = exporter.internal_date_to_trados_date(thedate) ;
		string expected = "17012000, 12:00:00" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_FIXTURE_TEST_CASE( open_destination, CTradosDataExporterFixture )
	{
		exporter.open_destination(_T("foo.txt")) ;
		BOOST_CHECK_EQUAL(2u, device->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(string("open"), device->m_sensing_variable[0]) ;
		BOOST_CHECK_EQUAL(string("foo.txt"), device->m_sensing_variable[1]) ;
	}
	BOOST_FIXTURE_TEST_CASE( write_preamble, CTradosDataExporterFixture )
	{
		exporter.write_preamble() ;
		BOOST_CHECK_EQUAL(3, (int)device->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(string("write_string"), device->m_sensing_variable[0]) ;
		BOOST_CHECK_EQUAL(string("write_string"), device->m_sensing_variable[1]) ;
		BOOST_CHECK_EQUAL(string("write_string"), device->m_sensing_variable[2]) ;
	}
	// issue #77: UTF-8 bytes of a wrongly decoded name, such as \'e2\'80\'9a
	BOOST_FIXTURE_TEST_CASE( preamble_has_no_garbled_font_names, CTradosDataExporterFixture )
	{
		const string table = exporter.m_fonts.get_table() ;
		BOOST_CHECK_MESSAGE(table.find("\\'e2\\'80") == string::npos, table) ;
	}
	// issue #77: the status bar names the exported file, not the open memory
	BOOST_AUTO_TEST_CASE( progress_names_exported_file )
	{
		struct NameListener : public CMockListener
		{
			CString m_file_name ;
			void OnProgressInit( const CString &file_name, size_t, size_t ) { m_file_name = file_name ; }
		} listener ;
		std::set< wstring > fonts ;
		TradosDataExporter exporter(fonts, &listener, get_props()) ;
		exporter.m_file = output_device_ptr(new OutputDeviceFake) ;
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_location(_T("C:\\memories\\m21.ftm")) ;

		exporter.open_destination(_T("C:\\exports\\m21-enfr.txt")) ;
		exporter.export_trados(mem) ;

		BOOST_CHECK(listener.m_file_name == _T("C:\\exports\\m21-enfr.txt")) ;
	}
	BOOST_FIXTURE_TEST_CASE( create_unicode_escape, CTradosDataExporterFixture )
	{

		string escape = exporter.create_unicode_escape(L't', 't') ;
		string actual = escape ;
		string expected = "\\uc1\\u116 t" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	// #204: export is unchanged until 3.2.0, because 3.1.2 can't read signed codes
	BOOST_FIXTURE_TEST_CASE( create_unicode_escape_above_32767_is_unsigned, CTradosDataExporterFixture )
	{
		BOOST_CHECK_EQUAL("\\uc1\\u55357 ?", exporter.create_unicode_escape(wchar_t(0xD83D), '?')) ;
	}
BOOST_AUTO_TEST_SUITE_END()
	//////////////////////////////////////////////////////////////////////////
	// multiterm_data_exporter_55
	//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( test_multiterm_data_exporter_55 )

	BOOST_AUTO_TEST_CASE( export_gloss)
	{
		CMockListener dummy ;
		multiterm_data_exporter_55 exporter(&dummy) ;

		exporter.set_source("Japanese") ;
		exporter.set_target("English") ;

		OutputDeviceFake *device = new OutputDeviceFake ;
		exporter.m_file = std::shared_ptr<OutputDevice>(device) ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec1(new record_local) ;
		record_pointer rec2(new record_local) ;
		rec1->set_source(L"りんご") ;
		rec1->set_trans(L"apple") ;

		rec2->set_source(L"日本語") ;
		rec2->set_trans(L"Japanese") ;

		mem->add_record(rec1) ;
		mem->add_record(rec2) ;

		exporter.export_gloss(mem) ;

		string fmt = "<%1%>%3%\r\n" ;
			  fmt += "<%2%>%4%\r\n" ;
			  fmt += "<Notes>-\r\n" ;
			  fmt += "***\r\n" ;
			  fmt += "<%1%>%5%\r\n" ;
			  fmt += "<%2%>%6%\r\n" ;
			  fmt += "<Notes>-\r\n" ;
			  fmt += "***\r\n" ;
		string expected = (format(fmt)
					% "Japanese" % "English"
					% string2string(rec1->get_source_plain())
					% string2string(rec1->get_trans_plain())
					% string2string(rec2->get_source_plain())
					% string2string(rec2->get_trans_plain())
					).str() ;

		BOOST_CHECK_EQUAL(expected, string(string2string(device->m_value))) ;
	}
	// issue #98: the status bar names the exported file, not the open glossary
	BOOST_AUTO_TEST_CASE( progress_names_exported_file )
	{
		TestTempDir temp ;
		const CString out = temp.path(_T("g15-export.txt")) ;
		CMockListener listener ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_location(_T("C:\\glossaries\\g15.fgloss")) ;
		multiterm_data_exporter_55 exporter(&listener) ;

		exporter.open_destination(out) ;
		exporter.export_gloss(mem) ;

		BOOST_CHECK_EQUAL(string2string(wstring(out)), string2string(wstring(listener.m_file_name))) ;
	}
BOOST_AUTO_TEST_SUITE_END()
	//////////////////////////////////////////////////////////////////////////
	// test_multiterm_data_exporter_6
	//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( test_multiterm_data_exporter_6 )

	BOOST_AUTO_TEST_CASE( export_gloss)
	{
		CMockListener dummy ;
		multiterm_data_exporter_6 exporter(&dummy) ;

		exporter.set_source(L"Japanese") ;
		exporter.set_target(L"English") ;

		OutputDeviceFake *device = new OutputDeviceFake ;
		exporter.m_file = std::shared_ptr<OutputDevice>(device) ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec1(new record_local) ;
		record_pointer rec2(new record_local) ;
		rec1->set_source(L"りんご") ;
		rec1->set_trans(L"apple") ;

		rec2->set_source(L"日本語") ;
		rec2->set_trans(L"Japanese") ;

		mem->add_record(rec1) ;
		mem->add_record(rec2) ;

		exporter.export_gloss(mem) ;

		wstring expected = L"Japanese\tEnglish\tNotes\n" ;
		expected += L"りんご\tapple\t-\n" ;
		expected += L"日本語\tJapanese\t-\n" ;

		BOOST_TEST_MESSAGE("Checking in export_gloss\n") ;

		BOOST_CHECK_EQUAL(expected, device->m_value) ;
	}
	// issue #98: the status bar names the exported file, not the open glossary
	BOOST_AUTO_TEST_CASE( progress_names_exported_file )
	{
		TestTempDir temp ;
		const CString out = temp.path(_T("g15-export.txt")) ;
		CMockListener listener ;
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_location(_T("C:\\glossaries\\g15.fgloss")) ;
		multiterm_data_exporter_6 exporter(&listener) ;

		exporter.open_destination(out) ;
		exporter.export_gloss(mem) ;

		BOOST_CHECK_EQUAL(string2string(wstring(out)), string2string(wstring(listener.m_file_name))) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
