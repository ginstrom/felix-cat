#pragma once

#include "record.h"
#include "miscwrappers.h"

namespace replacer
{
	using mem_engine::record_pointer ;

	// Parse the date-time from the datestring
	// This is used by both the search and replace features.
	void parse_datetime_from_string(misc_wrappers::date &thedate, const wstring datestring) ;

	// parse the time from the timestring
	void parse_time(const wstring &timestring, misc_wrappers::date &thedate ) ;
	// parse the date from the datestring
	void parse_date(const wstring &datestring, misc_wrappers::date &thedate ) ;
	// get the rest of the string after the tag
	wstring getrest(wstring from, wstring tag) ;
	/* Do the dates match?
	   Allows year or year/month matching. For example:
	    2010 == 2010-10-10
		2010-10 == 2010-10-10
	*/
	bool dates_match(const misc_wrappers::date query,
		const misc_wrappers::date entry) ;

	/* Is the query before the record date?
	   Allows year or year/month matching. For example:
	    2010 < 2010-10-10
		2010-10 < 2010-11-10
		BUT:
		! 2010-02 < 2010-02-01 (they are equal)
	*/
	bool date_after(const misc_wrappers::date query,
		const misc_wrappers::date entry) ;

	// Thrown by the typed-field replacers when the new value is not valid
	// (#25). The record is left unchanged.
	class invalid_value : public std::runtime_error
	{
	public:
		wstring m_field ;
		wstring m_value ;
		invalid_value(const wstring field, const wstring value) :
			std::runtime_error("invalid replacement value"),
			m_field(field),
			m_value(value)
		{
		}
	};

	// Strict parsers for typed values. They return false for anything that
	// isn't a valid value, instead of throwing or guessing.
	bool parse_reliability(const wstring text, size_t &reliability) ; // 0 to 9
	bool parse_count(const wstring text, size_t &count) ;             // 0 or more
	bool parse_bool(const wstring text, bool &val) ;                  // true or false
	// Parses YYYY[-MM[-DD]][ HH[:MM[:SS]]] into `thedate`, keeping fields
	// that the text leaves out. Returns false on non-numeric text.
	bool try_parse_datetime(misc_wrappers::date &thedate, const wstring datestring) ;
	// Is this a real calendar date and time? With `partial_ok`, a zero month
	// or day means "not given" (as in a search for `created:2010-10`).
	bool is_valid_date(const misc_wrappers::date &thedate, bool partial_ok) ;

	// replace `from` with `to` in `rec`
	// Throws invalid_value for an invalid typed value.
	record_pointer do_replace(record_pointer rec, wstring from, wstring to) ;

	// A copy of `rec` with the replacement made. Both the Replace preview and
	// the commit use this, so the preview shows what will be saved (#40).
	// Throws invalid_value for an invalid typed value.
	record_pointer replaced_copy(record_pointer rec, wstring from, wstring to) ;

	// Does `field` (source, trans, context, created-by, modified-by) ask to
	// replace the whole field? `tag:*` does (#24).
	bool is_whole_field(const wstring from) ;

	// replace in source
	record_pointer source(record_pointer rec, wstring from, wstring to) ;
	// replace in trans
	record_pointer trans(record_pointer rec, wstring from, wstring to) ;
	// replace context
	record_pointer context(record_pointer rec, wstring from, wstring to) ;
	// replace any
	record_pointer none_specified(record_pointer rec, wstring from, wstring to) ;

	record_pointer created_by(record_pointer rec, wstring from, wstring to) ;
	record_pointer date_created(record_pointer rec, wstring created_on) ;
	record_pointer modified_by(record_pointer rec,  wstring from, wstring to) ;
	record_pointer date_modified(record_pointer rec, wstring modified_on) ;
	record_pointer reliability(record_pointer rec, wstring reliability_score) ;
	record_pointer validated(record_pointer rec, wstring isvalidated) ;
	record_pointer refcount(record_pointer rec, wstring ref_count) ;

	// replace text
	void replace_text( wstring &old, const wstring &from, const wstring &to )  ;
}
