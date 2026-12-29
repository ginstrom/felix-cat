#include "stdafx.h"
#include "Path.h"

#ifdef UNIT_TEST

#include "unit_testing.h"
#include "MockListener.h"
#include <boost/test/unit_test.hpp>
#include "input_device_fake.h"
#include "mem_tests.h"
#include "test_paths.h"
#include "test_data_files.h"
#include <fstream>
#include <msxml6.h>
#include "test_temp_dir.h"


BOOST_AUTO_TEST_SUITE( TestMemoryMapRecords )

	using namespace app_props ;

	BOOST_AUTO_TEST_CASE( create_key_both )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = FALSE ;
		key_type expected(L"foo", L"bar") ;
		record_pointer rec = make_record(expected.first, expected.second) ;
		key_type actual = mem.get_key(rec) ;
		BOOST_CHECK_EQUAL(expected.first, actual.first) ;
		BOOST_CHECK_EQUAL(expected.second, actual.second) ;
	}
	BOOST_AUTO_TEST_CASE( create_key_single )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		key_type expected(L"foo", L"") ;
		record_pointer rec = make_record("foo", "bar") ;
		key_type actual = mem.get_key(rec) ;
		BOOST_CHECK_EQUAL(expected.first, actual.first) ;
		BOOST_CHECK_EQUAL(expected.second, actual.second) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = FALSE ;
	}
	BOOST_AUTO_TEST_CASE( record_exists_false )
	{
		memory_local mem(get_props()) ;
		record_pointer rec = make_record("foo", "bar") ;
		BOOST_CHECK(! mem.record_exists(rec)) ;
	}
	BOOST_AUTO_TEST_CASE( record_exists_true )
	{
		memory_local mem(get_props()) ;
		record_pointer rec = make_record("foo", "bar") ;
		mem.add_record(rec) ;
		BOOST_CHECK(mem.record_exists(rec)) ;
	}
	BOOST_AUTO_TEST_CASE( record_exists_unique_false )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		record_pointer rec = make_record("foo", "bar") ;
		BOOST_CHECK(! mem.record_exists(rec)) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = FALSE ;
	}
	BOOST_AUTO_TEST_CASE( record_exists_unique_true )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		record_pointer rec = make_record("foo", "bar") ;
		mem.add_record(rec) ;
		BOOST_CHECK(mem.record_exists(rec)) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = FALSE ;
	}
	BOOST_AUTO_TEST_CASE( should_add_true )
	{
		get_props()->m_mem_props.m_data.m_one_trans_per_source = FALSE ;
		memory_local mem(get_props()) ;
		record_pointer rec1 = make_record("aaa", "aaa") ;
		record_pointer rec2 = make_record("bbb", "bbb") ;
		mem.add_record(rec1) ;
		key_type key = mem.get_key(rec2) ;
		BOOST_CHECK(mem.should_add(key, rec2)) ;
	}
	BOOST_AUTO_TEST_CASE( should_add_false )
	{
		memory_local mem(get_props()) ;
		record_pointer rec1 = make_record("aaa", "aaa") ;
		record_pointer rec2 = make_record("aaa", "aaa") ;
		rec2->set_modified(rec1->get_modified()) ;
		mem.add_record(rec1) ;
		key_type key = mem.get_key(rec2) ;
		BOOST_CHECK(! mem.should_add(key, rec2)) ;
	}
	BOOST_AUTO_TEST_CASE( should_add_unique_false )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		record_pointer rec1 = make_record("aaa", "aaa") ;
		record_pointer rec2 = make_record("aaa", "bbb") ;
		rec2->set_modified(rec1->get_modified()) ;
		mem.add_record(rec1) ;
		key_type key = mem.get_key(rec2) ;
		BOOST_CHECK(! mem.should_add(key, rec2)) ;
	}
	BOOST_AUTO_TEST_CASE( should_add_unique_true )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		record_pointer rec1 = make_record("aaa", "aaa") ;
		record_pointer rec2 = make_record("aaa", "aaa") ;
		rec2->set_modified(rec1->get_modified()) ;
		mem.add_record(rec1) ;
		key_type key = mem.get_key(rec2) ;
		BOOST_CHECK(! mem.should_add(key, rec2)) ;
	}
	BOOST_AUTO_TEST_CASE( add_unique_size_1 )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		record_pointer rec1 = make_record("aaa", "aaa") ;
		record_pointer rec2 = make_record("aaa", "bbb") ;
		mem.add_record(rec1) ;
		mem.add_record(rec2) ;
		BOOST_CHECK_EQUAL(1u, mem.size()) ;
	}
	BOOST_AUTO_TEST_CASE( add_unique_newer_added )
	{
		memory_local mem(get_props()) ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		record_pointer rec1 = make_record("aaa", "aaa") ;
		rec1->set_modified(L"2011/09/07") ;
		record_pointer rec2 = make_record("aaa", "bbb") ;
		rec2->set_modified(L"2011/09/08") ;
		mem.add_record(rec1) ;
		mem.add_record(rec2) ;
		record_pointer added = mem.get_record_at(0) ;
		misc_wrappers::date modified = added->get_modified() ;
		wstring modstring = modified.get_date_string() ;
		wstring expected = L"2011/09/08" ;
		BOOST_CHECK_EQUAL(modstring, expected) ;
		BOOST_CHECK_EQUAL(added->get_trans_rich(), L"bbb") ;
		get_props()->m_mem_props.m_data.m_one_trans_per_source = FALSE ;
	}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestMemory )

	using namespace app_props ;

	// should_check_for_demo
	BOOST_AUTO_TEST_CASE( should_check_for_demo_false_empty )
	{
		memory_local mem(get_props()) ;
		BOOST_CHECK(! mem.should_check_for_demo()) ;
	}
	BOOST_AUTO_TEST_CASE( should_check_for_demo_false )
	{
		BOOST_STATIC_ASSERT(MAX_MEMORY_SIZE_FOR_DEMO == 10) ;
		memory_local mem(get_props()) ;
		const wstring dummy(L"a") ;
		for (size_t i=0 ; i<MAX_MEMORY_SIZE_FOR_DEMO+1 ; ++i)
		{
			add_record(mem, dummy, boost::lexical_cast<wstring>(i)) ;
		}
		BOOST_CHECK_EQUAL((int)mem.size(), (int)MAX_MEMORY_SIZE_FOR_DEMO+1) ;
		BOOST_CHECK(! mem.should_check_for_demo()) ;
	}
	BOOST_AUTO_TEST_CASE( should_check_for_demo_true )
	{
		memory_local mem(get_props()) ;
		const wstring dummy(L"a") ;
		for (size_t i=0 ; i< 100 ; ++i)
		{
			add_record(mem, dummy, boost::lexical_cast<wstring>(i)) ;
		}
		BOOST_CHECK_EQUAL((int)mem.size(), 100) ;
		BOOST_CHECK(mem.should_check_for_demo()) ;
	}

	// get_id
	BOOST_AUTO_TEST_CASE( MemoryId )
	{
		memory_local mem(get_props()) ;

		BOOST_CHECK(mem.get_id() > 0) ;
	}
	BOOST_AUTO_TEST_CASE( MemoryIdDoesntChange )
	{
		memory_local mem(get_props()) ;

		const size_t memid = mem.get_id() ;
		BOOST_CHECK_EQUAL(mem.get_id(), memid ) ;
	}
	BOOST_AUTO_TEST_CASE( TwoMemoryIds )
	{
		memory_local mem1(get_props()) ;
		memory_local mem2(get_props()) ;

		BOOST_CHECK(mem2.get_id() > mem1.get_id()) ;
	}
	// is_new
	BOOST_AUTO_TEST_CASE( is_new )
	{
		memory_local mem(get_props()) ;

		BOOST_CHECK(mem.is_new()) ;
	}
	BOOST_AUTO_TEST_CASE( is_local)
	{
		memory_local mem(get_props()) ;
		BOOST_CHECK( mem.is_local()) ;
	}


	// add_record
	BOOST_AUTO_TEST_CASE( AddRecord )
	{
		memory_local mem(get_props()) ;
		BOOST_CHECK_EQUAL( 0u, mem.size() ) ;
		BOOST_CHECK_EQUAL( true, mem.empty() ) ;

		add_record(mem, "dummy", "dummy") ;

		BOOST_CHECK_EQUAL( 1u, mem.size() ) ;
		BOOST_CHECK_EQUAL( false, mem.empty() ) ;

	}
	BOOST_AUTO_TEST_CASE( add_record_same_ids )
	{
		memory_local mem(get_props()) ;


		record_pointer r1 = make_record("r1", "t1") ;
		record_pointer r2 = make_record("r2", "t2") ;

		r1->set_id(3) ;
		r2->set_id(3) ;

		mem.add_record(r1) ;
		mem.add_record(r2) ;

		BOOST_CHECK_EQUAL( 3, (int)r1->get_id() ) ;
		BOOST_CHECK( r2->get_id() != 3 ) ;

	}
	BOOST_AUTO_TEST_CASE( add_record_same_diff_ids )
	{
		memory_local mem(get_props()) ;


		record_pointer r1 = make_record("s", "t") ;
		record_pointer r2 = make_record("s", "t") ;

		r1->set_id(1) ;
		r2->set_id(3) ;

		mem.add_record(r1) ;
		mem.add_record(r2) ;

		BOOST_CHECK_EQUAL( 1u, mem.size() ) ;
	}

	// batch_set_reliability
	BOOST_AUTO_TEST_CASE( batch_set_reliability_5)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec1 = add_record(mem, "dummy1", "dummy1") ;
		record_pointer rec2 = add_record(mem, "dummy2", "dummy2") ;

		BOOST_CHECK_EQUAL( 0u, rec1->get_reliability() ) ;
		BOOST_CHECK_EQUAL( 0u, rec2->get_reliability() ) ;

		mem.batch_set_reliability(5u) ;

		BOOST_CHECK_EQUAL( 5, (int)rec1->get_reliability() ) ;
		BOOST_CHECK_EQUAL( 5, (int)rec2->get_reliability() ) ;
	}
	BOOST_AUTO_TEST_CASE( batch_set_reliability_15_plus)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec1 = add_record(mem, "dummy1", "dummy1") ;
		record_pointer rec2 = add_record(mem, "dummy2", "dummy2") ;

		BOOST_CHECK_EQUAL( 0u, rec1->get_reliability() ) ;
		BOOST_CHECK_EQUAL( 0u, rec2->get_reliability() ) ;

		mem.batch_set_reliability(mem_engine::MAX_RELIABILITY+15u) ;

		BOOST_CHECK_EQUAL( (int)mem_engine::MAX_RELIABILITY, (int)rec1->get_reliability() ) ;
		BOOST_CHECK_EQUAL( (int)mem_engine::MAX_RELIABILITY, (int)rec2->get_reliability() ) ;
	}


	// id
	BOOST_AUTO_TEST_CASE( add_record_id_set )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec = make_record("spam1", "spam2") ;

		BOOST_CHECK_EQUAL(0u, rec->get_id()) ;
		mem.add_record(rec) ;
		BOOST_CHECK(rec->get_id() != 0) ;
	}
	BOOST_AUTO_TEST_CASE( add_record_diff_ids_set )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec1 = make_record("spam1", "spam2") ;
		record_pointer rec2 = make_record("egg1", "egg2") ;
		BOOST_CHECK_EQUAL((int)rec1->get_id(), (int)rec2->get_id()) ;
		mem.add_record(rec1) ;
		mem.add_record(rec2) ;
		BOOST_CHECK(rec1->get_id() != rec2->get_id()) ;
	}

	BOOST_AUTO_TEST_CASE( id_of_record_not_changed_if_nonzero )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec = make_record("spam1", "spam2") ;
		rec->set_id(57) ;
		mem.add_record(rec) ;
		BOOST_CHECK_EQUAL(57, (int)rec->get_id()) ;
	}
	// add by id
	BOOST_AUTO_TEST_CASE( add_by_id_new )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec = mem.add_by_id(10, L"spam", L"egg") ;
		BOOST_CHECK_EQUAL(10, (int)rec->get_id()) ;
		CStringA actual = rec->get_source_plain().c_str() ;
		string expected = "spam" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( add_by_id_dup )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec = make_record("spam1", "spam2") ;
		mem.add_record(rec) ;
		mem.add_by_id(rec->get_id(), L"added source", L"added trans") ;
		CStringA actual = rec->get_source_plain().c_str() ;
		string expected = "added source" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( add_by_id_non_empty )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "dummy", "dummy") ;
		record_pointer rec = mem.add_by_id(10, L"spam", L"egg") ;
		BOOST_CHECK_EQUAL(10, (int)rec->get_id()) ;
		CStringA actual = rec->get_source_plain().c_str() ;
		string expected = "spam" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
		BOOST_CHECK_EQUAL(2u, mem.size()) ;
	}
	// clear_memory
	BOOST_AUTO_TEST_CASE( clear_memory_empty )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		mem.clear_memory() ;
		BOOST_CHECK_EQUAL(0u, mem.size()) ;
		BOOST_CHECK_EQUAL(true, mem.is_saved()) ;
		BOOST_CHECK(mem.m_file_location.IsEmpty()) ;
	}
	BOOST_AUTO_TEST_CASE( clear_memory_nonempty )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_location(_T("C:\\test\\memory_serves\\aga.xml")) ;

		record_pointer rec(new record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg") ;
		mem.add_record(rec) ;

		mem.clear_memory() ;
		BOOST_CHECK_EQUAL(0u, mem.size()) ;
		BOOST_CHECK_EQUAL(false, mem.is_saved()) ;
		BOOST_CHECK(mem.m_file_location.IsEmpty()) ;
	}
	// remove_extra_string
	BOOST_AUTO_TEST_CASE( remove_extra_string )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		mem.m_extra_strings[L"foo"] = L"bar" ;
		BOOST_CHECK(! mem.m_extra_strings.empty()) ;

		mem.remove_extra_string(L"foo") ;

		BOOST_CHECK(mem.m_extra_strings.empty()) ;
	}

	// erase
	BOOST_AUTO_TEST_CASE( erase )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		record_pointer rec(new record_local()) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg") ;
		mem.add_record(rec) ;

		BOOST_CHECK_EQUAL( 1u, mem.size() ) ;
		BOOST_CHECK_EQUAL( false, mem.empty() ) ;

		mem.erase(rec) ;
		BOOST_CHECK_EQUAL( 0u, mem.size() ) ;
		BOOST_CHECK_EQUAL( true, mem.empty() ) ;
	}

	// set_extra_string
	BOOST_AUTO_TEST_CASE( set_extra_string_add )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		BOOST_CHECK( L"" == mem.get_extra_string(L"foo") ) ;

		mem.set_extra_string( L"foo", L"bar" ) ;
		BOOST_CHECK_EQUAL(1u, mem.m_extra_strings.size()) ;
		BOOST_CHECK( L"bar" == mem.get_extra_string(L"foo") ) ;
	}
	BOOST_AUTO_TEST_CASE( set_extra_string_erase )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		BOOST_CHECK( L"" == mem.get_extra_string(L"foo") ) ;

		mem.set_extra_string( L"foo", L"bar" ) ;
		BOOST_CHECK_EQUAL(1u, mem.m_extra_strings.size()) ;
		BOOST_CHECK( L"bar" == mem.get_extra_string(L"foo") ) ;

		mem.set_extra_string( L"foo", L"" ) ;
		BOOST_CHECK_EQUAL(0u, mem.m_extra_strings.size()) ;
		BOOST_CHECK( L"" == mem.get_extra_string(L"foo") ) ;
	}


	// get_correct_encoding
	BOOST_AUTO_TEST_CASE( GetFileEncodingXmlUtf8 )
	{
		TestTempDir temp ;
		file::CPath path ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		// xml file
		path = test_data::write_one_record_memory( temp ) ;

		UINT file_size = file::file::size( path.Path() ) ;

		file::view xml_view ;
		char *text = (char *)xml_view.create_view( path.Path() ) ;

		BOOST_CHECK_EQUAL( (int)CP_UTF8, (int)mem.get_correct_encoding( text, file_size ) ) ;
	}
	BOOST_AUTO_TEST_CASE( GetFileEncodingTextUtf8 )
	{
		TestTempDir temp ;
		file::CPath path ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		// utf-8 text file
		path = temp.write_codepage_file( _T("UTF8.txt"), test_data::japanese_sample_text(), CP_UTF8 ) ;

		UINT file_size = file::file::size( path.Path() ) ;

		file::view utf8_view ;
		char *text = (char *)utf8_view.create_view( path.Path() ) ;

		BOOST_CHECK_EQUAL( (int)CP_UTF8, (int)mem.get_correct_encoding( text, file_size ) ) ;

	}
	BOOST_AUTO_TEST_CASE( GetFileEncodingTextSjis )
	{
		TestTempDir temp ;
		file::CPath path ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		// sjis text file

		path = temp.write_codepage_file( _T("SJIS.txt"), test_data::japanese_sample_text(), 932 ) ;

		UINT file_size = file::file::size( path.Path() ) ;

		file::view sjis_view ;
		char *text = (char *)sjis_view.create_view( path.Path() ) ;

		BOOST_CHECK_EQUAL( 932u, mem.get_correct_encoding( text, file_size ) ) ;

	}
	BOOST_AUTO_TEST_CASE( GetFileEncodingTextUtf16 )
	{
		TestTempDir temp ;
		file::CPath path ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		// utf-16 text file

		path = temp.write_utf16_file( _T("UTF16.txt"), test_data::japanese_sample_text() ) ;

		UINT file_size = file::file::size( path.Path() ) ;

		file::view utf16_view ;
		char *text = (char *)utf16_view.create_view( path.Path() ) ;

		BOOST_CHECK_EQUAL( 1200u, mem.get_correct_encoding( text, file_size ) ) ;
	}

	// load_header_raw_text
	BOOST_AUTO_TEST_CASE( load_header_raw_text)
	{
		CMockListener listener ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_listener( static_cast< CProgressListener* >( &listener )  ) ;
		LPSTR text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
			"<!DOCTYPE memory >\n"
			"<!-- Created by Felix v 1.5 -->\n"
			"<memory>\n"

			"<head>\n"
			"<creator>Owner</creator>\n"
			"<created_on>2006/07/17 12:33:24</created_on>\n"
			"<creation_tool>Felix</creation_tool>\n"
			"<creation_tool_version>1.5</creation_tool_version>\n"
			"<num_records>10</num_records>\n"
			"<locked>false</locked>\n"
			"<is_memory>true</is_memory>\n"
			"</head>\n"

			"<records>\n"
			"</records>\n"
			"</memory>\n" ;
		mem.load_header_raw_text(text, strlen(text)) ;
		MemoryInfo *info = mem.get_memory_info() ;
		BOOST_CHECK_EQUAL(10, (int)info->get_count()) ;
		BOOST_CHECK_EQUAL(string("Felix"), string((LPCSTR)CW2A(info->get_creation_tool().c_str()))) ;
		BOOST_CHECK(mem.is_saved()) ;
	}
	// load_text
	BOOST_AUTO_TEST_CASE( TestZeroEntries )
	{
		CMockListener listener ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_listener( static_cast< CProgressListener* >( &listener )  ) ;
		LPSTR text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
			"<!DOCTYPE memory >\n"
			"<!-- Created by TransAssist v 1.5 -->\n"
			"<memory>\n"

			"<head>\n"
			"<creator>Owner</creator>\n"
			"<created_on>2006/07/17 12:33:24</created_on>\n"
			"<creation_tool>TransAssist</creation_tool>\n"
			"<creation_tool_version>1.5</creation_tool_version>\n"
			"<num_records>0</num_records>\n"
			"<locked>false</locked>\n"
			"<is_memory>true</is_memory>\n"
			"</head>\n"

			"<records>\n"
			"</records>\n"
			"</memory>\n" ;
		CString filename = _T("C:\\dev\\Test Files\\MemoryFiles\\EmptyMemory.xml") ;
		mem.load_text(text, filename, strlen(text)) ;
		BOOST_CHECK_EQUAL( 0u, mem.size() ) ;
		BOOST_CHECK(mem.is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( test_one_entry )
	{
		CMockListener listener ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_listener( static_cast< CProgressListener* >( &listener )  ) ;
		CString filename = _T("C:\\test\\test_memories\\one_record.xml") ;
		LPSTR text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
			"<!DOCTYPE memory >"
			"<!-- Created by Felix v 1.0 -->"
			"<memory>"
			"<head>"
			"<creator>RyanVista</creator>"
			"<created_on>2008/08/15 12:04:14</created_on>"
			"<creation_tool>Felix</creation_tool>"
			"<creation_tool_version>1.0</creation_tool_version>"
			"<num_records>1</num_records>"
			"<locked>false</locked>"
			"<is_memory>true</is_memory>"
			"</head>"

			"<records><record>  <source><![CDATA[foo]]></source>"
			"<trans><![CDATA[bar]]></trans>"
			"<date_created>2008/08/15 12:04:14</date_created>"
			"<last_modified>2008/08/15 12:04:15</last_modified>"
			"<reliability>0</reliability>"
			"<validated>false</validated>"
			"<ref_count>0</ref_count>"
			"</record>"
			"</records></memory>" ;
		// Will be true if it was saved, which it was...
		BOOST_CHECK(mem.load_text(text, filename, strlen(text))) ;
		BOOST_CHECK_EQUAL((int)mem.size(), 1) ;

		record_pointer rec = mem.get_record_at(0) ;

		BOOST_CHECK(L"foo" == rec->get_source_rich()) ;
		BOOST_CHECK(L"bar" == rec->get_trans_rich()) ;
		BOOST_CHECK_EQUAL(0u, rec->get_reliability()) ;
		BOOST_CHECK(! rec->is_validated()) ;
		BOOST_CHECK_EQUAL(0u, rec->get_refcount()) ;
	}

	//////////////////////////////////////////////////////////////////////////
	// load
	//////////////////////////////////////////////////////////////////////////

	BOOST_AUTO_TEST_CASE( test_big_memory )
	{
		CMockListener listener ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_listener( static_cast< CProgressListener* >( &listener )  ) ;
		// this will throw an AllocException on load. Make sure our backup
		// function works...
		mem.m_throw_exception = true ;
		TestTempDir temp ;
		BOOST_CHECK_NO_THROW(mem.load( test_data::write_one_record_memory(temp) )) ;
		BOOST_REQUIRE_EQUAL((int)mem.size(), 1) ;

		/*
		<source><![CDATA[foo]]></source>
		<trans><![CDATA[bar]]></trans>
		<date_created>2008/08/15 12:04:14</date_created>
		<last_modified>2008/08/15 12:04:15</last_modified>
		<reliability>0</reliability>
		<validated>false</validated>
		<ref_count>0</ref_count>
		*/

		record_pointer rec = mem.get_record_at(0) ;

		BOOST_CHECK(L"foo" == rec->get_source_rich()) ;
		BOOST_CHECK(L"bar" == rec->get_trans_rich()) ;
		BOOST_CHECK_EQUAL(0u, rec->get_reliability()) ;
		BOOST_CHECK_EQUAL(false, rec->is_validated()) ;
		BOOST_CHECK_EQUAL(0u, rec->get_refcount()) ;
	}
	BOOST_AUTO_TEST_CASE( TestDegenerateEmpty )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		// (Used to point at a file that no longer exists, so it passed for the wrong reason.)
		TestTempDir temp ;
		CString filename = temp.write_file( _T("EmptyFile.xml"), "", 0 ) ;
		BOOST_CHECK_THROW(mem.load( filename ), CException) ;
	}

	BOOST_AUTO_TEST_CASE( TestDegenerateBogus )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		// A TMX file with an .xml extension: not a Felix memory. (Used to point
		// at a file that no longer exists, so it passed for the wrong reason.)
		TestTempDir temp ;
		const char tmx[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
			"<tmx version=\"1.4\">\n"
			"<header creationtool=\"test\" creationtoolversion=\"1\" segtype=\"sentence\"\n"
			" o-tmf=\"test\" adminlang=\"en-US\" srclang=\"en-US\" datatype=\"plaintext\" />\n"
			"<body>\n"
			"<tu><tuv xml:lang=\"en-US\"><seg>foo</seg></tuv>"
			"<tuv xml:lang=\"ja\"><seg>bar</seg></tuv></tu>\n"
			"</body>\n"
			"</tmx>\n" ;
		CString filename = temp.write_file( _T("ReallyTmx.xml"), tmx, sizeof(tmx) - 1 ) ;
		BOOST_CHECK_THROW(mem.load( filename ), CException) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// find_matches
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_find_matches )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE( GetMatchesSize1)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "I luv spam", "Yes I do") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesSize1_brackets)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "&lt;I luv spam&gt;", "Yes I do") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"&lt;I luv spam&gt;" ;
		params.m_source = strip_tags(params.m_rich_source) ;

		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesSize1_br_tag)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "foo<br />bar and more stuff", "Yes I do") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"foo bar and more stuff" ;
		params.m_source = strip_tags(params.m_rich_source) ;

		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesSize1_not_active)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_active_off() ;
		add_record(mem, "I luv spam", "Yes I do") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(0u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesSize2)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "I luv spam", "Yes I do") ;
		add_record(mem, "I love spam", "Yes I do") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(2u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkup)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "baab", "baab") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"aa" ;
		params.m_source = L"aa" ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "<span class=\"nomatch\">b</span>aa<span class=\"nomatch\">b</span>" ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupIgnoreCaseQuery)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "baab", "baab") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"CAAC" ;
		params.m_source = L"CAAC" ;
		params.m_ignore_case = true ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "<span class=\"nomatch\">C</span>AA<span class=\"nomatch\">C</span>" ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupIgnoreCaseSource)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "BAAB", "BAAB") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"CAAC" ;
		params.m_source = L"CAAC" ;
		params.m_ignore_case = true ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "<span class=\"nomatch\">B</span>AA<span class=\"nomatch\">B</span>" ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupWordAlgo)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"I love spam and eggs." ;
		params.m_source = L"I love spam and eggs." ;
		params.m_match_algo = IDC_ALGO_WORD ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "I love <span class=\"nomatch\">ham</span> and eggs." ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupWordAlgoIgnoreCase)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"I LOVE SPAM AND EGGS." ;
		params.m_source = L"I LOVE SPAM AND EGGS." ;
		params.m_match_algo = IDC_ALGO_WORD ;
		params.m_ignore_case = true ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "I love <span class=\"nomatch\">ham</span> and eggs." ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupAutoAlgoIgnoreCaseQuery)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"I LOVE SPAM AND EGGS." ;
		params.m_source = L"I LOVE SPAM AND EGGS." ;
		params.m_match_algo = IDC_ALGO_AUTO ;
		params.m_ignore_case = true ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "I LOVE <span class=\"nomatch\">SPAM</span> AND EGGS." ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupAutoAlgoIgnoreCaseSource)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"I LOVE SPAM AND EGGS." ;
		params.m_source = L"I LOVE SPAM AND EGGS." ;
		params.m_match_algo = IDC_ALGO_AUTO ;
		params.m_ignore_case = true ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "I love <span class=\"nomatch\">ham</span> and eggs." ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetMatchesMarkupAutoAlgoIgnoreCasePerfect)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love Ham and Eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"I love Ham and Eggs." ;
		params.m_source = L"I love Ham and Eggs." ;
		params.m_match_algo = IDC_ALGO_AUTO ;
		params.m_ignore_case = true ;

		mem.find_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "I love Ham and Eggs." ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// find_trans_matches
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_find_trans_matches )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE(GetMatchesSize1)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "I luv spam", "I luv spam") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_trans_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}	
	BOOST_AUTO_TEST_CASE(GetMatchesSize1_brackets)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		add_record(mem, "A random source string", "&lt;I luv spam trans&gt;") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"&lt;I luv spam trans&gt;" ;
		params.m_source = strip_tags(params.m_rich_source) ;

		mem.find_trans_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE(GetMatchesSize1_not_active)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_active_off() ;
		add_record(mem, "I luv spam", "I luv spam") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_trans_matches(matches, params) ;

		BOOST_CHECK_EQUAL(0u, matches.size()) ;
	}

	BOOST_AUTO_TEST_CASE( GetTransMatchesMarkupWordAlgoIgnoreCaseQuery)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"NAILED TO THE PERCH." ;
		params.m_source = L"NAILED TO THE PERCH." ;
		params.m_match_algo = IDC_ALGO_WORD ;
		params.m_ignore_case = true ;

		mem.find_trans_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "NAILED TO THE PERCH." ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}

	BOOST_AUTO_TEST_CASE( GetTransMatchesMarkupWordAlgoIgnoreCaseTrans)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"NAILED TO THE PERCH." ;
		params.m_source = L"NAILED TO THE PERCH." ;
		params.m_match_algo = IDC_ALGO_WORD ;
		params.m_ignore_case = true ;

		mem.find_trans_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "Nailed to the perch." ;
		string actual = CStringA(match->get_markup()->GetTrans().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}
	BOOST_AUTO_TEST_CASE( GetTransMatchesMarkupCharAlgoIgnoreCaseTrans)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the porch.") ;

		trans_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"NAILED TO THE PERCH." ;
		params.m_source = L"NAILED TO THE PERCH." ;
		params.m_match_algo = IDC_ALGO_CHAR ;
		params.m_ignore_case = true ;

		mem.find_trans_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		trans_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "Nailed to the p<span class=\"nomatch\">o</span>rch." ;
		string actual = CStringA(match->get_markup()->GetTrans().c_str()) ;

		BOOST_CHECK_EQUAL(actual, expected) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// get_best_match_score
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_get_best_match_score )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE( test_get_best_match_score_1_0)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "spam", "spam") ;
		add_record(mem, "eggs", "eggs") ;
		add_record(mem, "sausage", "sausage") ;

		wstring query = L"spam" ;
		BOOST_CHECK_CLOSE((double)1.0f, mem.get_best_match_score(query), 0.001) ;
	}
	BOOST_AUTO_TEST_CASE( test_get_best_match_score_0_5)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "aaaa", "aaaa") ;
		add_record(mem, "bbbb", "bbbb") ;
		add_record(mem, "cccc", "cccc") ;

		wstring query = L"aadd" ;
		BOOST_CHECK_CLOSE((double)0.5f, mem.get_best_match_score(query), 0.001) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// get_glossary_matches
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_get_glossary_matches )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE( test_get_glossary_matches_100_char)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "egg", "trans") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"spam, egg, sausage and spam" ;
		params.m_source = L"spam, egg, sausage and spam" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		app_props::get_props()->m_mem_props.m_data.m_min_score = 100 ;
		mem.set_properties_glossary(&glossprops) ;

		mem.get_glossary_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		search_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		BOOST_CHECK(match->get_markup()->GetSource() == L"egg") ;
		BOOST_CHECK(match->get_markup()->GetTrans() == L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( test_get_glossary_matches_100_word)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "egg", "trans") ;
		add_record(mem, "spam", "tasty pork") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"spam, egg, sausage and spam" ;
		params.m_source = L"spam, egg, sausage and spam" ;
		params.m_ignore_case = true ;

		app_props::get_props()->m_mem_props.m_data.m_min_score = 100 ;

		mem.get_glossary_matches(matches, params) ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;
		search_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		BOOST_CHECK(match->get_markup()->GetSource() == L"spam") ;
		BOOST_CHECK(match->get_markup()->GetTrans() == L"tasty pork") ;
	}
	BOOST_AUTO_TEST_CASE( test_get_glossary_matches_50_char)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "eggs", "trans") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"spam, egg, sausage and spam" ;
		params.m_source = L"spam, egg, sausage and spam" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		glossprops.m_data.m_min_score = 50 ;
		mem.set_properties_glossary(&glossprops) ;

		mem.get_glossary_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		search_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "<span class=\"partial_match1\">eggs</span>" ;
		string actual = string2string(match->get_markup()->GetSource()).c_str() ;
		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK(match->get_markup()->GetTrans() == L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( test_get_glossary_matches_50_word)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "eggs", "trans") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"spam, egg, sausage and spam" ;
		params.m_source = L"spam, egg, sausage and spam" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		glossprops.m_data.m_min_score = 50 ;
		mem.set_properties_glossary(&glossprops) ;

		mem.get_glossary_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		search_match_container::iterator pos = matches.begin() ;
		search_match_ptr match = *pos ;

		string expected = "<span class=\"partial_match1\">eggs</span>" ;
		string actual = string2string(match->get_markup()->GetSource()).c_str() ;
		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK(match->get_markup()->GetTrans() == L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( test_get_glossary_matches_ignore_case_query_char)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "spam", "spam") ;
		add_record(mem, "egg", "egg") ;
		add_record(mem, "sausage", "sausage") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"I'll HAVE SPAM, EGG, SAUSAGE AND SPAM." ;
		params.m_source = L"I'll HAVE SPAM, EGG, SAUSAGE AND SPAM." ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.get_glossary_matches(matches, params) ;

		BOOST_CHECK_EQUAL(3, (int)matches.size()) ;
	}

	BOOST_AUTO_TEST_CASE( test_get_glossary_matches_ignore_case_source)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "SPAM", "SPAM") ;
		add_record(mem, "EGG", "EGG") ;
		add_record(mem, "SAUSAGE", "SAUSAGE") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"i'll have spam, egg, sausage and spam." ;
		params.m_source = L"i'll have spam, egg, sausage and spam." ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.get_glossary_matches(matches, params) ;

		BOOST_CHECK_EQUAL(3, (int)matches.size()) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// get_gloss_fuzzy
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_get_gloss_fuzzy )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE( get_gloss_fuzzy_kata_100)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, L"スパム", L"スパム") ;
		add_record(mem, L"豚肉", L"豚肉") ;
		add_record(mem, L"りんご", L"りんご") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"私は<b>スパム</b>が大好きだ。" ;
		params.m_source = L"私はスパムが大好きだ。" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.get_gloss_fuzzy(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}

	BOOST_AUTO_TEST_CASE( get_gloss_fuzzy_kanji_100)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, L"スパム", L"スパム") ;
		add_record(mem, L"豚肉", L"豚肉") ;
		add_record(mem, L"りんご", L"りんご") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"私は<b>豚肉</b>が大好きだ。" ;
		params.m_source = L"私は豚肉が大好きだ。" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.get_gloss_fuzzy(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}

	BOOST_AUTO_TEST_CASE( get_gloss_fuzzy_hira_100)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, L"スパム", L"スパム") ;
		add_record(mem, L"豚肉", L"豚肉") ;
		add_record(mem, L"りんご", L"りんご") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"私は<b>りんごム</b>が大好きだ。" ;
		params.m_source = L"私はりんごが大好きだ。" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.get_gloss_fuzzy(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}

	BOOST_AUTO_TEST_CASE( get_gloss_fuzzy_kata_exact)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, L"ビニロン", L"ビニロン") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"ビニロン" ;
		params.m_source = L"ビニロン" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.get_gloss_fuzzy(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		search_match_ptr match = *matches.begin() ;
		BOOST_CHECK_CLOSE(1.0, match->get_score(), 0.00001) ;
	}


	BOOST_AUTO_TEST_CASE( get_gloss_fuzzy_kata_50)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, L"スパム", L"スパム") ;
		add_record(mem, L"ベーコン", L"ベーコン") ;
		add_record(mem, L"りんご", L"りんご") ;

		search_match_container matches ;
		search_query_params params ;

		params.m_rich_source = L"私は<b>ベー</b>が大好きだ。" ;
		params.m_source = L"私はベーが大好きだ。" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		mem.set_properties_glossary(&glossprops) ;
		mem.m_gloss_properties->set_min_score(10) ;
		mem.get_gloss_fuzzy(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		search_match_ptr match = *matches.begin() ;
		BOOST_CHECK_CLOSE(0.5, match->get_score(), 0.00001) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// tabulate_fonts
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_tabulate_fonts )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE( test_tabulate_fonts_size_2)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "<font face=\"Helvetica\">spam</font>", "spam") ;
		add_record(mem, "<font face=\"Times\">spam</font>", "spam") ;

		font_tabulator tabulator ;

		mem.tabulate_fonts(tabulator) ;

		font_tabulator::font_set fonts = tabulator.get_font_set() ;
		BOOST_CHECK_EQUAL(2u, fonts.size()) ;
		BOOST_CHECK(fonts.find(L"helvetica") != fonts.end()) ;
		BOOST_CHECK(fonts.find(L"times") != fonts.end()) ;
		BOOST_CHECK(fonts.find(L"symbol") == fonts.end()) ;
	}


BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE( test_get_perfect_matches)

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE(empty_mem)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		search_match_container records ;
		wstring query = L"foo" ;

		mem.get_perfect_matches(records, query) ;
		BOOST_CHECK_EQUAL(0u, records.size()) ;
	}

	BOOST_AUTO_TEST_CASE(no_matches)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "aaa", "111") ;

		search_match_container records ;
		wstring query = L"bbb" ;

		mem.get_perfect_matches(records, query) ;
		BOOST_CHECK_EQUAL(0u, records.size()) ;
	}

	BOOST_AUTO_TEST_CASE(two_matches)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "aaa", "111") ;
		add_record(mem, "aaa", "222") ;

		search_match_container records ;
		wstring query = L"aaa" ;

		mem.get_perfect_matches(records, query) ;
		BOOST_CHECK_EQUAL(2u, records.size()) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// perform_search (concordance)       
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_perform_search_concordance )

	using namespace mem_engine ;
	using namespace except ;

	BOOST_AUTO_TEST_CASE( concordance_0)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		search_match_container matches ;
		search_query_params params ;

		// this will hold our matches
		params.m_source = L"zzz" ;
		params.m_ignore_case = true ;
		params.m_ignore_width = true ;
		params.m_ignore_hira_kata =	true ;
		params.m_use_regex = false ;

		mem.perform_search( matches, params ) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( concordance_1)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		search_match_container matches ;
		search_query_params params ;

		// this will hold our matches
		params.m_source = L"ham" ;
		params.m_ignore_case = true ;
		params.m_ignore_width = true ;
		params.m_ignore_hira_kata =	true ;
		params.m_use_regex = false ;

		mem.perform_search( matches, params ) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		search_match_ptr match = *(matches.begin()) ;
		BOOST_CHECK(match->get_record()->get_source_rich() == L"I love ham and eggs.") ;
		BOOST_CHECK_EQUAL(match->get_memory_id(), mem.get_id()) ;
	}

	// perform_search (reverse concordance)

	BOOST_AUTO_TEST_CASE( rconcordance)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		search_match_container matches ;
		search_query_params params ;

		params.m_trans = L"perch" ;
		params.m_ignore_case = true ;
		params.m_ignore_width = true ;
		params.m_ignore_hira_kata =	true ;
		params.m_use_regex = false ;

		// on empty memory
		mem.perform_search( matches, params ) ;
		BOOST_CHECK(matches.empty()) ;

		add_record(mem, "I love ham and eggs.", "Nailed to the perch.") ;

		params.m_trans = L"zzz" ;
		params.m_ignore_case = true ;
		params.m_ignore_width = true ;
		params.m_ignore_hira_kata =	true ;
		params.m_use_regex = false ;

		// one record but no match
		mem.perform_search( matches, params ) ;
		BOOST_CHECK(matches.empty()) ;

		// this will hold our matches
		params.m_trans = L"perch" ;
		params.m_ignore_case = true ;
		params.m_ignore_width = true ;
		params.m_ignore_hira_kata =	true ;
		params.m_use_regex = false ;

		// one match
		mem.perform_search( matches, params ) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		search_match_ptr match = *(matches.begin()) ;
		BOOST_CHECK(match->get_record()->get_trans_rich() == L"Nailed to the perch.") ;

		add_record(mem, "I love ham and eggs with toast.", "Nailed to the perch.") ;

		// two matches
		matches.clear() ;
		mem.perform_search( matches, params ) ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;

		match = *(matches.begin()) ;
		BOOST_CHECK(match->get_record()->get_trans_rich() == L"Nailed to the perch.") ;
	}
