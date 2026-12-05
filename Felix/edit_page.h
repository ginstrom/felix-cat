/*!
	@brief Edit Mode for the pages that show matches, or the record in review.
 */
#pragma once

#include "element_wrapper.h"
#include "memory_model.h"
#include "query.h"
#include "search_match.h"

//! What's on a match page or review page
struct edit_page
{
	typedef std::vector<mem_engine::search_match_ptr> match_list ;

	match_list m_matches ;	//!< the matches on the page, in order
	//! True if a row's number is its position in m_matches. If false, there's
	//! at most one match on the page, and its row's number means nothing.
	bool m_has_rows ;
	//! The lookup that found the matches, or NULL (in review). Saving the page
	//! can change the lookup's text, and remove matches whose records are empty.
	mem_engine::felix_query *m_lookup ;

	edit_page() : m_has_rows(false), m_lookup(NULL) {}
} ;

//! A page with a numbered row for each match, like the search results and
//! glossary pages. `matches` can be NULL.
edit_page make_rows_page(const mem_engine::felix_query *matches) ;

typedef std::vector<element_wrapper_ptr> element_list ;

//! Entering Edit Mode: puts the records' own text on the page
void fill_edit_page(const element_list &elements, const edit_page &page) ;
//! Leaving Edit Mode: saves the page's text in the records
void save_edit_page(const element_list &elements, const edit_page &page) ;
//! The same for search results and glossary pages. Each record on the page is
//! removed from its memory, and added again with the page's text.
void save_rows_page(const element_list &elements,
	std::shared_ptr<mem_engine::memory_model> memories, mem_engine::felix_query *matches) ;
//! The same for the page of a record that was just added ("Added New Entry"), in
//! the memory or glossary window. Saves the page's text in the record.
void save_record_page(const element_list &elements, mem_engine::record_pointer record) ;
