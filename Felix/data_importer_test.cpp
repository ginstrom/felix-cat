#include "StdAfx.h"
#include "data_importer.h"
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

BOOST_AUTO_TEST_SUITE_END()

#endif
