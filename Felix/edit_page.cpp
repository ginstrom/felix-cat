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

	FOREACH(element_wrapper_ptr element, elements)
	{
		const wstring id = element->get_id() ;
		if (id.empty())
		{
			continue ;
		}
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

	FOREACH(element_wrapper_ptr element, elements)
	{
		const wstring id = element->get_id() ;
		if (id.empty())
		{
			continue ;
		}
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
