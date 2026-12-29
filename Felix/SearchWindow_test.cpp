#include "StdAfx.h"
#include "SearchWindow.h"
#include "element_wrapper_fake.h"
#include "record_local.h"
#include "memory_local.h"
#include "action_delete_entry.h"
#include "action_delete_matches.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>

#include "document_wrapper_fake.h"
#include "felix_model_fake.h"
#include "frame_listener_fake.h"
#include "memory_remote.h"
#include "fake_transport.h"
#include "string_logger.h"


BOOST_AUTO_TEST_SUITE( TestCSearchWindow )

	using namespace mem_engine ;
	using namespace action;
	using namespace app_props ;

	memory_pointer add_controller(CSearchWindow &window, CString name1, CString name2)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		app_props::properties_memory props; 
		memory_pointer mem1 = model->add_memory() ;
		memory_pointer mem2 = model->add_memory() ;
		mem1->set_location(name1) ;
		mem2->set_location(name2) ;

		window.set_mem_controller(model) ;

		return mem1 ;
	}

	record_pointer add_record(memory_pointer &mem, string source, string trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(string2wstring(source)) ;
		rec->set_trans(string2wstring(trans)) ;
		mem->add_record(rec) ;
		return rec ;
	}

	// get_pos_arg
	BOOST_AUTO_TEST_CASE(get_pos_arg_back_1)
	{
		CSearchWindow window ;
		wstring url = L"c:\\foo\\bar\\1\\deletefilter" ;
		BOOST_CHECK_EQUAL(1u, window.get_pos_arg(url)) ;
	}
	BOOST_AUTO_TEST_CASE(get_pos_arg_forward_1)
	{
		CSearchWindow window ;
		wstring url = L"c:\\foo/bar/1/deletefilter" ;
		BOOST_CHECK_EQUAL(1u, window.get_pos_arg(url)) ;
	}
	BOOST_AUTO_TEST_CASE(get_pos_arg_forward_15)
	{
		CSearchWindow window ;
		wstring url = L"c:\\foo/bar/15/deletefilter" ;
		BOOST_CHECK_EQUAL(15, (int)window.get_pos_arg(url)) ;
	}

	// get_replace_matches_mem
	BOOST_AUTO_TEST_CASE(get_replace_matches_mem_0)
	{
		CSearchWindow window ;

		memory_pointer mem(new memory_local(get_props())) ;
		add_record(mem, "aaa", "bbb") ;
		wstring replace_from = L"source:xxx" ;
		search_match_container matches ;
		window.get_replace_matches_mem(mem, replace_from, matches) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE(get_replace_matches_mem_1)
	{
		CSearchWindow window ;
		memory_pointer mem(new memory_local(get_props())) ;
		add_record(mem, "aaa", "bbb") ;
		add_record(mem, "xxx", "yyy") ;
		wstring replace_from = L"source:xxx" ;
		search_match_container matches ;
		window.get_replace_matches_mem(mem, replace_from, matches) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}


	// url navigation
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense)
	{
		CSearchWindow window ;
		_bstr_t url = L"foo" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(1u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
	}
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_deleterecord)
	{
		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		search_match_ptr match = mem->make_match(rec) ;
		match->set_values_to_record() ;
		window.m_matches.push_back(match) ;

		window.m_search_runner.add_term(L"foo") ;
		_bstr_t url = L"/0/deleterecord" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(2u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "handle_deleterecord"); 
	}


	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_undodelete)
	{
		CSearchWindow window ;
		add_controller(window, L"foo", L"bar") ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec = add_record(mem, "foo", "bar") ;
		window.m_undo = undo_action_ptr(new ActionDeleteEntry(mem, rec)) ;

		_bstr_t url = L"/undodelete" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(3, (int)window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "handle_undodelete"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[2], "CSearchWindow::retrieve_and_show_matches"); 
	}

	
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_foo)
	{
		CSearchWindow window ;
		_bstr_t url = L"foo" ;
		BOOST_CHECK(window.OnBeforeNavigate2(url)) ;
	}
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_deleterecord)
	{
		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;

		search_match_ptr match = mem->make_match(rec) ;
		match->set_values_to_record() ;
		window.m_matches.push_back(match) ;

		window.m_search_runner.add_term(L"foo") ;
		_bstr_t url = L"/0/deleterecord" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
	}

	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_deleterecord_page_stays_same)
	{
		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;

		search_match_ptr match = mem->make_match(rec) ;
		match->set_values_to_record() ;
		for (int i = 0 ; i < 230 ; ++i)
		{
			window.m_matches.push_back(match) ;
		}
		window.m_current_match = 100 ;
		window.m_paginator.set_num_records(window.m_matches.size()) ;
		window.m_paginator.goto_page(10) ;
		BOOST_CHECK_EQUAL(10u, window.m_paginator.get_current_page()) ;

		window.m_search_runner.add_term(L"foo") ;
		_bstr_t url = L"/0/deleterecord" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(10u, window.m_paginator.get_current_page()) ;
	}


	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_undodelete)
	{
		CSearchWindow window ;
		add_controller(window, L"foo", L"bar") ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec = add_record(mem, "foo", "bar") ;
		window.m_undo = undo_action_ptr(new ActionDeleteEntry(mem, rec)) ;
		mem->erase(rec) ;

		_bstr_t url = L"/undodelete" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		BOOST_CHECK_EQUAL(L"foo", mem->get_record_at(0)->get_source_rich()) ;
	}

	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_pound)
	{
		CSearchWindow window ;
		_bstr_t url = L"foo#" ;
		BOOST_CHECK(! window.OnBeforeNavigate2(url)) ;
	}
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_save_results)
	{
		FrameListenerFake listener ;
		CSearchWindow window(&listener) ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/save_results" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(2u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "save_results"); 

		BOOST_CHECK_EQUAL(1u, listener.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(listener.m_sensing_variable[0], "save_memory_as"); 

	}

	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_delete_results)
	{
		FrameListenerFake listener ;
		CSearchWindow window(&listener) ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/delete_results" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(3u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "delete_results"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[2], "CSearchWindow::show_search_page"); 
	}
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_delete_results_message)
	{
		FrameListenerFake listener ;
		CSearchWindow window(&listener) ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/delete_results" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(window.m_message, L"Performed action [Delete Matches]. <a href=\"/start/undo\">Undo</a>"); 
	}
	//////////////////////////////////////////////////////////////////////////
	// Sense url nav for replace window
	//////////////////////////////////////////////////////////////////////////
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_gotoreplace)
	{
		CSearchWindow window ;
		add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/gotoreplace" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(3, (int)window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "handle_gotoreplace"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[2], "CSearchWindow::set_filterbox_text"); 
	}

	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_replace_find)
	{
		CSearchWindow window ;
		add_controller(window, L"foo", L"bar") ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/replace_find" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(2u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "handle_replace_find"); 
	}
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_replace_replace)
	{
		CSearchWindow window ;
		add_controller(window, L"foo", L"bar") ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/replace_replace" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(2u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
		BOOST_CHECK_EQUAL(window.m_sensing_variable[1], "handle_replace_replace"); 
	}
	BOOST_AUTO_TEST_CASE(test_OnBeforeNavigate2_sense_replace_all)
	{
		CSearchWindow window ;
		add_controller(window, L"foo", L"bar") ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		_bstr_t url = L"/replace_all" ;
		window.OnBeforeNavigate2(url) ;
		BOOST_CHECK_EQUAL(1u, window.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(window.m_sensing_variable[0], "CSearchWindow::OnBeforeNavigate2"); 
	}


	// handlers
	BOOST_AUTO_TEST_CASE(get_search_matches)
	{
		typedef std::vector<mem_engine::search_match_ptr> match_vec ;

		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		window.m_search_runner.add_term(L"foo") ;

		match_vec matches ;
		window.get_search_matches(matches) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;

		search_match_ptr match = matches[0] ;
		BOOST_CHECK_EQUAL(L"foo", match->get_record()->get_source_rich()) ;
	}
	BOOST_AUTO_TEST_CASE(handle_deleterecord)
	{
		typedef std::vector<mem_engine::search_match_ptr> match_vec ;

		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		window.m_search_runner.add_term(L"foo") ;

		window.get_search_matches(window.m_matches) ;
		BOOST_CHECK_EQUAL(1u, window.m_matches.size()) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;

		wstring url = L"/0/deleterecord" ;
		window.handle_deleterecord(window.get_doc3(), url) ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
	}

	BOOST_AUTO_TEST_CASE(handle_editrecord_page_stays_same)
	{
		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;

		search_match_ptr match = mem->make_match(rec) ;
		match->set_values_to_record() ;
		for (int i = 0 ; i < 130 ; ++i)
		{
			window.m_matches.push_back(match) ;
		}
		window.m_current_match = 50 ;
		window.m_paginator.set_num_records(window.m_matches.size()) ;
		window.m_paginator.goto_page(5) ;
		BOOST_CHECK_EQUAL(5u, window.m_paginator.get_current_page()) ;

		window.m_search_runner.add_term(L"foo") ;
		wstring url = L"/0/editrecord" ;
		window.handle_editrecord(window.get_doc3(), url) ;
		BOOST_CHECK_EQUAL(5u, window.m_paginator.get_current_page()) ;
	}


	BOOST_AUTO_TEST_CASE(delete_record)
	{
		typedef std::vector<mem_engine::search_match_ptr> match_vec ;

		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		window.m_search_runner.add_term(L"foo") ;

		match_vec matches_before ;
		window.get_search_matches(matches_before) ;
		BOOST_CHECK_EQUAL(1u, matches_before.size()) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;

		window.delete_record(matches_before[0]) ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE(delete_record_message)
	{
		typedef std::vector<mem_engine::search_match_ptr> match_vec ;

		CSearchWindow window ;
		memory_pointer mem = add_controller(window, L"foo", L"bar") ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		window.m_search_runner.add_term(L"foo") ;

		match_vec matches_before ;
		window.get_search_matches(matches_before) ;
		BOOST_CHECK_EQUAL(1u, matches_before.size()) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;

		window.delete_record(matches_before[0]) ;

		BOOST_CHECK_EQUAL(window.m_message, L"Deleted record (<a href=\"/undodelete\">Undo</a>)"); 
	}


BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( test_perform_replace )

	using namespace mem_engine ;
		// perform_replace
	BOOST_AUTO_TEST_CASE(source_spam_to_ham)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"spam") ;

		doc3_wrapper_fake *wrapper = new doc3_wrapper_fake() ;
		// replace stuff
		element_wrapper_ptr replacefrom_box(new element_wrapper_fake()) ;
		replacefrom_box->set_attribute(L"value", L"source:spam") ;
		element_wrapper_ptr replaceto_box(new element_wrapper_fake()) ;
		replaceto_box->set_attribute(L"value", L"ham") ;

		wrapper->add_element(L"replacefrom", replacefrom_box) ;
		wrapper->add_element(L"replaceto", replaceto_box) ;

		CSearchWindow window ;
		window.perform_replace(doc3_wrapper_ptr(wrapper), rec) ;

		BOOST_CHECK_EQUAL(L"ham", rec->get_source_rich()) ;
		BOOST_CHECK_EQUAL(L"spam", rec->get_trans_rich()) ;
	}
	BOOST_AUTO_TEST_CASE(trans_spam_to_ham)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"spam") ;

		doc3_wrapper_fake *wrapper = new doc3_wrapper_fake() ;
		// replace stuff
		element_wrapper_ptr replacefrom_box(new element_wrapper_fake()) ;
		replacefrom_box->set_attribute(L"value", L"trans:spam") ;
		element_wrapper_ptr replaceto_box(new element_wrapper_fake()) ;
		replaceto_box->set_attribute(L"value", L"ham") ;

		wrapper->add_element(L"replacefrom", replacefrom_box) ;
		wrapper->add_element(L"replaceto", replaceto_box) ;

		CSearchWindow window ;
		window.perform_replace(doc3_wrapper_ptr(wrapper), rec) ;

		BOOST_CHECK_EQUAL(L"spam", rec->get_source_rich()) ;
		BOOST_CHECK_EQUAL(L"ham", rec->get_trans_rich()) ;
	}
	BOOST_AUTO_TEST_CASE(both_spam_to_ham)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"spam") ;

		doc3_wrapper_fake *wrapper = new doc3_wrapper_fake() ;
		// replace stuff
		element_wrapper_ptr replacefrom_box(new element_wrapper_fake()) ;
		replacefrom_box->set_attribute(L"value", L"spam") ;
		element_wrapper_ptr replaceto_box(new element_wrapper_fake()) ;
		replaceto_box->set_attribute(L"value", L"ham") ;

		wrapper->add_element(L"replacefrom", replacefrom_box) ;
		wrapper->add_element(L"replaceto", replaceto_box) ;

		CSearchWindow window ;
		window.perform_replace(doc3_wrapper_ptr(wrapper), rec) ;

		BOOST_CHECK_EQUAL(L"ham", rec->get_source_rich()) ;
		BOOST_CHECK_EQUAL(L"ham", rec->get_trans_rich()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// handle_replace_all
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( test_handle_replace_all )

	using namespace mem_engine;


	memory_pointer add_controller(CSearchWindow &window, CString name1, CString name2)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		app_props::properties_memory props; 
		memory_pointer mem1 = model->add_memory() ;
		memory_pointer mem2 = model->add_memory() ;
		mem1->set_location(name1) ;
		mem2->set_location(name2) ;

		window.set_mem_controller(model) ;

		return mem1 ;
	}

	doc3_wrapper_ptr make_doc(wstring from, wstring to)
	{
		element_wrapper_ptr filterbox(new element_wrapper_fake()) ;
		element_wrapper_ptr replacelinks(new element_wrapper_fake()) ;
		element_wrapper_ptr searchresults(new element_wrapper_fake()) ;

		element_wrapper_ptr replacefrom(new element_wrapper_fake()) ;
		element_wrapper_ptr replaceto(new element_wrapper_fake()) ;

		replacefrom->set_attribute(L"value",from) ;
		replaceto->set_attribute(L"value", to) ;

		doc3_wrapper_fake *wrapper = new doc3_wrapper_fake() ;
		wrapper->add_element(L"filterbox", filterbox) ;
		wrapper->add_element(L"replacelinks", replacelinks) ;
		wrapper->add_element(L"searchresults", searchresults) ;
		wrapper->add_element(L"replacefrom", replacefrom) ;
		wrapper->add_element(L"replaceto", replaceto) ;

		return doc3_wrapper_ptr(wrapper) ;
	}

	record_pointer add_rec(memory_pointer mem, wstring source, wstring trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(source) ;
		rec->set_trans(trans) ;
		mem->add_record(rec) ;
		return rec ;
	}

	BOOST_AUTO_TEST_CASE(result_empty_mems)
	{
		auto wrapped = make_doc(L"spam", L"ham") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"foo", L"bar") ;

		wstring text = L"{$result}" ;
		window.handle_replace_all(wrapped, text, L"") ;

		wstring expected = L"None" ;

		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"searchresults")->get_inner_text(), expected) ;
		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"filterbox")->get_inner_text(), L"") ;
	}
	BOOST_AUTO_TEST_CASE(result_none_found)
	{
		auto wrapped = make_doc(L"aaa", L"bbb") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		add_rec(mem, L"xxx", L"xxx") ;

		wstring text = L"{$result}" ;
		window.handle_replace_all(wrapped, text, L"") ;

		wstring expected = L"None" ;

		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"searchresults")->get_inner_text(), expected) ;
		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"filterbox")->get_inner_text(), L"") ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE(one_match_one_record)
	{
		auto wrapped = make_doc(L"xxx", L"yyy") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		add_rec(mem, L"xxx", L"xxx") ;

		wstring text = L"{$result}" ;
		window.handle_replace_all(wrapped, text, L"") ;

		wstring expected = L"None" ;

		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"searchresults")->get_inner_text(), expected) ;
		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"filterbox")->get_inner_text(), L"") ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		record_pointer rec = mem->get_record_at(0) ;
		BOOST_CHECK_EQUAL(rec->get_source_plain(), wstring(L"yyy")) ;
		BOOST_CHECK_EQUAL(rec->get_trans_rich(), wstring(L"yyy")) ;
	}
	BOOST_AUTO_TEST_CASE(one_match_one_record_created)
	{
		auto wrapped = make_doc(L"created:", L"1990/11/12 07:10") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		add_rec(mem, L"xxx", L"xxx") ;

		wstring text = L"{$result}" ;
		window.handle_replace_all(wrapped, text, L"") ;

		wstring expected = L"None" ;

		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"searchresults")->get_inner_text(), expected) ;
		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"filterbox")->get_inner_text(), L"") ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		record_pointer rec = mem->get_record_at(0) ;
		BOOST_CHECK_EQUAL(rec->get_created().wYear, 1990) ;
	}
	BOOST_AUTO_TEST_CASE(created_with_filter)
	{
		auto wrapped = make_doc(L"created:", L"2000/11/12 07:10") ;
		CSearchWindow window ;
		window.m_search_runner.add_term(L"xxx") ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		add_rec(mem, L"xxx", L"xxx") ;

		wstring text = L"{$result}" ;
		window.handle_replace_all(wrapped, text, L"") ;

		wstring expected = L"None" ;

		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"searchresults")->get_inner_text(), expected) ;
		BOOST_CHECK_EQUAL(wrapped->get_element_by_id(L"filterbox")->get_inner_text(), L"") ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		record_pointer rec = mem->get_record_at(0) ;
		BOOST_CHECK_EQUAL(rec->get_created().wYear, 2000) ;
	}
	// #24: created-by:* replaces every record's creator through Replace All
	BOOST_AUTO_TEST_CASE(created_by_asterisk_replace_all)
	{
		auto wrapped = make_doc(L"created-by:*", L"Carol") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		add_rec(mem, L"aaa", L"aaa")->set_creator(L"Alice") ;
		add_rec(mem, L"bbb", L"bbb")->set_creator(L"Bob") ;

		window.handle_replace_all(wrapped, L"{$message}", L"") ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK_EQUAL(L"Carol", mem->get_record_at(0)->get_creator()) ;
		BOOST_CHECK_EQUAL(L"Carol", mem->get_record_at(1)->get_creator()) ;
	}
	// #25: an invalid reliability is rejected and the record is unchanged
	BOOST_AUTO_TEST_CASE(invalid_reliability_rejected)
	{
		auto wrapped = make_doc(L"reliability:", L"abc") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		add_rec(mem, L"aaa", L"aaa")->set_reliability(4) ;

		window.handle_replace_all(wrapped, L"{$message}", L"") ;

		BOOST_CHECK_EQUAL(4, (int)mem->get_record_at(0)->get_reliability()) ;
		const wstring message = wrapped->get_element_by_id(L"searchresults")->get_inner_text() ;
		BOOST_CHECK(message.find(L"abc") != wstring::npos) ;
		BOOST_CHECK(message.find(L"reliability") != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE(invalid_date_rejected)
	{
		auto wrapped = make_doc(L"created:", L"2026-02-30") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		record_pointer rec = add_rec(mem, L"aaa", L"aaa") ;
		rec->set_created(misc_wrappers::date(2001, 3, 4)) ;

		window.handle_replace_all(wrapped, L"{$message}", L"") ;

		BOOST_CHECK_EQUAL(2001, mem->get_record_at(0)->get_created().wYear) ;
	}
	// #40: the preview shows the record the commit saves
	BOOST_AUTO_TEST_CASE(preview_matches_commit)
	{
		auto wrapped = make_doc(L"source:aaa", L"ccc") ;
		CSearchWindow window ;

		memory_pointer mem = add_controller(window, L"mem1", L"mem2") ;
		record_pointer rec = add_rec(mem, L"aaa", L"bbb") ;
		rec->set_creator(L"Alice") ;
		rec->set_modified_by(L"Bob") ;

		record_pointer preview = window.make_replace_preview(wrapped, rec) ;

		search_match_ptr match = mem->make_match(rec) ;
		window.replace_in_memory(match, L"source:aaa", L"ccc") ;
		record_pointer committed = mem->get_record_at(0) ;

		BOOST_CHECK_EQUAL(L"Alice", preview->get_creator()) ;
		BOOST_CHECK_EQUAL(committed->get_creator(), preview->get_creator()) ;
		BOOST_CHECK_EQUAL(committed->get_modified_by(), preview->get_modified_by()) ;
		BOOST_CHECK_EQUAL(committed->get_source_rich(), preview->get_source_rich()) ;
		BOOST_CHECK_EQUAL(committed->get_trans_rich(), preview->get_trans_rich()) ;
		BOOST_CHECK_EQUAL(committed->get_context_rich(), preview->get_context_rich()) ;
		BOOST_CHECK_EQUAL(committed->get_reliability(), preview->get_reliability()) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #111: Find and Replace on the Replace page
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( test_replace_page_find_replace )

	using namespace mem_engine;

	struct replace_page
	{
		CSearchWindow window ;
		memory_pointer mem ;
		doc3_wrapper_ptr doc ;

		replace_page(LPCWSTR from, LPCWSTR to) : doc(get_fake_search_doc())
		{
			model_iface_ptr model(new FelixModelInterfaceFake) ;
			mem = model->add_memory() ;
			mem->set_location(L"mem1") ;
			window.set_mem_controller(model) ;
			doc->get_element_by_id(L"replacefrom")->set_attribute(L"value", from) ;
			doc->get_element_by_id(L"replaceto")->set_attribute(L"value", to) ;
		}
		record_pointer add(LPCWSTR source, LPCWSTR trans)
		{
			record_pointer rec(new record_local) ;
			rec->set_source(source) ;
			rec->set_trans(trans) ;
			mem->add_record(rec) ;
			return rec ;
		}
		void find() { window.handle_replace_find(doc) ; }
		void replace() { window.handle_replace_replace(doc) ; }
		wstring page()
		{
			return doc->get_element_by_id(L"searchresults")->get_inner_text() ;
		}
		bool shows(const wstring &text)
		{
			return page().find(text) != wstring::npos ;
		}
		// The source in the "Now" column, or empty if no match is shown.
		wstring shown_source()
		{
			const wstring text = page() ;
			size_t pos = text.find(L"<th>Source</th>") ;
			if (pos == wstring::npos)
			{
				return wstring() ;
			}
			pos = text.find(L"<td>", pos) ;
			const size_t end = text.find(L"</td>", pos) ;
			return boost::trim_copy(text.substr(pos + 4, end - pos - 4)) ;
		}
		// The sources of all records, sorted.
		std::vector<wstring> sources()
		{
			std::vector<wstring> result ;
			for (size_t i = 0 ; i < mem->size() ; ++i)
			{
				result.push_back(mem->get_record_at(i)->get_source_plain()) ;
			}
			std::sort(result.begin(), result.end()) ;
			return result ;
		}
		bool has_source(const wstring &source)
		{
			const std::vector<wstring> all = sources() ;
			return std::find(all.begin(), all.end(), source) != all.end() ;
		}
	} ;

	wstring no_more_matches()
	{
		return R2WSTR(IDS_REPLACE_NO_MORE_MATCHES) ;
	}

	// The issue's steps: after the last match, Find says so, then starts again at the first.
	BOOST_AUTO_TEST_CASE( find_past_last_then_first )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;

		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 2 of 2")) ;
		fix.find() ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		BOOST_CHECK(fix.shown_source().empty()) ;
		BOOST_CHECK(! fix.shows(R2WSTR(IDS_NO_MATCHES))) ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
	}
	BOOST_AUTO_TEST_CASE( find_one_match_twice_past_end )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;

		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;
		fix.find() ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;
	}
	BOOST_AUTO_TEST_CASE( find_no_match_says_no_matches )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"lion", L"t1") ;

		fix.find() ;
		BOOST_CHECK(fix.shows(R2WSTR(IDS_NO_MATCHES))) ;
		BOOST_CHECK(! fix.shows(no_more_matches())) ;
		BOOST_CHECK(fix.shown_source().empty()) ;
	}
	// Replace on the only match changes it.
	BOOST_AUTO_TEST_CASE( replace_only_match )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;

		fix.find() ;
		BOOST_CHECK_EQUAL(fix.shown_source(), L"hippo one") ;
		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"zebra one")) ;
		BOOST_CHECK(! fix.has_source(L"hippo one")) ;
		BOOST_CHECK(fix.shown_source().empty()) ;
	}
	// Three matches that stop matching: each Replace changes the record shown, and shows one not yet changed.
	BOOST_AUTO_TEST_CASE( replace_three_that_stop_matching )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;
		fix.add(L"hippo three", L"t3") ;

		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 3")) ;
		for (int i = 0 ; i < 3 ; ++i)
		{
			const wstring shown = fix.shown_source() ;
			BOOST_REQUIRE(boost::starts_with(shown, L"hippo ")) ;
			fix.replace() ;
			BOOST_CHECK(! fix.has_source(shown)) ;
			BOOST_CHECK(fix.has_source(L"zebra " + shown.substr(6))) ;
			const wstring next = fix.shown_source() ;
			BOOST_CHECK(next.empty() || boost::starts_with(next, L"hippo ")) ;
			if (i < 2)
			{
				BOOST_CHECK(fix.shows(L"Match 1 of " + int2wstring(2 - i))) ;
			}
		}
		BOOST_CHECK(fix.shown_source().empty()) ;
		std::vector<wstring> expected ;
		expected.push_back(L"zebra one") ;
		expected.push_back(L"zebra three") ;
		expected.push_back(L"zebra two") ;
		BOOST_CHECK(fix.sources() == expected) ;
	}
	// Records that still match after Replace: Replace moves on to the next one, and changes the last one.
	BOOST_AUTO_TEST_CASE( replace_two_that_still_match )
	{
		replace_page fix(L"hippo", L"hippopotamus") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;

		fix.find() ;
		const wstring first = fix.shown_source() ;
		BOOST_REQUIRE(! first.empty()) ;
		fix.replace() ;
		BOOST_CHECK(fix.has_source(L"hippopotamus " + first.substr(6))) ;
		const wstring second = fix.shown_source() ;
		BOOST_REQUIRE(boost::starts_with(second, L"hippo ")) ;
		BOOST_CHECK(second != first) ;
		// the replaced record still matches, so it is still counted
		BOOST_CHECK(fix.shows(L" of 2")) ;

		fix.replace() ;
		std::vector<wstring> expected ;
		expected.push_back(L"hippopotamus one") ;
		expected.push_back(L"hippopotamus two") ;
		BOOST_CHECK(fix.sources() == expected) ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		BOOST_CHECK(fix.shown_source().empty()) ;

		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
	}
	// Replace on the last of three matches, reached with Find.
	BOOST_AUTO_TEST_CASE( replace_last_of_three )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;
		fix.add(L"hippo three", L"t3") ;

		fix.find() ;
		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 3 of 3")) ;
		const wstring last = fix.shown_source() ;
		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"zebra " + last.substr(6))) ;
		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
	}
	// Replace on the last match, when the record still matches afterwards: the end, not the same record again.
	BOOST_AUTO_TEST_CASE( replace_last_that_still_matches )
	{
		replace_page fix(L"hippo", L"hippopotamus") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;
		fix.add(L"hippo three", L"t3") ;

		fix.find() ;
		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 3 of 3")) ;
		const wstring last = fix.shown_source() ;
		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"hippopotamus " + last.substr(6))) ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		BOOST_CHECK(fix.shown_source().empty()) ;
	}
	// A rejected value leaves the record as it was, and moves on.
	BOOST_AUTO_TEST_CASE( replace_rejected_value )
	{
		replace_page fix(L"reliability:", L"abc") ;
		fix.add(L"hippo one", L"t1")->set_reliability(4) ;
		fix.add(L"hippo two", L"t2")->set_reliability(4) ;

		fix.find() ;
		const wstring first = fix.shown_source() ;
		fix.replace() ;

		BOOST_CHECK_EQUAL(4, (int)fix.mem->get_record_at(0)->get_reliability()) ;
		BOOST_CHECK_EQUAL(4, (int)fix.mem->get_record_at(1)->get_reliability()) ;
		BOOST_CHECK(fix.shows(L"abc")) ;
		BOOST_CHECK(fix.shows(L"Match 2 of 2")) ;
		BOOST_CHECK(fix.shown_source() != first) ;
	}
	// Replace changes nothing when no match is shown.
	BOOST_AUTO_TEST_CASE( replace_before_find )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;

		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"hippo one")) ;
	}
	BOOST_AUTO_TEST_CASE( replace_after_end )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;

		fix.find() ;
		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"hippo one")) ;
		BOOST_CHECK(fix.has_source(L"hippo two")) ;
	}
	BOOST_AUTO_TEST_CASE( replace_after_replace_all )
	{
		replace_page fix(L"hippo", L"hippopotamus") ;
		fix.add(L"hippo one", L"t1") ;

		fix.find() ;
		fix.window.handle_replace_all(fix.doc, L"{$message}", L"") ;
		BOOST_CHECK(fix.has_source(L"hippopotamus one")) ;
		const wstring page = fix.page() ;
		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"hippopotamus one")) ;
		BOOST_CHECK_EQUAL(1u, fix.mem->size()) ;
		// the page Replace All left is still there
		BOOST_CHECK(fix.page() == page) ;
	}
	BOOST_AUTO_TEST_CASE( replace_after_reopening_page )
	{
		replace_page fix(L"hippo", L"zebra") ;
		fix.add(L"hippo one", L"t1") ;

		fix.find() ;
		fix.window.OnBeforeNavigate2(L"gotoreplace") ;
		fix.replace() ;

		BOOST_CHECK(fix.has_source(L"hippo one")) ;
	}

	// App check s39 (D2): changing the From text without New Search starts
	// Find again at the first match, instead of keeping the old position.
	void set_from(replace_page &fix, LPCWSTR from)
	{
		fix.doc->get_element_by_id(L"replacefrom")->set_attribute(L"value", from) ;
	}
	void add_fruit(replace_page &fix)
	{
		fix.add(L"apple one", L"t1") ;
		fix.add(L"apple two", L"t2") ;
		fix.add(L"kiwi one", L"t3") ;
		fix.add(L"pear one", L"t4") ;
		fix.add(L"pear two", L"t5") ;
		fix.add(L"pear three", L"t6") ;
	}
	BOOST_AUTO_TEST_CASE( find_new_from_starts_at_first )
	{
		replace_page fix(L"apple", L"fig") ;
		add_fruit(fix) ;

		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
		set_from(fix, L"kiwi") ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;
		BOOST_CHECK_EQUAL(L"kiwi one", fix.shown_source()) ;
	}
	BOOST_AUTO_TEST_CASE( find_new_from_after_last_match )
	{
		replace_page fix(L"kiwi", L"fig") ;
		add_fruit(fix) ;

		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;
		set_from(fix, L"pear") ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 3")) ;
	}
	// The same From text keeps going through the matches.
	BOOST_AUTO_TEST_CASE( find_same_from_goes_on )
	{
		replace_page fix(L"pear", L"fig") ;
		add_fruit(fix) ;

		fix.find() ;
		set_from(fix, L"pear") ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 2 of 3")) ;
	}
	// A filter added on the Search page also starts Find again at the first match.
	BOOST_AUTO_TEST_CASE( find_new_filter_starts_at_first )
	{
		replace_page fix(L"pear", L"fig") ;
		add_fruit(fix) ;

		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 2 of 3")) ;
		fix.window.m_search_runner.add_term(L"source:t") ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
	}
	// #166: the records changed since the last Find, though the From text didn't
	BOOST_AUTO_TEST_CASE( find_after_the_memory_was_replaced_starts_at_first )
	{
		replace_page fix(L"source:aaa", L"ccc") ;
		fix.add(L"aaa", L"t0") ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;

		// as ClearMemories and three new records
		fix.mem->clear_memory() ;
		fix.add(L"aaa one", L"t1") ;
		fix.add(L"aaa two", L"t2") ;
		fix.add(L"aaa three", L"t3") ;
		fix.find() ;

		BOOST_CHECK(fix.shows(L"Match 1 of 3")) ;
	}
	// The records are compared, not their IDs: another record can have the old ID,
	// for example when one memory is closed and another loaded.
	BOOST_AUTO_TEST_CASE( find_after_another_record_has_the_old_id_starts_at_first )
	{
		replace_page fix(L"source:aaa", L"ccc") ;
		const size_t old_id = fix.add(L"aaa", L"t0")->get_id() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;

		fix.mem->clear_memory() ;
		fix.add(L"aaa new", L"t1")->set_id(old_id) ;
		fix.find() ;

		BOOST_CHECK(fix.shows(L"Match 1 of 1")) ;
	}
	// Replace's own change doesn't count: Find goes on from the match shown.
	BOOST_AUTO_TEST_CASE( find_after_replace_goes_on )
	{
		replace_page fix(L"hippo", L"hippopotamus") ;
		fix.add(L"hippo one", L"t1") ;
		fix.add(L"hippo two", L"t2") ;
		fix.add(L"hippo three", L"t3") ;

		fix.find() ;
		fix.replace() ;
		BOOST_CHECK(fix.shows(L"Match 2 of 3")) ;
		fix.find() ;

		BOOST_CHECK(fix.shows(L"Match 3 of 3")) ;
	}

	// Review of b7bc7a1: Replace after the From text or a filter changed,
	// without Find, changes no record and shows the first match, as Find would.
	BOOST_AUTO_TEST_CASE( replace_new_from_without_find )
	{
		replace_page fix(L"pear", L"fig") ;
		add_fruit(fix) ;
		const std::vector<wstring> before = fix.sources() ;

		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 2 of 3")) ;
		set_from(fix, L"p") ;
		fix.replace() ;

		BOOST_CHECK(fix.sources() == before) ;
		BOOST_CHECK(fix.shows(L"Match 1 of 5")) ;
		fix.replace() ;
		BOOST_CHECK(fix.sources() != before) ;
	}
	BOOST_AUTO_TEST_CASE( replace_new_filter_without_find )
	{
		replace_page fix(L"pear", L"fig") ;
		add_fruit(fix) ;
		const std::vector<wstring> before = fix.sources() ;

		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(L"Match 2 of 3")) ;
		fix.window.m_search_runner.add_term(L"source:t") ;
		fix.replace() ;

		BOOST_CHECK(fix.sources() == before) ;
		BOOST_CHECK(fix.shows(L"Match 1 of 2")) ;
	}
	// App check s39 (D3): past the last match, the page doesn't also say no records match.
	BOOST_AUTO_TEST_CASE( no_more_matches_without_no_records )
	{
		replace_page fix(L"kiwi", L"fig") ;
		add_fruit(fix) ;

		fix.find() ;
		fix.find() ;
		BOOST_CHECK(fix.shows(no_more_matches())) ;
		BOOST_CHECK(! fix.shows(L"No records match your criteria.")) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #26: an empty result says so
BOOST_AUTO_TEST_SUITE( test_results_message )

	BOOST_AUTO_TEST_CASE(no_matches_with_terms)
	{
		BOOST_CHECK_EQUAL(R2WSTR(IDS_NO_MATCHES), results_message(L"", 0, true)) ;
	}
	BOOST_AUTO_TEST_CASE(no_terms_no_message)
	{
		BOOST_CHECK(results_message(L"", 0, false).empty()) ;
	}
	BOOST_AUTO_TEST_CASE(matches_keep_message)
	{
		BOOST_CHECK_EQUAL(L"msg", results_message(L"msg", 2, true)) ;
	}
	BOOST_AUTO_TEST_CASE(message_and_no_matches)
	{
		BOOST_CHECK_EQUAL(L"msg " + R2WSTR(IDS_NO_MATCHES), results_message(L"msg", 0, true)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// stored dates that aren't real dates still render (#25)
BOOST_AUTO_TEST_SUITE( test_invalid_date_rendering )

	BOOST_AUTO_TEST_CASE(february_30_renders)
	{
		misc_wrappers::date bad(2026, 2, 30, 10, 5, 0) ;
		BOOST_CHECK_EQUAL(wstring(L"2026/02/30 10:05:00"), wstring(bad.get_date_time_string().c_str())) ;
	}

BOOST_AUTO_TEST_SUITE_END()


// The Search Memory window on a remote memory (step 12, defect F-B).
// Remote memories have no record list, so the window asks the server for
// candidates (concordance) and filters them with the search terms.
BOOST_AUTO_TEST_SUITE( test_search_window_remote )

	using namespace mem_engine ;
	typedef std::vector<mem_engine::search_match_ptr> match_vec ;

	namespace
	{
		http_response records_response(const std::string &records_json)
		{
			http_response r ;
			r.status = 200 ;
			r.body = "{\"records\":" + records_json + "}" ;
			return r ;
		}

		std::string field_of(const http_request &req)
		{
			return boost::json::value_to<std::string>(boost::json::parse(req.body).at("field")) ;
		}

		std::string query_of(const http_request &req)
		{
			return boost::json::value_to<std::string>(boost::json::parse(req.body).at("query")) ;
		}

		//! A Search window whose only memory is remote memory 1 of the
		//! contract fixtures, connected as the fixture user.
		struct remote_search_fixture
		{
			std::shared_ptr<FakeTransport> fake ;
			memory_remote *remote ;
			memory_pointer mem ;
			CSearchWindow window ;
			size_t connect_requests ;

			remote_search_fixture() :
				fake(FakeTransport::from_fixtures()),
				remote(new memory_remote(app_props::get_props(), .5, fake)),
				mem(remote)
			{
				remote->connect(L"http://localhost:8765/api/mems/1/", L"translator", L"translator-pass") ;
				connect_requests = fake->requests.size() ;
				model_iface_ptr model(new FelixModelInterfaceFake) ;
				model->insert_memory(mem) ;
				window.set_mem_controller(model) ;
			}

			//! The concordance requests sent since connecting.
			std::vector<http_request> concordance_requests() const
			{
				std::vector<http_request> found ;
				for (size_t i = connect_requests ; i < fake->requests.size() ; ++i)
				{
					if (FakeTransport::path_of(fake->requests[i].url) == "/api/v1/memories/1/concordance")
					{
						found.push_back(fake->requests[i]) ;
					}
				}
				return found ;
			}
		} ;
	}

	BOOST_FIXTURE_TEST_CASE( a_plain_term_searches_source_and_trans_on_the_server, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;	// source: nothing; trans: the concordance-trans fixture
		window.m_search_runner.add_term(L"please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 2u) ;
		BOOST_CHECK_EQUAL(field_of(sent[0]), "source") ;
		BOOST_CHECK_EQUAL(query_of(sent[0]), "please") ;
		BOOST_CHECK_EQUAL(field_of(sent[1]), "trans") ;
		BOOST_CHECK_EQUAL(query_of(sent[1]), "please") ;

		BOOST_REQUIRE_EQUAL(matches.size(), 3u) ;	// records 2, 3 and 9
		FOREACH(search_match_ptr match, matches)
		{
			BOOST_CHECK_EQUAL(match->get_memory_id(), mem->get_id()) ;
			BOOST_CHECK(match->get_memory_location() == L"Printer manual") ;
			BOOST_CHECK(match->get_markup()->GetTrans() == match->get_record()->get_trans_rich()) ;
		}
	}

	BOOST_FIXTURE_TEST_CASE( a_source_term_searches_only_the_source, remote_search_fixture )
	{
		// "source:用紙トレイ" (paper tray): the concordance-source fixture, records 1 and 9.
		window.m_search_runner.add_term(L"source:\x7528\x7d19\x30c8\x30ec\x30a4") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 1u) ;
		BOOST_CHECK_EQUAL(field_of(sent[0]), "source") ;
		BOOST_CHECK_EQUAL(matches.size(), 2u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_trans_term_searches_only_the_trans, remote_search_fixture )
	{
		window.m_search_runner.add_term(L"trans:please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 1u) ;
		BOOST_CHECK_EQUAL(field_of(sent[0]), "trans") ;
		BOOST_CHECK_EQUAL(matches.size(), 3u) ;
	}

	BOOST_FIXTURE_TEST_CASE( every_term_filters_the_server_candidates, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;
		window.m_search_runner.add_term(L"turn") ;
		window.m_search_runner.add_term(L"please") ;
		window.m_search_runner.add_term(L"reliability-gt:1") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		BOOST_CHECK_EQUAL(concordance_requests().size(), 2u) ;	// only one text term goes to the server
		BOOST_REQUIRE_EQUAL(matches.size(), 1u) ;	// record 3, "Please turn on the printer."
		BOOST_CHECK_EQUAL(matches[0]->get_record()->get_id(), 3u) ;
	}

	BOOST_FIXTURE_TEST_CASE( the_longest_text_term_goes_to_the_server, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;
		window.m_search_runner.add_term(L"tray") ;
		window.m_search_runner.add_term(L"please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 2u) ;
		BOOST_CHECK_EQUAL(query_of(sent[0]), "please") ;
		BOOST_CHECK_EQUAL(query_of(sent[1]), "please") ;
		BOOST_REQUIRE_EQUAL(matches.size(), 1u) ;	// record 9, "Please check the paper tray."
		BOOST_CHECK_EQUAL(matches[0]->get_record()->get_id(), 9u) ;
	}

	BOOST_FIXTURE_TEST_CASE( of_two_terms_the_same_length_the_first_goes_to_the_server, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;
		fake->script(records_response("[]")) ;
		window.m_search_runner.add_term(L"tray") ;
		window.m_search_runner.add_term(L"turn") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 2u) ;
		BOOST_CHECK_EQUAL(query_of(sent[0]), "tray") ;
		BOOST_CHECK_EQUAL(query_of(sent[1]), "tray") ;
	}

	BOOST_FIXTURE_TEST_CASE( trailing_spaces_dont_make_a_term_longer, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;
		fake->script(records_response("[]")) ;
		window.m_search_runner.add_term(L"turn") ;
		window.m_search_runner.add_term(L"tray   ") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 2u) ;
		BOOST_CHECK_EQUAL(query_of(sent[0]), "turn") ;
		BOOST_CHECK_EQUAL(query_of(sent[1]), "turn") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_longer_tagged_term_beats_a_shorter_plain_one, remote_search_fixture )
	{
		window.m_search_runner.add_term(L"tray") ;
		window.m_search_runner.add_term(L"trans:please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 1u) ;
		BOOST_CHECK_EQUAL(field_of(sent[0]), "trans") ;
		BOOST_CHECK_EQUAL(query_of(sent[0]), "please") ;
		BOOST_CHECK_EQUAL(matches.size(), 1u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_term_the_server_cant_search_is_skipped_for_a_later_one, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;
		window.m_search_runner.add_term(L"trans:regex:^Please") ;
		window.m_search_runner.add_term(L"please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;

		const std::vector<http_request> sent = concordance_requests() ;
		BOOST_REQUIRE_EQUAL(sent.size(), 2u) ;
		BOOST_CHECK_EQUAL(query_of(sent[0]), "please") ;
		BOOST_CHECK_EQUAL(query_of(sent[1]), "please") ;
		BOOST_CHECK_EQUAL(matches.size(), 3u) ;	// the regex still filters: all three start with "Please"
	}

	BOOST_FIXTURE_TEST_CASE( a_mem_filter_naming_this_memory_still_asks_the_server, remote_search_fixture )
	{
		fake->script(records_response("[]")) ;
		window.m_search_runner.add_term(L"mem:printer") ;	// "Printer manual"
		window.m_search_runner.add_term(L"please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;
		BOOST_CHECK_EQUAL(concordance_requests().size(), 2u) ;
		BOOST_CHECK_EQUAL(matches.size(), 3u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_record_found_in_source_and_trans_is_shown_once, remote_search_fixture )
	{
		const std::string record = "[{\"id\":7,\"source\":\"spam\",\"trans\":\"spam\"}]" ;
		fake->script(records_response(record)) ;
		fake->script(records_response(record)) ;
		window.m_search_runner.add_term(L"spam") ;

		match_vec matches ;
		window.get_search_matches(matches) ;
		BOOST_CHECK_EQUAL(matches.size(), 1u) ;
	}

	BOOST_FIXTURE_TEST_CASE( tag_only_and_regex_only_terms_ask_the_server_nothing, remote_search_fixture )
	{
		// No v1 call lists a memory's records, and concordance has no regex.
		window.m_search_runner.add_term(L"reliability-gt:1") ;
		window.m_search_runner.add_term(L"regex:^Please") ;
		window.m_search_runner.add_term(L"source:*") ;

		match_vec matches ;
		window.get_search_matches(matches) ;
		BOOST_CHECK_EQUAL(concordance_requests().size(), 0u) ;
		BOOST_CHECK_EQUAL(matches.size(), 0u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_mem_filter_for_another_memory_asks_the_server_nothing, remote_search_fixture )
	{
		window.m_search_runner.add_term(L"mem:spam") ;
		window.m_search_runner.add_term(L"please") ;

		match_vec matches ;
		window.get_search_matches(matches) ;
		BOOST_CHECK_EQUAL(concordance_requests().size(), 0u) ;
		BOOST_CHECK_EQUAL(matches.size(), 0u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_server_search_gives_no_matches, remote_search_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next(L"WinHTTP: timed out") ;
		fake->fail_next(L"WinHTTP: timed out") ;
		window.m_search_runner.add_term(L"please") ;

		match_vec matches ;
		BOOST_CHECK_NO_THROW(window.get_search_matches(matches)) ;
		BOOST_CHECK_EQUAL(matches.size(), 0u) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
		BOOST_CHECK(log.has_text("WinHTTP: timed out")) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #136: Undo after another memory of the search was closed
BOOST_AUTO_TEST_SUITE( test_search_window_undo_closed_memory )

	using namespace mem_engine ;
	using namespace action ;

	BOOST_AUTO_TEST_CASE( undo_and_redo_links_skip_a_closed_memory )
	{
		CSearchWindow window ;
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		window.set_mem_controller(model) ;
		std::vector<search_match_ptr> matches ;
		std::vector<memory_pointer> mems ;
		for (int i = 0 ; i < 2 ; ++i)
		{
			memory_pointer mem = model->add_memory() ;
			mem->set_location(L"mem") ;
			record_pointer rec(new record_local) ;
			rec->set_source(L"pump") ;
			rec->set_trans(L"trans") ;
			mem->add_record(rec) ;
			mems.push_back(mem) ;
			matches.push_back(mem->make_match(rec)) ;
		}
		window.m_undo = undo_action_ptr(new ActionDeleteMatches(model, matches)) ;
		window.m_undo->redo() ;
		// the first match's memory
		model->get_memories()->remove_memory_by_id(mems[0]->get_id()) ;

		window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;

		BOOST_CHECK_EQUAL(1u, mems[1]->size()) ;
		BOOST_CHECK(window.m_message.find(L"/start/redo") != wstring::npos) ;

		window.OnBeforeNavigate2(_bstr_t(L"/start/redo")) ;

		BOOST_CHECK_EQUAL(0u, mems[1]->size()) ;
		BOOST_CHECK(window.m_message.find(L"/start/undo") != wstring::npos) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
