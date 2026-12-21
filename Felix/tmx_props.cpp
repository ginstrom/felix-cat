#include "StdAfx.h"
#include "tmx_props.h"
#include "logging.h"
#include "tag_stripper.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace tmx_props
{
	const wchar_t * const NOTE_KEY = L"note" ;

	namespace
	{
		//! Names that Felix's own files or pages use
		bool is_reserved(const wstring &name)
		{
			static const wchar_t * const names[] = {
				L"record", L"id", L"source", L"trans", L"context",
				L"creator", L"modified_by", L"created", L"modified",
				L"date_created", L"last_modified",
				L"ref_count", L"refcount", L"validated", L"reliability",
				L"mem", L"memory", L"query", NOTE_KEY
			} ;
			for (const wchar_t *reserved : names)
			{
				if (boost::iequals(name, reserved))
				{
					return true ;
				}
			}
			return false ;
		}

		bool is_digit(const wchar_t c)
		{
			return c >= L'0' && c <= L'9' ;
		}
		bool is_ascii_letter(const wchar_t c)
		{
			return ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) ;
		}
		bool is_surrogate(const wchar_t c)
		{
			return c >= 0xD800 && c <= 0xDFFF ;
		}

		//! The position of the '.' in a number that ends the name (as in "note.2"), or npos
		size_t find_number_suffix(const wstring &name)
		{
			const size_t dot = name.find_last_of(L'.') ;
			if (dot == wstring::npos || dot == 0 || dot + 1 == name.size())
			{
				return wstring::npos ;
			}
			for (size_t i = dot + 1 ; i < name.size() ; ++i)
			{
				if (! is_digit(name[i]))
				{
					return wstring::npos ;
				}
			}
			return dot ;
		}

		const size_t ESCAPE_SIZE = 7 ;	// _xHHHH_

		bool is_escape(const wstring &text, const size_t pos)
		{
			if (pos + ESCAPE_SIZE > text.size()
				|| text[pos] != L'_' || text[pos + 1] != L'x' || text[pos + 6] != L'_')
			{
				return false ;
			}
			for (size_t i = pos + 2 ; i < pos + 6 ; ++i)
			{
				if (! is_digit(text[i]) && ! ( text[i] >= L'A' && text[i] <= L'F' ))
				{
					return false ;
				}
			}
			return true ;
		}

		void add_escape(wstring &key, const wchar_t c)
		{
			wchar_t buffer[ESCAPE_SIZE + 1] = {0} ;
			swprintf_s(buffer, L"_x%04X_", static_cast<unsigned int>(c)) ;
			key += buffer ;
		}

		bool is_safe_in_key(const wchar_t c, const bool is_first)
		{
			if (c < 0x80)
			{
				if (is_ascii_letter(c) || c == L'_')
				{
					return true ;
				}
				return ! is_first && ( is_digit(c) || c == L'-' || c == L'.' || c == L':' ) ;
			}
			return c > 0x9F && ! is_surrogate(c) && ! iswspace(c) && ! iswpunct(c) ;
		}

		void add_code_point(wstring &text, const unsigned long code)
		{
			if (code > 0xFFFF)
			{
				text += static_cast<wchar_t>(0xD800 + ( ( code - 0x10000 ) >> 10 )) ;
				text += static_cast<wchar_t>(0xDC00 + ( ( code - 0x10000 ) & 0x3FF )) ;
			}
			else
			{
				text += static_cast<wchar_t>(code) ;
			}
		}

		//! Adds the character that an entity (without its & and ;) stands for.
		bool add_entity(wstring &text, const wstring &entity)
		{
			if (entity.size() > 1 && entity[0] == L'#')
			{
				const bool is_hex = entity[1] == L'x' || entity[1] == L'X' ;
				const wchar_t *digits = entity.c_str() + ( is_hex ? 2 : 1 ) ;
				wchar_t *end = NULL ;
				const unsigned long code = iswxdigit(*digits) ? wcstoul(digits, &end, is_hex ? 16 : 10) : 0 ;
				if (code == 0 || code > 0x10FFFF || *end != 0)
				{
					return false ;
				}
				add_code_point(text, code) ;
				return true ;
			}
			if (entity == L"apos")
			{
				text += L'\'' ;
				return true ;
			}
			if (entity == L"nbsp")
			{
				text += L'\x00A0' ;	// symbol_map makes it an ordinary space
				return true ;
			}
			static const symbol_map symbols ;
			if (! symbols.exists(entity))
			{
				return false ;
			}
			text += symbols.get_val(entity) ;
			return true ;
		}

		wstring decode_entities(const wstring &escaped)
		{
			const size_t MAX_ENTITY_SIZE = 32 ;
			wstring text ;
			text.reserve(escaped.size()) ;
			for (size_t i = 0 ; i < escaped.size() ; ++i)
			{
				if (escaped[i] == L'&')
				{
					const size_t end = escaped.find(L';', i) ;
					if (end != wstring::npos && end - i <= MAX_ENTITY_SIZE
						&& add_entity(text, escaped.substr(i + 1, end - i - 1)))
					{
						i = end ;
						continue ;
					}
				}
				text += escaped[i] ;
			}
			return text ;
		}

		//! Escapes plain text, and drops the characters XML 1.0 doesn't allow
		wstring escape(const wstring &text)
		{
			wstring escaped ;
			escaped.reserve(text.size()) ;
			for (const wchar_t c : text)
			{
				switch (c)
				{
				case L'&': escaped += L"&amp;" ; break ;
				case L'<': escaped += L"&lt;" ; break ;
				case L'>': escaped += L"&gt;" ; break ;
				default:
					if (( c >= 0x20 || c == L'\t' || c == L'\n' || c == L'\r' ) && c < 0xFFFE)
					{
						escaped += c ;
					}
				}
			}
			return escaped ;
		}

		wstring escape_attribute(const wstring &text)
		{
			return boost::replace_all_copy(escape(text), L"\"", L"&quot;") ;
		}

		//! The text of an element, given what's between its tags
		wstring element_text(const wstring &inner_xml)
		{
			const wstring CDATA_START = L"<![CDATA[" ;
			const wstring CDATA_END = L"]]>" ;
			wstring text ;
			size_t pos = 0 ;
			while (pos < inner_xml.size())
			{
				const size_t start = inner_xml.find(CDATA_START, pos) ;
				if (start == wstring::npos)
				{
					break ;
				}
				text += decode_entities(inner_xml.substr(pos, start - pos)) ;
				const size_t cdata = start + CDATA_START.size() ;
				const size_t end = inner_xml.find(CDATA_END, cdata) ;
				if (end == wstring::npos)
				{
					return text + inner_xml.substr(cdata) ;
				}
				text += inner_xml.substr(cdata, end - cdata) ;
				pos = end + CDATA_END.size() ;
			}
			return text + decode_entities(inner_xml.substr(pos)) ;
		}

		bool is_at(const wstring &xml, const size_t pos, const wchar_t *text)
		{
			return xml.compare(pos, wcslen(text), text) == 0 ;
		}

		//! True if a start tag with this name is at `pos`, and not only one that starts with it
		bool is_start_tag(const wstring &xml, const size_t pos, const wstring &name)
		{
			const size_t end = pos + 1 + name.size() ;
			return xml.compare(pos + 1, name.size(), name) == 0
				&& end < xml.size()
				&& ( iswspace(xml[end]) || xml[end] == L'>' || xml[end] == L'/' ) ;
		}

		//! The position of the tag's '>', skipping any in quotes
		size_t find_tag_end(const wstring &xml, size_t pos)
		{
			wchar_t quote = 0 ;
			for ( ; pos < xml.size() ; ++pos)
			{
				const wchar_t c = xml[pos] ;
				if (quote)
				{
					if (c == quote)
					{
						quote = 0 ;
					}
				}
				else if (c == L'"' || c == L'\'')
				{
					quote = c ;
				}
				else if (c == L'>')
				{
					return pos ;
				}
			}
			return wstring::npos ;
		}

		wstring get_type(const wstring &tag)
		{
			static const boost::wregex type_finder(L"\\stype\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')") ;
			boost::wsmatch match ;
			if (! boost::regex_search(tag, match, type_finder))
			{
				return wstring() ;
			}
			return decode_entities(match[1].matched ? match[1].str() : match[2].str()) ;
		}

		void add_prop(prop_map &props, const wstring &key, const wstring &value)
		{
			wstring numbered_key = key ;
			for (int number = 2 ; ; ++number)
			{
				const prop_map::const_iterator pos = props.find(numbered_key) ;
				if (pos == props.end())
				{
					props[numbered_key] = value ;
					return ;
				}
				if (pos->second == value)
				{
					return ;
				}
				numbered_key = key + L"." + int2wstring(number) ;
			}
		}
	}

	wstring encode_key(const wstring &type)
	{
		const wstring name = type.empty() ? wstring(L"prop") : type ;
		const size_t number_suffix = find_number_suffix(name) ;
		const bool reserved = is_reserved(name) ;

		wstring key ;
		for (size_t i = 0 ; i < name.size() ; ++i)
		{
			const bool is_safe = is_safe_in_key(name[i], i == 0)
				&& ! ( i == 0 && reserved )
				&& i != number_suffix
				&& ! is_escape(name, i) ;
			if (is_safe)
			{
				key += name[i] ;
			}
			else
			{
				add_escape(key, name[i]) ;
			}
		}
		return key ;
	}

	wstring decode_key(const wstring &key)
	{
		wstring type ;
		for (size_t i = 0 ; i < key.size() ; )
		{
			if (is_escape(key, i))
			{
				type += static_cast<wchar_t>(wcstoul(key.substr(i + 2, 4).c_str(), NULL, 16)) ;
				i += ESCAPE_SIZE ;
			}
			else
			{
				type += key[i] ;
				++i ;
			}
		}
		return type ;
	}

	void read_props(const wstring &xml, prop_map &props)
	{
		size_t pos = 0 ;
		while (( pos = xml.find(L'<', pos) ) != wstring::npos)
		{
			if (is_at(xml, pos, L"<!--"))
			{
				pos = xml.find(L"-->", pos) ;
				if (pos == wstring::npos)
				{
					return ;
				}
				continue ;
			}
			const bool is_note = is_start_tag(xml, pos, L"note") ;
			if (! is_note && ! is_start_tag(xml, pos, L"prop"))
			{
				++pos ;
				continue ;
			}
			const size_t tag_end = find_tag_end(xml, pos) ;
			if (tag_end == wstring::npos)
			{
				logging::log_warn("TMX file has a note or prop tag with no end") ;
				return ;
			}
			const wstring tag = xml.substr(pos, tag_end - pos) ;
			pos = tag_end + 1 ;
			if (tag[tag.size() - 1] == L'/')
			{
				continue ;
			}
			const size_t text_end = xml.find(is_note ? L"</note" : L"</prop", pos) ;
			if (text_end == wstring::npos)
			{
				logging::log_warn("TMX file has a note or prop with no end tag") ;
				return ;
			}
			const wstring value = escape(element_text(xml.substr(pos, text_end - pos))) ;
			pos = text_end + 1 ;
			if (! value.empty())
			{
				add_prop(props, is_note ? wstring(NOTE_KEY) : encode_key(get_type(tag)), value) ;
			}
		}
	}

	wstring write_props(const prop_map &props, const wstring &indent)
	{
		wstring xml ;
		for (const prop_map::value_type &prop : props)
		{
			wstring key = prop.first ;
			const size_t number_suffix = find_number_suffix(key) ;
			if (number_suffix != wstring::npos && props.count(key.substr(0, number_suffix)))
			{
				key.resize(number_suffix) ;
			}
			const wstring value = escape(decode_entities(prop.second)) ;
			if (value.empty())
			{
				continue ;
			}
			if (key == NOTE_KEY)
			{
				xml += L"\n" + indent + L"<note>" + value + L"</note>" ;
			}
			else if (! is_reserved(key))
			{
				xml += L"\n" + indent + L"<prop type=\"" + escape_attribute(decode_key(key)) + L"\">"
					+ value + L"</prop>" ;
			}
		}
		return xml ;
	}
}
