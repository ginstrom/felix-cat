#pragma once

// Names in .ftm and TMX files (#226)
namespace xml_names
{
	// "]]>" isn't allowed in XML text either
	inline bool needs_cdata(const wstring &name)
	{
		return name.find_first_of(L"&<") != wstring::npos || name.find(L"]]>") != wstring::npos ;
	}

	//! Whether the text at `pos`, just after a "<", is a tag that .ftm readers look for
	inline bool is_format_tag(const wstring &name, size_t pos)
	{
		if (pos < name.size() && name[pos] == L'/')
		{
			++pos ;
		}
		// "<record" covers <record> and <records>; the extra strings have an attribute
		if (name.compare(pos, 6, L"record") == 0 || name.compare(pos, 7, L"string ") == 0)
		{
			return true ;
		}
		const wchar_t *const tags[] = {
			L"memory>", L"head>", L"id>", L"source>", L"trans>", L"context>", L"creator>", L"modified_by>",
			L"reliability>", L"validated>", L"ref_count>", L"date_created>", L"last_modified>", L"created>",
			L"modified>", L"created_on>", L"modified_on>", L"field>", L"client>", L"source_language>",
			L"target_language>", L"creation_tool>", L"creation_tool_version>", L"num_records>", L"locked>",
			L"is_memory>", L"extra_strings>", L"string>" } ;
		for (const wchar_t *tag : tags)
		{
			if (name.compare(pos, wcslen(tag), tag) == 0)
			{
				return true ;
			}
		}
		return false ;
	}

	//! The text of the element that holds `name`: CDATA only if the name needs it.
	//! The file is searched for its tags, so none of them may appear in a name:
	//! the section ends after the "<" and another takes the rest. Other names stay
	//! in one section, which is all that 3.1.2 reads.
	inline wstring element_text(const wstring &name)
	{
		if (! needs_cdata(name))
		{
			return name ;
		}
		const wstring split = L"]]><![CDATA[" ;
		wstring text = L"<![CDATA[" ;
		for (size_t i = 0 ; i < name.size() ; ++i)
		{
			// a CDATA section can't hold "]]>"
			if (name.compare(i, 3, L"]]>") == 0)
			{
				text += L"]]" + split + L">" ;
				i += 2 ;
				continue ;
			}
			text += name[i] ;
			if (name[i] == L'<' && is_format_tag(name, i + 1))
			{
				text += split ;
			}
		}
		return text + L"]]>" ;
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
