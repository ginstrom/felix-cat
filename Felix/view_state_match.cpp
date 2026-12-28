#include "stdafx.h"
#include "view_state_match.h"
#include "text_templates.h"
#include "logging.h"
#include "resource_string.h"
#include "text_templates.h"
#include "Exceptions.h"
#include "record_local.h"
#include "system_message.h"

//////////////////////////////////////////////////////////////////////////
// ViewStateMatch
//////////////////////////////////////////////////////////////////////////

void ViewStateMatch::set_search_matches( mem_engine::felix_query *search_matches )
{
	m_search_matches = search_matches ;
}

int ViewStateMatch::get_edit_record_title()
{
	if (m_search_matches->empty())
	{
		return IDS_ADD_ENTRY;
	}
	return IDS_EDIT_RECORD_TITLE ;
}

void ViewStateMatch::set_current( size_t num )
{
	m_search_matches->set_current(num) ;
}

std::vector<mem_engine::memory_pointer> ViewStateMatch::get_editable_memories()
{
	std::vector<mem_engine::memory_pointer> memories ;
	add_match_memories(memories, m_search_matches) ;
	return memories ;
}

void ViewStateMatch::delete_match( size_t index )
{
	if ( m_search_matches->empty() )
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES);
		return ;
	}

	if ( index >= m_search_matches->size() )
	{
#ifndef UNIT_TEST
		logging::log_warn("Match: match index out of range") ;
#endif
		m_window_listener->user_feedback(IDS_OUT_OF_RANGE) ;
		return ;
	}

	// before the lock check, which would use the first open memory
	if ( checks_closed_records() && refuse_if_closed(m_search_matches->at(index)->get_memory_id()) )
	{
		return ;
	}

	if ( refuse_match_if_locked(m_search_matches->at(index)) )
	{
		return ;
	}

	if ( ! m_window_listener->check_delete() )
	{
		return ;
	}

	erase_by_index(*this, index) ;

	deleted_match_feedback(*this) ;
}

size_t ViewStateMatch::get_current()
{
	return m_search_matches->current_pos() ;
}

ViewStateMatch::ViewStateMatch() : m_search_matches(NULL), m_should_scroll(true)
{

}

//////////////////////////////////////////////////////////////////////////
// ViewStateMatchMain
//////////////////////////////////////////////////////////////////////////
// These must be the same matches that Edit Mode saves to.
std::vector<mem_engine::memory_pointer> ViewStateMatchMain::get_editable_memories()
{
	std::vector<mem_engine::memory_pointer> memories ;
	const edit_page page = get_edit_page() ;
	FOREACH(search_match_ptr match, page.m_matches)
	{
		// not get_memory_from_match(): another memory's lock doesn't matter
		memories.push_back(get_open_memory(match->get_memory_id())) ;
	}
	return memories ;
}

bool ViewStateMatchMain::has_closed_memory()
{
	const edit_page page = get_edit_page() ;
	FOREACH(search_match_ptr match, page.m_matches)
	{
		if (! is_memory_open(match->get_memory_id()))
		{
			return true ;
		}
	}
	return false ;
}

// The page can still be used if only the current match or the one-page setting
// has changed.
bool ViewStateMatchMain::is_page_out_of_date()
{
	if (m_drawn_page_id != m_view->get_page_id())
	{
		return true ;
	}
	if (! m_is_drawn)
	{
		return false ;
	}
	const edit_page::match_list &drawn = m_drawn_page.m_matches ;
	const edit_page::match_list found = make_edit_page(true).m_matches ;
	if (m_drawn_page.m_has_rows || drawn.empty())
	{
		return drawn != found ;
	}
	return std::find(found.begin(), found.end(), drawn[0]) == found.end() ;
}

// Only the current match is shown, unless all of them are on one page.
edit_page ViewStateMatchMain::make_edit_page(bool is_single_page)
{
	edit_page page ;
	page.m_lookup = m_search_matches ;
	page.m_has_rows = is_single_page ;
	if (! m_search_matches || m_search_matches->empty())
	{
		return page ;
	}
	if (! is_single_page)
	{
		page.m_matches.push_back(m_search_matches->current()) ;
		return page ;
	}
	for (size_t i = 0 ; i < m_search_matches->size() ; ++i)
	{
		page.m_matches.push_back(m_search_matches->at(i)) ;
	}
	return page ;
}

edit_page ViewStateMatchMain::get_edit_page()
{
	const bool has_matches = m_search_matches && ! m_search_matches->empty() ;
	if (m_is_drawn && has_matches)
	{
		return m_drawn_page ;
	}
	return make_edit_page(m_window_listener->is_single_page()) ;
}

void ViewStateMatchMain::handle_toggle_edit_mode()
{
	if ( ! m_view->is_edit_mode() ) // we are entering edit mode
	{
		if (refuse_edit_mode())
		{
			return ;
		}
		// user feedback
		m_window_listener->user_feedback( IDS_ENTERING_EDIT_MODE ) ;

		m_view->handle_enter_edit_mode_match(get_edit_page()) ;

		m_window_listener->user_feedback( IDS_IN_EDIT_MODE ) ;
	}
	else
	{
		if (discard_edits_if_locked())
		{
			return ;
		}
		m_window_listener->user_feedback( IDS_LEAVING_EDIT_MODE ) ;

		save_match_page(get_edit_page()) ;

		m_window_listener->user_feedback( IDS_LEFT_EDIT_MODE ) ;

		for ( size_t i = 0u ; i < m_search_matches->size() ; ++i )
		{
			mem_engine::search_match_ptr match = m_search_matches->at( i ) ;
			if ( i == m_search_matches->current_pos() ) 
			{
				m_window_listener->redo_lookup( match, true ) ;
			}
			else
			{
				m_window_listener->redo_lookup( match, false ) ;
			}
		}

		this->show_content() ;
	}
}

bool ViewStateMatchMain::retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add)
{
	mem_engine::memory_pointer mem = m_model->get_memory_by_id(mem_id) ;
	if (refuse_if_locked(mem))
	{
		return false ;
	}
	mem_engine::search_match_ptr current_match = m_window_listener->get_item_under_edit() ;
	ATLASSERT( mem_id == current_match->get_memory_id() ) ;
	const mem_engine::record_pointer old_rec = current_match->get_record() ;
	if (! is_add)
	{
		mem->replace(old_rec, new_rec) ;
	}
	else
	{
		mem->add_record(new_rec) ;
	}
	current_match->set_record(new_rec) ;
	current_match->set_values_to_record() ;
	m_window_listener->set_new_record(new_rec) ;
	m_window_listener->set_new_record_memory_id(mem->get_id()) ;
	m_window_listener->redo_lookup(current_match, true) ;
	m_window_listener->user_feedback(IDS_CORRECTED_TRANS) ;
	return true ;
}

void ViewStateMatchMain::show_content()
{
	const wstring content = get_view_content();

	m_view->set_text( content ) ;
	m_drawn_page_id = m_view->get_page_id() ;
	m_window_listener->check_mousewheel() ;

	m_view->ensure_document_complete() ;
	if (m_view->is_edit_mode())
	{
		// or the marked differences would be saved
		m_view->fill_page(get_edit_page()) ;
	}
	if ( m_window_listener->is_single_page() ) 
	{
		const wstring current_id = ulong2wstring( m_search_matches->current_pos() ) ;
		m_view->scroll_element_into_view( current_id ) ;
	}
	else if (m_should_scroll)
	{
		m_view->set_scroll_pos(0) ;
	}

	m_window_listener->set_bg_color_if_needed() ;
}

mem_engine::search_match_ptr ViewStateMatchMain::get_current_match()
{
	if (m_search_matches->empty())
	{
		record_pointer rec(new mem_engine::record_local) ;
		rec->set_source( m_search_matches->get_query_rich() ) ;
		search_match_ptr match(new search_match(rec)) ;
		match->set_values_to_record() ;
		match->set_memory_id(this->m_model->get_first_memory()->get_id()) ;
		return match ;
	}
	return m_search_matches->current( ) ;
}

void ViewStateMatchMain::activate()
{
	m_window_listener->set_menu_checkmark(ID_VIEW_MATCH, true);
	m_window_listener->set_menu_checkmark(ID_VIEW_SEARCH, false);
}

void ViewStateMatchMain::set_props( app_props::props_ptr props )
{
	m_props = props ;
}

void ViewStateMatchMain::set_gloss_matches( mem_engine::felix_query *matches )
{
	m_gloss_matches = matches ;
}

wstring ViewStateMatchMain::get_view_content()
{
	const static wstring GlossMatchFmt( L"<span class=\"gloss_match\">%s</span>" ) ;

	const wstring old_source = m_search_matches->m_params.get_source_rich() ;
	wstring content ;

	// If there are no matches and we are marking up gloss matches,
	// set up the source query so that gloss matches are marked up
	if(this->m_search_matches->empty() && 
		this->m_gloss_matches && 
		this->m_props->m_view_props.m_data.m_show_gloss_matches)
	{
		wstring source = old_source ;
		mem_engine::gloss_match_set gloss_sources ;
		for(size_t i = 0 ; i < this->m_gloss_matches->size() ; ++i)
		{
			search_match_ptr gloss_match = this->m_gloss_matches->at(i) ;
			const wstring gloss_source = gloss_match->get_record()->get_source_plain() ;
			gloss_sources.insert(boost::trim_copy(gloss_source)) ;
		}
		FOREACH(wstring gloss, gloss_sources)
		{
			const wstring marked_up = (wformat(GlossMatchFmt) % gloss).str() ;
			source = boost::replace_all_copy(source, gloss, marked_up) ;
		}
		this->m_search_matches->m_params.set_source(source) ;
	}

	const bool is_single_page = m_window_listener->is_single_page() ;
	if ( is_single_page )
	{
		content = m_search_matches->get_html_all() ;			
	}
	else if ( m_window_listener->is_short_format() )
	{
		content = m_search_matches->get_html_short() ; 
	}
	else
	{
		content = m_search_matches->get_html_long() ;
	}
	m_search_matches->m_params.set_source(old_source) ;
	m_drawn_page = make_edit_page(is_single_page) ;
	m_is_drawn = true ;
	return content ;
}