BOOST_AUTO_TEST_SUITE_END()

#include "memory_fake.h"

//////////////////////////////////////////////////////////////////////////
// concordance searches inactive memories; lookups don't (#65)
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_inactive_memory_search )

	using namespace mem_engine ;

	struct inactive_memory
	{
		memory_local mem ;
		inactive_memory() : mem(app_props::get_props(), 0.0f)
		{
			record_pointer rec(new record_local) ;
			rec->set_source(L"I love ham and eggs.") ;
			rec->set_trans(L"Nailed to the perch.") ;
			mem.add_record(rec) ;
			mem.set_active_off() ;
		}
		~inactive_memory()
		{
			mem.set_saved_flag(true) ;
		}
		size_t search( const search_query_params &params )
		{
			search_match_container matches ;
			mem.perform_search(matches, params) ;
			return matches.size() ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( source_concordance )
	{
		inactive_memory fix ;
		search_query_params params ;
		params.m_source = L"ham" ;
		params.m_use_regex = false ;
		BOOST_CHECK_EQUAL(1u, fix.search(params)) ;
	}
	BOOST_AUTO_TEST_CASE( translation_concordance )
	{
		inactive_memory fix ;
		search_query_params params ;
		params.m_trans = L"perch" ;
		params.m_use_regex = false ;
		BOOST_CHECK_EQUAL(1u, fix.search(params)) ;
	}
	BOOST_AUTO_TEST_CASE( regex_concordance )
	{
		inactive_memory fix ;
		search_query_params params ;
		params.m_source = L"h.m" ;
		params.m_use_regex = true ;
		BOOST_CHECK_EQUAL(1u, fix.search(params)) ;
	}
	BOOST_AUTO_TEST_CASE( lookups_skip_it )
	{
		inactive_memory fix ;
		search_query_params params ;
		params.m_source = L"I love ham and eggs." ;
		params.m_trans = L"Nailed to the perch." ;

		trans_match_container matches ;
		fix.mem.find_matches(matches, params) ;
		BOOST_CHECK(matches.empty()) ;

		trans_match_container trans_matches ;
		fix.mem.find_trans_matches(trans_matches, params) ;
		BOOST_CHECK(trans_matches.empty()) ;

		search_match_container gloss_matches ;
		fix.mem.get_glossary_matches(gloss_matches, params) ;
		BOOST_CHECK(gloss_matches.empty()) ;
	}
	BOOST_AUTO_TEST_CASE( fake_memory_concordance )
	{
		memory_fake mem ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"I love ham and eggs.") ;
		rec->set_trans(L"Nailed to the perch.") ;
		mem.add_record(rec) ;
		mem.set_active_off() ;

		search_query_params params ;
		params.m_source = L"ham" ;
		params.m_use_regex = false ;
		search_match_container matches ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		mem.set_saved_flag(true) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// test_validated_percent
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_validated_percent )
	using namespace mem_engine ;
	using namespace except ;

	// make_match
	BOOST_AUTO_TEST_CASE(empty_mem)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		BOOST_CHECK_EQUAL(mem.get_validated_percent(), L"0%") ;
	}

	BOOST_AUTO_TEST_CASE(none_validated)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		record_pointer rec1 = add_record(mem, "aaa", "aaa") ;
		rec1->set_validated(false) ;
		BOOST_CHECK_EQUAL(mem.get_validated_percent(), L"0%") ;
	}
	BOOST_AUTO_TEST_CASE(all_validated)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		record_pointer rec1 = add_record(mem, "aaa", "aaa") ;
		record_pointer rec2 = add_record(mem, "bbb", "bbb") ;
		rec1->set_validated(true) ;
		rec2->set_validated(true) ;
		BOOST_CHECK_EQUAL(mem.get_validated_percent(), L"100%") ;
	}
	BOOST_AUTO_TEST_CASE(half_validated)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		record_pointer rec1 = add_record(mem, "aaa", "aaa") ;
		record_pointer rec2 = add_record(mem, "bbb", "bbb") ;
		rec1->set_validated(true) ;
		rec2->set_validated(false) ;
		BOOST_CHECK_EQUAL(mem.get_validated_percent(), L"50%") ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// test_other_mem_local_stuff
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_other_mem_local_stuff )

	using namespace mem_engine ;
	using namespace except ;

	// make_match
	BOOST_AUTO_TEST_CASE(make_match)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;
		mem.m_file_location = _T("c:\\foo.ftm") ;

		search_match_ptr match = mem.make_match() ;
		BOOST_CHECK_EQUAL(match->get_memory_id(), mem.get_id()) ;
		BOOST_CHECK_EQUAL(match->get_memory_location(), L"foo") ;
	}

	// adding records
	BOOST_AUTO_TEST_CASE(cant_add_record_to_locked_mem)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		mem.set_locked_on() ;

		BOOST_CHECK(! mem.add_record(make_record("foo", "bar"))) ;
	}
	BOOST_AUTO_TEST_CASE(cant_add_invalid_record)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		BOOST_CHECK_THROW(mem.add_record(make_record("foo", "")), CException) ;
	}

	// get_progress_interval
	BOOST_AUTO_TEST_CASE(get_progress_interval_4000)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		BOOST_CHECK_EQUAL(4000 / 200, mem.get_progress_interval(4000)) ;
	}
	BOOST_AUTO_TEST_CASE(get_progress_interval_10)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		BOOST_CHECK_EQUAL(10, mem.get_progress_interval(10)) ;
	}
	BOOST_AUTO_TEST_CASE(get_progress_interval_0)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		BOOST_CHECK_EQUAL(10, mem.get_progress_interval(0)) ;
	}

	BOOST_AUTO_TEST_CASE(exception_size_over_max_user_says_bail)
	{
		CMockListener listener ;
		listener.m_should_bail = true ;
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		mem.set_listener( static_cast< CProgressListener* >( &listener )  ) ;

		CString filename("c:\\foo.ftm") ;
		CException the_error(_T("boom")) ;
		BOOST_CHECK_THROW(mem.handle_cexception_on_load(filename, false, the_error), CException) ;
		BOOST_CHECK_EQUAL(2u, listener.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL("ShouldBailFromException", listener.m_sensing_variable[0]) ;
		BOOST_CHECK_EQUAL("OnProgressDoneLoad", listener.m_sensing_variable[1]) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( test_memory_info )

	using namespace mem_engine ;
	using namespace except ;

	// header info
	BOOST_AUTO_TEST_CASE(init)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		MemoryInfo *info = mem.get_memory_info() ;

		BOOST_CHECK_EQUAL(VERSION, string2string(info->get_creation_tool_version())) ;
		BOOST_CHECK_EQUAL(L"Felix", info->get_creation_tool()) ;
		BOOST_CHECK(! info->is_locked()) ;
	}
	BOOST_AUTO_TEST_CASE(set_locked_on)
	{
		// create a local memory
		memory_local mem(app_props::get_props(), 0.0f) ;

		MemoryInfo *info = mem.get_memory_info() ;

		BOOST_CHECK(! info->is_locked()) ;
		mem.set_locked_on() ;
		BOOST_CHECK(info->is_locked()) ;
	}

	BOOST_AUTO_TEST_CASE( RefreshUserName )
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		MemoryInfo *mem_info = mem.get_memory_info() ;
		mem_info->set_creator( L"FooBar" ) ;
		BOOST_CHECK_EQUAL( L"FooBar", mem.get_memory_info()->get_creator() ) ;

		BOOST_CHECK_EQUAL( test_paths::user_name(),  mem_info->get_current_user()) ;
	}

	BOOST_AUTO_TEST_CASE(get_creation_date)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		InputDeviceFake *fake = new InputDeviceFake ;
		fake->m_filetime = L"2001/11/12 11:12:13" ;
		input_device_ptr input(fake) ;
		mem.detect_date_created(_T("foo.txt"), input) ;
		wstring actual = mem.get_memory_info()->get_created_on() ;
		BOOST_CHECK_EQUAL(actual, fake->m_filetime) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( test_copy_mem_info )

