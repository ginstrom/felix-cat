#pragma once

#include <algorithm>

// Names in .ftm and TMX files (#226)
namespace xml_names
{
	// "]]>" isn't allowed in XML text either
	inline bool needs_cdata(const wstring &name)
	{
		return name.find_first_of(L"&<") != wstring::npos || name.find(L"]]>") != wstring::npos ;
	}

	//! The text of the element that holds `name`: CDATA only if the name needs it
	inline wstring element_text(const wstring &name)
	{
		if (! needs_cdata(name))
		{
			return name ;
		}
		// A CDATA section can't hold "]]>", so it's split between two sections
		return L"<![CDATA[" + boost::replace_all_copy(name, L"]]>", L"]]]]><![CDATA[>") + L"]]>" ;
	}

	//! True if `xml` is nothing but CDATA sections; `text` gets what they hold
	inline bool read_cdata(const wstring &xml, wstring &text)
	{
		const wstring start = L"<![CDATA[" ;
		const wstring end = L"]]>" ;
		wstring held ;
		size_t pos = 0 ;
		do
		{
			if (xml.compare(pos, start.size(), start) != 0)
			{
				return false ;
			}
			const size_t close = xml.find(end, pos + start.size()) ;
			if (close == wstring::npos)
			{
				return false ;
			}
			held.append(xml, pos + start.size(), close - pos - start.size()) ;
			pos = close + end.size() ;
		} while (pos < xml.size()) ;

		text = held ;
		return true ;
	}

	inline const char *find_text(const char *text, const char *what) { return strstr(text, what) ; }
	inline const wchar_t *find_text(const wchar_t *text, const wchar_t *what) { return wcsstr(text, what) ; }

	//! The first `what` in `text` that isn't inside a CDATA section, or NULL.
	//! A name can hold the tags that the file is searched for.
	template <class CHAR_T>
	const CHAR_T *find_outside_cdata(const CHAR_T *text, const CHAR_T *what,
		const CHAR_T *cdata_start, const CHAR_T *cdata_end)
	{
		for (;;)
		{
			const CHAR_T *found = find_text(text, what) ;
			if (! found)
			{
				return NULL ;
			}
			// only a section that starts before `found` matters, and the text
			// past `found` may not end in a NUL
			const CHAR_T *section = std::search(text, found, cdata_start, cdata_start + 9) ;
			if (section == found)
			{
				return found ;
			}
			const CHAR_T *close = find_text(section, cdata_end) ;
			if (! close) // not a section: an older version wrote a name with this text
			{
				return found ;
			}
			text = close + 3 ;
		}
	}
	inline const char *find_outside_cdata(const char *text, const char *what)
	{
		return find_outside_cdata<char>(text, what, "<![CDATA[", "]]>") ;
	}
	inline const wchar_t *find_outside_cdata(const wchar_t *text, const wchar_t *what)
	{
		return find_outside_cdata<wchar_t>(text, what, L"<![CDATA[", L"]]>") ;
	}

	//! The end tag of the element whose value starts at `value`, or NULL.
	//! A name in CDATA can hold the end tag itself.
	inline const wchar_t *find_value_end(const wchar_t *value, const wchar_t *end_tag)
	{
		const wchar_t *pos = value ;
		while (wcsncmp(pos, L"<![CDATA[", 9) == 0)
		{
			const wchar_t *close = wcsstr(pos, L"]]>") ;
			if (! close)
			{
				break ;
			}
			pos = close + 3 ;
			if (wcsncmp(pos, end_tag, wcslen(end_tag)) == 0)
			{
				return pos ;
			}
		}
		// not CDATA through to the end tag: an older version wrote the text as it was
		return wcsstr(value, end_tag) ;
	}

	//! The </record> that ends the record starting at `record`, or NULL
	inline const wchar_t *find_record_end(const wchar_t *record)
	{
		const wchar_t *const names[][2] = {
			{ L"<creator>", L"</creator>" },
			{ L"<modified_by>", L"</modified_by>" } } ;

		const wchar_t *end = wcsstr(record, L"</record>") ;
		for (size_t i = 0 ; end && i < 2 ; ++i)
		{
			const wchar_t *start_tag = names[i][0] ;
			const wchar_t *open = std::search(record, end, start_tag, start_tag + wcslen(start_tag)) ;
			if (open == end)
			{
				continue ;
			}
			const wchar_t *value_end = find_value_end(open + wcslen(start_tag), names[i][1]) ;
			if (value_end && value_end > end)
			{
				end = wcsstr(value_end, L"</record>") ;
			}
		}
		return end ;
	}

	//! `name` as a TMX attribute value
	inline wstring escape_attribute(const wstring &name)
	{
		wstring escaped ;
		escaped.reserve(name.size()) ;
		for (const wchar_t c : name)
		{
			switch (c)
			{
			case L'&': escaped += L"&amp;" ; break ;
			case L'<': escaped += L"&lt;" ; break ;
			case L'>': escaped += L"&gt;" ; break ;
			case L'"': escaped += L"&quot;" ; break ;
			// Felix's reader ends a value at either kind of quote
			case L'\'': escaped += L"&apos;" ; break ;
			default: escaped += c ;
			}
		}
		return escaped ;
	}

	//! Adds the character that `entity` (without its & and ;) stands for. XML's own entities only.
	inline bool add_entity(wstring &text, const wstring &entity)
	{
		if (entity == L"amp") { text += L'&' ; return true ; }
		if (entity == L"lt") { text += L'<' ; return true ; }
		if (entity == L"gt") { text += L'>' ; return true ; }
		if (entity == L"quot") { text += L'"' ; return true ; }
		if (entity == L"apos") { text += L'\'' ; return true ; }
		if (entity.size() < 2 || entity[0] != L'#')
		{
			return false ;
		}
		const bool is_hex = entity[1] == L'x' ;
		const wchar_t *digits = entity.c_str() + ( is_hex ? 2 : 1 ) ;
		wchar_t *end = NULL ;
		const unsigned long code = iswxdigit(*digits) ? wcstoul(digits, &end, is_hex ? 16 : 10) : 0 ;
		if (code == 0 || code > 0x10FFFF || *end != 0)
		{
			return false ;
		}
		if (code > 0xFFFF)
		{
			text += static_cast<wchar_t>(0xD800 + ( ( code - 0x10000 ) >> 10 )) ;
			text += static_cast<wchar_t>(0xDC00 + ( ( code - 0x10000 ) & 0x3FF )) ;
		}
		else
		{
			text += static_cast<wchar_t>(code) ;
		}
		return true ;
	}

	//! A TMX attribute value as text. Anything that isn't an entity is kept as it is,
	//! because Felix 3.1.2 and earlier didn't escape names.
	inline wstring decode_attribute(const wstring &value)
	{
		wstring text ;
		text.reserve(value.size()) ;
		for (size_t i = 0 ; i < value.size() ; ++i)
		{
			if (value[i] == L'&')
			{
				const size_t end = value.find(L';', i) ;
				if (end != wstring::npos && end - i <= 10
					&& add_entity(text, value.substr(i + 1, end - i - 1)))
				{
					i = end ;
					continue ;
				}
			}
			text += value[i] ;
		}
		return text ;
	}
}