//////////////////////////////////////////////////////////////////////////
// ViewStateMatchGloss
//////////////////////////////////////////////////////////////////////////
void ViewStateMatchGloss::handle_toggle_edit_mode()
{
	if ( ! m_view->is_edit_mode() ) // we are entering edit mode
	{
		if (refuse_edit_mode())
		{
			return ;
		}
		// user feedback
		m_window_listener->user_feedback( IDS_ENTERING_EDIT_MODE ) ;
		// or marks and other text that isn't in the records would be saved
		m_view->fill_page(make_rows_page(m_search_matches)) ;
		m_view->handle_enter_edit_mode_new_record() ;
		m_window_listener->user_feedback( IDS_IN_EDIT_MODE ) ;
	}
	else
	{
		if (discard_edits_if_locked())
		{
			return ;
		}
		m_window_listener->user_feedback( IDS_LEAVING_EDIT_MODE ) ;

		if( false == save_match_rows( m_search_matches, &view_interface::handle_leave_edit_mode_concordance_glossary ) )
		{
			ATLTRACE(" ... All records deleted\n") ;
			m_window_listener->user_feedback( IDS_DELETED_ENTRY ) ;
			m_view->set_text( R2WSTR( IDS_POST_EDIT_ALL_DELETED ) ) ;
			m_window_listener->check_mousewheel() ;
			logging::log_debug("Match: all records deleted") ;
			return ;
		}
		m_window_listener->user_feedback( IDS_LEFT_EDIT_MODE ) ;

		this->show_content() ;
	}
}

// Every match is on the page, and saving it removes each record from its memory
bool ViewStateMatchGloss::has_closed_memory()
{
	return has_closed_match_memory(m_search_matches) ;
}

bool ViewStateMatchGloss::retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add)
{
	// closed while the dialog was open: the first glossary mustn't be changed instead
	if (refuse_if_closed(mem_id))
	{
		return false ;
	}
	memory_pointer mem ;
	try
	{
		mem = m_model->get_memory_by_id(mem_id) ;
	}
	catch (except::CProgramException &e )
	{
		logging::log_exception(e) ;
		mem = m_model->get_first_memory() ;
	}
	if (refuse_if_locked(mem))
	{
		return false ;
	}
	mem_engine::search_match_ptr current_match = m_window_listener->get_item_under_edit() ;
	if (is_add)
	{
		mem->add_record(new_rec) ;
	}
	else
	{
		ATLASSERT( mem_id == current_match->get_memory_id() ) ;
		const mem_engine::record_pointer old_rec = current_match->get_record() ;
		mem->replace(old_rec, new_rec) ;
	}

	current_match->set_record(new_rec) ;
	current_match->set_values_to_record() ;
	m_window_listener->set_new_record(new_rec) ;
	m_window_listener->set_new_record_memory_id(mem->get_id()) ;
	m_window_listener->user_feedback( is_add ? IDS_ADDED_TRANSLATION : IDS_UPDATED_ENTRY ) ;
	return true ;
}

void ViewStateMatchGloss::show_content()
{
	wstring html_content = get_match_html_content();

	m_view->set_text(html_content) ;
	if (! m_search_matches->empty() && m_view->is_edit_mode())
	{
		m_view->fill_page(make_rows_page(m_search_matches)) ;
	}
	if (m_should_scroll)
	{
		m_view->set_scroll_pos(0) ;
	}
	m_window_listener->check_mousewheel() ;
	// give the user feedback
	if ( m_search_matches->size() == 1 )
	{
		m_window_listener->user_feedback( IDS_FOUND_1_MATCH ) ;
	}
	else
	{
		m_window_listener->user_feedback(system_message(IDS_FOUND_X_MATCHES, int_arg(m_search_matches->size()))) ;
	}
}


wstring ViewStateMatchGloss::get_match_html_content()
{
	if ( m_search_matches->empty() )
	{
		wstring p = L"<p>" ;
		wstring pe = L"</p>" ;
		return p + static_cast<LPCWSTR>(system_message_w( IDS_FOUND_X_MATCHES, int_arg_w(0) )) +  pe ;
	}
	else
	{
		m_search_matches->m_simple_view = m_properties_gloss->get_simple_view() ;
		return m_search_matches->get_html_short() ;
	}
}

mem_engine::search_match_ptr ViewStateMatchGloss::get_current_match()
{
	if (m_search_matches->empty())
	{
		return get_query_as_match();
	}
	return m_search_matches->current( ) ;
}

mem_engine::search_match_ptr ViewStateMatchGloss::get_query_as_match()
{
	record_pointer rec(new mem_engine::record_local) ;
	rec->set_source( m_search_matches->get_query_rich() ) ;
	search_match_ptr match = this->m_model->get_first_memory()->make_match(rec) ;
	match->set_values_to_record() ;
	return match ;
}

void ViewStateMatchGloss::set_app_props( app_props::properties_glossary *properties )
{
	m_properties_gloss = properties ;
}

void ViewStateMatchGloss::activate()
{

}
