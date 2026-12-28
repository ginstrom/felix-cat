#include "stdafx.h"
#include "edit_page.h"
#include "ViewCollectionWalker.h"
#include "tag_stripper.h"

using namespace mem_engine ;

namespace
{
	// The match for the fields before the first row number, or NULL
	search_match_ptr get_first_match(const edit_page &page)
	{
		if (page.m_has_rows || page.m_matches.empty())
		{
			return search_match_ptr() ;
		}
		return page.m_matches[0] ;
	}

	// The match for a numbered row, or NULL if there isn't one
	search_match_ptr get_row_match(const edit_page &page, const wstring &row)
	{
		// the templates for one match always number its row 0
		if (! page.m_has_rows)
		{
			return get_first_match(page) ;
		}
		try
		{
			const long pos = boost::lexical_cast<long>(row) ;
			if (pos >= 0 && static_cast<size_t>(pos) < page.m_matches.size())
			{
				return page.m_matches[pos] ;
			}
		}
		catch (boost::bad_lexical_cast &)
		{
			// too big
		}
		logging::log_warn("Edit Mode: there is no match for row " + string2string(row)) ;
		return search_match_ptr() ;
	}

	// "Creator" and "Modified By" on the full pages
	const LPCWSTR CREATOR_ID = L"creator" ;
	const LPCWSTR MODIFIED_BY_ID = L"modified_by" ;
	// The attribute with the name shown when Edit Mode started, after a "="
	const LPCWSTR SHOWN_NAME = L"felix_shown_name" ;

	bool is_name(element_wrapper_ptr element)
	{
		const wstring id = element->get_id() ;
		return (id == CREATOR_ID || id == MODIFIED_BY_ID)
			&& boost::iequals(element->get_tag(), L"td") ;
	}

	// Gives the record a name that the user has changed. The text on the page is HTML.
	// Every record has these names, so an emptied field is ignored.
	void save_name(element_wrapper_ptr element, record_pointer rec)
	{
		const wstring shown = element->get_attribute(SHOWN_NAME) ;
		const wstring text = element->get_inner_text() ;
		if (shown.empty() || shown == L"=" + text)
		{
			return ;
		}
		wstring name = strip_tags(text) ;
		boost::replace_all(name, L"\x00A0", L" ") ;
		boost::trim(name) ;
		if (name.empty())
		{
			return ;
		}
		if (element->get_id() == CREATOR_ID)
		{
			rec->set_creator(name) ;
		}
		else
		{
			rec->set_modified_by(name) ;
		}
	}

	bool is_field(const wstring &id)
	{
		const tag_name_holder &tags = tag_name_holder::instance() ;
		return id == tags.query_tag
			|| id == tags.source_tag
			|| id == tags.trans_tag
			|| id == tags.context_tag
			|| id == tags.reliability_tag
			|| id == tags.validated_tag
			|| id == tags.dummy_source_id
			|| id == tags.dummy_trans_id ;
	}

	// The box with the QC warnings on the "Added New Entry" page (#134)
	const LPCWSTR QC_WARNING_ID = L"qc_warning" ;

	// The elements with IDs that are part of the page itself. A record's text can have
	// elements with any ID in it, and copied rows can be pasted into a field, so
	// nothing inside a field counts. Glossary matches also have hidden details, with
	// the record's text in them again, in cells with no ID. Felix's templates have no
	// fields there, so nothing inside the details counts either. Nor does anything
	// inside the box with the QC warnings.
	// Call this before changing the page: elements that have been removed from a field
	// are no longer inside it.
	element_list get_page_elements(const element_list &elements)
	{
		element_list found ;
		element_wrapper_ptr field ;
		element_wrapper_ptr details ;

		FOREACH(element_wrapper_ptr element, elements)
		{
			const wstring id = element->get_id() ;
			if (id.empty()
				|| (field && field->contains(element))
				|| (details && details->contains(element)))
			{
				continue ;
			}

			found.push_back(element) ;
			if (is_field(id))
			{
				field = element ;
			}
			else if (id.find(L"item_") == 0 || id == QC_WARNING_ID)
			{
				details = element ;
			}
		}
		return found ;
	}