using namespace mem_engine ;
using namespace except ;
	// header info
	BOOST_AUTO_TEST_CASE(new_mem)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		copy_mem_info(from, to) ;
		wstring actual = static_cast<LPCWSTR>(to->get_location()) ;
		wstring expected = L"New" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK(to->is_new()) ;
	}
	BOOST_AUTO_TEST_CASE(has_loc)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;
		from->set_location("C:\\foo\\bar.ftm") ;

		copy_mem_info(from, to) ;
		wstring actual = static_cast<LPCWSTR>(to->get_location()) ;
		wstring expected = L"C:\\foo\\bar.ftm" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK(! to->is_new()) ;
	}
	BOOST_AUTO_TEST_CASE(set_creator)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_creator(L"Barbie") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_creator() ;
		wstring expected = L"Barbie" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(set_field)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_field(L"Electronics") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_field() ;
		wstring expected = L"Electronics" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}	
	BOOST_AUTO_TEST_CASE(set_created_on)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_created_on(L"2005/10/05 10:11:12") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_created_on() ;
		wstring expected = L"2005/10/05 10:11:12" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}	
	BOOST_AUTO_TEST_CASE(set_source_language)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_source_language(L"Pargunese") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_source_language() ;
		wstring expected = L"Pargunese" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}	
	BOOST_AUTO_TEST_CASE(set_target_language)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_target_language(L"Wookie") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_target_language() ;
		wstring expected = L"Wookie" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}	
	BOOST_AUTO_TEST_CASE(set_client)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_client(L"Elmo") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_client() ;
		wstring expected = L"Elmo" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}	
	BOOST_AUTO_TEST_CASE(set_count)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;
		from->add_record(make_record("foo", "bar")) ;

		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;

		BOOST_CHECK_EQUAL(1, to_info->get_count()) ;
	}	
	BOOST_AUTO_TEST_CASE(set_locked_on)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_locked_on() ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;

		BOOST_CHECK(to_info->is_locked()) ;
	}	
	BOOST_AUTO_TEST_CASE(set_locked_off)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_locked_off() ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;

		BOOST_CHECK(! to_info->is_locked()) ;
	}	
	BOOST_AUTO_TEST_CASE(set_is_memory_on)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_is_memory_on() ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;

		BOOST_CHECK(to_info->is_memory()) ;
	}	
	BOOST_AUTO_TEST_CASE(set_is_memory_off)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_is_memory_off() ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;

		BOOST_CHECK(! to_info->is_memory()) ;
	}	
	BOOST_AUTO_TEST_CASE(set_creation_tool)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_creation_tool(L"Felix") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_creation_tool() ;
		wstring expected = L"Felix" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(set_creation_tool_version)
	{
		// create a local memory
		memory_pointer from(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_pointer to(new memory_local(app_props::get_props(), 0.0f)) ;

		MemoryInfo *from_info = from->get_memory_info() ;
		from_info->set_creation_tool_version(L"1.6.1") ;
		MemoryInfo *to_info = to->get_memory_info() ;

		copy_mem_info(from, to) ;
		wstring actual = to_info->get_creation_tool_version() ;
		wstring expected = L"1.6.1" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// Issue #160: characters outside the BMP (U+1F600, U+20B9F) survive a save
// and reopen of a native memory or glossary.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( test_memory_supplementary_chars )

	using namespace mem_engine ;

	// U+1F600 GRINNING FACE and U+20B9F (CJK Extension B), as surrogate pairs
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

	string file_bytes(const CString &path)
	{
		std::ifstream in(static_cast<LPCWSTR>(path), std::ios::binary) ;
		return string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) ;
	}

	CString save_with_supplementary_chars(const TestTempDir &temp, LPCTSTR name, bool is_memory)
	{
		memory_pointer mem(new memory_local(app_props::get_props())) ;
		mem->set_is_memory(is_memory) ;
		mem->get_memory_info()->set_field(L"field " + GRIN) ;
		mem->get_memory_info()->set_client(L"client " + KANJI) ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"src " + GRIN + L" " + KANJI + L" end") ;
		rec->set_trans(L"trn " + KANJI + GRIN + L" end") ;
		rec->set_context(L"ctx " + GRIN) ;
		mem->add_record(rec) ;
		const CString path = temp.path(name) ;
		mem->set_location(path) ;
		mem->save_memory() ;
		return path ;
	}

	void check_reopened(const CString &path, bool is_memory)
	{
		memory_pointer mem(new memory_local(app_props::get_props())) ;
		mem->set_is_memory(is_memory) ;
		mem->load(path) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		record_pointer rec = mem->get_record_at(0) ;
		BOOST_CHECK_EQUAL(units(L"src " + GRIN + L" " + KANJI + L" end"), units(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL(units(L"trn " + KANJI + GRIN + L" end"), units(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL(units(L"ctx " + GRIN), units(rec->get_context_rich())) ;
		BOOST_CHECK_EQUAL(units(L"field " + GRIN), units(mem->get_memory_info()->get_field())) ;
		BOOST_CHECK_EQUAL(units(L"client " + KANJI), units(mem->get_memory_info()->get_client())) ;
	}

	BOOST_AUTO_TEST_CASE( memory_saves_four_byte_utf8 )
	{
		TestTempDir temp ;
		const string bytes = file_bytes(save_with_supplementary_chars(temp, _T("emoji.ftm"), true)) ;
		BOOST_CHECK(bytes.find("<![CDATA[src \xF0\x9F\x98\x80 \xF0\xA0\xAE\x9F end]]>") != string::npos) ;
		BOOST_CHECK(bytes.find("<![CDATA[ctx \xF0\x9F\x98\x80]]>") != string::npos) ;
		// no surrogate halves encoded on their own (ED A0..BF xx)
		BOOST_CHECK(bytes.find("\xED\xA0") == string::npos) ;
		BOOST_CHECK(bytes.find("\xED\xA1") == string::npos) ;
	}
	BOOST_AUTO_TEST_CASE( memory_round_trips_supplementary_chars )
	{
		TestTempDir temp ;
		check_reopened(save_with_supplementary_chars(temp, _T("emoji.ftm"), true), true) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_round_trips_supplementary_chars )
	{
		TestTempDir temp ;
		check_reopened(save_with_supplementary_chars(temp, _T("emoji.fgloss"), false), false) ;
	}
	// The bytes Felix 3.1.0 wrote for such a record: each surrogate half as
	// its own three-byte sequence. They now reopen as the real characters.
	BOOST_AUTO_TEST_CASE( memory_saved_by_felix_3_1_0_reopens_with_the_characters )
	{
		const char xml[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n"
			"<!-- Created by Felix v 3.1.0 -->\r\n"
			"<memory>\r\n<head>\r\n<creator>tester</creator>\r\n"
			"<num_records>1</num_records>\r\n<locked>false</locked>\r\n"
			"<is_memory>true</is_memory>\r\n</head>\r\n\r\n"
			"<records>\r\n<record>\n"
			"  <id>1</id>\n"
			"  <source><![CDATA[b160 src \xED\xA0\xBD\xED\xB8\x80 \xED\xA1\x82\xED\xBE\x9F end]]></source>\n"
			"  <trans><![CDATA[b160 trn \xED\xA1\x82\xED\xBE\x9F\xED\xA0\xBD\xED\xB8\x80 end]]></trans>\n"
			"  <context><![CDATA[ctx \xED\xA0\xBD\xED\xB8\x80]]></context>\n"
			"  <reliability>0</reliability>\n"
			"  <validated>false</validated>\n"
			"  <ref_count>0</ref_count>\n"
			"  <date_created>2026/12/08 16:29:23</date_created>\n"
			"  <last_modified>2026/12/08 16:29:23</last_modified>\n"
			"</record>\n</records>\r\n</memory>" ;
		TestTempDir temp ;
		const CString path = temp.write_file(_T("b160.ftm"), xml, sizeof(xml) - 1) ;
		memory_pointer mem(new memory_local(app_props::get_props())) ;
		mem->load(path) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		record_pointer rec = mem->get_record_at(0) ;
		BOOST_CHECK_EQUAL(units(L"b160 src " + GRIN + L" " + KANJI + L" end"), units(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL(units(L"b160 trn " + KANJI + GRIN + L" end"), units(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL(units(L"ctx " + GRIN), units(rec->get_context_rich())) ;
	}

	// A 3.1.0 memory that also has a malformed byte: the characters are
	// recovered and the bad byte becomes U+FFFD.
	BOOST_AUTO_TEST_CASE( memory_with_surrogate_halves_and_a_bad_byte_reopens )
	{
		const char xml[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n"
			"<memory>\r\n<head>\r\n<num_records>1</num_records>\r\n"
			"<is_memory>true</is_memory>\r\n</head>\r\n"
			"<records>\r\n<record>\n"
			"  <source><![CDATA[src \xED\xA0\xBD\xED\xB8\x80 \xFF end]]></source>\n"
			"  <trans><![CDATA[trn \xED\xA1\x82\xED\xBE\x9F]]></trans>\n"
			"</record>\n</records>\r\n</memory>" ;
		TestTempDir temp ;
		const CString path = temp.write_file(_T("bad_byte.ftm"), xml, sizeof(xml) - 1) ;
		memory_pointer mem(new memory_local(app_props::get_props())) ;
		mem->load(path) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		record_pointer rec = mem->get_record_at(0) ;
		const wstring source = rec->get_source_rich() ;
		const wstring before = L"src " + GRIN + L" " ;
		const wstring after = L" end" ;
		BOOST_TEST_MESSAGE(units(source)) ;
		BOOST_REQUIRE(source.size() > before.size() + after.size()) ;
		BOOST_CHECK_EQUAL(units(before), units(source.substr(0, before.size()))) ;
		BOOST_CHECK_EQUAL(units(after), units(source.substr(source.size() - after.size()))) ;
		const wstring middle = source.substr(before.size(), source.size() - before.size() - after.size()) ;
		BOOST_CHECK_EQUAL(units(wstring(middle.size(), L'\xFFFD')), units(middle)) ;
		BOOST_CHECK_EQUAL(units(L"trn " + KANJI), units(rec->get_trans_rich())) ;
	}

BOOST_AUTO_TEST_SUITE_END()



// #226: names containing & or < in .ftm files
BOOST_AUTO_TEST_SUITE( test_names_with_markup_in_ftm )

	namespace
	{
		using namespace mem_engine ;

		bool is_well_formed_xml(const CString &path)
		{
			::CoInitialize(NULL) ;
			CComPtr<IXMLDOMDocument2> document ;
			BOOST_REQUIRE(SUCCEEDED(document.CoCreateInstance(__uuidof(DOMDocument60)))) ;
			document->put_async(VARIANT_FALSE) ;
			VARIANT_BOOL loaded = VARIANT_FALSE ;
			document->load(CComVariant(path), &loaded) ;
			return loaded == VARIANT_TRUE ;
		}

		void check_names_round_trip(const wstring &name)
		{
			TestTempDir temp ;
			const CString path = temp.path(_T("names.ftm")) ;

			memory_local mem(app_props::get_props()) ;
			mem.get_memory_info()->set_creator(name) ;
			mem.get_memory_info()->set_client(L"Acme") ;
			record_pointer rec(new record_local()) ;
			rec->set_source(L"spam") ;
			rec->set_trans(L"egg") ;
			rec->set_creator(name) ;
			rec->set_modified_by(name) ;
			mem.add_record(rec) ;
			mem.set_location(path) ;
			BOOST_REQUIRE(mem.save_memory()) ;

			BOOST_CHECK(is_well_formed_xml(path)) ;

			memory_local loaded(app_props::get_props()) ;
			BOOST_REQUIRE(loaded.load(path)) ;
			BOOST_REQUIRE_EQUAL(1u, loaded.size()) ;
			BOOST_CHECK_EQUAL(string2string(name), string2string(loaded.get_memory_info()->get_creator())) ;
			BOOST_CHECK_EQUAL("Acme", string2string(loaded.get_memory_info()->get_client())) ;
			record_pointer read = loaded.get_record_at(0) ;
			BOOST_CHECK_EQUAL(string2string(name), string2string(read->get_creator())) ;
			BOOST_CHECK_EQUAL(string2string(name), string2string(read->get_modified_by())) ;
		}
	}

	BOOST_AUTO_TEST_CASE( ampersand_and_angle_bracket )
	{
		check_names_round_trip(L"Smith & Co <x>") ;
	}
	BOOST_AUTO_TEST_CASE( literal_entity_text )
	{
		check_names_round_trip(L"Tom &amp; Jerry") ;
	}
	BOOST_AUTO_TEST_CASE( cdata_end )
	{
		check_names_round_trip(L"a]]>b & c") ;
	}
	BOOST_AUTO_TEST_CASE( tags_of_the_file_format )
	{
		check_names_round_trip(L"<records><record></head><client>x</client><num_records>9</num_records>") ;
	}
	BOOST_AUTO_TEST_CASE( creator_end_tag_in_a_name )
	{
		check_names_round_trip(L"a</creator>b") ;
	}
	BOOST_AUTO_TEST_CASE( modified_by_end_tag_in_a_name )
	{
		check_names_round_trip(L"a</modified_by>b") ;
	}
	BOOST_AUTO_TEST_CASE( record_end_tag_in_a_name )
	{
		check_names_round_trip(L"a]]></record></creator>b") ;
	}
	// Records with a damaged or missing name element don't take in the ones after them
	namespace
	{
		void check_records_after(const std::string &first_record, const size_t loaded)
		{
			TestTempDir temp ;
			const std::string text =
				"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n<memory>\r\n<head>\r\n<num_records>3</num_records>\r\n</head>\r\n\r\n"
				"<records>\r\n" + first_record +
				"<record>\n  <id>2</id>\n  <source><![CDATA[two]]></source>\n  <trans><![CDATA[deux]]></trans>\n"
				"  <creator><![CDATA[a&b]]></creator>\n  <modified_by><![CDATA[a&b]]></modified_by>\n</record>\n"
				"<record>\n  <id>3</id>\n  <source><![CDATA[three]]></source>\n  <trans><![CDATA[trois]]></trans>\n"
				"  <creator>c</creator>\n  <modified_by>c</modified_by>\n</record>\n"
				"</records>\r\n</memory>" ;
			const CString path = temp.write_file(_T("damaged.ftm"), text.c_str(), text.size()) ;

			memory_local mem(app_props::get_props()) ;
			BOOST_CHECK(mem.load(path)) ;
			BOOST_CHECK_EQUAL(loaded, mem.size()) ;
		}
		const std::string first_texts =
			"<record>\n  <id>1</id>\n  <source><![CDATA[spam]]></source>\n  <trans><![CDATA[egg]]></trans>\n" ;
	}
	BOOST_AUTO_TEST_CASE( name_without_end_tag_does_not_join_records )
	{
		check_records_after(first_texts + "  <creator>Bob</record>\n", 3u) ;
	}
	BOOST_AUTO_TEST_CASE( name_with_damaged_end_tag_does_not_join_records )
	{
		check_records_after(first_texts + "  <creator>Bob</creator >\n</record>\n", 3u) ;
	}
	BOOST_AUTO_TEST_CASE( creator_tag_in_text_does_not_join_records )
	{
		check_records_after("<record>\n  <id>1</id>\n  <source><![CDATA[set <creator> here]]></source>\n"
			"  <trans><![CDATA[egg]]></trans>\n</record>\n", 3u) ;
	}
	BOOST_AUTO_TEST_CASE( old_file_with_unescaped_names_still_loads )
	{
		TestTempDir temp ;
		const char text[] =
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n<memory>\r\n<head>\r\n"
			"<creator>Smith & Co <x></creator>\r\n<num_records>1</num_records>\r\n</head>\r\n\r\n"
			"<records>\r\n<record>\n  <id>1</id>\n  <source><![CDATA[spam]]></source>\n  <trans><![CDATA[egg]]></trans>\n"
			"  <creator>A & B <c></creator>\n  <modified_by>&amp; Co</modified_by>\n</record>\n</records>\r\n</memory>" ;
		const CString path = temp.write_file(_T("old.ftm"), text, sizeof(text) - 1) ;

		memory_local mem(app_props::get_props()) ;
		BOOST_REQUIRE(mem.load(path)) ;
		BOOST_REQUIRE_EQUAL(1u, mem.size()) ;
		BOOST_CHECK_EQUAL("Smith & Co <x>", string2string(mem.get_memory_info()->get_creator())) ;
		BOOST_CHECK_EQUAL("A & B <c>", string2string(mem.get_record_at(0)->get_creator())) ;
		BOOST_CHECK_EQUAL("&amp; Co", string2string(mem.get_record_at(0)->get_modified_by())) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif
