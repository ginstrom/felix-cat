#include "stdafx.h"
#include "replacer.h"

namespace replacer
{

	bool startswith(wstring from, wstring tag)
	{
		return boost::trim_copy(from).substr(0, tag.size()) == tag ;
	}
	wstring getrest(wstring from, wstring tag)
	{
		return boost::trim_copy(from.substr(tag.size())) ;
	}
	void parse_datetime_from_string(misc_wrappers::date &thedate, const wstring datestring)
	{
		if (datestring.empty())
		{
			// clear the date
			thedate = misc_wrappers::date() ;
			return ;
		}
		textstream_reader<wchar_t> reader ;
		const wstring local_datestring = boost::trim_copy(datestring) ;

		// split the date string into date and time components
		// (separated by space)
		// may only have date, in which case the vector will have
		// one member
		std::vector<wstring> date_time ;
		reader.set_buffer(local_datestring.c_str()) ;
		reader.split(date_time, L" ") ;

		// parse the date portion
		parse_date(date_time[0], thedate);
		// parse the time portion, if any
		if (date_time.size() > 1)
		{
			parse_time(date_time[1], thedate) ;
		}

	}

	// HH:MM:SS
	void parse_time(const wstring &timestring, misc_wrappers::date &thedate ) 
	{
		textstream_reader<wchar_t> reader ;
		reader.set_buffer(timestring.c_str()) ;
		std::vector<wstring> bits ;
		reader.split(bits, L":") ;
		if (bits.size() >= 1)
		{
			thedate.set_hour(bits[0]) ;
		}
		if (bits.size() >= 2)
		{
			thedate.set_minute(bits[1]) ;
		}
		if (bits.size() >= 3)
		{
			thedate.set_second(bits[2]) ;
		}
		if (bits.size() >= 4)
		{
			thedate.set_milliseconds(bits[3]) ;
		}
	}
	// YYYY/MM/DD
	void parse_date(const wstring &datestring, misc_wrappers::date &thedate ) 
	{
		textstream_reader<wchar_t> reader ;
		reader.set_buffer(datestring.c_str()) ;
		std::vector<wstring> bits ;
		reader.split(bits, L"-/") ;
		if (bits.size() >= 1)
		{
			thedate.set_year(bits[0]) ;
		}
		if (bits.size() >= 2)
		{
			thedate.set_month(bits[1]) ;
		}
		if (bits.size() >= 3)
		{
			thedate.set_day(bits[2]) ;
		}
	}

	bool dates_match(const misc_wrappers::date rec_date,
		const misc_wrappers::date query)
	{
		// year
		if (rec_date.wYear != query.wYear)
		{
			return false ;
		}
		// month
		ATLASSERT(rec_date.wYear == query.wYear) ;
		if (! query.wMonth)
		{
			return true ;
		}
		if (rec_date.wMonth != query.wMonth)
		{
			return false ;
		}
		// day
		ATLASSERT(rec_date.wMonth == query.wMonth) ;
		if (! query.wDay)
		{
			return true ;
		}
		if (rec_date.wDay != query.wDay)
		{
			return false ;
		}

		// hour
		if (rec_date.wHour != query.wHour)
		{
			return false ;
		}
		// minute
		if (rec_date.wMinute != query.wMinute)
		{
			return false ;
		}
		// second
		if (rec_date.wSecond != query.wSecond)
		{
			return false ;
		}
		return true ;
	}
	// is rec_date after the query?
	bool date_after(const misc_wrappers::date rec_date,
		const misc_wrappers::date query)
	{
		// we need this, because we match on partial info.
		// e.g., `2000-10` == `2000-10-05`
		if (dates_match(rec_date, query))
		{
			return false ;
		}
		return rec_date > query ;

	}
	// replace `from` with `to`
	record_pointer do_replace(record_pointer rec, wstring from, wstring to)
	{
		// text fields -- source, trans, context
		if (startswith(from, L"source:"))
		{
			return source(rec, getrest(from, L"source:"), to) ;
		}
		if (startswith(from, L"trans:"))
		{
			return trans(rec, getrest(from, L"trans:"), to) ;
		}
		if (startswith(from, L"context:"))
		{
			return context(rec, getrest(from, L"context:"), to) ;
		}

		// non-text fields: reliability, validated, etc.
		if (startswith(from, L"reliability:"))
		{
			return reliability(rec, to) ;
		}
		if (startswith(from, L"validated:"))
		{
			return validated(rec, to) ;
		}
		if (startswith(from, L"created-by:"))
		{
			return created_by(rec, getrest(from, L"created-by:"), to) ;
		}
		if (startswith(from, L"modified-by:"))
		{
			return modified_by(rec, getrest(from, L"modified-by:"), to) ;
		}
		if (startswith(from, L"refcount:"))
		{
			return refcount(rec, to) ;
		}

		if (startswith(from, L"created:"))
		{
			return date_created(rec, to) ;
		}
		if (startswith(from, L"modified:"))
		{
			return date_modified(rec, to) ;
		}

		return none_specified(rec, from, to) ;
	}

