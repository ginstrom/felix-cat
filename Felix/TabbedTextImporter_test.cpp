#include "stdafx.h"
#include "TabbedTextImporter.h"
#include "MockListener.h"
#include "input_device_fake.h"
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

BOOST_AUTO_TEST_SUITE_END()
#endif
