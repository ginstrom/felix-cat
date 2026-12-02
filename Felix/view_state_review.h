#pragma once

#include "view_state.h"
#include "record.h"
#include "TranslationMemory.h"
#include "query.h"

class ViewStateReview : public ViewState
{
public:
	typedef mem_engine::record_pointer record_pointer ;
	typedef mem_engine::memory_pointer memory_pointer ;

	mem_engine::felix_query *m_search_matches ;
	//! The record on the page when it was last drawn, and the page's number then
	record_pointer m_drawn_record ;
	size_t m_drawn_page_id ;
	//! The last record deleted here, and the number of the page that says so
	record_pointer m_deleted_record ;
	size_t m_deleted_page_id ;

	ViewStateReview() : m_search_matches(NULL), m_drawn_page_id(0), m_deleted_page_id(0)
	{

	}	
	void set_search_matches(mem_engine::felix_query *search_matches);
	void set_current(size_t num);
	virtual size_t get_current();
	void handle_toggle_edit_mode();
	//! What's on the page, for Edit Mode
	edit_page get_edit_page() ;
	bool retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add);
	void show_content();
	//! Call this after drawing the review page
	void set_drawn() ;
	bool is_page_out_of_date() ;
	bool has_closed_memory() ;
	//! For the Edit dialog. Delete and its OK already use only the record's own memory.
	bool checks_closed_records() { return true ; }
	bool has_removed_record() ;
	void show_dropped_edits() ;
	mem_engine::search_match_ptr get_current_match();
	void activate();
	void delete_match(size_t index);
	std::vector<mem_engine::memory_pointer> get_editable_memories() ;
	mem_engine::search_match_ptr make_review_match() ;
};
