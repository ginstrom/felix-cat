#include "stdafx.h"
#include "view_state_concordance.h"
#include "text_templates.h"
#include "logging.h"
#include "resource_string.h"
#include "text_templates.h"
#include "Exceptions.h"
#include "system_message.h"
#include "record_local.h"

//////////////////////////////////////////////////////////////////////////
// ViewStateConcordance
//////////////////////////////////////////////////////////////////////////



void ViewStateConcordance::redo_concordance()
{
	mem_engine::search_match_container matches ;
	m_model->perform_search( matches, m_search_matches->m_params ) ;
	m_search_matches->set_matches( matches ) ;
}

void ViewStateConcordance::set_search_matches( mem_engine::felix_query *search_matches )
{
	m_search_matches = search_matches ;
}

int ViewStateConcordance::get_edit_record_title()
{
	if (m_search_matches->empty())
	{
		return IDS_ADD_ENTRY;
	}
	return IDS_EDIT_RECORD_TITLE ;
}

void ViewStateConcordance::set_current( size_t num )
{
	m_search_matches->set_current(num) ;
}

std::vector<mem_engine::memory_pointer> ViewStateConcordance::get_editable_memories()
{
	std::vector<mem_engine::memory_pointer> memories ;
	add_match_memories(memories, m_search_matches) ;
	return memories ;
}

// Every result is on the page, and saving it removes each record from its memory
bool ViewStateConcordance::has_closed_memory()
{
	return has_closed_match_memory(m_search_matches) ;
}

void ViewStateConcordance::delete_match( size_t index )
{
	if ( m_search_matches->empty() )
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES);
		return ;
	}

	if ( index >= m_search_matches->size() )
	{
#ifndef UNIT_TEST
		logging::log_warn("Concordance: match index out of range") ;
#endif
		m_window_listener->user_feedback(IDS_OUT_OF_RANGE) ;
		return ;
	}

	// before the lock check, which would use the first open memory
	if ( refuse_if_closed(m_search_matches->at(index)->get_memory_id()) )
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

size_t ViewStateConcordance::get_current()
{
	return m_search_matches->current_pos() ;
}


mem_engine::search_match_ptr ViewStateConcordance::get_current_match()
{
	if (m_search_matches->empty())
	{
		record_pointer rec(new mem_engine::record_local) ;
		rec->set_source( m_search_matches->get_query_rich() ) ;
		search_match_ptr match = this->m_model->get_first_memory()->make_match(rec) ;
		match->set_values_to_record() ;
		return match ;
	}
	return m_search_matches->current( ) ;
}

ViewStateConcordance::ViewStateConcordance() : m_search_matches(NULL), m_should_scroll(true)
{

}

//////////////////////////////////////////////////////////////////////////
// ViewStateConcordanceMain
//////////////////////////////////////////////////////////////////////////

void ViewStateConcordanceMain::handle_toggle_edit_mode()
{
	if ( ! m_view->is_edit_mode() ) // we are entering edit mode
	{
		if (refuse_edit_mode())
		{
			return ;
		}
		// user feedback
		m_window_listener->user_feedback( IDS_ENTERING_EDIT_MODE ) ;

		m_view->handle_enter_edit_mode_concordance(m_search_matches) ;

		m_window_listener->user_feedback( IDS_IN_EDIT_MODE ) ;
	}
	else
	{
		if (discard_edits_if_locked())
		{
			return ;
		}
		m_window_listener->user_feedback( IDS_LEAVING_EDIT_MODE ) ;

		if( false == save_match_rows( m_search_matches, &view_interface::handle_leave_edit_mode_concordance ) )
		{
			ATLTRACE(" ... All records deleted\n") ;
			m_window_listener->user_feedback( IDS_DELETED_ENTRY ) ;
			m_view->set_text( R2WSTR( IDS_POST_EDIT_ALL_DELETED ) ) ;
			m_window_listener->check_mousewheel() ;
			logging::log_debug("Concordance: all records deleted") ;
			return ;
		}
		m_window_listener->user_feedback( IDS_LEFT_EDIT_MODE ) ;

		this->show_content() ;

	}
}

bool ViewStateConcordanceMain::retrieve_edit_record( size_t mem_id, mem_engine::record_pointer new_rec, bool is_add )
{
	// closed while the dialog was open: the first memory mustn't be changed instead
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
	this->redo_concordance() ;
	m_window_listener->user_feedback( is_add ? IDS_ADDED_TRANSLATION : IDS_UPDATED_ENTRY ) ;
	return true ;
}

void ViewStateConcordanceMain::show_content()
{
	if ( m_search_matches->size() == 0 )
	{
		wstring content = get_no_match_content();
		m_view->set_text(content) ;
	}
	else
	{
		m_view->set_text(m_search_matches->get_html_long()) ;
		if (m_view->is_edit_mode())
		{
			// or the marked search text, and the space for an empty context, would be saved
			m_view->fill_page(make_rows_page(m_search_matches)) ;
		}
	}

	m_window_listener->check_mousewheel() ;
}

wstring ViewStateConcordanceMain::get_no_match_content()
{
	wstring content = wstring(L"<b>")
		+ R2WSTR( IDS_SEARCH_RESULTS ) 
		+ L":</b><br />";
	content += (LPCWSTR)system_message_w( IDS_FOUND_X_MATCHES, L"0" ) ;
	return content ;
}



void ViewStateConcordanceMain::activate()
{
	m_window_listener->set_menu_checkmark(ID_VIEW_MATCH, false);
	m_window_listener->set_menu_checkmark(ID_VIEW_SEARCH, true);
}
//////////////////////////////////////////////////////////////////////////
// ViewStateConcordanceGloss
//////////////////////////////////////////////////////////////////////////
void ViewStateConcordanceGloss::handle_toggle_edit_mode()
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
			logging::log_debug("Concordance (glossary): all records deleted") ;
			return ;
		}
		m_window_listener->user_feedback( IDS_LEFT_EDIT_MODE ) ;

		this->show_content() ;
	}
}

bool ViewStateConcordanceGloss::retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add)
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
	ATLASSERT( mem_id == current_match->get_memory_id() ) ;
	const mem_engine::record_pointer old_rec = current_match->get_record() ;
	if (is_add)
	{
		mem->add_record(new_rec) ;
	}
	else
	{
		mem->replace(old_rec, new_rec) ;
	}
	current_match->set_record(new_rec) ;
	current_match->set_values_to_record() ;
	m_window_listener->set_new_record(new_rec) ;
	m_window_listener->set_new_record_memory_id(mem->get_id()) ;
	m_window_listener->user_feedback( is_add ? IDS_ADDED_TRANSLATION : IDS_UPDATED_ENTRY ) ;
	return true ;
}

void ViewStateConcordanceGloss::show_content()
{
	wstring html_content ;

	if ( m_search_matches->size() == 0 )
	{
		CStringW msg = system_message_w( IDS_FOUND_X_MATCHES, int_arg_w( 0 ) ) ;
		html_content << L"<p>" <<  static_cast< LPCWSTR >( msg )  << L"</p>" ;
	}
	else
	{
		m_search_matches->set_start_numbering(m_properties_gloss->m_data.m_numbering) ;
		html_content = m_search_matches->get_html_long() ;
	}


	// give the user feedback
	CString status_text = system_message
		( 
		IDS_FOUND_X_MATCHES_FOR_STRING, 
		int_arg( m_search_matches->size() ), 
		CString( m_search_matches->get_source_plain().c_str() )
		) ;
	m_window_listener->user_feedback( status_text ) ;


	m_view->set_text( html_content ) ;
	if (! m_search_matches->empty() && m_view->is_edit_mode())
	{
		m_view->fill_page(make_rows_page(m_search_matches)) ;
	}
	m_window_listener->check_mousewheel() ;
	if (m_should_scroll)
	{
		m_view->set_scroll_pos(0) ;
	}
}
