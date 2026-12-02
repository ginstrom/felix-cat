#pragma once

#include "view_state.h"
#include "record.h"
#include "TranslationMemory.h"
#include "query.h"
#include "Felix_properties.h"

class ViewStateMatch : public ViewState
{
public:
	typedef mem_engine::record_pointer record_pointer ;
	typedef mem_engine::memory_pointer memory_pointer ;

	mem_engine::felix_query *m_search_matches ;

	bool m_should_scroll ;

	ViewStateMatch();	
	virtual ~ViewStateMatch(){}
	void set_current(size_t num);
	virtual size_t get_current();
	void set_search_matches(mem_engine::felix_query *search_matches);
	int get_edit_record_title();
	void delete_match(size_t index);
	std::vector<mem_engine::memory_pointer> get_editable_memories() ;

};

class ViewStateMatchMain : public ViewStateMatch
{
	app_props::props_ptr m_props ;
	mem_engine::felix_query *m_gloss_matches; 
	//! What was on the page when this view last drew it. The current match and the
	//! one-page setting can change without redrawing it.
	edit_page m_drawn_page ;
	bool m_is_drawn ;
	//! The page's number then. If it has changed, the page has been replaced.
	size_t m_drawn_page_id ;

	edit_page make_edit_page(bool is_single_page) ;

public:
	ViewStateMatchMain() : m_gloss_matches(NULL), m_is_drawn(false), m_drawn_page_id(0), ViewStateMatch() {}
	void set_props(app_props::props_ptr props);
	void set_gloss_matches(mem_engine::felix_query *matches);
	void show_content();

	wstring get_view_content();

	mem_engine::search_match_ptr get_current_match();
	void activate();
	void handle_toggle_edit_mode();
	//! What's on the page, for Edit Mode
	edit_page get_edit_page() ;
	bool is_page_out_of_date() ;
	bool has_closed_memory() ;
	bool checks_closed_records() { return true ; }
	std::vector<mem_engine::memory_pointer> get_editable_memories() ;
	bool retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add);

};

class ViewStateMatchGloss : public ViewStateMatch
{
public:
	app_props::properties_glossary		*m_properties_gloss ;

	ViewStateMatchGloss() : m_properties_gloss(NULL){}

	void set_app_props(app_props::properties_glossary *properties);
	void show_content();

	wstring get_match_html_content();

	mem_engine::search_match_ptr get_current_match();

	mem_engine::search_match_ptr get_query_as_match();

	void activate();
	void handle_toggle_edit_mode();
	bool has_closed_memory() ;
	bool checks_closed_records() { return true ; }
	bool retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add);
};