	record_pointer replaced_copy(record_pointer rec, wstring from, wstring to)
	{
		record_pointer copy = rec->clone() ;
		do_replace(copy, from, to) ;
		return copy ;
	}

	bool is_whole_field(const wstring from)
	{
		return boost::trim_copy(from) == L"*" ;
	}

	namespace
	{
		bool all_digits(const wstring &text, size_t max_len)
		{
			if (text.empty() || text.size() > max_len)
			{
				return false ;
			}
			FOREACH(wchar_t c, text)
			{
				if (c < L'0' || c > L'9')
				{
					return false ;
				}
			}
			return true ;
		}

		bool is_leap_year(unsigned year)
		{
			return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0 ;
		}

		unsigned days_in_month(unsigned year, unsigned month)
		{
			static const unsigned days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31} ;
			if (month == 2 && is_leap_year(year))
			{
				return 29 ;
			}
			return days[month-1] ;
		}

		// split on any of `separators`, keeping empty pieces
		std::vector<wstring> split_on(const wstring &text, const wchar_t *separators)
		{
			std::vector<wstring> bits ;
			boost::split(bits, text, boost::is_any_of(separators)) ;
			return bits ;
		}
	}

	bool parse_count(const wstring text, size_t &count)
	{
		const wstring trimmed = boost::trim_copy(text) ;
		if (! all_digits(trimmed, 9))
		{
			return false ;
		}
		count = boost::lexical_cast<size_t>(trimmed) ;
		return true ;
	}

	bool parse_reliability(const wstring text, size_t &reliability)
	{
		size_t val = 0 ;
		if (! parse_count(text, val) || val > mem_engine::MAX_RELIABILITY)
		{
			return false ;
		}
		reliability = val ;
		return true ;
	}

	bool parse_bool(const wstring text, bool &val)
	{
		const wstring trimmed = boost::trim_copy(text) ;
		if (boost::iequals(trimmed, L"true"))
		{
			val = true ;
			return true ;
		}
		if (boost::iequals(trimmed, L"false"))
		{
			val = false ;
			return true ;
		}
		return false ;
	}

	bool try_parse_datetime(misc_wrappers::date &thedate, const wstring datestring)
	{
		const wstring trimmed = boost::trim_copy(datestring) ;
		if (trimmed.empty())
		{
			return false ;
		}
		std::vector<wstring> date_time ;
		boost::split(date_time, trimmed, boost::is_any_of(L" "), boost::token_compress_on) ;
		if (date_time.size() > 2)
		{
			return false ;
		}
		const std::vector<wstring> date_bits = split_on(date_time[0], L"-/") ;
		if (date_bits.size() > 3 || ! all_digits(date_bits[0], 4))
		{
			return false ;
		}
		for (size_t i = 1 ; i < date_bits.size() ; ++i)
		{
			if (! all_digits(date_bits[i], 2))
			{
				return false ;
			}
		}
		if (date_time.size() > 1)
		{
			const std::vector<wstring> time_bits = split_on(date_time[1], L":") ;
			if (time_bits.size() > 4)
			{
				return false ;
			}
			for (size_t i = 0 ; i < time_bits.size() ; ++i)
			{
				if (! all_digits(time_bits[i], i < 3 ? 2 : 3))
				{
					return false ;
				}
			}
		}
		parse_datetime_from_string(thedate, trimmed) ;
		return true ;
	}

	bool is_valid_date(const misc_wrappers::date &thedate, bool partial_ok)
	{
		if (thedate.wYear < 1601 || thedate.wYear > 9999)
		{
			return false ;
		}
		if (thedate.wMonth == 0)
		{
			return partial_ok && thedate.wDay == 0 ;
		}
		if (thedate.wMonth > 12)
		{
			return false ;
		}
		if (thedate.wDay == 0)
		{
			return partial_ok ;
		}
		if (thedate.wDay > days_in_month(thedate.wYear, thedate.wMonth))
		{
			return false ;
		}
		return thedate.wHour < 24 && thedate.wMinute < 60
			&& thedate.wSecond < 60 && thedate.wMilliseconds < 1000 ;
	}

	void replace_text( wstring &old, const wstring &from, const wstring &to )
	{
		const wstring REGEX_TAG = L"regex:" ;
		if (boost::starts_with(from, REGEX_TAG))
		{
			const wstring pattern  = L"(" + getrest(from, REGEX_TAG) + L")" ;
			boost::wregex from_regex( pattern, boost::regex::extended|boost::regex::icase) ;
			old = boost::regex_replace(old, from_regex, to) ;
		}
		else
		{
			boost::replace_all(old, from, to) ;
		}
	}
	// replace in one named field; `tag:*` replaces the whole field (#24)
	void replace_field( wstring &old, const wstring &from, const wstring &to )
	{
		if (is_whole_field(from))
		{
			old = to ;
			return ;
		}
		replace_text(old, from, to) ;
	}

	record_pointer source(record_pointer rec, wstring from, wstring to)
	{
		wstring old_source = rec->get_source_rich() ;
		replace_field(old_source, from, to);
		rec->set_source(old_source) ;
		return rec ;
	}
	record_pointer trans(record_pointer rec, wstring from, wstring to)
	{
		wstring old_trans = rec->get_trans_rich() ;
		replace_field(old_trans, from, to) ;
		rec->set_trans(old_trans) ;
		return rec ;
	}
	record_pointer context(record_pointer rec, wstring from, wstring to)
	{
		wstring old_context = rec->get_context_rich() ;
		replace_field(old_context, from, to) ;
		rec->set_context(old_context) ;
		return rec ;
	}
	// if not field is specified, replace in source, trans, and context
	// (an untagged `*` is plain text here, never "the whole field")
	record_pointer none_specified(record_pointer rec, wstring from, wstring to)
	{
		wstring text = rec->get_source_rich() ;
		replace_text(text, from, to) ;
		rec->set_source(text) ;

		text = rec->get_trans_rich() ;
		replace_text(text, from, to) ;
		rec->set_trans(text) ;

		text = rec->get_context_rich() ;
		replace_text(text, from, to) ;
		rec->set_context(text) ;
		return rec ;
	}

	record_pointer created_by(record_pointer rec, wstring from, wstring to)
	{
		wstring old = rec->get_creator() ;
		replace_field(old, from, to) ;
		rec->set_creator(old) ;
		return rec ;
	}
	record_pointer date_created(record_pointer rec, wstring created_on)
	{
		misc_wrappers::date old = rec->get_created() ;
		if (! try_parse_datetime(old, created_on) || ! is_valid_date(old, false))
		{
			throw invalid_value(L"created", created_on) ;
		}
		rec->set_created(old) ;
		return rec ;
	}
	record_pointer modified_by(record_pointer rec,  wstring from, wstring to)
	{
		wstring old = rec->get_modified_by() ;
		replace_field(old, from, to) ;
		rec->set_modified_by(old) ;
		return rec ;
	}
	record_pointer date_modified(record_pointer rec, wstring modified_on)
	{
		misc_wrappers::date old = rec->get_modified() ;
		if (! try_parse_datetime(old, modified_on) || ! is_valid_date(old, false))
		{
			throw invalid_value(L"modified", modified_on) ;
		}
		rec->set_modified(old) ;
		return rec ;
	}
	record_pointer reliability(record_pointer rec, wstring reliability_score)
	{
		size_t val = 0 ;
		if (! parse_reliability(reliability_score, val))
		{
			throw invalid_value(L"reliability", reliability_score) ;
		}
		rec->set_reliability(val) ;
		return rec ;
	}
	record_pointer refcount(record_pointer rec, wstring ref_count)
	{
		size_t val = 0 ;
		if (! parse_count(ref_count, val))
		{
			throw invalid_value(L"refcount", ref_count) ;
		}
		rec->set_refcount(val) ;
		return rec ;
	}

	record_pointer validated(record_pointer rec, wstring isvalidated)
	{
		bool val = false ;
		if (! parse_bool(isvalidated, val))
		{
			throw invalid_value(L"validated", isvalidated) ;
		}
		rec->set_validated(val) ;
		return rec ;
	}

}
