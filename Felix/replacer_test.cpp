
#include "StdAfx.h"
#include "replacer.h"
#include "miscwrappers.h"
#include "record_local.h"


#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( parse_datetime_from_string_tests )

	using namespace mem_engine;

	BOOST_AUTO_TEST_CASE(year_only)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;

		replacer::parse_datetime_from_string(thedate, L"2010") ;
		BOOST_CHECK_EQUAL(2010, thedate.wYear) ;
		BOOST_CHECK_EQUAL(10, thedate.wMonth) ;
		BOOST_CHECK_EQUAL(1, thedate.wDay) ;
	}
	BOOST_AUTO_TEST_CASE(year_month_slash)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;

		replacer::parse_datetime_from_string(thedate, L"2010/8") ;
		BOOST_CHECK_EQUAL(2010, thedate.wYear) ;
		BOOST_CHECK_EQUAL(8, thedate.wMonth) ;
		BOOST_CHECK_EQUAL(1, thedate.wDay) ;
	}
	BOOST_AUTO_TEST_CASE(year_month_dash)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;

		replacer::parse_datetime_from_string(thedate, L"2010-12") ;
		BOOST_CHECK_EQUAL(2010, thedate.wYear) ;
		BOOST_CHECK_EQUAL(12, thedate.wMonth) ;
		BOOST_CHECK_EQUAL(1, thedate.wDay) ;
	}
	BOOST_AUTO_TEST_CASE(year_month_day)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;

		replacer::parse_datetime_from_string(thedate, L"2010-1-23") ;
		BOOST_CHECK_EQUAL(2010, thedate.wYear) ;
		BOOST_CHECK_EQUAL(1, thedate.wMonth) ;
		BOOST_CHECK_EQUAL(23, thedate.wDay) ;
	}
	BOOST_AUTO_TEST_CASE(yyyy_mm_dd_hh_MM_ss)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;
		thedate.wHour = 1 ;
		thedate.wMinute = 1 ;
		thedate.wSecond = 1 ;

		replacer::parse_datetime_from_string(thedate, L"2010-1-23 11:12:13") ;
		BOOST_CHECK_EQUAL(2010, thedate.wYear) ;
		BOOST_CHECK_EQUAL(1, thedate.wMonth) ;
		BOOST_CHECK_EQUAL(23, thedate.wDay) ;
		BOOST_CHECK_EQUAL(11, thedate.wHour) ;
		BOOST_CHECK_EQUAL(12, thedate.wMinute) ;
		BOOST_CHECK_EQUAL(13, thedate.wSecond) ;
	}
	BOOST_AUTO_TEST_CASE(yyyy_mm_dd_hh_MM)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;
		thedate.wHour = 1 ;
		thedate.wMinute = 1 ;
		thedate.wSecond = 1 ;

		replacer::parse_datetime_from_string(thedate, L"2010-1-23 11:12") ;
		BOOST_CHECK_EQUAL(2010, thedate.wYear) ;
		BOOST_CHECK_EQUAL(1, thedate.wMonth) ;
		BOOST_CHECK_EQUAL(23, thedate.wDay) ;
		BOOST_CHECK_EQUAL(11, thedate.wHour) ;
		BOOST_CHECK_EQUAL(12, thedate.wMinute) ;
		BOOST_CHECK_EQUAL(1, thedate.wSecond) ;
	}

	BOOST_AUTO_TEST_CASE(parses_time)
	{
		misc_wrappers::date lhs, rhs ;
		replacer::parse_datetime_from_string(lhs, L"1999/10/10 05:11:12"); 
		replacer::parse_datetime_from_string(rhs, L"1999/10/10 04:11:12"); 

		BOOST_CHECK(replacer::date_after(lhs, rhs)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( replacer_tests )

	using namespace mem_engine;

	BOOST_AUTO_TEST_CASE(source)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam") ;

		replacer::source(rec, L"spam", L"egg"); 

		BOOST_CHECK_EQUAL(L"egg", rec->get_source_rich()) ;
		BOOST_CHECK_EQUAL("", string2string(rec->get_trans_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(source_japanese)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"ひらがな") ;

		replacer::source(rec, L"ひらがな", L"カタカナ"); 

		BOOST_CHECK_EQUAL(L"カタカナ", rec->get_source_rich()) ;
	}
	BOOST_AUTO_TEST_CASE(source_regex)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam xxx egg") ;

		replacer::source(rec, L"regex:(\\s(\\w\\w\\w)\\s)", L" \\3-\\3 "); 

		wstring expected = L"spam xxx-xxx egg" ;
		BOOST_CHECK_EQUAL(expected, rec->get_source_rich()) ;
	}

	BOOST_AUTO_TEST_CASE(trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_trans(L"spam") ;

		replacer::trans(rec, L"spam", L"egg"); 

		BOOST_CHECK_EQUAL("egg", string2string(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(rec->get_source_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(context)
	{
		record_pointer rec(new record_local) ;
		rec->set_context(L"spam") ;

		replacer::context(rec, L"spam", L"egg"); 

		BOOST_CHECK_EQUAL("egg", string2string(rec->get_context_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(rec->get_source_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(none_specified)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"a spam") ;
		rec->set_trans(L"b spam") ;
		rec->set_context(L"c spam") ;

		replacer::none_specified(rec, L"spam", L"egg"); 

		BOOST_CHECK_EQUAL("a egg", string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL("b egg", string2string(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL("c egg", string2string(rec->get_context_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(created_by)
	{
		record_pointer rec(new record_local) ;
		rec->set_creator(L"Ryan Ginstrom") ;

		replacer::created_by(rec, L"Ryan", L"Reiko"); 

		BOOST_CHECK_EQUAL("Reiko Ginstrom", string2string(rec->get_creator())) ;
	}
	BOOST_AUTO_TEST_CASE(created_by_asterisk)
	{
		record_pointer rec(new record_local) ;
		rec->set_creator(L"Ryan Ginstrom") ;

		replacer::created_by(rec, L"*", L"Reiko"); 

		BOOST_CHECK_EQUAL("Reiko", string2string(rec->get_creator())) ;
	}
	BOOST_AUTO_TEST_CASE(validated_true)
	{
		record_pointer rec(new record_local) ;
		rec->set_validated_off() ;

		replacer::validated(rec, L"true"); 

		BOOST_CHECK(rec->is_validated()) ;
	}
	BOOST_AUTO_TEST_CASE(validated_false)
	{
		record_pointer rec(new record_local) ;
		rec->set_validated_on() ;

		replacer::validated(rec, L"false"); 

		BOOST_CHECK(!rec->is_validated()) ;
	}
	BOOST_AUTO_TEST_CASE(reliability)
	{
		record_pointer rec(new record_local) ;
		rec->set_reliability(5) ;

		replacer::reliability(rec, L"8"); 

		BOOST_CHECK_EQUAL(8, (int)rec->get_reliability()) ;
	}
	BOOST_AUTO_TEST_CASE(refcount)
	{
		record_pointer rec(new record_local) ;
		rec->set_refcount(0) ;

		replacer::refcount(rec, L"100"); 

		BOOST_CHECK_EQUAL(100, (int)rec->get_refcount()) ;
	}
	BOOST_AUTO_TEST_CASE(created)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;
		record_pointer rec(new record_local) ;
		rec->set_created(thedate) ;

		replacer::date_created(rec, L"1999/9/9") ;

		misc_wrappers::date newdate = rec->get_created() ;

		BOOST_CHECK_EQUAL(1999, newdate.wYear) ;
		BOOST_CHECK_EQUAL(9, newdate.wMonth) ;
		BOOST_CHECK_EQUAL(9, newdate.wDay) ;
	}
	BOOST_AUTO_TEST_CASE(modified)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;
		record_pointer rec(new record_local) ;
		rec->set_modified(thedate) ;

		replacer::date_modified(rec, L"1999-9-9") ;

		misc_wrappers::date newdate = rec->get_modified() ;

		BOOST_CHECK_EQUAL(1999, newdate.wYear) ;
		BOOST_CHECK_EQUAL(9, newdate.wMonth) ;
		BOOST_CHECK_EQUAL(9, newdate.wDay) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// do_replace
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( do_replace_tests )

using namespace mem_engine;

	BOOST_AUTO_TEST_CASE(source)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam") ;

		replacer::do_replace(rec, L"source:spam", L"egg") ;

		BOOST_CHECK_EQUAL("egg", string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(rec->get_trans_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_trans(L"spam") ;

		replacer::do_replace(rec, L"trans:spam", L"egg") ;

		BOOST_CHECK_EQUAL("egg", string2string(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(rec->get_source_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(context)
	{
		record_pointer rec(new record_local) ;
		rec->set_context(L"spam") ;

		replacer::do_replace(rec, L"context:spam", L"egg") ;

		BOOST_CHECK_EQUAL("egg", string2string(rec->get_context_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(rec->get_source_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(none_specified)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"a spam") ;
		rec->set_trans(L"b spam") ;
		rec->set_context(L"c spam") ;

		replacer::do_replace(rec, L"spam", L"egg") ;

		BOOST_CHECK_EQUAL("a egg", string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL("b egg", string2string(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL("c egg", string2string(rec->get_context_rich())) ;
	}
	BOOST_AUTO_TEST_CASE(created_by)
	{
		record_pointer rec(new record_local) ;
		rec->set_creator(L"Ryan Ginstrom") ;

		replacer::do_replace(rec, L"created-by:Ryan", L"Reiko") ;

		BOOST_CHECK_EQUAL("Reiko Ginstrom", string2string(rec->get_creator())) ;
	}
	BOOST_AUTO_TEST_CASE(created_by_asterisk)
	{
		record_pointer rec(new record_local) ;
		rec->set_creator(L"Ryan Ginstrom") ;

		replacer::do_replace(rec, L"created-by:*", L"Reiko") ;

		BOOST_CHECK_EQUAL("Reiko", string2string(rec->get_creator())) ;
	}
	BOOST_AUTO_TEST_CASE(validated_true)
	{
		record_pointer rec(new record_local) ;
		rec->set_validated_off() ;

		replacer::do_replace(rec, L"validated:spam", L"true") ;

		BOOST_CHECK(rec->is_validated()) ;
	}
	BOOST_AUTO_TEST_CASE(validated_false)
	{
		record_pointer rec(new record_local) ;
		rec->set_validated_on() ;

		replacer::do_replace(rec, L"validated:", L"false") ;

		BOOST_CHECK(!rec->is_validated()) ;
	}
	BOOST_AUTO_TEST_CASE(reliability)
	{
		record_pointer rec(new record_local) ;
		rec->set_reliability(5) ;

		replacer::do_replace(rec, L"reliability:spam", L"3") ;

		BOOST_CHECK_EQUAL(3, (int)rec->get_reliability()) ;
	}
	BOOST_AUTO_TEST_CASE(refcount)
	{
		record_pointer rec(new record_local) ;
		rec->set_refcount(0) ;

		replacer::do_replace(rec, L"refcount:", L"9") ;

		BOOST_CHECK_EQUAL(9, (int)rec->get_refcount()) ;
	}
	BOOST_AUTO_TEST_CASE(created)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;
		record_pointer rec(new record_local) ;
		rec->set_created(thedate) ;

		replacer::do_replace(rec, L"created:", L"1999-9-9") ;

		misc_wrappers::date newdate = rec->get_created() ;

		BOOST_CHECK_EQUAL(1999, newdate.wYear) ;
		BOOST_CHECK_EQUAL(9, newdate.wMonth) ;
		BOOST_CHECK_EQUAL(9, newdate.wDay) ;
	}
	BOOST_AUTO_TEST_CASE(modified)
	{
		misc_wrappers::date thedate ;
		thedate.wYear = 2000 ;
		thedate.wMonth = 10 ; 
		thedate.wDay = 1 ;
		record_pointer rec(new record_local) ;
		rec->set_modified(thedate) ;

		replacer::do_replace(rec, L"modified:", L"1999-9-9") ;

		misc_wrappers::date newdate = rec->get_modified() ;

		BOOST_CHECK_EQUAL(1999, newdate.wYear) ;
		BOOST_CHECK_EQUAL(9, newdate.wMonth) ;
		BOOST_CHECK_EQUAL(9, newdate.wDay) ;
	}

	// #24: `tag:*` replaces the whole field
	BOOST_AUTO_TEST_CASE(context_asterisk)
	{
		record_pointer rec(new record_local) ;
		rec->set_context(L"old context") ;
		replacer::do_replace(rec, L"context:*", L"new") ;
		BOOST_CHECK_EQUAL(L"new", rec->get_context_rich()) ;
	}
	BOOST_AUTO_TEST_CASE(source_asterisk)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"old source") ;
		replacer::do_replace(rec, L"source:*", L"new") ;
		BOOST_CHECK_EQUAL(L"new", rec->get_source_rich()) ;
	}
	BOOST_AUTO_TEST_CASE(modified_by_asterisk)
	{
		record_pointer rec(new record_local) ;
		rec->set_modified_by(L"Bob") ;
		replacer::do_replace(rec, L"modified-by:*", L"Carol") ;
		BOOST_CHECK_EQUAL(L"Carol", rec->get_modified_by()) ;
	}
	// an untagged * is plain text, so it can't wipe all three fields
	BOOST_AUTO_TEST_CASE(untagged_asterisk_is_text)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"a*b") ;
		rec->set_trans(L"abc") ;
		replacer::do_replace(rec, L"*", L"x") ;
		BOOST_CHECK_EQUAL(L"axb", rec->get_source_rich()) ;
		BOOST_CHECK_EQUAL(L"abc", rec->get_trans_rich()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #25: invalid values for typed fields are rejected and the record is unchanged
BOOST_AUTO_TEST_SUITE( replacer_invalid_value_tests )

	using namespace mem_engine ;

	BOOST_AUTO_TEST_CASE(reliability_not_a_number)
	{
		record_pointer rec(new record_local) ;
		rec->set_reliability(5) ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"reliability:", L"abc"), replacer::invalid_value) ;
		BOOST_CHECK_EQUAL(5, (int)rec->get_reliability()) ;
	}
	BOOST_AUTO_TEST_CASE(reliability_too_high)
	{
		record_pointer rec(new record_local) ;
		rec->set_reliability(5) ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"reliability:", L"10"), replacer::invalid_value) ;
		BOOST_CHECK_EQUAL(5, (int)rec->get_reliability()) ;
	}
	BOOST_AUTO_TEST_CASE(reliability_bounds_accepted)
	{
		record_pointer rec(new record_local) ;
		replacer::do_replace(rec, L"reliability:", L" 9 ") ;
		BOOST_CHECK_EQUAL(9, (int)rec->get_reliability()) ;
		replacer::do_replace(rec, L"reliability:", L"0") ;
		BOOST_CHECK_EQUAL(0, (int)rec->get_reliability()) ;
	}
	BOOST_AUTO_TEST_CASE(refcount_negative)
	{
		record_pointer rec(new record_local) ;
		rec->set_refcount(3) ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"refcount:", L"-1"), replacer::invalid_value) ;
		BOOST_CHECK_EQUAL(3, (int)rec->get_refcount()) ;
	}
	BOOST_AUTO_TEST_CASE(validated_maybe)
	{
		record_pointer rec(new record_local) ;
		rec->set_validated_on() ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"validated:", L"maybe"), replacer::invalid_value) ;
		BOOST_CHECK(rec->is_validated()) ;
	}
	BOOST_AUTO_TEST_CASE(validated_case_insensitive)
	{
		record_pointer rec(new record_local) ;
		rec->set_validated_off() ;
		replacer::do_replace(rec, L"validated:", L"TRUE") ;
		BOOST_CHECK(rec->is_validated()) ;
	}
	BOOST_AUTO_TEST_CASE(created_february_30)
	{
		record_pointer rec(new record_local) ;
		misc_wrappers::date thedate(2001, 3, 4) ;
		rec->set_created(thedate) ;
		try
		{
			replacer::do_replace(rec, L"created:", L"2026-02-30") ;
			BOOST_FAIL("expected invalid_value") ;
		}
		catch (replacer::invalid_value &e)
		{
			BOOST_CHECK_EQUAL(L"created", e.m_field) ;
			BOOST_CHECK_EQUAL(L"2026-02-30", e.m_value) ;
		}
		BOOST_CHECK_EQUAL(2001, rec->get_created().wYear) ;
		BOOST_CHECK_EQUAL(4, rec->get_created().wDay) ;
	}
	BOOST_AUTO_TEST_CASE(created_leap_day_accepted)
	{
		record_pointer rec(new record_local) ;
		replacer::do_replace(rec, L"created:", L"2024-02-29") ;
		BOOST_CHECK_EQUAL(29, rec->get_created().wDay) ;
	}
	BOOST_AUTO_TEST_CASE(modified_text_and_empty)
	{
		record_pointer rec(new record_local) ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"modified:", L"abc"), replacer::invalid_value) ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"modified:", L""), replacer::invalid_value) ;
		BOOST_CHECK_THROW(replacer::do_replace(rec, L"modified:", L"2020-01-01 25:00"), replacer::invalid_value) ;
	}
	BOOST_AUTO_TEST_CASE(is_valid_date_partial)
	{
		BOOST_CHECK(replacer::is_valid_date(misc_wrappers::date(2010, 10, 0), true)) ;
		BOOST_CHECK(! replacer::is_valid_date(misc_wrappers::date(2010, 10, 0), false)) ;
		BOOST_CHECK(! replacer::is_valid_date(misc_wrappers::date(2010, 13, 1), true)) ;
		BOOST_CHECK(! replacer::is_valid_date(misc_wrappers::date(2010, 0, 5), true)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #40: the preview and the commit both use replaced_copy
BOOST_AUTO_TEST_SUITE( replacer_replaced_copy_tests )

	using namespace mem_engine ;

	BOOST_AUTO_TEST_CASE(keeps_creator_and_original)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"aaa") ;
		rec->set_trans(L"bbb") ;
		rec->set_creator(L"Alice") ;
		rec->set_modified_by(L"Bob") ;

		record_pointer copy = replacer::replaced_copy(rec, L"source:aaa", L"ccc") ;

		BOOST_CHECK_EQUAL(L"ccc", copy->get_source_rich()) ;
		BOOST_CHECK_EQUAL(L"Alice", copy->get_creator()) ;
		BOOST_CHECK_EQUAL(L"aaa", rec->get_source_rich()) ;
	}

BOOST_AUTO_TEST_SUITE_END()


#endif 


