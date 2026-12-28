/*!
	@brief Unit tests for CMainFrame class
	@author Ryan Ginstrom
 */

#include "StdAfx.h"
#include "MemoryWindowFrame.h"
#include "preferences_tools.h"
#include "reg_msg_filter.h"
#include "record_local.h"
#include "memory_local.h"
#include "felix_factory.h"
#include "test_temp_dir.h"
#include "test_data_files.h"
#include "input_device_file.h"
#include <fstream>
#include <functional>

#ifdef UNIT_TEST
#include "view_interface_fake.h"
#include <boost/test/unit_test.hpp>

#define MAKE_TEST_FRAME(frame) frame_ptr frame = make_frame()
using namespace mem_engine ;

BOOST_AUTO_TEST_SUITE( TestCMainFrame )


	void add_record(frame_ptr frame, LPCWSTR source, LPCWSTR trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(wstring(source)) ;
		rec->set_trans(wstring(trans)) ;
		frame->add_record(rec) ;
	}

	search_match_ptr get_first_match(frame_ptr frame, search_query_params &params)
	{
		trans_match_container matches ;
		frame->get_matches(matches, params) ;

		trans_match_container::iterator pos = matches.begin() ;
		return *pos ;
	}

	/************************************************************************/
	/* tests start here                                                     */
	/************************************************************************/	



	// Tests for CMainFrame

	BOOST_AUTO_TEST_CASE( get_record_translation_standard)
	{
		MAKE_TEST_FRAME(frame) ;
		frame->m_props->m_mem_props.m_data.m_plaintext = FALSE ;

		record_pointer record(new record_local) ;
		record->set_trans(L"spam") ;

		wstring normalized = frame->get_record_translation(record) ;

		string expected = "spam" ;
		string actual = (LPCSTR)CStringA(normalized.c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK_EQUAL(1u, record->get_refcount()) ;
	}
	BOOST_AUTO_TEST_CASE( get_record_translation_plain)
	{
		MAKE_TEST_FRAME(frame) ;
		frame->m_props->m_mem_props.m_data.m_plaintext = TRUE ;

		record_pointer record(new record_local) ;
		record->set_trans(L"<bold>spam &lt; &amp; &gt; eggs</bold>") ;

		BOOST_CHECK_EQUAL(record->get_trans_plain(), L"spam < & > eggs") ;

		wstring normalized = frame->get_record_translation(record) ;

		string expected = "spam &lt; &amp; &gt; eggs" ;
		string actual = (LPCSTR)CStringA(normalized.c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}

	/************************************************************************/
	/* message tests                                                        */
	/************************************************************************/
	BOOST_AUTO_TEST_CASE( AddMessageFilter)
	{
		MAKE_TEST_FRAME(frame) ;

		try
		{
			CMessageLoop theLoop;
			_Module.AddMessageLoop(&theLoop);
			register_message_filter(frame.get()) ;
			_Module.RemoveMessageLoop();
			BOOST_CHECK(true) ;
		}
		catch (...)
		{
			BOOST_FAIL("Exception thrown while mucking about with message filter") ;
		}

	}

	BOOST_AUTO_TEST_CASE( toggle_markup)
	{
		MAKE_TEST_FRAME(frame) ;
		BOOL old_markup = frame->m_props->m_gen_props.m_data.m_show_markup ;

		WindowsMessage dummy ;

		frame->on_user_toggle_markup(dummy) ;

		BOOST_CHECK(old_markup != frame->m_props->m_gen_props.m_data.m_show_markup) ;

		frame->on_user_toggle_markup(dummy) ;

		BOOST_CHECK(old_markup == frame->m_props->m_gen_props.m_data.m_show_markup) ;
	}


	BOOST_AUTO_TEST_CASE(test_check_shell_execute_result_ok)
	{

		MAKE_TEST_FRAME(frame) ;
		CString path = L"c:\\foo" ;
		int result = 40 ;
		frame->check_shell_execute_result(result, path) ;
		BOOST_CHECK(true) ;
	}
	BOOST_AUTO_TEST_CASE(test_check_shell_execute_result_bad)
	{

		MAKE_TEST_FRAME(frame) ;
		CString path = L"c:\\foo" ;
		int result = 10 ;
		try
		{
			frame->check_shell_execute_result(result, path) ;
		}
		catch (except::CWinException&)
		{
			BOOST_CHECK(true) ;
			return ;
		}
		BOOST_FAIL("Should have thrown with bad result") ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// match lookup
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestCMainFrameMatchLookup )

	using namespace mem_engine;

	void add_record(frame_ptr frame, LPCWSTR source, LPCWSTR trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(wstring(source)) ;
		rec->set_trans(wstring(trans)) ;
		frame->add_record(rec) ;
		frame->get_memory_model()->get_first_memory()->set_minimum_score(50) ;
	}

	search_match_ptr get_first_match(frame_ptr frame, search_query_params &params)
	{
		trans_match_container matches ;
		frame->get_matches(matches, params) ;

		trans_match_container::iterator pos = matches.begin() ;
		return *pos ;
	}

	void add_gloss(frame_ptr frame, LPCWSTR source, LPCWSTR trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(wstring(source)) ;
		rec->set_trans(wstring(trans)) ;

		frame->get_glossary_window()->add_record(rec) ;
	}

	/************************************************************************/
	/* lookup                                                               */
	/************************************************************************/

	BOOST_AUTO_TEST_CASE( lookup_does_not_change_markup)
	{
		MAKE_TEST_FRAME(frame) ;
		BOOL old_markup = frame->m_props->m_gen_props.m_data.m_show_markup ;

		WindowsMessage dummy ;

		wstring query = L"spam" ;

		frame->lookup(query) ;
		BOOST_CHECK_EQUAL(frame->m_trans_matches.m_params.m_show_marking,
			!! old_markup) ;

		frame->on_user_toggle_markup(dummy) ;
		BOOST_CHECK(old_markup != frame->m_props->m_gen_props.m_data.m_show_markup) ;

		frame->lookup(query) ;
		BOOST_CHECK_EQUAL(frame->m_trans_matches.m_params.m_show_marking,
			! old_markup) ;

		frame->on_user_toggle_markup(dummy) ;

		BOOST_CHECK(old_markup == 	frame->m_props->m_gen_props.m_data.m_show_markup) ;
	}
	BOOST_AUTO_TEST_CASE(lookup_brackets)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"&lt;spam&gt;", L"foo") ;

		wstring query = L"&lt;spam&gt;" ;

		frame->lookup(query) ;
		BOOST_CHECK_EQUAL(1u, frame->m_trans_matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE(lookup_trans_brackets)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"source", L"&lt;trans&gt;") ;

		wstring query = L"&lt;trans&gt;" ;

		frame->lookup_trans(query) ;
		BOOST_CHECK_EQUAL(1u, frame->m_trans_matches.size()) ;
	}
	// MON[0]〜MON[6] of ScheduleNo1〜7
	BOOST_AUTO_TEST_CASE(lookup_naishi)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"MON[0]〜MON[6] of ScheduleNo1〜7", L"MON[0]〜MON[6] of ScheduleNo1〜7") ;

		wstring query = L"MON[0]〜MON[6] of ScheduleNo1〜7" ;

		frame->lookup(query) ;
		BOOST_CHECK_EQUAL(1u, frame->m_trans_matches.size()) ;
	}

	// match lookup stuff
	BOOST_AUTO_TEST_CASE( get_matches_size_0)
	{
		MAKE_TEST_FRAME(frame) ;

		search_query_params params ;
		params.m_rich_source = L"beans beans spam and eggs" ;
		params.m_source = L"beans beans spam and eggs" ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;

		BOOST_CHECK_EQUAL(0u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_size_1)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans spam and eggs" ;
		params.m_source = L"beans beans spam and eggs" ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_size_1_trans)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans spam and eggs" ;
		params.m_source = L"beans beans spam and eggs" ;

		search_match_ptr match = get_first_match(frame, params) ;
		CStringA actual = match->get_markup()->GetTrans().c_str() ;
		CStringA expected = "lovely plumage" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_size_1_trans_bold)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"beans beans spam and egg", L"lovely <b>plumage</b>") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans spam and eggs" ;
		params.m_source = L"beans beans spam and eggs" ;

		search_match_ptr match = get_first_match(frame, params) ;
		CStringA actual = match->get_markup()->GetTrans().c_str() ;
		CStringA expected = "lovely <b>plumage</b>" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_size_2)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;
		add_record(frame, L"sausage beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans spam and eggs" ;
		params.m_source = L"beans beans spam and eggs" ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;

		BOOST_CHECK_EQUAL(2u, matches.size()) ;
	}

	/************************************************************************/
	/* get_matches with number placement                                    */
	/************************************************************************/
	BOOST_AUTO_TEST_CASE( get_matches_placement_size_1)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans spam and eggs" ;
		params.m_source = L"beans beans spam and eggs" ;
		params.m_place_numbers = true ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;
		BOOST_CHECK_EQUAL(1u, matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_placement_size_2)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans and 2 eggs", L"beans and 2 eggs") ;

		search_query_params params ;
		params.m_rich_source = L"beans and 3 eggs" ;
		params.m_source = L"beans and 3 eggs" ;
		params.m_place_numbers = true ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;
	}

	BOOST_AUTO_TEST_CASE( get_matches_placement_eating_numbers)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"5. bar", L"5. bar") ;

		search_query_params params ;
		params.m_rich_source = L"3.foo bar" ;
		params.m_source = L"3.foo bar" ;
		params.m_place_numbers = true ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;

		search_match_ptr match = *matches.begin() ;
		string actual = (LPCSTR)CStringA(match->get_record()->get_trans_plain().c_str()) ;
		string expected = "3. bar" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
		double actualscore = match->get_score() ;
		double expectedscore = 6.0 / 9.0 ;
		BOOST_CHECK_CLOSE(expectedscore, actualscore, 0.01) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_placement_eating_numbers_flipped_trans)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"５．IP感じ", L"５．IP感じ") ;

		search_query_params params ;
		params.m_rich_source = L"３．感じ" ;
		params.m_source = L"３．感じ" ;
		params.m_place_numbers = true ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;

		search_match_ptr match = *matches.begin() ;

		wstring actualtrans = match->get_record()->get_trans_plain() ;
		wstring expectedtrans = L"３．IP感じ" ;
		BOOST_CHECK_EQUAL(expectedtrans, actualtrans) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_placement_eating_numbers_flipped_source)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"５．IP感じ", L"５．IP感じ") ;

		search_query_params params ;
		params.m_rich_source = L"３．感じ" ;
		params.m_source = L"３．感じ" ;
		params.m_place_numbers = true ;

		search_match_ptr match = get_first_match(frame, params) ;

		wstring actualsource = match->get_record()->get_source_plain() ;
		wstring expectedsource = L"５．IP感じ" ;
		BOOST_CHECK_EQUAL(expectedsource, actualsource) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_placement_eating_numbers_flipped_marked_source)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"５．IP感じ", L"５．IP感じ") ;

		search_query_params params ;
		params.m_rich_source = L"３．感じ" ;
		params.m_source = L"３．感じ" ;
		params.m_place_numbers = true ;

		search_match_ptr match = get_first_match(frame, params) ;

		wstring actualsource = match->get_markup()->GetSource() ;
		wstring expectedsource = L"<span class=\"placement\">３．</span><span class=\"nomatch\">IP</span>感じ" ;
		BOOST_CHECK_EQUAL(expectedsource, actualsource) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_placement_eating_numbers_flipped_score)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"５．IP感じ", L"５．IP感じ") ;

		search_query_params params ;
		params.m_rich_source = L"３．感じ" ;
		params.m_source = L"３．感じ" ;
		params.m_place_numbers = true ;

		search_match_ptr match = get_first_match(frame, params) ;

		double actualscore = match->get_score() ;
		double expectedscore = 2.0 / 3.0 ;
		BOOST_CHECK_CLOSE(expectedscore, actualscore, 0.01) ;
	}

	/************************************************************************/
	/* get_matches with gloss placement                                     */
	/************************************************************************/
	BOOST_AUTO_TEST_CASE( get_matches_gloss_placement_size_2)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"bbb aaa bbb", L"zzz xxx zzz") ;
		add_gloss(frame, L"aaa", L"xxx") ;
		add_gloss(frame, L"ccc", L"yyy") ;

		search_query_params params ;
		params.m_rich_source = L"bbb ccc bbb" ;
		params.m_source = L"bbb ccc bbb" ;
		params.m_place_numbers = false ;
		params.m_place_gloss = true ;
		frame->get_properties()->m_mem_props.m_data.m_place_gloss = TRUE ;

		trans_match_container matches ;
		frame->get_matches(matches, params) ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;
		search_match_ptr first = *matches.begin() ;
		record_pointer rec = first->get_record() ;
		wstring expected_source = L"bbb ccc bbb" ;
		wstring expected_trans = L"zzz yyy zzz" ;
		BOOST_CHECK_EQUAL(rec->get_source_rich(), expected_source) ;
		BOOST_CHECK_EQUAL(rec->get_trans_rich(), expected_trans) ;
		BOOST_CHECK(first->get_score() > .9) ;
	}


	/************************************************************************/
	/* get_matches with markup                                              */
	/************************************************************************/
	BOOST_AUTO_TEST_CASE( get_matches_markup)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = "beans beans <span class=\"nomatch\">sp</span>am and egg" ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_query)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = "beans beans <span class=\"nomatch\">h</span>am and egg" ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_twice)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = CStringA(match->get_markup()->GetSource().c_str()) ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_query_twice)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = CStringA(match->get_markup()->GetQuery().c_str()) ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_word_algo)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;
		params.m_match_algo = IDC_ALGO_WORD ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = "beans beans <span class=\"nomatch\">spam</span> and egg" ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_word_algo_query)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;
		params.m_match_algo = IDC_ALGO_WORD ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = "beans beans <span class=\"nomatch\">ham</span> and egg" ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_word_algo_twice)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;
		params.m_match_algo = IDC_ALGO_WORD ;

		search_match_ptr match = get_first_match(frame, params) ;

		string first_time = CStringA(match->get_markup()->GetSource().c_str()) ;
		string second_time = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(first_time, second_time) ;
	}
	BOOST_AUTO_TEST_CASE( get_matches_markup_word_algo_query_twice)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"beans beans spam and egg", L"lovely plumage") ;

		search_query_params params ;
		params.m_rich_source = L"beans beans ham and egg" ;
		params.m_source = L"beans beans ham and egg" ;
		params.m_match_algo = IDC_ALGO_WORD ;

		search_match_ptr match = get_first_match(frame, params) ;

		string first_time = CStringA(match->get_markup()->GetQuery().c_str()) ;
		string second_time = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(first_time, second_time) ;
	}

	// recalculate_match
	BOOST_AUTO_TEST_CASE( recalculate_source)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"aabbcc", L"112233") ;

		search_query_params params ;
		params.m_rich_source = L"aaddcc" ;
		params.m_source = L"aaddcc" ;
		params.m_match_algo = IDC_ALGO_CHAR ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = "aa<span class=\"nomatch\">bb</span>cc" ;

		frame->recalculate_match(match, params) ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( recalculate_query)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"aabbcc", L"112233") ;

		search_query_params params ;
		params.m_rich_source = L"aaddcc" ;
		params.m_source = L"aaddcc" ;
		params.m_match_algo = IDC_ALGO_CHAR ;

		search_match_ptr match = get_first_match(frame, params) ;

		string expected = "aa<span class=\"nomatch\">dd</span>cc" ;

		frame->recalculate_match(match, params) ;
		string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( recalculate_source_trans_lookup)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"aabbcc", L"112233") ;

		search_query_params params ;
		params.m_rich_source = L"11aa33" ;
		params.m_source = L"11aa33" ;
		params.m_match_algo = IDC_ALGO_CHAR ;

		frame->lookup_trans(params.m_rich_source) ;
		search_match_ptr match = frame->m_trans_matches.at(0) ;
		frame->m_model->set_reverse_lookup(true) ;
		frame->recalculate_match(match, params) ;

		string expected = "aabbcc" ;
		string actual = CStringA(match->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( recalculate_trans_trans_lookup)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"aabbcc", L"112233") ;

		search_query_params params ;
		params.m_rich_source = L"11aa33" ;
		params.m_source = L"11aa33" ;
		params.m_match_algo = IDC_ALGO_CHAR ;

		frame->lookup_trans(params.m_rich_source) ;
		search_match_ptr match = frame->m_trans_matches.at(0) ;
		frame->m_model->set_reverse_lookup(true) ;
		frame->recalculate_match(match, params) ;

		string expected = "11<span class=\"nomatch\">22</span>33" ;
		string actual = CStringA(match->get_markup()->GetTrans().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( recalculate_query_trans_lookup)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"aabbcc", L"112233") ;

		search_query_params params ;
		params.m_rich_source = L"11aa33" ;
		params.m_source = L"11aa33" ;
		params.m_match_algo = IDC_ALGO_CHAR ;

		frame->lookup_trans(params.m_rich_source) ;
		search_match_ptr match = frame->m_trans_matches.at(0) ;
		frame->m_model->set_reverse_lookup(true) ;
		frame->recalculate_match(match, params) ;

		wstring expected = L"11<span class=\"nomatch\">aa</span>33" ;
		wstring actual = match->get_markup()->GetQuery() ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// correct translations
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestConnect )

	using namespace mem_engine;

	// review match
	BOOST_AUTO_TEST_CASE(add_null_mem)
	{
		MAKE_TEST_FRAME(frame) ;

		LRESULT res = frame->add_remote_memory(frame->m_model,
											   memory_pointer()) ;

		BOOST_CHECK_EQUAL(-1L, res) ;
		BOOST_CHECK_EQUAL(0u, frame->m_model->size()) ;
	}

	// review match
	BOOST_AUTO_TEST_CASE(add_ok_mem)
	{
		MAKE_TEST_FRAME(frame) ;

		LRESULT res = frame->add_remote_memory(frame->m_model,
												memory_pointer(new memory_local(frame->m_props))) ;

		BOOST_CHECK_EQUAL(0L, res) ;
		BOOST_CHECK_EQUAL(1u, frame->m_model->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// correct translations
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestCorrectTrans )

	using namespace mem_engine;

	// review match
	BOOST_AUTO_TEST_CASE(from_top_memory)
	{
		MAKE_TEST_FRAME(frame) ;

		memory_pointer mem2 = frame->m_model->add_memory() ;
		memory_pointer mem1 = frame->m_model->add_memory() ;

		record_pointer record(new record_local) ;
		search_match_ptr match = search_match_ptr(new search_match(record)) ;
		record->set_source(L"foo") ;
		record->set_trans(L"bar") ;
		mem1->add_record(record) ;
		match->set_memory_id(mem1->get_id()) ;
		frame->m_review_match = match ;
		frame->m_display_state = WindowListener::TRANS_REVIEW_STATE ;

		frame->correct_trans(L"corrected") ;

		wstring expected_trans = L"corrected" ;

		BOOST_CHECK_EQUAL(expected_trans, record->get_trans_rich()) ;
		BOOST_CHECK_EQUAL(0u, mem2->size()) ;
		BOOST_CHECK_EQUAL(1u, mem1->size()) ;

	}

	// review match
	BOOST_AUTO_TEST_CASE(from_bottom_memory)
	{
		MAKE_TEST_FRAME(frame) ;

		memory_pointer mem2 = frame->m_model->add_memory() ;
		memory_pointer mem1 = frame->m_model->add_memory() ;

		record_pointer record(new record_local) ;
		search_match_ptr match = search_match_ptr(new search_match(record)) ;
		record->set_source(L"foo") ;
		record->set_trans(L"bar") ;
		mem2->add_record(record) ;
		match->set_memory_id(mem2->get_id()) ;
		frame->m_review_match = match ;
		frame->m_display_state = WindowListener::TRANS_REVIEW_STATE ;

		frame->correct_trans(L"corrected") ;

		wstring expected_trans = L"corrected" ;

		BOOST_CHECK_EQUAL(expected_trans, record->get_trans_rich()) ;
		BOOST_CHECK_EQUAL(0u, mem1->size()) ;
		BOOST_CHECK_EQUAL(1u, mem2->size()) ;

	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// concordance
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestCMainFrameConcordance )

	using namespace mem_engine;

	void add_record(frame_ptr frame, LPCWSTR source, LPCWSTR trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(wstring(source)) ;
		rec->set_trans(wstring(trans)) ;
		frame->add_record(rec) ;
	}

	BOOST_AUTO_TEST_CASE(get_concordance_size_1)
	{
		MAKE_TEST_FRAME(frame) ;

		add_record(frame, L"aaa BBB ccc", L"get_concordance_size_1") ;

		frame->get_concordances(L"BBB") ;

		BOOST_CHECK_EQUAL(1u, frame->m_search_matches.size()) ;
	}


BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// search init
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestCMainFrameInitSearchStuff )

	using namespace mem_engine ;
	// init_lookup_properties
	BOOST_AUTO_TEST_CASE( test_init_trans_matches_for_lookup_on)
	{
		MAKE_TEST_FRAME(frame) ;

		search_query_params dest ;
		app_props::props_ptr source(new app_props::properties) ;

		source->m_mem_props.m_data.m_ignore_case = TRUE ;
		source->m_mem_props.m_data.m_ignore_width = TRUE ;
		source->m_mem_props.m_data.m_ignore_hir_kat = TRUE ;
		source->m_mem_props.m_data.m_assess_format_penalty = TRUE ;

		source->m_alg_props.m_data.m_match_algo = IDC_ALGO_WORD ;

		source->m_mem_props.m_data.m_place_numbers = TRUE ;
		source->m_mem_props.m_data.m_place_gloss = TRUE ;
		source->m_mem_props.m_data.m_place_rules = TRUE ;

		frame->init_lookup_properties(source, dest) ;
		BOOST_CHECK(dest.m_ignore_case) ;
		BOOST_CHECK(dest.m_ignore_width) ;
		BOOST_CHECK(dest.m_ignore_hira_kata) ;
		BOOST_CHECK(dest.m_assess_format_penalty) ;

		BOOST_CHECK_EQUAL(dest.m_match_algo, IDC_ALGO_WORD) ;

		BOOST_CHECK(dest.m_place_numbers) ;
		BOOST_CHECK(dest.m_place_gloss) ;
		BOOST_CHECK(dest.m_place_rules) ;
	}

	BOOST_AUTO_TEST_CASE( test_init_trans_matches_for_lookup_off)
	{
		MAKE_TEST_FRAME(frame) ;

		search_query_params dest ;
		app_props::props_ptr source(new app_props::properties) ;

		source->m_mem_props.m_data.m_ignore_case = FALSE ;
		source->m_mem_props.m_data.m_ignore_width = FALSE ;
		source->m_mem_props.m_data.m_ignore_hir_kat = FALSE ;
		source->m_mem_props.m_data.m_assess_format_penalty = FALSE ;

		source->m_alg_props.m_data.m_match_algo = IDC_ALGO_CHAR ;

		source->m_mem_props.m_data.m_place_numbers = FALSE ;
		source->m_mem_props.m_data.m_place_gloss = FALSE ;

		frame->init_lookup_properties(source, dest) ;

		BOOST_CHECK(!dest.m_ignore_case) ;
		BOOST_CHECK(!dest.m_ignore_width) ;
		BOOST_CHECK(!dest.m_ignore_hira_kata) ;
		BOOST_CHECK(!dest.m_assess_format_penalty) ;

		BOOST_CHECK_EQUAL(dest.m_match_algo, IDC_ALGO_CHAR) ;

		BOOST_CHECK(!dest.m_place_numbers) ;
		BOOST_CHECK(!dest.m_place_gloss) ;
	}


BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// settings
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestCMainFrameSettings )

	using namespace mem_engine ;

	void add_record(frame_ptr frame, LPCWSTR source, LPCWSTR trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(wstring(source)) ;
		rec->set_trans(wstring(trans)) ;
		frame->add_record(rec) ;
	}

	BOOST_AUTO_TEST_CASE( get_window_type_string)
	{
		MAKE_TEST_FRAME(frame) ;

		CStringA typestring = frame->get_window_type_string() ;

		BOOST_CHECK_EQUAL("Memory", typestring) ;
	}
	BOOST_AUTO_TEST_CASE( put_show_marking)
	{
		MAKE_TEST_FRAME(frame) ;

		VARIANT_BOOL old_markup = frame->get_show_marking() ;

		frame->put_show_marking(VARIANT_TRUE) ;
		BOOST_CHECK(VARIANT_TRUE == frame->get_show_marking()) ;

		frame->put_show_marking(VARIANT_FALSE) ;
		BOOST_CHECK(VARIANT_FALSE == frame->get_show_marking()) ;

		frame->put_show_marking(old_markup) ;
	}
	BOOST_AUTO_TEST_CASE( get_review_content)
	{
		MAKE_TEST_FRAME(frame) ;

		record_pointer record(new record_local) ;
		frame->m_review_match = search_match_ptr(new search_match(record)) ;
		record->set_source(L"foo") ;
		record->set_trans(L"bar") ;

		memory_pointer mem = frame->m_model->add_memory() ;

		CStringA actual = frame->get_review_content(mem).c_str() ;

		string text ;
		text += "<table class=\"base\">\r\n" ;
		text += "	<tr>\r\n" ;
		text += "		<th class=\"header\" colspan=\"2\">\r\n" ;
		text += "			Review Translation\r\n" ;
		text += "		</th>\r\n" ;
		text += "	</tr>\r\n" ;
		text += "  <tr id=\"0\">\r\n" ;
		text += "    <th class=\"perfect\">Source</th>\r\n" ;
		text += "	<td class=\"match_content\" id=\"source\" style=\"color: #000000\">foo</td>\r\n" ;
		text += "  </tr>\r\n" ;
		text += "  <tr>\r\n" ;
		text += "    <th class=\"perfect\">Trans</td>\r\n" ;
		text += "	<td class=\"match_content\" id=\"trans\" style=\"color: #000000\">bar</td>\r\n" ;
		text += "  </tr>\r\n" ;
		text += "</table>\r\n" ;
		text += "\r\n" ;
		text += "<p>\r\n" ;
		text += "  <a href=\"142:0\" title=\"Edit entry\">Edit</a> | \r\n" ;
		text += "  <a href=\"593:0\" title=\"Delete entry\">Delete</a>\r\n" ;
		text += "</p>\r\n" ;
		text += "\r\n" ;
		text += "  <hr style=\"margin-top:3px;\" />\r\n" ;
		text += "\r\n" ;
		text += "<div style=\"float:left;\"> \r\n" ;
		text += "  <a href=\"127:0\" title=\"Register glossary entries\">Register Glossary</a> | \r\n" ;
		text += "  <a href=\"129:0\" title=\"Add entry to glossary\">Add to Glossary</a>\r\n" ;
		text += "</div>\r\n" ;
		text += "<div style=\"float:right;\"> \r\n" ;
		text += "	<A title=\"View detailed information about this entry\" href=\"152:159\">More &gt;&gt;</A>\r\n" ;
		text += "</div>\r\n" ;
		text += "\r\n" ;
		text += "<br clear=\"all\" />\r\n" ;
		text += "\r\n" ;
		text += "<table class=\"actions\">\r\n" ;
		text += "  <tr>\r\n" ;
		text += "    <td><b>Memory</b>: New</td>\r\n" ;
		text += "	<td><b>Reference Count</b>: 0</td>\r\n" ;
		text += "   </tr>\r\n" ;
		text += "</table>" ;

		string actual_text(actual) ;
		string expected = text ;

		BOOST_CHECK_EQUAL(expected, actual_text) ;
	}
	BOOST_AUTO_TEST_CASE( clear_memory)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"foo", L"bar") ;
		BOOST_CHECK_EQUAL(1u, frame->get_memory_model()->get_first_memory()->size()) ;
		frame->clear_memory() ;
		BOOST_CHECK_EQUAL(0u, frame->get_memory_model()->get_first_memory()->size()) ;
	}

	// get_active_mem_name
	BOOST_AUTO_TEST_CASE( get_active_mem_name_new)
	{
		MAKE_TEST_FRAME(frame) ;
		string actual = (LPCSTR)CStringA(frame->get_active_mem_name()) ;
		string expected = "New" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_active_mem_name_spam)
	{
		MAKE_TEST_FRAME(frame) ;
		add_record(frame, L"aabbcc", L"112233") ;

		frame->m_model->get_first_memory()->set_location(_T("C:\\test\\spam.ftm"));

		string actual = (LPCSTR)CStringA(frame->get_active_mem_name()) ;
		string expected = "spam" ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	// on_user_status_feedback: dialogs ask the frame to show a resource string
	BOOST_AUTO_TEST_CASE( test_on_user_status_feedback_no_more_matches )
	{
		MAKE_TEST_FRAME(frame) ;
		WindowsMessage message(NULL, UWM_USER_MESSAGE, USER_STATUS_FEEDBACK, IDS_NO_MORE_MATCHES) ;
		frame->on_user_status_feedback(message) ;
		BOOST_CHECK_EQUAL(2u, frame->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(frame->m_sensing_variable[1], (LPCSTR)CStringA(resource_string_a(IDS_NO_MORE_MATCHES))) ;
	}
	BOOST_AUTO_TEST_CASE( test_on_user_status_feedback_select_memory )
	{
		MAKE_TEST_FRAME(frame) ;
		WindowsMessage message(NULL, UWM_USER_MESSAGE, USER_STATUS_FEEDBACK, IDS_SELECT_MEMORY_FIRST) ;
		frame->on_user_status_feedback(message) ;
		BOOST_CHECK_EQUAL(2u, frame->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(frame->m_sensing_variable[1], (LPCSTR)CStringA(resource_string_a(IDS_SELECT_MEMORY_FIRST))) ;
	}
	BOOST_AUTO_TEST_CASE( test_on_user_status_feedback_registered )
	{
		MAKE_TEST_FRAME(frame) ;
		BOOST_CHECK(frame->m_user_message_map.find(USER_STATUS_FEEDBACK) != frame->m_user_message_map.end()) ;
	}
	BOOST_AUTO_TEST_CASE( test_send_status_feedback_no_parent_is_harmless )
	{
		send_status_feedback(NULL, IDS_NO_MORE_MATCHES) ;
		BOOST_CHECK(true) ;
	}
	// match_count_feedback
	BOOST_AUTO_TEST_CASE( test_msg_match_count_feedback_1 )
	{
		MAKE_TEST_FRAME(frame) ;
		frame->match_count_feedback(1) ;
		BOOST_CHECK_EQUAL(1u, frame->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(frame->m_sensing_variable[0], "Found 1 match." ) ;
	}
	BOOST_AUTO_TEST_CASE( test_msg_match_count_feedback_0 )
	{
		MAKE_TEST_FRAME(frame) ;
		frame->match_count_feedback(0) ;
		BOOST_CHECK_EQUAL(1u, frame->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(frame->m_sensing_variable[0], "Found 0 matches." ) ;
	}
	BOOST_AUTO_TEST_CASE( test_msg_match_count_feedback_10 )
	{
		MAKE_TEST_FRAME(frame) ;
		frame->match_count_feedback(10) ;
		BOOST_CHECK_EQUAL(1u, frame->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(frame->m_sensing_variable[0], "Found 10 matches." ) ;
	}
	BOOST_AUTO_TEST_CASE( test_msg_match_count_feedback_1001 )
	{
		MAKE_TEST_FRAME(frame) ;
		frame->match_count_feedback(1001) ;
		BOOST_CHECK_EQUAL(1u, frame->m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(frame->m_sensing_variable[0], "Found 1,001 matches." ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

/************************************************************************/
/* get_reg_gloss_record                                                 */
/************************************************************************/

BOOST_AUTO_TEST_SUITE( TestCMainFrame_get_reg_gloss_record )

	using namespace mem_engine ;

	BOOST_AUTO_TEST_CASE( concordance_state_0 )
	{
		MAKE_TEST_FRAME(frame) ;

		search_match_ptr match = frame->get_model()->get_first_memory()->make_match() ;
		match->get_record()->set_source(L"concordance_state_0") ;
		frame->m_search_matches.add_match(match) ;

		frame->set_display_state(WindowListener::CONCORDANCE_DISPLAY_STATE) ;

		record_pointer rec = frame->get_reg_gloss_record(0u) ;
		BOOST_CHECK_EQUAL(rec->get_source_plain(), L"concordance_state_0" ) ;
	}

	BOOST_AUTO_TEST_CASE( initial_state )
	{
		MAKE_TEST_FRAME(frame) ;

		search_match_ptr match = frame->get_model()->get_first_memory()->make_match() ;
		match->get_record()->set_source(L"concordance_state_0") ;
		frame->m_search_matches.add_match(match) ;

		frame->set_display_state(WindowListener::INIT_DISPLAY_STATE) ;

		record_pointer rec = frame->get_reg_gloss_record(0u) ;
		BOOST_CHECK(rec->get_source_plain().empty()) ;
	}

	BOOST_AUTO_TEST_CASE( match_state_0 )
	{
		MAKE_TEST_FRAME(frame) ;

		search_match_ptr match = frame->get_model()->get_first_memory()->make_match() ;
		match->get_record()->set_source(L"concordance_state_0") ;
		frame->m_search_matches.add_match(match) ;

		match = frame->get_model()->get_first_memory()->make_match() ;
		match->get_record()->set_source(L"match_state_0") ;
		frame->m_trans_matches.add_match(match) ;

		frame->set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;

		record_pointer rec = frame->get_reg_gloss_record(0u) ;
		BOOST_CHECK_EQUAL(rec->get_source_plain(), L"match_state_0" ) ;
	}

	BOOST_AUTO_TEST_CASE( new_state )
	{
		MAKE_TEST_FRAME(frame) ;

		record_pointer newrec(new record_local) ;
		newrec->set_source(L"new_state") ;

		frame->set_new_record(newrec) ;

		search_match_ptr match = frame->get_model()->get_first_memory()->make_match() ;
		match->get_record()->set_source(L"match_state_0") ;
		frame->m_trans_matches.add_match(match) ;

		frame->set_display_state(WindowListener::NEW_RECORD_DISPLAY_STATE) ;

		record_pointer rec = frame->get_reg_gloss_record(0u) ;
		BOOST_CHECK_EQUAL(rec->get_source_plain(), L"new_state" ) ;
	}


	BOOST_AUTO_TEST_CASE( review_state )
	{
		MAKE_TEST_FRAME(frame) ;

		record_pointer newrec(new record_local) ;
		newrec->set_source(L"review_state") ;

		frame->set_review_match(newrec, 0) ;

		search_match_ptr match = frame->get_model()->get_first_memory()->make_match() ;
		match->get_record()->set_source(L"match_state_0") ;
		frame->m_trans_matches.add_match(match) ;

		frame->set_display_state(WindowListener::TRANS_REVIEW_STATE) ;

		record_pointer rec = frame->get_reg_gloss_record(0u) ;
		BOOST_CHECK_EQUAL(rec->get_source_plain(), wstring(L"review_state")) ;
	}
BOOST_AUTO_TEST_SUITE_END()


BOOST_AUTO_TEST_SUITE( TestCMainFrameWindowWrapper )
	// window wrapper stuff

	BOOST_AUTO_TEST_CASE(test_is_window_true)
	{
		MAKE_TEST_FRAME(frame) ;
		WindowWrapperFake *fake_window = new WindowWrapperFake ;
		window_wrapper_ptr window(fake_window) ;
		fake_window->m_is_window = TRUE ;
		frame->m_get_window = boost::bind(&get_window_fake, window, _1) ;
		BOOST_CHECK(frame->is_window()) ;
	}
	BOOST_AUTO_TEST_CASE(test_is_window_false)
	{
		MAKE_TEST_FRAME(frame) ;
		WindowWrapperFake *fake_window = new WindowWrapperFake ;
		window_wrapper_ptr window(fake_window) ;
		fake_window->m_is_window = FALSE ;
		frame->m_get_window = boost::bind(&get_window_fake, window, _1) ;
		BOOST_CHECK(! frame->is_window()) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// #211: without the Rule Manager's COM server, a plain message instead of a COM error
BOOST_AUTO_TEST_SUITE( TestMemoryFrameRuleManager )

	struct RuleManagerFrame : public MemoryWindowFrame
	{
		bool m_is_installed{false} ;
		std::vector<std::wstring> m_messages ;
		RuleManagerFrame() :
			MemoryWindowFrame(FelixFactory::make_model_interface(app_props::get_props()), app_props::get_props()) {}
		bool is_rule_manager_installed() { return m_is_installed ; }
		void show_no_rule_manager(LPCWSTR message) { m_messages.push_back(message) ; }
	} ;
	void check_message(int language)
	{
		RuleManagerFrame frame ;
		frame.m_appstate.m_preferred_gui_lang = static_cast<WORD>(language) ;
		WindowsMessage message ;
		frame.on_tools_rule_manager(message) ;
		BOOST_REQUIRE_EQUAL(1u, frame.m_messages.size()) ;
		BOOST_CHECK(frame.m_messages[0] == no_rule_manager_message(language == LANG_JAPANESE)) ;
	}
	BOOST_AUTO_TEST_CASE( message_english ) { check_message(LANG_ENGLISH) ; }
	BOOST_AUTO_TEST_CASE( message_japanese ) { check_message(LANG_JAPANESE) ; }
	BOOST_AUTO_TEST_CASE( no_message_if_installed )
	{
		RuleManagerFrame frame ;
		frame.m_is_installed = true ;
		WindowsMessage message ;
		frame.on_tools_rule_manager(message) ;
		BOOST_CHECK(frame.m_messages.empty()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestMemoryFrameShouldAddRecordToGlossary )
	// window wrapper stuff

	BOOST_AUTO_TEST_CASE(test_zero_len)
	{
		MAKE_TEST_FRAME(frame) ;
		record_pointer record(new record_local) ;
		frame->m_props->m_gloss_props.m_data.m_max_add = 0 ;

		BOOST_CHECK(! frame->should_add_record_to_glossary(record)) ;
	}
	BOOST_AUTO_TEST_CASE(test_record_shorter_than_props)
	{
		MAKE_TEST_FRAME(frame) ;
		record_pointer record(new record_local) ;
		record->set_source(L"123") ;
		frame->m_props->m_gloss_props.m_data.m_max_add = 2 ;

		BOOST_CHECK(! frame->should_add_record_to_glossary(record)) ;
	}
	BOOST_AUTO_TEST_CASE(test_true)
	{
		MAKE_TEST_FRAME(frame) ;
		record_pointer record(new record_local) ;
		record->set_source(L"123") ;
		frame->m_props->m_gloss_props.m_data.m_max_add = 4 ;

		BOOST_CHECK(frame->should_add_record_to_glossary(record)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #19: File > Open with Merge merges into the memory that was open (A).
// A keeps its name, path and header; B's file is never written.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestMemoryFrameOpenWithMerge )

	// make_frame() uses the global properties: choose Merge, put it back after.
	struct merge_choice_setting
	{
		app_props::props_ptr m_props ;
		BOOL m_query_merge ;
		int m_merge_choice ;
		merge_choice_setting() : m_props(app_props::get_props())
		{
			m_query_merge = m_props->m_gen_props.m_data.m_query_merge ;
			m_merge_choice = m_props->m_gen_props.m_data.m_merge_choice ;
			m_props->m_gen_props.m_data.m_query_merge = TRUE ;
			m_props->m_gen_props.m_data.m_merge_choice = IDC_MERGE ;
		}
		~merge_choice_setting()
		{
			m_props->m_gen_props.m_data.m_query_merge = m_query_merge ;
			m_props->m_gen_props.m_data.m_merge_choice = m_merge_choice ;
		}
	} ;

	record_pointer merge_record(const wstring &source, const wstring &trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(source) ;
		rec->set_trans(trans) ;
		return rec ;
	}

	// Saves a memory with two records ("<prefix> one", "<prefix> two").
	CString write_test_memory(const TestTempDir &temp, LPCTSTR name,
		const wstring &creator, const wstring &source_lang, const wstring &prefix)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_is_memory(true) ;
		mem->get_memory_info()->set_creator(creator) ;
		mem->get_memory_info()->set_source_language(source_lang) ;
		mem->get_memory_info()->set_target_language(L"English") ;
		mem->add_record(merge_record(prefix + L" one", L"one")) ;
		mem->add_record(merge_record(prefix + L" two", L"two")) ;
		const CString path = temp.path(name) ;
		mem->set_location(path) ;
		mem->save_memory() ;
		return path ;
	}

	std::string read_file_bytes(const CString &path)
	{
		std::ifstream in(static_cast<LPCWSTR>(path), std::ios::binary) ;
		return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) ;
	}

	size_t records_on_disk(const CString &path)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->load(path) ;
		return mem->size() ;
	}

	bool was_sensed(frame_ptr frame, const std::string &text)
	{
		return std::find(frame->m_sensing_variable.begin(), frame->m_sensing_variable.end(), text)
			!= frame->m_sensing_variable.end() ;
	}

	BOOST_AUTO_TEST_CASE( merged_memory_keeps_A_location_and_header )
	{
		merge_choice_setting setting ;
		TestTempDir temp ;
		const CString a = write_test_memory(temp, _T("one.ftm"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;

		MAKE_TEST_FRAME(frame) ;
		BOOST_CHECK(frame->load(a, false)) ;
		memory_pointer mem_a = frame->get_model()->get_first_memory() ;
		const wstring created_on = mem_a->get_memory_info()->get_created_on() ;

		BOOST_CHECK(frame->load(b, true)) ;

		BOOST_CHECK_EQUAL(1u, frame->get_model()->size()) ;
		memory_pointer mem = frame->get_model()->get_first_memory() ;
		BOOST_CHECK(mem == mem_a) ;
		BOOST_CHECK_EQUAL(string2string(wstring(static_cast<LPCWSTR>(a))),
			string2string(wstring(static_cast<LPCWSTR>(mem->get_location())))) ;
		BOOST_CHECK_EQUAL(4u, mem->size()) ;
		BOOST_CHECK_EQUAL("alice", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK_EQUAL("Japanese", string2string(mem->get_memory_info()->get_source_language())) ;
		BOOST_CHECK_EQUAL(string2string(created_on), string2string(mem->get_memory_info()->get_created_on())) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( save_after_merge_writes_A_and_leaves_B_unchanged )
	{
		merge_choice_setting setting ;
		TestTempDir temp ;
		const CString a = write_test_memory(temp, _T("one.ftm"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;
		const std::string b_before = read_file_bytes(b) ;

		MAKE_TEST_FRAME(frame) ;
		frame->load(a, false) ;
		frame->load(b, true) ;
		frame->save_memory(frame->get_model()->get_first_memory()) ;

		BOOST_CHECK_EQUAL(4u, records_on_disk(a)) ;
		BOOST_CHECK(b_before == read_file_bytes(b)) ;
	}

	BOOST_AUTO_TEST_CASE( merge_reports_merged_records_in_status_bar )
	{
		merge_choice_setting setting ;
		TestTempDir temp ;
		const CString a = write_test_memory(temp, _T("one.ftm"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;

		MAKE_TEST_FRAME(frame) ;
		frame->load(a, false) ;
		frame->load(b, true) ;

		BOOST_CHECK(was_sensed(frame, "Merged 2 records from [other-c.ftm] into [one.ftm].")) ;
	}

	BOOST_AUTO_TEST_CASE( failed_merge_keeps_A )
	{
		merge_choice_setting setting ;
		TestTempDir temp ;
		const CString a = write_test_memory(temp, _T("one.ftm"), L"alice", L"Japanese", L"a") ;
		const CString empty = temp.write_file(_T("empty.ftm"), "", 0) ;

		MAKE_TEST_FRAME(frame) ;
		frame->load(a, false) ;
		memory_pointer mem_a = frame->get_model()->get_first_memory() ;
		const wstring created_on = mem_a->get_memory_info()->get_created_on() ;

		BOOST_CHECK_THROW(frame->load(empty, true), except::CException) ;

		BOOST_CHECK_EQUAL(1u, frame->get_model()->size()) ;
		memory_pointer mem = frame->get_model()->get_first_memory() ;
		BOOST_CHECK(mem == mem_a) ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK_EQUAL(string2string(wstring(static_cast<LPCWSTR>(a))),
			string2string(wstring(static_cast<LPCWSTR>(mem->get_location())))) ;
		BOOST_CHECK_EQUAL(string2string(created_on), string2string(mem->get_memory_info()->get_created_on())) ;
		BOOST_CHECK(mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_into_locked_A_fails_and_leaves_A_alone )
	{
		merge_choice_setting setting ;
		TestTempDir temp ;
		const CString a = write_test_memory(temp, _T("one.ftm"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;

		MAKE_TEST_FRAME(frame) ;
		frame->load(a, false) ;
		memory_pointer mem_a = frame->get_model()->get_first_memory() ;
		mem_a->set_locked_on() ;
		mem_a->set_saved_flag(true) ;

		BOOST_CHECK(! frame->load(b, true)) ;

		BOOST_CHECK_EQUAL(1u, frame->get_model()->size()) ;
		BOOST_CHECK(frame->get_model()->get_first_memory() == mem_a) ;
		BOOST_CHECK_EQUAL(2u, mem_a->size()) ;
		BOOST_CHECK(mem_a->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_into_never_saved_A_stays_new )
	{
		merge_choice_setting setting ;
		TestTempDir temp ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;

		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem_a = frame->get_model()->add_memory() ;
		mem_a->add_record(merge_record(L"a one", L"one")) ;
		mem_a->add_record(merge_record(L"a two", L"two")) ;
		BOOST_CHECK_EQUAL(1u, frame->get_model()->size()) ;

		BOOST_CHECK(frame->load(b, true)) ;

		BOOST_CHECK_EQUAL(1u, frame->get_model()->size()) ;
		memory_pointer mem = frame->get_model()->get_first_memory() ;
		BOOST_CHECK(mem == mem_a) ;
		BOOST_CHECK(mem->is_new()) ;
		BOOST_CHECK_EQUAL(4u, mem->size()) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	// merge_file_into directly (contract C3)
	memory_pointer make_merge_target(const TestTempDir &temp)
	{
		memory_pointer target = FelixFactory().make_memory() ;
		target->set_is_memory(true) ;
		MemoryInfo *info = target->get_memory_info() ;
		info->set_creator(L"alice") ;
		info->set_client(L"client-a") ;
		info->set_field(L"field-a") ;
		info->set_source_language(L"Japanese") ;
		info->set_target_language(L"English") ;
		info->set_created_on(L"2001/02/03 04:05:06") ;
		target->set_location(temp.path(_T("one.ftm"))) ;
		target->add_record(merge_record(L"a one", L"one")) ;
		target->set_saved_flag(true) ;
		return target ;
	}

	void check_target_header_unchanged(memory_pointer target, const TestTempDir &temp)
	{
		const MemoryInfo *info = target->get_memory_info() ;
		BOOST_CHECK_EQUAL("alice", string2string(info->get_creator())) ;
		BOOST_CHECK_EQUAL("client-a", string2string(info->get_client())) ;
		BOOST_CHECK_EQUAL("field-a", string2string(info->get_field())) ;
		BOOST_CHECK_EQUAL("Japanese", string2string(info->get_source_language())) ;
		BOOST_CHECK_EQUAL("English", string2string(info->get_target_language())) ;
		BOOST_CHECK_EQUAL("2001/02/03 04:05:06", string2string(info->get_created_on())) ;
		BOOST_CHECK_EQUAL(string2string(wstring(static_cast<LPCWSTR>(temp.path(_T("one.ftm"))))),
			string2string(wstring(static_cast<LPCWSTR>(target->get_location())))) ;
	}

	BOOST_AUTO_TEST_CASE( merge_file_into_adds_records_and_keeps_header )
	{
		TestTempDir temp ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;
		memory_pointer target = make_merge_target(temp) ;

		MAKE_TEST_FRAME(frame) ;
		BOOST_CHECK(frame->merge_file_into(target, b)) ;

		BOOST_CHECK_EQUAL(3u, target->size()) ;
		check_target_header_unchanged(target, temp) ;
		BOOST_CHECK(! target->is_locked()) ;
		BOOST_CHECK(! target->is_saved()) ;
		BOOST_CHECK_EQUAL(0u, frame->get_model()->size()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_file_into_locked_target_returns_false_and_adds_nothing )
	{
		TestTempDir temp ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;
		memory_pointer target = make_merge_target(temp) ;
		target->set_locked_on() ;
		target->set_saved_flag(true) ;

		MAKE_TEST_FRAME(frame) ;
		BOOST_CHECK(! frame->merge_file_into(target, b)) ;

		BOOST_CHECK_EQUAL(1u, target->size()) ;
		check_target_header_unchanged(target, temp) ;
		BOOST_CHECK(target->is_locked()) ;
		BOOST_CHECK(target->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_file_into_bad_file_throws_and_leaves_target_alone )
	{
		TestTempDir temp ;
		const CString empty = temp.write_file(_T("empty.ftm"), "", 0) ;
		memory_pointer target = make_merge_target(temp) ;

		MAKE_TEST_FRAME(frame) ;
		BOOST_CHECK_THROW(frame->merge_file_into(target, empty), except::CException) ;

		BOOST_CHECK_EQUAL(1u, target->size()) ;
		check_target_header_unchanged(target, temp) ;
		BOOST_CHECK(target->is_saved()) ;
	}

	// Not a merge: loading into an empty window still takes the file's
	// location and header.
	BOOST_AUTO_TEST_CASE( plain_load_takes_file_location_and_header )
	{
		TestTempDir temp ;
		const CString b = write_test_memory(temp, _T("other-c.ftm"), L"bob", L"German", L"b") ;

		MAKE_TEST_FRAME(frame) ;
		BOOST_CHECK(frame->load(b, false)) ;

		memory_pointer mem = frame->get_model()->get_first_memory() ;
		BOOST_CHECK_EQUAL(string2string(wstring(static_cast<LPCWSTR>(b))),
			string2string(wstring(static_cast<LPCWSTR>(mem->get_location())))) ;
		BOOST_CHECK_EQUAL("bob", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #31: a failed save (Save As or first Save) leaves the memory's name,
// path and creator unchanged.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestMemoryFrameSaveFailure )

	// Holds a file open with no sharing, so that anyone else's write fails.
	struct held_file
	{
		HANDLE m_handle ;
		held_file(const CString &path)
			: m_handle(::CreateFile(path, GENERIC_READ | GENERIC_WRITE, 0, NULL,
				CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL))
		{
		}
		~held_file()
		{
			if (m_handle != INVALID_HANDLE_VALUE)
			{
				::CloseHandle(m_handle) ;
			}
		}
	} ;

	memory_pointer make_test_memory(const wstring &creator)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_is_memory(true) ;
		mem->get_memory_info()->set_creator(creator) ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		return mem ;
	}

	string as_utf8(const CString &text)
	{
		return string2string(wstring(static_cast<LPCWSTR>(text))) ;
	}

	BOOST_AUTO_TEST_CASE( save_as_file_to_held_file_keeps_name_and_creator )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		const CString old_path = temp.path(_T("old.ftm")) ;
		mem->set_location(old_path) ;
		mem->save_memory() ;
		BOOST_CHECK(mem->is_saved()) ;

		const CString held_path = temp.path(_T("held.ftm")) ;
		held_file held(held_path) ;
		BOOST_REQUIRE(held.m_handle != INVALID_HANDLE_VALUE) ;

		BOOST_CHECK(! frame->save_memory_as_file(mem, held_path)) ;

		BOOST_CHECK_EQUAL(as_utf8(old_path), as_utf8(mem->get_location())) ;
		BOOST_CHECK_EQUAL("alice-test-creator", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK_EQUAL(0u, ::GetFileSize(held.m_handle, NULL)) ;
	}

	BOOST_AUTO_TEST_CASE( save_as_file_to_held_file_from_new_memory_is_new_again )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		BOOST_REQUIRE(mem->is_new()) ;

		const CString held_path = temp.path(_T("held.ftm")) ;
		held_file held(held_path) ;
		BOOST_REQUIRE(held.m_handle != INVALID_HANDLE_VALUE) ;

		BOOST_CHECK(! frame->save_memory_as_file(mem, held_path)) ;

		BOOST_CHECK(mem->is_new()) ;
		BOOST_CHECK_EQUAL("alice-test-creator", string2string(mem->get_memory_info()->get_creator())) ;
	}

	BOOST_AUTO_TEST_CASE( save_as_file_to_free_path_renames_and_sets_creator )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		mem->set_location(temp.path(_T("old.ftm"))) ;
		mem->save_memory() ;

		const CString new_path = temp.path(_T("new.ftm")) ;
		BOOST_CHECK(frame->save_memory_as_file(mem, new_path)) ;

		BOOST_CHECK_EQUAL(as_utf8(new_path), as_utf8(mem->get_location())) ;
		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK_EQUAL(string2string(mem->get_memory_info()->get_current_user()),
			string2string(mem->get_memory_info()->get_creator())) ;

		memory_pointer reloaded = FelixFactory().make_memory() ;
		reloaded->load(new_path) ;
		BOOST_CHECK_EQUAL(1u, reloaded->size()) ;
		BOOST_CHECK_EQUAL(string2string(mem->get_memory_info()->get_current_user()),
			string2string(reloaded->get_memory_info()->get_creator())) ;
	}

	BOOST_AUTO_TEST_CASE( save_as_file_to_same_name_keeps_creator )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		const CString path = temp.path(_T("same.ftm")) ;
		mem->set_location(path) ;
		mem->save_memory() ;

		BOOST_CHECK(frame->save_memory_as_file(mem, path)) ;

		BOOST_CHECK_EQUAL(as_utf8(path), as_utf8(mem->get_location())) ;
		BOOST_CHECK_EQUAL("alice-test-creator", string2string(mem->get_memory_info()->get_creator())) ;
	}

	BOOST_AUTO_TEST_CASE( save_memory_on_held_file_restores_location )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;

		// no extension: save_memory would add ".ftm" before writing
		const CString held_path = temp.path(_T("held.ftm")) ;
		held_file held(held_path) ;
		BOOST_REQUIRE(held.m_handle != INVALID_HANDLE_VALUE) ;
		const CString bare_path = temp.path(_T("held")) ;
		mem->set_location(bare_path) ;

		BOOST_CHECK(! frame->save_memory(mem)) ;

		BOOST_CHECK_EQUAL(as_utf8(bare_path), as_utf8(mem->get_location())) ;
	}

	// "Save changes?" Yes on close: a failed write must stop the close.
	BOOST_AUTO_TEST_CASE( let_user_save_to_held_file_cancels )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		const CString held_path = temp.path(_T("held.ftm")) ;
		held_file held(held_path) ;
		BOOST_REQUIRE(held.m_handle != INVALID_HANDLE_VALUE) ;
		mem->set_location(held_path) ;
		BOOST_REQUIRE(! mem->is_saved()) ;

		BOOST_CHECK_EQUAL(IDCANCEL, frame->LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(as_utf8(held_path), as_utf8(mem->get_location())) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( let_user_save_to_free_path_saves )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		const CString path = temp.path(_T("free.ftm")) ;
		mem->set_location(path) ;

		BOOST_CHECK_EQUAL(IDYES, frame->LetUserSaveMemory(mem)) ;

		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK(file::CPath(path).FileExists()) ;
	}

	// The location LetUserSaveMemory gets from the Save dialog for a new memory.
	BOOST_AUTO_TEST_CASE( save_at_held_file_from_new_memory_is_new_again )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		BOOST_REQUIRE(mem->is_new()) ;
		const CString held_path = temp.path(_T("held.ftm")) ;
		held_file held(held_path) ;
		BOOST_REQUIRE(held.m_handle != INVALID_HANDLE_VALUE) ;

		BOOST_CHECK(! frame->save_memory_at(mem, held_path)) ;

		BOOST_CHECK(mem->is_new()) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( save_at_free_path_from_new_memory_saves_there )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = make_test_memory(L"alice-test-creator") ;
		const CString path = temp.path(_T("first.ftm")) ;

		BOOST_CHECK(frame->save_memory_at(mem, path)) ;

		BOOST_CHECK_EQUAL(as_utf8(path), as_utf8(mem->get_location())) ;
		BOOST_CHECK(mem->is_saved()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #32: the Save dialog pre-fills the saved memory's own name (empty for a
// never-saved memory) and opens in the memory window's own last folder.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestMemoryFrameSaveDialogDefaults )

	// The Save dialog reads the global history: set it, put it back after.
	struct history_setting
	{
		app_props::props_ptr m_props ;
		wstring m_memory_location ;
		wstring m_glossary_location ;
		history_setting(const wstring &memory_location, const wstring &glossary_location)
			: m_props(app_props::get_props())
		{
			m_memory_location = m_props->m_history_props.m_memory_location ;
			m_glossary_location = m_props->m_history_props.m_glossary_location ;
			m_props->m_history_props.m_memory_location = memory_location ;
			m_props->m_history_props.m_glossary_location = glossary_location ;
		}
		~history_setting()
		{
			m_props->m_history_props.m_memory_location = m_memory_location ;
			m_props->m_history_props.m_glossary_location = m_glossary_location ;
		}
	} ;

	string as_text(const CString &text)
	{
		return string2string(wstring(static_cast<LPCWSTR>(text))) ;
	}

	// Saves `mem` (with one record) as `path`.
	void save_as(memory_pointer mem, const CString &path)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		mem->set_location(path) ;
		mem->save_memory() ;
	}

	BOOST_AUTO_TEST_CASE( default_name_of_new_memory_is_empty )
	{
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = frame->m_model->add_memory() ;
		BOOST_REQUIRE(mem->is_new()) ;

		BOOST_CHECK_EQUAL("", as_text(CCommonWindowFunctionality::default_save_file_name(mem))) ;
	}

	BOOST_AUTO_TEST_CASE( default_name_of_saved_memory_is_its_path )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = frame->m_model->add_memory() ;
		const CString path = temp.path(_T("renamed.ftm")) ;
		save_as(mem, path) ;

		BOOST_CHECK_EQUAL(as_text(path), as_text(CCommonWindowFunctionality::default_save_file_name(mem))) ;
	}

	// The issue: three new memories, one saved as renamed.ftm, then Save All.
	BOOST_AUTO_TEST_CASE( new_memories_do_not_get_another_memorys_name )
	{
		TestTempDir temp ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer new1 = frame->m_model->add_memory() ;
		memory_pointer new2 = frame->m_model->add_memory() ;
		memory_pointer renamed = frame->m_model->add_memory() ;
		save_as(renamed, temp.path(_T("renamed.ftm"))) ;
		BOOST_REQUIRE(frame->get_memory_model()->get_first_memory() == renamed) ;

		BOOST_CHECK_EQUAL("", as_text(frame->get_save_dialog_defaults(new1).m_file_name)) ;
		BOOST_CHECK_EQUAL("", as_text(frame->get_save_dialog_defaults(new2).m_file_name)) ;
	}

	BOOST_AUTO_TEST_CASE( memory_window_starts_in_last_memory_folder )
	{
		history_setting history(L"C:\\memory-folder\\last.ftm", L"C:\\glossary-folder\\last.fgloss") ;
		MAKE_TEST_FRAME(frame) ;
		memory_pointer mem = frame->m_model->add_memory() ;

		BOOST_CHECK_EQUAL("C:\\memory-folder\\last.ftm",
			string2string(frame->get_save_dialog_defaults(mem).m_folder)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// Close-time "Save changes? Yes" on a memory loaded from another format:
// cancelling the native-format prompt or the export dialog must stop the
// close, not close unsaved.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestMemoryFrameForeignSaveCancel )

	// A memory window whose save prompts are answered by the test.
	struct ForeignSaveFrame : public MemoryWindowFrame
	{
		INT_PTR m_native_answer ;
		INT_PTR m_export_answer ;
		// What the "user" does in the export dialog before pressing OK (typing a language, say)
		std::function<void(CExportDialog &)> m_dialog_action ;
		int m_num_export_dialogs ;
		ForeignSaveFrame() :
			MemoryWindowFrame(FelixFactory::make_model_interface(app_props::get_props()), app_props::get_props()),
			m_native_answer(IDCANCEL),
			m_export_answer(IDCANCEL),
			m_num_export_dialogs(0)
		{
		}
		INT_PTR wants_to_save_in_native_format()
		{
			return m_native_answer ;
		}
		INT_PTR show_export_dialog(CExportDialog & dialog)
		{
			++m_num_export_dialogs ;
			if (m_dialog_action)
			{
				m_dialog_action(dialog) ;
			}
			return m_export_answer ;
		}
		// Picks these languages in the import dialog and presses OK
		tstring m_import_source ;
		tstring m_import_target ;
		INT_PTR show_import_dialog(CImportDialog &dialog)
		{
			dialog.set_source(m_import_source) ;
			dialog.set_trans(m_import_target) ;
			return IDOK ;
		}
	} ;
	typedef std::shared_ptr<ForeignSaveFrame> foreign_frame_ptr ;

	// A memory window whose save throws (as an export can).
	struct ThrowingSaveFrame : public MemoryWindowFrame
	{
		ThrowingSaveFrame() :
			MemoryWindowFrame(FelixFactory::make_model_interface(app_props::get_props()), app_props::get_props())
		{
		}
		void do_save(mem_engine::memory_pointer mem)
		{
			mem->set_location(mem->get_location() + _T(".tmx")) ;
			throw std::runtime_error("export failed") ;
		}
	} ;

	string location_text(const CString &text)
	{
		return string2string(wstring(static_cast<LPCWSTR>(text))) ;
	}

	// An unsaved memory in the frame's model, loaded from `path`.
	memory_pointer add_foreign_memory(MemoryWindowFrame &frame, const CString &path)
	{
		memory_pointer mem = frame.m_model->add_memory() ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		mem->set_location(path) ;
		return mem ;
	}

	BOOST_AUTO_TEST_CASE( tmx_cancel_native_prompt_cancels_close )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_native_answer = IDCANCEL ;
		const CString path = temp.path(_T("imported.tmx")) ;
		memory_pointer mem = add_foreign_memory(*frame, path) ;
		BOOST_REQUIRE(! mem->is_saved()) ;

		BOOST_CHECK_EQUAL(IDCANCEL, frame->LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(location_text(path), location_text(mem->get_location())) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( tmx_cancel_export_dialog_cancels_close )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_native_answer = IDYES ;
		frame->m_export_answer = IDCANCEL ;
		const CString path = temp.path(_T("imported.tmx")) ;
		memory_pointer mem = add_foreign_memory(*frame, path) ;

		BOOST_CHECK_EQUAL(IDCANCEL, frame->LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(1, frame->m_num_export_dialogs) ;
		BOOST_CHECK_EQUAL(location_text(path), location_text(mem->get_location())) ;
	}

	BOOST_AUTO_TEST_CASE( txt_cancel_export_dialog_cancels_close )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_native_answer = IDYES ;
		frame->m_export_answer = IDCANCEL ;
		const CString path = temp.path(_T("imported.txt")) ;
		memory_pointer mem = add_foreign_memory(*frame, path) ;

		BOOST_CHECK_EQUAL(IDCANCEL, frame->LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(1, frame->m_num_export_dialogs) ;
		BOOST_CHECK_EQUAL(location_text(path), location_text(mem->get_location())) ;
	}

	// issues #70, #77: a language typed into the export dialog still gives the exported file its languages
	namespace
	{
		// The file's bytes without NULs, so UTF-16 text can be searched for ASCII
		string read_whole_file(const CString &path)
		{
			std::ifstream in(static_cast<LPCTSTR>(path), std::ios::binary) ;
			string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) ;
			text.erase(std::remove(text.begin(), text.end(), '\0'), text.end()) ;
			return text ;
		}
	}
	BOOST_AUTO_TEST_CASE( typed_languages_tmx_export_has_language_codes )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_native_answer = IDYES ; // Yes: save in the foreign format
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("japanese"), _T("english")) ; } ;
		const CString path = temp.path(_T("typed.tmx")) ;
		memory_pointer mem = add_foreign_memory(*frame, path) ;

		BOOST_CHECK_EQUAL(IDYES, frame->LetUserSaveMemory(mem)) ;

		const string text = read_whole_file(path) ;
		BOOST_CHECK(text.find("srclang=\"JA\"") != string::npos) ;
		BOOST_CHECK(text.find("xml:lang=\"JA\"") != string::npos) ;
		BOOST_CHECK(text.find("xml:lang=\"EN\"") != string::npos) ;
	}
	BOOST_AUTO_TEST_CASE( typed_languages_trados_export_has_language_codes )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_native_answer = IDYES ;
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("japanese"), _T("english")) ; } ;
		const CString path = temp.path(_T("typed.txt")) ;
		memory_pointer mem = add_foreign_memory(*frame, path) ;

		BOOST_CHECK_EQUAL(IDYES, frame->LetUserSaveMemory(mem)) ;

		const string text = read_whole_file(path) ;
		BOOST_CHECK(text.find("<Seg L=JA>") != string::npos) ;
		BOOST_CHECK(text.find("<Seg L=EN>") != string::npos) ;
	}

	// issue #77: exporting a copy doesn't rename the open memory
	BOOST_AUTO_TEST_CASE( trados_export_keeps_memory_name )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("English"), _T("French")) ; } ;
		const CString memory_path = temp.path(_T("m21.ftm")) ;
		const CString export_path = temp.path(_T("m21-enfr.txt")) ;
		memory_pointer mem = add_foreign_memory(*frame, memory_path) ;

		BOOST_CHECK(frame->export_trados(export_path, mem)) ;

		BOOST_CHECK_EQUAL(location_text(memory_path), location_text(mem->get_location())) ;
		BOOST_CHECK(file::CPath(export_path).FileExists()) ;
	}
	BOOST_AUTO_TEST_CASE( trados_export_keeps_new_memory_new )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("English"), _T("French")) ; } ;
		memory_pointer mem = add_foreign_memory(*frame, CString()) ;
		BOOST_REQUIRE(mem->is_new()) ;

		BOOST_CHECK(frame->export_trados(temp.path(_T("copy.txt")), mem)) ;

		BOOST_CHECK(mem->is_new()) ;
	}
	// issue #203: the same for TMX
	BOOST_AUTO_TEST_CASE( tmx_export_keeps_memory_name )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("English"), _T("French")) ; } ;
		const CString memory_path = temp.path(_T("sample.ftm")) ;
		const CString export_path = temp.path(_T("sample-export.tmx")) ;
		memory_pointer mem = add_foreign_memory(*frame, memory_path) ;
		BOOST_REQUIRE(! mem->is_saved()) ;

		BOOST_CHECK(frame->export_tmx(export_path, mem)) ;

		BOOST_CHECK_EQUAL(location_text(memory_path), location_text(mem->get_location())) ;
		BOOST_CHECK(! mem->is_saved()) ; // the changes are still not in sample.ftm
		BOOST_CHECK(read_whole_file(export_path).find("<seg>source</seg>") != string::npos) ;

		// a later File > Save writes the memory's own file
		frame->do_save(mem) ;
		BOOST_CHECK(file::CPath(memory_path).FileExists()) ;
		BOOST_CHECK(mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_export_keeps_new_memory_new )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("English"), _T("French")) ; } ;
		memory_pointer mem = add_foreign_memory(*frame, CString()) ;
		BOOST_REQUIRE(mem->is_new()) ;

		BOOST_CHECK(frame->export_tmx(temp.path(_T("copy.tmx")), mem)) ;

		BOOST_CHECK(mem->is_new()) ;
		BOOST_CHECK(file::CPath(temp.path(_T("copy.tmx"))).FileExists()) ;
	}

	// issue #140: a failed import leaves no empty memory behind
	void check_failed_import(MemoryWindowFrame &frame, std::function<void()> import)
	{
		memory_pointer first = frame.m_model->add_memory() ;
		const size_t num_memories = frame.m_model->size() ;
		bool threw = false ;
		try
		{
			import() ;
		}
		catch ( except::CException & )
		{
			threw = true ;
		}
		catch ( std::exception & )
		{
			threw = true ;
		}
		BOOST_CHECK(threw) ; // so that the user still gets the message
		BOOST_CHECK_EQUAL(num_memories, frame.m_model->size()) ;
		BOOST_CHECK(first == frame.m_model->get_first_memory()) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_import_of_empty_file_leaves_no_memory )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		const CString path = temp.write_file(_T("empty.tmx"), "", 0) ;
		input_device_ptr input(new InputDeviceFile) ;
		check_failed_import(*frame, [&]() { frame->import_tmx(path, input) ; }) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_import_of_bad_encoding_leaves_no_memory )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		const CString path = test_data::write_shift_jis_tmx(temp) ;
		input_device_ptr input(new InputDeviceFile) ;
		check_failed_import(*frame, [&]() { frame->import_tmx(path, input) ; }) ;
	}
	BOOST_AUTO_TEST_CASE( trados_import_of_bad_encoding_leaves_no_memory )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_import_source = _T("JA") ;
		frame->m_import_target = _T("EN-US") ;
		const CString path = test_data::write_shift_jis_trados(temp) ;
		check_failed_import(*frame, [&]() { frame->import_trados(path) ; }) ;
	}
	BOOST_AUTO_TEST_CASE( trados_import_without_records_leaves_no_memory )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_import_source = _T("JA") ;
		frame->m_import_target = _T("EN-US") ;
		memory_pointer first = frame->m_model->add_memory() ;
		const size_t num_memories = frame->m_model->size() ;

		BOOST_CHECK(! frame->import_trados(test_data::write_no_record_trados(temp))) ;

		BOOST_CHECK_EQUAL(num_memories, frame->m_model->size()) ;
		BOOST_CHECK(first == frame->m_model->get_first_memory()) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_import_adds_memory_at_top )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		memory_pointer first = frame->m_model->add_memory() ;
		const size_t num_memories = frame->m_model->size() ;
		const CString path = test_data::write_one_record_tmx(temp) ;
		input_device_ptr input(new InputDeviceFile) ;

		BOOST_CHECK(frame->import_tmx(path, input)) ;

		BOOST_CHECK_EQUAL(num_memories + 1, frame->m_model->size()) ;
		memory_pointer imported = frame->m_model->get_first_memory() ;
		BOOST_CHECK(imported != first) ;
		BOOST_CHECK_EQUAL(1u, imported->size()) ;
		BOOST_CHECK(imported->is_saved()) ;
		BOOST_CHECK_EQUAL(location_text(path), location_text(imported->get_location())) ;
	}
	// issue #77: File > Open on Felix's own Trados export loads every record
	BOOST_AUTO_TEST_CASE( trados_export_opens_in_felix )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_export_answer = IDOK ;
		frame->m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("English (United States)"), _T("French")) ; } ;
		frame->m_import_source = _T("EN-US") ;
		frame->m_import_target = _T("FR") ;
		memory_pointer mem = add_foreign_memory(*frame, temp.path(_T("m21.ftm"))) ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"source 2") ;
		rec->set_trans(L"trans 2") ;
		mem->add_record(rec) ;
		const CString export_path = temp.path(_T("m21-enfr.txt")) ;
		BOOST_REQUIRE(frame->export_trados(export_path, mem)) ;

		BOOST_CHECK(frame->import_trados(export_path)) ;

		memory_pointer imported = frame->m_model->get_first_memory() ;
		BOOST_REQUIRE(imported != mem) ;
		BOOST_CHECK_EQUAL(location_text(export_path), location_text(imported->get_location())) ;
		BOOST_CHECK_EQUAL(2u, imported->size()) ;
	}

	BOOST_AUTO_TEST_CASE( tmx_save_in_felix_format_closes )
	{
		TestTempDir temp ;
		foreign_frame_ptr frame(new ForeignSaveFrame) ;
		frame->m_native_answer = IDNO ; // No: save in Felix format
		memory_pointer mem = add_foreign_memory(*frame, temp.path(_T("imported.tmx"))) ;

		BOOST_CHECK_EQUAL(IDYES, frame->LetUserSaveMemory(mem)) ;

		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK(file::CPath(temp.path(_T("imported.tmx.ftm"))).FileExists()) ;
	}

	BOOST_AUTO_TEST_CASE( save_that_throws_keeps_new_memory_new )
	{
		TestTempDir temp ;
		std::shared_ptr<ThrowingSaveFrame> frame(new ThrowingSaveFrame) ;
		memory_pointer mem = frame->m_model->add_memory() ;
		BOOST_REQUIRE(mem->is_new()) ;

		BOOST_CHECK_THROW(frame->save_memory_at(mem, temp.path(_T("first.ftm"))), std::runtime_error) ;

		BOOST_CHECK(mem->is_new()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #28 (review N1): Tools > Load Preferences changes the user name that
// new and edited records, and the memory's Modified by, use.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestLoadedPreferencesUserName )

	// Puts the global user name setting and the saved name back after a test.
	struct user_name_setting
	{
		app_props::props_ptr m_props ;
		CString m_old_setting ;
		wstring m_old_saved ;
		user_name_setting() : m_props(app_props::get_props()),
			m_old_saved(mem_engine::get_record_username())
		{
			m_old_setting = m_props->m_gen_props.m_data.m_user_name ;
		}
		~user_name_setting()
		{
			_tcscpy_s(m_props->m_gen_props.m_data.m_user_name, m_old_setting) ;
			mem_engine::set_record_username(m_old_saved) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( loaded_name_is_used_for_records )
	{
		user_name_setting restore ;
		MAKE_TEST_FRAME(frame) ;
		mem_engine::set_record_username(L"Name Before Load") ;
		// what loading a preferences file puts in the properties
		_tcscpy_s(frame->m_props->m_gen_props.m_data.m_user_name, _T("Loaded Name")) ;

		frame->reflect_loaded_preferences(frame->m_appstate.m_preferred_gui_lang) ;

		BOOST_CHECK(mem_engine::get_record_username() == L"Loaded Name") ;
	}

	// App check s39 (D1): the app path. The name is set (by Load Preferences or
	// by Preferences OK), then a memory is made (as File > New, opening a file
	// or adding the first record does), then records are added through the
	// GUI (record created first) and through COM (not created). All use the name.
	void check_records_use(frame_ptr frame, const wstring &name)
	{
		mem_engine::memory_pointer mem = frame->m_model->add_memory() ;

		record_pointer gui_rec(new record_local()) ;
		gui_rec->set_source(L"gui source") ;
		gui_rec->set_trans(L"gui trans") ;
		gui_rec->create() ;
		frame->add_record(gui_rec) ;

		record_pointer com_rec(new record_local()) ;
		com_rec->set_source(L"com source") ;
		com_rec->set_trans(L"com trans") ;
		frame->add_record(com_rec) ;

		BOOST_CHECK_EQUAL(string2string(name), string2string(gui_rec->get_creator())) ;
		BOOST_CHECK_EQUAL(string2string(name), string2string(gui_rec->get_modified_by())) ;
		BOOST_CHECK_EQUAL(string2string(name), string2string(com_rec->get_creator())) ;
		BOOST_CHECK_EQUAL(string2string(name), string2string(com_rec->get_modified_by())) ;
		BOOST_CHECK_EQUAL(string2string(name), string2string(mem->get_memory_info()->get_modified_by())) ;
	}
	BOOST_AUTO_TEST_CASE( loaded_name_used_after_new_memory )
	{
		user_name_setting restore ;
		MAKE_TEST_FRAME(frame) ;
		_tcscpy_s(frame->m_props->m_gen_props.m_data.m_user_name, _T("QA Loaded 28")) ;
		frame->reflect_loaded_preferences(frame->m_appstate.m_preferred_gui_lang) ;

		check_records_use(frame, L"QA Loaded 28") ;
	}
	BOOST_AUTO_TEST_CASE( preferences_name_used_after_new_memory )
	{
		user_name_setting restore ;
		MAKE_TEST_FRAME(frame) ;
		// what Preferences OK does (on_tools_preferences)
		_tcscpy_s(frame->m_props->m_gen_props.m_data.m_user_name, _T("QA Pref 28")) ;
		mem_engine::set_record_username(L"QA Pref 28") ;

		check_records_use(frame, L"QA Pref 28") ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #156: Tools > Load Preferences closes the open memories and glossaries.
// It first asks about each one with unsaved changes ("Save changes?", as
// closing does); Cancel stops the load and changes nothing.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestLoadPreferencesUnsavedChanges )

	// Answers the "Save changes?" prompt (user_wants_to_save) for a test,
	// and records each file it was asked about.
	struct save_prompt_fake
	{
		// Given in order, one per prompt; m_answer once they run out.
		std::vector<INT_PTR> m_answers ;
		INT_PTR m_answer ;
		std::vector<wstring> m_asked ;
		save_prompt_fake() : m_answer(IDCANCEL)
		{
		}
		INT_PTR ask(const CString &f_name)
		{
			m_asked.push_back(wstring(static_cast<LPCWSTR>(f_name))) ;
			if (m_asked.size() <= m_answers.size())
			{
				return m_answers[m_asked.size() - 1] ;
			}
			return m_answer ;
		}
	} ;

	// A memory window whose save prompt is answered by the test.
	struct PromptedMemoryFrame : public MemoryWindowFrame
	{
		save_prompt_fake &m_prompt ;
		PromptedMemoryFrame(app_props::props_ptr props, save_prompt_fake &prompt) :
			MemoryWindowFrame(FelixFactory::make_model_interface(props), props),
			m_prompt(prompt)
		{
		}
		INT_PTR user_wants_to_save(const CString &f_name)
		{
			return m_prompt.ask(f_name) ;
		}
	} ;

	// A glossary window whose save prompt is answered by the test.
	struct PromptedGlossary : public GlossaryWindowFrame
	{
		save_prompt_fake &m_prompt ;
		PromptedGlossary(app_props::props_ptr props, save_prompt_fake &prompt) :
			GlossaryWindowFrame(props),
			m_prompt(prompt)
		{
		}
		INT_PTR user_wants_to_save(const CString &f_name)
		{
			return m_prompt.ask(f_name) ;
		}
	} ;

	// A frame with its own properties, and a glossary window, as the app has.
	// Puts the record user name (which loading preferences sets) back after.
	struct load_prefs_fixture
	{
		TestTempDir m_temp ;
		save_prompt_fake m_prompt ;
		app_props::props_ptr m_props ;
		std::shared_ptr<PromptedMemoryFrame> m_frame ;
		gloss_window_pointer m_gloss ;
		wstring m_old_record_username ;

		load_prefs_fixture() :
			m_props(new app_props::properties),
			m_old_record_username(mem_engine::get_record_username())
		{
			m_frame.reset(new PromptedMemoryFrame(m_props, m_prompt)) ;
			m_gloss.reset(new PromptedGlossary(m_props, m_prompt)) ;
			m_frame->m_glossary_windows.m_glossary_windows.push_back(m_gloss) ;
			m_gloss->set_listener(static_cast<CGlossaryWinListener*>(m_frame.get())) ;
			_tcscpy_s(m_props->m_gen_props.m_data.m_user_name, _T("Name Before Load")) ;
		}
		~load_prefs_fixture()
		{
			mem_engine::set_record_username(m_old_record_username) ;
		}

		memory_pointer add_record_to(memory_pointer mem)
		{
			record_pointer rec(new record_local()) ;
			rec->set_source(L"source") ;
			rec->set_trans(L"trans") ;
			mem->add_record(rec) ;
			return mem ;
		}
		// A memory with a record that has never been saved.
		memory_pointer add_unsaved_memory()
		{
			return add_record_to(m_frame->m_model->add_memory()) ;
		}
		// A glossary with a record that has never been saved.
		memory_pointer add_unsaved_glossary()
		{
			return add_record_to(m_gloss->get_model()->add_memory()) ;
		}
		// A memory saved at `filename`, then changed.
		memory_pointer add_changed_memory(LPCTSTR filename)
		{
			memory_pointer mem = add_unsaved_memory() ;
			mem->set_location(m_temp.path(filename)) ;
			return mem ;
		}
		memory_pointer add_changed_glossary(LPCTSTR filename)
		{
			memory_pointer mem = add_unsaved_glossary() ;
			mem->set_location(m_temp.path(filename)) ;
			return mem ;
		}
		memory_pointer save(memory_pointer mem)
		{
			mem->save_memory() ;
			BOOST_REQUIRE(mem->is_saved()) ;
			return mem ;
		}

		// A .fprefx file whose user name is "Name From File", and no memories.
		CString write_fprefx()
		{
			app_props::properties file_props ;
			_tcscpy_s(file_props.m_gen_props.m_data.m_user_name, _T("Name From File")) ;
			const CString path = m_temp.path(_T("prefs.fprefx")) ;
			file_props.save_file(path) ;
			return path ;
		}
		void load_fprefx()
		{
			m_frame->load_new_preferences(write_fprefx(), m_frame->m_appstate.m_preferred_gui_lang) ;
		}
		// The old format is imported into the registry with REG IMPORT. The file
		// doesn't exist, so the import fails and changes nothing in the registry.
		void load_reg()
		{
			m_frame->load_old_preferences(m_temp.path(_T("no-such-prefs.fprefs"))) ;
		}

		string user_name()
		{
			return string2string(wstring(CT2W(m_props->m_gen_props.m_data.m_user_name))) ;
		}
		size_t num_prompts()
		{
			return m_prompt.m_asked.size() ;
		}
	} ;

	string as_text(const CString &text)
	{
		return string2string(wstring(static_cast<LPCWSTR>(text))) ;
	}
	bool file_exists(const CString &path)
	{
		return ::GetFileAttributes(path) != INVALID_FILE_ATTRIBUTES ;
	}

	// ---- .fprefx ----

	BOOST_AUTO_TEST_CASE( fprefx_unsaved_memory_cancel_keeps_it_and_settings )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.add_unsaved_memory() ;
		f.m_prompt.m_answer = IDCANCEL ;

		f.load_fprefx() ;

		BOOST_REQUIRE_EQUAL(1u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL(as_text(mem->get_location()), string2string(f.m_prompt.m_asked[0])) ;
		BOOST_REQUIRE_EQUAL(1u, f.m_frame->m_model->size()) ;
		BOOST_CHECK(f.m_frame->m_model->get_first_memory() == mem) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(! mem->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}
	BOOST_AUTO_TEST_CASE( fprefx_unsaved_glossary_cancel_keeps_it_and_settings )
	{
		load_prefs_fixture f ;
		memory_pointer gloss = f.add_unsaved_glossary() ;
		f.m_prompt.m_answer = IDCANCEL ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_REQUIRE_EQUAL(1u, f.m_gloss->get_model()->size()) ;
		BOOST_CHECK(f.m_gloss->get_model()->get_first_memory() == gloss) ;
		BOOST_CHECK_EQUAL(1u, gloss->size()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}
	BOOST_AUTO_TEST_CASE( fprefx_no_discards_and_loads )
	{
		load_prefs_fixture f ;
		f.add_unsaved_memory() ;
		f.add_unsaved_glossary() ;
		f.m_prompt.m_answer = IDNO ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL("Name From File", f.user_name()) ;
		BOOST_CHECK(f.m_gloss->get_model()->empty()) ;
	}
	BOOST_AUTO_TEST_CASE( fprefx_yes_saves_then_loads )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.add_changed_memory(_T("changed.ftm")) ;
		memory_pointer gloss = f.add_changed_glossary(_T("changed.fgloss")) ;
		f.m_prompt.m_answer = IDYES ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK(file_exists(f.m_temp.path(_T("changed.ftm")))) ;
		BOOST_CHECK(file_exists(f.m_temp.path(_T("changed.fgloss")))) ;
		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK_EQUAL("Name From File", f.user_name()) ;
		BOOST_CHECK(f.m_gloss->get_model()->empty()) ;
	}
	BOOST_AUTO_TEST_CASE( fprefx_nothing_unsaved_loads_without_asking )
	{
		load_prefs_fixture f ;
		f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		f.save(f.add_changed_glossary(_T("saved.fgloss"))) ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(0u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL("Name From File", f.user_name()) ;
		BOOST_CHECK(f.m_gloss->get_model()->empty()) ;
	}

	// #129: the page is closed too, so its edits are saved in the memory first, and
	// then the memory needs saving. The windows' View > Edit Mode only runs its checks
	// in the tests, so this does what saving the page would.
	template<class STATE>
	struct editing_state : public STATE
	{
		view_interface_fake m_fake_view ;
		memory_pointer m_mem ;
		int m_error ;	// why the edits can't be saved, or 0
		editing_state(CCommonWindowFunctionality &window, memory_pointer mem, int error = 0) :
			m_mem(mem),
			m_error(error)
		{
			window.init_state(this) ;
			this->set_view(&m_fake_view) ;
			m_fake_view.m_is_edit_mode = true ;
			window.m_view_state = this ;
		}
		bool has_removed_record()
		{
			m_fake_view.m_is_edit_mode = false ;
			if (m_error)
			{
				this->m_window_listener->user_feedback(m_error) ;
				return false ;
			}
			m_mem->set_saved_flag(false) ;
			return false ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( fprefx_asks_about_page_edits )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		memory_pointer gloss = f.save(f.add_changed_glossary(_T("saved.fgloss"))) ;
		editing_state<ViewStateInitialMain> mem_state(*f.m_frame, mem) ;
		editing_state<ViewStateInitialGloss> gloss_state(*f.m_gloss, gloss) ;

		f.load_fprefx() ;

		// the answer was Cancel
		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_CHECK(! mem->is_saved()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
		f.m_gloss->m_view_state = &f.m_gloss->m_view_state_initial ;
		f.m_frame->m_view_state = &f.m_frame->m_view_state_initial ;
	}
	BOOST_AUTO_TEST_CASE( reg_asks_about_glossary_page_edits )
	{
		load_prefs_fixture f ;
		memory_pointer gloss = f.save(f.add_changed_glossary(_T("saved.fgloss"))) ;
		editing_state<ViewStateInitialGloss> gloss_state(*f.m_gloss, gloss) ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL(1u, f.m_gloss->get_model()->size()) ;
		f.m_gloss->m_view_state = &f.m_gloss->m_view_state_initial ;
	}

	// If the page's edits can't be saved, the reason is the last thing shown, not
	// "Cancelled" or "Preferences loaded" (#129)
	int times_shown(MemoryWindowFrame &frame, UINT id)
	{
		const string text = resource_string_a(id) ;
		return static_cast<int>(std::count(frame.m_sensing_variable.begin(), frame.m_sensing_variable.end(), text)) ;
	}
	BOOST_AUTO_TEST_CASE( fprefx_cancel_says_why_page_edits_were_not_saved )
	{
		load_prefs_fixture f ;
		memory_pointer locked = f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		f.add_unsaved_memory() ;
		f.m_prompt.m_answer = IDCANCEL ;
		editing_state<ViewStateInitialMain> mem_state(*f.m_frame, locked, IDS_MEMORY_LOCKED) ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL(1, times_shown(*f.m_frame, IDS_CANCELLED_ACTION)) ;
		BOOST_CHECK_EQUAL(as_text(resource_string(IDS_MEMORY_LOCKED)), as_text(f.m_frame->m_status_text)) ;
		f.m_frame->m_view_state = &f.m_frame->m_view_state_initial ;
	}
	BOOST_AUTO_TEST_CASE( reg_cancel_says_why_page_edits_were_not_saved )
	{
		load_prefs_fixture f ;
		memory_pointer locked = f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		f.add_unsaved_memory() ;
		f.m_prompt.m_answer = IDCANCEL ;
		editing_state<ViewStateInitialMain> mem_state(*f.m_frame, locked, IDS_MEMORY_LOCKED) ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(as_text(resource_string(IDS_MEMORY_LOCKED)), as_text(f.m_frame->m_status_text)) ;
		f.m_frame->m_view_state = &f.m_frame->m_view_state_initial ;
	}
	// With no window, the tests don't get the "Preferences loaded" message that hides
	// the reason, so this checks that the reason is shown again after the load.
	BOOST_AUTO_TEST_CASE( fprefx_load_says_again_why_page_edits_were_not_saved )
	{
		load_prefs_fixture f ;
		memory_pointer locked = f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		editing_state<ViewStateInitialMain> mem_state(*f.m_frame, locked, IDS_MEMORY_LOCKED) ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL("Name From File", f.user_name()) ;
		BOOST_CHECK_EQUAL(2, times_shown(*f.m_frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK_EQUAL(as_text(resource_string(IDS_MEMORY_LOCKED)), as_text(f.m_frame->m_status_text)) ;
		f.m_frame->m_view_state = &f.m_frame->m_view_state_initial ;
	}
	BOOST_AUTO_TEST_CASE( reg_load_says_again_why_page_edits_were_not_saved )
	{
		load_prefs_fixture f ;
		memory_pointer locked = f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		editing_state<ViewStateInitialMain> mem_state(*f.m_frame, locked, IDS_MEMORY_LOCKED) ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(2, times_shown(*f.m_frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK_EQUAL(as_text(resource_string(IDS_MEMORY_LOCKED)), as_text(f.m_frame->m_status_text)) ;
		f.m_frame->m_view_state = &f.m_frame->m_view_state_initial ;
	}
	// A New Glossary that is cancelled closes the page's Edit Mode too
	BOOST_AUTO_TEST_CASE( cancelled_new_glossary_says_why_page_edits_were_not_saved )
	{
		load_prefs_fixture f ;
		memory_pointer gloss = f.add_unsaved_glossary() ;
		f.m_prompt.m_answer = IDCANCEL ;
		editing_state<ViewStateInitialGloss> gloss_state(*f.m_gloss, gloss, IDS_GLOSSARY_LOCKED) ;

		f.m_gloss->on_file_new() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL(1u, f.m_gloss->get_model()->size()) ;
		BOOST_CHECK(f.m_gloss->m_dropped_edits_message.IsEmpty()) ;
		BOOST_CHECK_EQUAL(as_text(resource_string(IDS_GLOSSARY_LOCKED)), as_text(f.m_gloss->m_status_text)) ;
		f.m_gloss->m_view_state = &f.m_gloss->m_view_state_initial ;
	}

	// #157: 3.1.0 and earlier listed a never-saved memory as "New" in the preferences and
	// the start-up history. It isn't a file, so skip it and load the others.
	BOOST_AUTO_TEST_CASE( history_skips_new_entry_from_older_felix )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		const CString path = mem->get_location() ;
		std::vector<wstring> &history = f.m_props->m_history_props.m_loaded_mems ;
		history.clear() ;
		history.push_back(static_cast<LPCWSTR>(path)) ;
		history.push_back(L"New") ;	// loaded first: the list is read from the end

		BOOST_CHECK_NO_THROW(f.m_frame->load_history()) ;

		BOOST_REQUIRE_EQUAL(1u, f.m_frame->m_model->size()) ;
		BOOST_CHECK_EQUAL(as_text(path), as_text(f.m_frame->m_model->get_first_memory()->get_location())) ;
	}
	// A file that has been moved or deleted is still reported
	BOOST_AUTO_TEST_CASE( history_reports_missing_file )
	{
		load_prefs_fixture f ;
		std::vector<wstring> &history = f.m_props->m_history_props.m_loaded_mems ;
		history.clear() ;
		history.push_back(static_cast<LPCWSTR>(f.m_temp.path(_T("gone.ftm")))) ;

		BOOST_CHECK_THROW(f.m_frame->load_history(), except::CException) ;
	}

	// Review finding: No to one, then Cancel to the next. The load stops, so
	// the one answered No still has its unsaved changes, and exit still asks.
	BOOST_AUTO_TEST_CASE( fprefx_no_then_cancel_keeps_both_unsaved )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.add_unsaved_memory() ;
		memory_pointer gloss = f.add_unsaved_glossary() ;
		f.m_prompt.m_answers.push_back(IDNO) ;
		f.m_prompt.m_answers.push_back(IDCANCEL) ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK(! mem->is_saved()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
		BOOST_CHECK_EQUAL(1u, f.m_frame->m_model->size()) ;
		BOOST_CHECK_EQUAL(1u, f.m_gloss->get_model()->size()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}
	// A Yes that saved the file stays saved after a later Cancel.
	BOOST_AUTO_TEST_CASE( fprefx_yes_then_cancel_keeps_the_save )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.add_changed_memory(_T("changed.ftm")) ;
		memory_pointer gloss = f.add_unsaved_glossary() ;
		f.m_prompt.m_answers.push_back(IDYES) ;
		f.m_prompt.m_answers.push_back(IDCANCEL) ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK(file_exists(f.m_temp.path(_T("changed.ftm")))) ;
		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}

	// Only the first glossary window is reloaded, so the others stay open
	// with their changes, and aren't asked about.
	BOOST_AUTO_TEST_CASE( fprefx_second_glossary_window_stays_open_without_asking )
	{
		load_prefs_fixture f ;
		gloss_window_pointer second(new PromptedGlossary(f.m_props, f.m_prompt)) ;
		f.m_frame->m_glossary_windows.m_glossary_windows.push_back(second) ;
		second->set_listener(static_cast<CGlossaryWinListener*>(f.m_frame.get())) ;
		memory_pointer gloss = f.add_record_to(second->get_model()->add_memory()) ;

		f.load_fprefx() ;

		BOOST_CHECK_EQUAL(0u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL("Name From File", f.user_name()) ;
		BOOST_REQUIRE_EQUAL(1u, second->get_model()->size()) ;
		BOOST_CHECK_EQUAL(1u, gloss->size()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
	}

	// ---- old format (.reg, .fprefs) ----

	BOOST_AUTO_TEST_CASE( reg_no_then_cancel_keeps_both_unsaved )
	{
		load_prefs_fixture f ;
		memory_pointer first = f.add_unsaved_memory() ;
		memory_pointer second = f.add_unsaved_memory() ;
		f.m_prompt.m_answers.push_back(IDNO) ;
		f.m_prompt.m_answers.push_back(IDCANCEL) ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK(! first->is_saved()) ;
		BOOST_CHECK(! second->is_saved()) ;
		BOOST_CHECK_EQUAL(2u, f.m_frame->m_model->size()) ;
		BOOST_CHECK_EQUAL(1u, first->size()) ;
		BOOST_CHECK_EQUAL(1u, second->size()) ;
	}

	// The old format clears every glossary window, so it asks about all of them.
	BOOST_AUTO_TEST_CASE( reg_second_glossary_window_cancel_keeps_it )
	{
		load_prefs_fixture f ;
		gloss_window_pointer second(new PromptedGlossary(f.m_props, f.m_prompt)) ;
		f.m_frame->m_glossary_windows.m_glossary_windows.push_back(second) ;
		second->set_listener(static_cast<CGlossaryWinListener*>(f.m_frame.get())) ;
		f.save(f.add_changed_glossary(_T("first.fgloss"))) ;
		memory_pointer gloss = f.add_record_to(second->get_model()->add_memory()) ;
		f.m_prompt.m_answer = IDCANCEL ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_CHECK_EQUAL(1u, gloss->size()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}

	BOOST_AUTO_TEST_CASE( reg_unsaved_memory_cancel_keeps_it_and_settings )
	{
		load_prefs_fixture f ;
		memory_pointer mem = f.add_unsaved_memory() ;
		f.m_prompt.m_answer = IDCANCEL ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_REQUIRE_EQUAL(1u, f.m_frame->m_model->size()) ;
		BOOST_CHECK(f.m_frame->m_model->get_first_memory() == mem) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(! mem->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}
	BOOST_AUTO_TEST_CASE( reg_unsaved_glossary_cancel_keeps_it_and_settings )
	{
		load_prefs_fixture f ;
		memory_pointer gloss = f.add_unsaved_glossary() ;
		f.m_prompt.m_answer = IDCANCEL ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(1u, f.num_prompts()) ;
		BOOST_REQUIRE_EQUAL(1u, f.m_gloss->get_model()->size()) ;
		BOOST_CHECK(f.m_gloss->get_model()->get_first_memory() == gloss) ;
		BOOST_CHECK_EQUAL(1u, gloss->size()) ;
		BOOST_CHECK(! gloss->is_saved()) ;
		BOOST_CHECK_EQUAL("Name Before Load", f.user_name()) ;
	}
	BOOST_AUTO_TEST_CASE( reg_no_discards_and_loads )
	{
		load_prefs_fixture f ;
		f.add_unsaved_memory() ;
		memory_pointer gloss = f.add_unsaved_glossary() ;
		f.m_prompt.m_answer = IDNO ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK(f.m_frame->m_model->empty()) ;
		BOOST_CHECK_EQUAL(0u, gloss->size()) ;
	}
	BOOST_AUTO_TEST_CASE( reg_yes_saves_then_loads )
	{
		load_prefs_fixture f ;
		f.add_changed_memory(_T("changed.ftm")) ;
		f.add_changed_glossary(_T("changed.fgloss")) ;
		f.m_prompt.m_answer = IDYES ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(2u, f.num_prompts()) ;
		BOOST_CHECK(file_exists(f.m_temp.path(_T("changed.ftm")))) ;
		BOOST_CHECK(file_exists(f.m_temp.path(_T("changed.fgloss")))) ;
		BOOST_CHECK(f.m_frame->m_model->empty()) ;
	}
	BOOST_AUTO_TEST_CASE( reg_nothing_unsaved_loads_without_asking )
	{
		load_prefs_fixture f ;
		f.save(f.add_changed_memory(_T("saved.ftm"))) ;
		f.save(f.add_changed_glossary(_T("saved.fgloss"))) ;

		f.load_reg() ;

		BOOST_CHECK_EQUAL(0u, f.num_prompts()) ;
		BOOST_CHECK(f.m_frame->m_model->empty()) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// concordance includes inactive memories (#65)
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestCMainFrameConcordanceInactive )

	using namespace mem_engine;

	memory_pointer add_inactive_memory( model_iface_ptr model )
	{
		memory_pointer mem = model->add_memory() ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"Alpha record one.") ;
		rec->set_trans(L"Bravo trans two.") ;
		mem->add_record(rec) ;
		mem->set_active_off() ;
		mem->set_saved_flag(true) ;
		return mem ;
	}

	BOOST_AUTO_TEST_CASE( source_concordance )
	{
		MAKE_TEST_FRAME(frame) ;
		add_inactive_memory(frame->m_model) ;
		frame->get_concordances(L"Alpha") ;
		BOOST_CHECK_EQUAL(1u, frame->m_search_matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( translation_concordance )
	{
		MAKE_TEST_FRAME(frame) ;
		add_inactive_memory(frame->m_model) ;
		frame->get_translation_concordances(L"Bravo") ;
		BOOST_CHECK_EQUAL(1u, frame->m_search_matches.size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif


