#include "stdafx.h"
#include "edit_page.h"
#include "ViewCollectionWalker.h"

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

	// The elements with IDs that are part of the page itself. A record's text can have
	// elements with any ID in it, and copied rows can be pasted into a field, so
	// nothing inside a field counts. Glossary matches also have hidden details, with
	// the record's text in them again. There, row numbers don't count, and neither do
	// fields that the row already has. Users' own templates can have other fields there.
	// Call this before changing the page: elements that have been removed from a field
	// are no longer inside it.
	element_list get_page_elements(const element_list &elements)
	{
		element_list found ;
		element_wrapper_ptr field ;
		element_wrapper_ptr details ;
		std::set<wstring> row_ids ;

		FOREACH(element_wrapper_ptr element, elements)
		{
			const wstring id = element->get_id() ;
			if (id.empty() || (field && field->contains(element)))
			{
				continue ;
			}
			const bool is_row = str::is_int_rep(id) ;
			const bool is_in_details = details && details->contains(element) ;
			if (is_in_details && (is_row || row_ids.find(id) != row_ids.end()))
			{
				continue ;
			}

			found.push_back(element) ;
			if (is_row)
			{
				row_ids.clear() ;
				continue ;
			}
			row_ids.insert(id) ;
			if (is_field(id))
			{
				field = element ;
			}
			else if (! is_in_details && id.find(L"item_") == 0)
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
	// text, unless it's now empty.
	void save_row(const page_row &row, std::shared_ptr<memory_model> memories, edit_page::match_list &saved)
	{
		CViewCollectionWalker walker ;
		record_pointer rec = row.m_match->get_record() ;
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
			edit_page::match_list not_used ;
			walker.AddRecordToList(rec, memories, row.m_match, not_used) ;
			throw ;
		}
		if (rec->is_valid_record())
		{
			walker.AddRecordToList(rec, memories, row.m_match, saved) ;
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
}

void save_edit_page(const element_list &elements, const edit_page &page)
{
	search_match_ptr match = get_first_match(page) ;
	tag_name_holder &tags = tag_name_holder::instance() ;
	CViewCollectionWalker walker ;
	// matches whose records were empty before their text was saved
	edit_page::match_list empty_matches ;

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
		else if (match)
		{
			walker.ElementToRecord(element, match->get_record()) ;
		}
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

	FOREACH(const page_row &row, rows)
	{
		save_row(row, memories, saved) ;
	}
	matches->set_matches(saved) ;
}
