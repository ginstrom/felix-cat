/*!
	@file tmx_props.h
	@brief TMX <prop> and <note> elements, stored as extra strings (#21).
 */

#pragma once

#include <map>

namespace tmx_props
{
	//! Extra strings: the key, and the value as escaped text ("&lt;", "&amp;"...)
	typedef std::map<wstring, wstring> prop_map ;

	//! The key that <note> elements are stored under
	extern const wchar_t * const NOTE_KEY ;

	/** Turns a prop's type into a key that's safe in Felix's own files.

		The key is used as a tag name there, so spaces, punctuation, and names that
		Felix uses itself are stored as _xHHHH_. Letters, numbers, and - _ . : are kept.
	 */
	wstring encode_key(const wstring &type) ;
	//! Turns the key back into the prop's type
	wstring decode_key(const wstring &key) ;

	/** Adds the props and notes in `xml` to `props`.

		If a key is already used for another value, the new one gets a number: "note.2".
		`xml` mustn't include a <seg>, because a segment can contain any tag.
	 */
	void read_props(const wstring &xml, prop_map &props) ;

	//! The <prop> and <note> elements, each on a new line after `indent`.
	//! Leaves out the items that Felix shows on its own pages, such as the memory's name.
	wstring write_props(const prop_map &props, const wstring &indent) ;
}
