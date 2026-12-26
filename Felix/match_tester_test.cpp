#include "StdAfx.h"
#include ".\match_tester.h"
#include "record_local.h"
#include "memory_local.h"

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

//////////////////////////////////////////////////////////////////////////
// search_match_tester_regex
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_search_match_tester_regex )

	using namespace mem_engine ;

	// #209: a message for each malformed expression
	void check_regex_error(const wstring &source, const wstring &trans, const wstring &context, const string &bad)
	{
		search_query_params params ;
		params.m_source = source ;
		params.m_trans = trans ;
		params.m_context = context ;
		const string error = string2string(get_regex_error(params)) ;
		if (bad.empty())
		{
			BOOST_CHECK_EQUAL("", error) ;
			return ;
		}
		BOOST_CHECK_MESSAGE(error.find("\"" + bad + "\": not a valid regular expression.") != string::npos, error) ;
		// Boost quotes the expression in its own words, which garbles Japanese
		BOOST_CHECK_MESSAGE(error.find("HERE") == string::npos, error) ;
	}
	BOOST_AUTO_TEST_CASE( regex_error_none )
	{
		check_regex_error(L"a.c", L"[ab]+", L"(x|y)", "") ;
		check_regex_error(L"", L"", L"", "") ;
	}
	BOOST_AUTO_TEST_CASE( regex_error_source ) { check_regex_error(L"[", L"", L"", "[") ; }
	BOOST_AUTO_TEST_CASE( regex_error_trans ) { check_regex_error(L"a", L"(", L"", "(") ; }
	BOOST_AUTO_TEST_CASE( regex_error_context ) { check_regex_error(L"a", L"b", L"c[", "c[") ; }
	BOOST_AUTO_TEST_CASE( regex_error_japanese )
	{
		check_regex_error(L"\x65E5\x672C[", L"", L"", string2string(wstring(L"\x65E5\x672C["))) ;
	}
	BOOST_AUTO_TEST_CASE( regex_error_has_details )
	{
		search_query_params params ;
		params.m_source = L"[" ;
		const string error = string2string(get_regex_error(params)) ;
		BOOST_CHECK_MESSAGE(error.find("Unmatched [") != string::npos, error) ;
	}

	// validity
	BOOST_AUTO_TEST_CASE(test_validated_false_false)
	{
		search_query_params params ;
		params.m_only_validated = false ;
		search_match_tester_regex tester(params) ;

		record_pointer rec(new record_local) ;
		BOOST_CHECK(! rec->is_validated()) ;
		BOOST_CHECK(tester.test_validity(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(test_validated_true_false)
	{
		search_query_params params ;
		params.m_only_validated = true ;
		search_match_tester_regex tester(params) ;

		record_pointer rec(new record_local) ;
		BOOST_CHECK(! rec->is_validated()) ;
		BOOST_CHECK(! tester.test_validity(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(test_validated_true)
	{
		search_query_params params ;
		params.m_only_validated = true ;
		search_match_tester_regex tester(params) ;

		record_pointer rec(new record_local) ;
		rec->set_validated_on() ;
		BOOST_CHECK(rec->is_validated()) ;
		BOOST_CHECK(tester.test_validity(rec)) ;
	}

	// reliability is a minimum: records at or above it pass (issue #23)
	BOOST_AUTO_TEST_CASE(test_reliability_is_minimum)
	{
		search_query_params params ;
		params.m_use_regex = true ;
		params.m_min_reliability = 5 ;
		search_match_tester_regex tester(params) ;

		record_pointer rec(new record_local) ;
		rec->set_reliability(0) ;
		BOOST_CHECK(! tester.test_reliability(rec)) ;
		rec->set_reliability(4) ;
		BOOST_CHECK(! tester.test_reliability(rec)) ;
		rec->set_reliability(5) ;
		BOOST_CHECK(tester.test_reliability(rec)) ;
		rec->set_reliability(8) ;
		BOOST_CHECK(tester.test_reliability(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(test_reliability_minimum_zero_passes_all)
	{
		search_query_params params ;
		params.m_use_regex = true ;
		params.m_min_reliability = 0 ;
		search_match_tester_regex tester(params) ;

		record_pointer rec(new record_local) ;
		rec->set_reliability(0) ;
		BOOST_CHECK(tester.test_reliability(rec)) ;
		rec->set_reliability(8) ;
		BOOST_CHECK(tester.test_reliability(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(is_match_excludes_below_min_reliability)
	{
		search_query_params params ;
		params.m_use_regex = true ;
		params.m_source = L".*" ;
		params.m_min_reliability = 5 ;
		search_match_tester_regex matcher(params) ;

		record_pointer low(new record_local) ;
		low->set_source(L"low") ;
		low->set_reliability(3) ;
		record_pointer high(new record_local) ;
		high->set_source(L"high") ;
		high->set_reliability(8) ;

		BOOST_CHECK(! matcher.is_match(low)) ;
		BOOST_CHECK(matcher.is_match(high)) ;
	}

	BOOST_AUTO_TEST_CASE( basic_match)
	{
		search_query_params params ;
		params.m_use_regex = true ;
		params.m_source = L"spam" ;

		search_match_tester_regex matcher(params) ;

		record_pointer rec(new record_local) ;
		rec->set_source(L"I luv spam") ;

		BOOST_CHECK(matcher.is_match(rec)) ;
	}
	BOOST_AUTO_TEST_CASE( basic_nomatch)
	{
		search_query_params params ;
		params.m_use_regex = true ;
		params.m_source = L"egg" ;

		search_match_tester_regex matcher(params) ;

		record_pointer rec(new record_local) ;
		rec->set_source(L"I luv spam") ;

		BOOST_CHECK(! matcher.is_match(rec)) ;
	}
	BOOST_AUTO_TEST_CASE( get_search_match_one)
	{
		record_pointer rec1(new record_local) ;
		rec1->set_source(L"1") ;
		search_query_params params ;
		search_match_tester_regex matcher(params) ;

		search_match_ptr match1 = matcher.get_search_match(rec1) ;

		wstring expected = L"1" ;
		wstring actual = match1->get_markup()->GetSource() ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(is_match_one_source)
	{
		record_pointer rec1(new record_local) ;
		rec1->set_source(L"egg 1") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_source = L"egg" ;
		search_match_tester_regex matcher(params) ;

		matcher.is_match(rec1) ;
		search_match_ptr match1 = matcher.get_search_match(rec1) ;

		wstring expected = L"<span class=\"concordance_match\">egg</span> 1" ;
		wstring actual = match1->get_markup()->GetSource() ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}

	BOOST_AUTO_TEST_CASE(match_num_regex_source_true)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"egg 13") ;
		rec->set_trans(L"egg 13 chicks") ;
		rec->set_context(L"13 eggs") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_source = L"\\d{2}" ;
		search_match_tester_regex matcher(params) ;

		BOOST_CHECK(matcher.is_match(rec)) ;
		search_match_ptr match = matcher.get_search_match(rec) ;

		wstring expected = L"egg <span class=\"concordance_match\">13</span>" ;
		wstring actual = match->get_markup()->GetSource() ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(match_num_regex_source_false)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"egg 1") ;
		rec->set_trans(L"egg 13 chicks") ;
		rec->set_context(L"13 eggs") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_source = L"\\d{2}" ;
		search_match_tester_regex matcher(params) ;

		BOOST_CHECK(!matcher.is_match(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(match_num_regex_trans_true)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"egg 13") ;
		rec->set_trans(L"egg 13 chicks") ;
		rec->set_context(L"13 eggs") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_trans = L"\\d{2}" ;
		search_match_tester_regex matcher(params) ;

		BOOST_CHECK(matcher.is_match(rec)) ;
		search_match_ptr match = matcher.get_search_match(rec) ;

		wstring expected = L"egg <span class=\"concordance_match\">13</span> chicks" ;
		wstring actual = match->get_markup()->GetTrans() ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(match_num_regex_trans_false)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"egg 13") ;
		rec->set_trans(L"egg 1a3 chicks") ;
		rec->set_context(L"13 eggs") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_trans = L"\\d{2}" ;
		search_match_tester_regex matcher(params) ;

		BOOST_CHECK(!matcher.is_match(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(match_num_regex_context_true)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"egg 13") ;
		rec->set_trans(L"egg 13 chicks") ;
		rec->set_context(L"13 eggs") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_context = L"\\d{2}" ;
		search_match_tester_regex matcher(params) ;

		BOOST_CHECK(matcher.is_match(rec)) ;
		search_match_ptr match = matcher.get_search_match(rec) ;

		wstring expected = L"<span class=\"concordance_match\">13</span> eggs" ;
		wstring actual = match->get_markup()->GetContext() ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(match_num_regex_context_false)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"egg 13") ;
		rec->set_trans(L"egg 13 chicks") ;
		rec->set_context(L"eggs") ;

		search_query_params params ;
		params.m_use_regex = true ;
		params.m_context = L"\\d{2}" ;
		search_match_tester_regex matcher(params) ;

		BOOST_CHECK(!matcher.is_match(rec)) ;
	}

	BOOST_AUTO_TEST_CASE( is_match_two)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;
		record_pointer rec1(new record_local) ;
		rec1->set_source(L"egg 1") ;

		record_pointer rec2(new record_local) ;
		rec2->set_source(L"egg 2") ;

		search_query_params params ;
		params.m_use_regex = false ;
		params.m_source = L"egg" ;
		search_match_tester_regex matcher(params) ;

		matcher.set_search_match(mem.make_match()) ;
		matcher.is_match(rec1) ;
		search_match_ptr match1 = matcher.get_search_match(rec1) ;
		matcher.set_search_match(mem.make_match()) ;
		matcher.is_match(rec2) ;
		search_match_ptr match2 = matcher.get_search_match(rec2) ;

		wstring expected = L"<span class=\"concordance_match\">egg</span> 1" ;
		wstring actual = match1->get_markup()->GetSource() ;
		BOOST_CHECK_EQUAL(expected, actual) ;

		expected = L"<span class=\"concordance_match\">egg</span> 2" ;
		actual = match2->get_markup()->GetSource() ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// search_match_tester
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_search_match_tester )

	using namespace mem_engine ;

	// context
	BOOST_AUTO_TEST_CASE(test_context_false)
	{
		search_query_params params ;
		search_match_tester tester(params) ;
		tester.m_context_pattern = L"abc" ;

		record_pointer rec(new record_local) ;
		rec->set_context(L"XXX") ;

		BOOST_CHECK(! tester.test_context(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(test_context_true)
	{
		search_query_params params ;
		search_match_tester tester(params) ;
		tester.m_context_pattern = L"abc" ;

		record_pointer rec(new record_local) ;
		rec->set_context(L"XXX abc XXX") ;

		BOOST_CHECK(tester.test_context(rec)) ;
	}
	// validity
	BOOST_AUTO_TEST_CASE(test_validated_false_false)
	{
		search_query_params params ;
		params.m_only_validated = false ;
		search_match_tester tester(params) ;

		record_pointer rec(new record_local) ;
		BOOST_CHECK(! rec->is_validated()) ;
		BOOST_CHECK(tester.test_validity(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(test_validated_true_false)
	{
		search_query_params params ;
		params.m_only_validated = true ;
		search_match_tester tester(params) ;

		record_pointer rec(new record_local) ;
		BOOST_CHECK(! rec->is_validated()) ;
		BOOST_CHECK(! tester.test_validity(rec)) ;
	}
	BOOST_AUTO_TEST_CASE(test_validated_true)
	{
		search_query_params params ;
		params.m_only_validated = true ;
		search_match_tester tester(params) ;

		record_pointer rec(new record_local) ;
		rec->set_validated_on() ;
		BOOST_CHECK(rec->is_validated()) ;
		BOOST_CHECK(tester.test_validity(rec)) ;
	}

	// normalize
	BOOST_AUTO_TEST_CASE(test_normalize_case)
	{
		search_query_params params ;
		params.m_ignore_case = true ;
		search_match_tester tester(params) ;

		wstring query = L"ABC" ;
		tester.normalize(query) ;

		wstring expected = L"abc" ;

		BOOST_CHECK_EQUAL(expected, query) ;
	}

	BOOST_AUTO_TEST_CASE(test_normalize_hira_kara)
	{
		search_query_params params ;
		params.m_ignore_case = true ;
		params.m_ignore_hira_kata = true ;
		search_match_tester tester(params) ;

		wstring query = L"あいうえお" ;
		tester.normalize(query) ;

		wstring expected = L"アイウエオ" ;

		BOOST_CHECK_EQUAL(expected, query) ;
	}

	BOOST_AUTO_TEST_CASE(test_normalize_width)
	{
		search_query_params params ;
		params.m_ignore_width = true ;
		search_match_tester tester(params) ;

		wstring query = L"１２３" ;
		tester.normalize(query) ;

		wstring expected = L"123" ;

		BOOST_CHECK_EQUAL(expected, query) ;
	}

	BOOST_AUTO_TEST_CASE(test_mark_up_string)
	{
		search_query_params params ;
		search_match_tester tester(params) ;

		wstring base = L"1234567" ;
		wstring sub = L"345" ;

		wstring actual = tester.mark_up_string(base,
											   base.find(sub),
											   sub.size()) ;

		wstring expected = L"12<span class=\"concordance_match\">345</span>67" ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}

	BOOST_AUTO_TEST_CASE(is_match_one)
	{
		record_pointer rec1(new record_local) ;
		rec1->set_source(L"egg 1") ;

		search_query_params params ;
		params.m_use_regex = false ;
		params.m_source = L"egg" ;
		search_match_tester matcher(params) ;

		matcher.is_match(rec1) ;
		search_match_ptr match1 = matcher.get_search_match(rec1) ;

		string expected = "<span class=\"concordance_match\">egg</span> 1" ;
		string actual = CStringA(match1->get_markup()->GetSource().c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE(is_match_two)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		record_pointer rec1(new record_local) ;
		rec1->set_source(L"egg 1") ;

		record_pointer rec2(new record_local) ;
		rec2->set_source(L"egg 2") ;

		search_query_params params ;
		params.m_use_regex = false ;
		params.m_source = L"egg" ;
		search_match_tester matcher(params) ;

		matcher.set_search_match(mem.make_match()) ;
		matcher.is_match(rec1) ;
		search_match_ptr match1 = matcher.get_search_match(rec1) ;
		matcher.set_search_match(mem.make_match()) ;
		matcher.is_match(rec2) ;
		search_match_ptr match2 = matcher.get_search_match(rec2) ;

		string expected = "<span class=\"concordance_match\">egg</span> 1" ;
		string actual = CStringA(match1->get_markup()->GetSource().c_str()) ;
		BOOST_CHECK_EQUAL(expected, actual) ;

		expected = "<span class=\"concordance_match\">egg</span> 2" ;
		actual = (LPCSTR)CStringA(match2->get_markup()->GetSource().c_str()) ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// gloss_match_tester
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( test_gloss_match_tester )

	using namespace mem_engine ;
	// gloss_match_tester
	BOOST_AUTO_TEST_CASE(is_match_one)
	{
		record_pointer rec1(new record_local) ;
		rec1->set_source(L"spam") ;

		gloss_match_tester matcher(L"I like spam and eggs") ;

		matcher.test_source(rec1) ;
		search_match_ptr match1 = matcher.get_search_match() ;

		string expected = "spam" ;
		string actual = CStringA(match1->get_markup()->GetSource().c_str()) ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( is_match_two)
	{
		// create a local memory
		memory_local mem(app_props::get_props()) ;

		record_pointer rec1(new record_local) ;
		rec1->set_source(L"spam") ;

		record_pointer rec2(new record_local) ;
		rec2->set_source(L"eggs") ;

		gloss_match_tester matcher(L"I like spam and eggs") ;

		matcher.set_search_match(mem.make_match()) ;
		matcher.test_source(rec1) ;
		search_match_ptr match1 = matcher.get_search_match() ;
		matcher.set_search_match(mem.make_match()) ;
		matcher.test_source(rec2) ;
		search_match_ptr match2 = matcher.get_search_match() ;

		string expected = "spam" ;
		string actual = CStringA(match1->get_markup()->GetSource().c_str()) ;
		BOOST_CHECK_EQUAL(expected, actual) ;

		expected = "eggs" ;
		actual = (LPCSTR)CStringA(match2->get_markup()->GetSource().c_str()) ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif