#include "stdafx.h"
#include "view_state_review.h"
#include "text_templates.h"
#include "logging.h"
#include "resource_string.h"
#include "text_templates.h"
#include "Exceptions.h"
#include "record_local.h"

//////////////////////////////////////////////////////////////////////////
// ViewStateReview
//////////////////////////////////////////////////////////////////////////

edit_page ViewStateReview::get_edit_page()
{
	// not the matches: they're from the last lookup
	edit_page page ;
	page.m_matches.push_back(m_window_listener->get_review_match()) ;
	return page ;
}

void ViewStateReview::set_drawn()
{
	m_drawn_record = m_window_listener->get_review_match()->get_record() ;
	m_drawn_page_id = m_view->get_page_id() ;
}

bool ViewStateReview::is_page_out_of_date()
{
	if (m_drawn_page_id != m_view->get_page_id())
	{
		return true ;
	}
	return m_drawn_record && m_drawn_record != m_window_listener->get_review_match()->get_record() ;
}

bool ViewStateReview::has_closed_memory()
{
	return ! is_memory_open(m_window_listener->get_review_match()->get_memory_id()) ;
}

bool ViewStateReview::has_removed_record()
{
	search_match_ptr review = m_window_listener->get_review_match() ;
	// some memories can't tell whether they hold a record, but this page can
	if (m_deleted_record == review->get_record() && m_deleted_page_id == m_view->get_page_id())
	{
		return true ;
	}
	// 0 means that we don't know which memory it's in
	const size_t id = review->get_memory_id() ;
	return id != 0 && is_memory_open(id) && ! get_open_memory(id)->holds_record(review->get_record()) ;
}

void ViewStateReview::show_dropped_edits()
{
	// If the record was deleted or cleared, its page has already been replaced.
	// Otherwise, the edits are still on the page.
	if (! has_removed_record() || m_drawn_page_id == m_view->get_page_id())
	{
		show_content() ;
	}
}

void ViewStateReview::handle_toggle_edit_mode()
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

		m_view->handle_leave_edit_mode_match(get_edit_page()) ;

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

		return ;
	}
}

bool ViewStateReview::retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add)
{
	memory_pointer mem = get_open_memory(mem_id) ;
	if (! mem)
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES) ;
		return false ;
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
	m_window_listener->set_review_match(new_rec, mem_id) ;
	m_window_listener->redo_lookup(current_match, true) ;
	m_window_listener->user_feedback( IDS_CORRECTED_TRANS ) ;
	return true ;
}

void ViewStateReview::show_content()
{
	mem_engine::search_match_ptr match = make_review_match() ;

	cpptempl::data_map data ;
	m_search_matches->fill_match_template_params(data, match);

	// fill in the template
	wstring content ;
	if ( m_window_listener->is_short_format() )
	{
		content = cpptempl::parse(cpptempl::get_template_text(_T("review.txt")), data) ;
	}
	else
	{
		content = cpptempl::parse(cpptempl::get_template_text(_T("review_full.txt")), data) ;
	}
	m_view->set_text(content) ;
	m_drawn_record = match->get_record() ;
	m_drawn_page_id = m_view->get_page_id() ;
	m_view->set_scroll_pos(0) ;
	m_window_listener->set_bg_color_if_needed() ;
}

// A match for the record in review, in the record's own memory
mem_engine::search_match_ptr ViewStateReview::make_review_match()
{
	search_match_ptr review = m_window_listener->get_review_match() ;
	// get_open_memory() can make a memory if there are none
	const size_t id = review->get_memory_id() ;
	memory_pointer mem = is_memory_open(id) ? get_open_memory(id) : memory_pointer() ;
	search_match_ptr match ;
	if (mem)
	{
		match = mem->make_match(review->get_record()) ;
	}
	else
	{
		match = search_match_ptr(new search_match(review->get_record())) ;
		match->set_memory_id(review->get_memory_id()) ;
	}
	match->set_values_to_record() ;
	return match ;
}

mem_engine::search_match_ptr ViewStateReview::get_current_match()
{
	return make_review_match() ;
}

void ViewStateReview::activate()
{
	m_window_listener->set_menu_checkmark(ID_VIEW_MATCH, true);
	m_window_listener->set_menu_checkmark(ID_VIEW_SEARCH, false);
}

void ViewStateReview::set_search_matches( mem_engine::felix_query *search_matches )
{
	m_search_matches = search_matches ;
}

void ViewStateReview::set_current( size_t num )
{
	m_search_matches->set_current(num) ;
}

// Edit Mode changes only the record in review.
std::vector<mem_engine::memory_pointer> ViewStateReview::get_editable_memories()
{
	std::vector<mem_engine::memory_pointer> memories ;
	memories.push_back(get_open_memory(m_window_listener->get_review_match()->get_memory_id())) ;
	return memories ;
}

void ViewStateReview::delete_match( size_t index )
{
	index ;
	ATLASSERT( index == 0 ) ;
	search_match_ptr review = m_window_listener->get_review_match() ;
	memory_pointer mem = get_open_memory(review->get_memory_id()) ;
	if (! mem)
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES) ;
		return ;
	}

	if ( refuse_if_locked(mem) )
	{
		return ;
	}
	if ( ! m_window_listener->check_delete() )
	{
		return ;
	}
	mem->erase(review->get_record()) ;

	const wstring feedback = L"<center><h1>" + resource_string_w( IDS_DELETED_ENTRY ) + L"</h1></center>" ;
	m_view->set_text(feedback) ;
	m_deleted_record = review->get_record() ;
	m_deleted_page_id = m_view->get_page_id() ;
	m_window_listener->user_feedback(IDS_DELETED_ENTRY) ;
	m_window_listener->check_mousewheel() ;
	m_view->set_scroll_pos(0) ;
}

size_t ViewStateReview::get_current()
{
	return 0u ;
}