	// A row of search results or a glossary page
	struct page_row
	{
		search_match_ptr m_match ;
		element_list m_fields ;
	} ;

	// The rows that have a match. Each match is used only once. Fields that aren't in
	// one of these rows are left out.
	std::vector<page_row> get_rows(const element_list &elements, const edit_page &page)
	{
		std::vector<page_row> rows ;
		std::set<search_match_ptr> used ;
		bool is_in_row = false ;

		FOREACH(element_wrapper_ptr element, get_page_elements(elements))
		{
			const wstring id = element->get_id() ;
			if (str::is_int_rep(id))
			{
				page_row row ;
				row.m_match = get_row_match(page, id) ;
				is_in_row = row.m_match && used.insert(row.m_match).second ;
				if (is_in_row)
				{
					rows.push_back(row) ;
				}
			}
			else if (is_in_row)
			{
				rows.back().m_fields.push_back(element) ;
			}
		}
		return rows ;
	}

	// Removes the row's record from its memory, and adds it again with the page's
	// text, unless it's now empty. Then `emptied` gets the match. If this throws, the
	// record may not have been added again, and the match has the only copy of it.
	void save_row(const page_row &row, std::shared_ptr<memory_model> memories,
		edit_page::match_list &saved, edit_page::match_list &emptied)
	{
		CViewCollectionWalker walker ;
		record_pointer rec = row.m_match->get_record() ;
		// if the record can't be added again, the page must still show its new text
		const auto add_record = [&](edit_page::match_list &added)
		{
			row.m_match->set_values_to_record() ;
			walker.AddRecordToList(rec, memories, row.m_match, added) ;
		} ;
		const wstring old_source = rec->get_source_rich() ;
		const wstring old_trans = rec->get_trans_rich() ;

		walker.EraseRecord(row.m_match, memories) ;
		try
		{
			FOREACH(element_wrapper_ptr field, row.m_fields)
			{
				walker.ElementToRecord(field, rec) ;
			}
		}
		catch (...)
		{
			// put it back, or it would be lost
			if (! rec->is_valid_record())
			{
				rec->set_source(old_source) ;
				rec->set_trans(old_trans) ;
			}
			try
			{
				edit_page::match_list not_used ;
				add_record(not_used) ;
			}
			catch (...)
			{
				// the first error is the one to report (#132)
				logging::log_error("Edit Mode: couldn't put a record back") ;
			}
			throw ;
		}
		if (rec->is_valid_record())
		{
			add_record(saved) ;
		}
		else
		{
			emptied.push_back(row.m_match) ;
		}
	}

	void remove_match(felix_query *matches, search_match_ptr match)
	{
		for (size_t i = 0 ; i < matches->size() ; ++i)
		{
			if (matches->at(i) == match)
			{
				matches->erase_at(i) ;
				return ;
			}
		}
	}
}

edit_page make_rows_page(const felix_query *matches)
{
	edit_page page ;
	page.m_has_rows = true ;
	if (matches)
	{
		page.m_matches = matches->m_match_list ;
	}
	return page ;
}

void fill_edit_page(const element_list &elements, const edit_page &page)
{
	search_match_ptr match = get_first_match(page) ;
	tag_name_holder &tags = tag_name_holder::instance() ;
	CViewCollectionWalker walker ;

	FOREACH(element_wrapper_ptr element, get_page_elements(elements))
	{
		const wstring id = element->get_id() ;
		if (str::is_int_rep(id))
		{
			match = get_row_match(page, id) ;
		}
		else if (tags.is_query_tag(id))
		{
			if (page.m_lookup)
			{
				element->set_inner_text(page.m_lookup->get_query_rich()) ;
			}
		}
		else if (match)
		{
			walker.RecordToElement(element, match->get_record()) ;
		}
	}
	remember_names(elements) ;
}

void save_edit_page(const element_list &elements, const edit_page &page)
{
	search_match_ptr match = get_first_match(page) ;
	tag_name_holder &tags = tag_name_holder::instance() ;
	CViewCollectionWalker walker ;
	// matches whose records were empty before their text was saved
	edit_page::match_list empty_matches ;
	// saved last, because saving the other fields sets "Modified By"
	std::vector<std::pair<element_wrapper_ptr, record_pointer>> names ;

	FOREACH(element_wrapper_ptr element, get_page_elements(elements))
	{
		const wstring id = element->get_id() ;
		if (str::is_int_rep(id))
		{
			match = get_row_match(page, id) ;
			if (match && ! match->get_record()->is_valid_record())
			{
				empty_matches.push_back(match) ;
			}
		}
		else if (tags.is_query_tag(id))
		{
			if (page.m_lookup)
			{
				page.m_lookup->set_query(element->get_inner_text()) ;
			}
		}
		else if (match && is_name(element))
		{
			names.push_back(std::make_pair(element, match->get_record())) ;
		}
		else if (match)
		{
			walker.ElementToRecord(element, match->get_record()) ;
		}
	}

	for (const auto &name : names)
	{
		save_name(name.first, name.second) ;
	}

	if (page.m_lookup)
	{
		FOREACH(search_match_ptr empty_match, empty_matches)
		{
			remove_match(page.m_lookup, empty_match) ;
		}
	}
}

void save_rows_page(const element_list &elements,
	std::shared_ptr<memory_model> memories, felix_query *matches)
{
	// before anything changes
	const std::vector<page_row> rows = get_rows(elements, make_rows_page(matches)) ;
	edit_page::match_list saved ;
	edit_page::match_list emptied ;

	try
	{
		FOREACH(const page_row &row, rows)
		{
			// rule matches aren't from a glossary, so there's nothing to save (#127)
			if (row.m_match->get_memory_id() == RULE_MEMORY_ID)
			{
				saved.push_back(row.m_match) ;
				continue ;
			}
			save_row(row, memories, saved, emptied) ;
		}
	}
	catch (...)
	{
		// These records are gone (#132). One that couldn't be added again stays in the
		// list, so that turning Edit Mode on and off again can add it.
		FOREACH(search_match_ptr match, emptied)
		{
			remove_match(matches, match) ;
		}
		throw ;
	}
	matches->set_matches(saved) ;
}

void save_record_page(const element_list &elements, record_pointer record)
{
	CViewCollectionWalker walker ;
	// The record's own text is in its fields, and again in the hidden details
	const element_list page_elements = get_page_elements(elements) ;
	FOREACH(element_wrapper_ptr element, page_elements)
	{
		if (! is_name(element))
		{
			walker.ElementToRecord(element, record) ;
		}
	}
	// last, because saving the other fields sets "Modified By"
	FOREACH(element_wrapper_ptr element, page_elements)
	{
		if (is_name(element))
		{
			save_name(element, record) ;
		}
	}
}

void remember_names(const element_list &elements)
{
	FOREACH(element_wrapper_ptr element, get_page_elements(elements))
	{
		if (is_name(element))
		{
			element->set_attribute(SHOWN_NAME, L"=" + element->get_inner_text()) ;
		}
	}
}

void fill_new_glossary_page(const element_list &elements)
{
	remember_names(elements) ;
	FOREACH(element_wrapper_ptr element, get_page_elements(elements))
	{
		if (element->get_id() == L"context_tmp")
		{
			element->set_inner_text(wstring()) ;
			element->set_id(tag_name_holder::instance().context_tag) ;
			return ;
		}
	}
}

bool save_new_glossary_page(const element_list &elements, memory_pointer mem, record_pointer record)
{
	// Reading the page can fail, so read it into a copy first (#135)
	save_record_page(elements, record->clone()) ;

	mem->erase(record) ;
	save_record_page(elements, record) ;
	return record->is_valid_record() ;
}
