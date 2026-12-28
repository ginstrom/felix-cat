#include "stdafx.h"
#include "view_state_new.h"
#include "text_templates.h"
#include "logging.h"
#include "resource_string.h"
#include "text_templates.h"
#include "Exceptions.h"
#include "record_local.h"
#include "SearchWindow.h"		// escape_entities
#include "system_message.h"

//////////////////////////////////////////////////////////////////////////
// ViewStateNew
//////////////////////////////////////////////////////////////////////////



bool ViewStateNew::retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add)
{
	mem_engine::memory_pointer mem = get_open_memory(mem_id) ;
	if (! mem)
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES) ;
		return false ;
	}
	if (refuse_if_locked(mem))
	{
		return false ;
	}
	if (is_add)
	{
		mem->add_record(new_rec) ;
	}
	else
	{
		const mem_engine::record_pointer old_rec = m_window_listener->get_item_under_edit()->get_record() ;
		mem->replace(old_rec, new_rec) ;
	}

	m_window_listener->set_new_record(new_rec) ;
	m_window_listener->set_new_record_memory_id(mem->get_id()) ;
	m_window_listener->user_feedback( is_add ? IDS_ADDED_TRANSLATION : IDS_UPDATED_ENTRY ) ;
	return true ;
}

// The page shows the record that was just added, and saving it changes that memory.
// 0 means that no memory is known, as for the glossary page of a deleted record.
bool ViewStateNew::has_closed_memory()
{
	const size_t id = (size_t)m_window_listener->get_new_record_memory_id() ;
	return id != 0 && is_closed_memory(id) ;
}

mem_engine::memory_pointer ViewStateNew::get_new_record_memory()
{
	return get_open_memory(m_window_listener->get_new_record_memory_id()) ;
}

std::vector<mem_engine::memory_pointer> ViewStateNew::get_editable_memories()
{
	std::vector<mem_engine::memory_pointer> memories ;
	memories.push_back(get_new_record_memory()) ;
	return memories ;
}

void ViewStateNew::delete_match( size_t index )
{
	index ;
	ATLASSERT( index == 0 ) ;
	memory_pointer mem = get_new_record_memory() ;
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
	mem->erase(m_window_listener->get_new_record()) ;

	const wstring feedback = L"<center><h1>" + resource_string_w( IDS_DELETED_ENTRY ) + L"</h1></center>" ;
	m_view->set_text(feedback) ;
	m_window_listener->user_feedback(IDS_DELETED_ENTRY) ;
	m_window_listener->check_mousewheel() ;
	m_view->set_scroll_pos(0) ;
}
//////////////////////////////////////////////////////////////////////////
// ViewStateNewMain
//////////////////////////////////////////////////////////////////////////
void ViewStateNewMain::handle_toggle_edit_mode()
{
	if ( ! m_view->is_edit_mode() ) // we are entering edit mode
	{
		if (refuse_edit_mode())
		{
			return ;
		}
		// user feedback
		m_window_listener->user_feedback( IDS_ENTERING_EDIT_MODE ) ;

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

		record_pointer new_rec = m_window_listener->get_new_record() ;
		save_new_record_page(get_new_record_memory(), new_rec) ;
		m_window_listener->user_feedback( IDS_LEFT_EDIT_MODE ) ;

		if ( new_rec->is_valid_record() ) 
		{
			this->show_content() ;
			return ;
		}

		ATLASSERT ( m_model->empty() == false ) ; 
		memory_pointer mem = get_new_record_memory() ;
		if (! mem)
		{
			m_window_listener->user_feedback(IDS_NO_MATCHES) ;
			return ;
		}
		try
		{
			mem->erase(new_rec) ;
			wstring content ; 
			content << L"<center><h1>" << resource_string_w( IDS_DELETED_ENTRY ) << L"</h1></center>" ;

			m_view->set_text( content ) ;
			m_window_listener->check_mousewheel() ;
			m_view->set_scroll_pos(0) ;
		}
		catch (except::CProgramException& e)
		{
			logging::log_exception(e) ;
			e.notify_user("Failed to delete record: memory not found") ;
		}

		return ;
	}
}
void ViewStateNewMain::show_content()
{
	m_view->ensure_document_complete() ;

	const wstring tpl_text = cpptempl::get_template_text("match_new.txt") ;

	record_pointer new_rec = m_window_listener->get_new_record() ;
	cpptempl::data_map data ;
	data[L"source"] = cpptempl::make_data(new_rec->get_source_rich()) ;
	data[L"trans"] = cpptempl::make_data(new_rec->get_trans_rich()) ;

	cpptempl::data_map record ;

	record[L"num0"] = cpptempl::make_data(ulong2wstring(0u)) ;
	record[L"num"] = cpptempl::make_data(ulong2wstring(1u)) ;
	record[L"source"] = cpptempl::make_data(new_rec->get_source_rich()) ;
	record[L"trans"] = cpptempl::make_data(new_rec->get_trans_rich()) ;
	record[L"context"] = cpptempl::make_data(new_rec->get_context_rich()) ;
	record[L"created"] = cpptempl::make_data(new_rec->get_created().get_date_time_string()) ;
	record[L"modified"] = cpptempl::make_data(new_rec->get_modified().get_date_time_string()) ;
	record[L"reliability"] = cpptempl::make_data(ulong2wstring(new_rec->get_reliability())) ;
	record[L"validated"] = cpptempl::make_data(bool2wstring(new_rec->is_validated())) ;

	record[L"creator"] = cpptempl::make_data(new_rec->get_creator()) ;
	record[L"modified_by"] = cpptempl::make_data(new_rec->get_modified_by()) ;
	record[L"refcount"] = cpptempl::make_data(ulong2wstring(new_rec->get_refcount())) ;
	record[L"ref_count"] = cpptempl::make_data(ulong2wstring(new_rec->get_refcount())) ;

	data[L"record"] = cpptempl::make_data(record) ;


	cpptempl::data_list qc_messages ;
	if (m_props && m_props->live_checking())
	{
		std::vector<wstring> messages ;
		m_window_listener->get_qc_messages(new_rec, messages) ;
		FOREACH(wstring message, messages)
		{
			// it has text from glossaries in it, so it's shown as text (#134)
			qc_messages.push_back(cpptempl::make_data(escape_entities(message))) ;
		}
	}
	data[L"qc_messages"] = cpptempl::make_data(qc_messages) ;

	m_view->set_text( cpptempl::parse(tpl_text, data) ) ;
	m_window_listener->check_mousewheel() ;

	m_window_listener->set_bg_color_if_needed() ;

	m_view->ensure_document_complete() ;
}

mem_engine::search_match_ptr ViewStateNewMain::get_current_match()
{
	search_match_ptr match(new search_match(m_window_listener->get_new_record())) ;
	match->set_values_to_record() ;
	match->set_base_score(1.0) ;
	const int mem_id = m_window_listener->get_new_record_memory_id() ;
	match->set_memory_id(mem_id ? mem_id : m_model->get_first_mem_id()) ;
	return match ;
}

void ViewStateNewMain::activate()
{
	m_window_listener->set_menu_checkmark(ID_VIEW_MATCH, false);
	m_window_listener->set_menu_checkmark(ID_VIEW_SEARCH, false);
}
//////////////////////////////////////////////////////////////////////////
// ViewStateNewGloss
//////////////////////////////////////////////////////////////////////////
void ViewStateNewGloss::handle_toggle_edit_mode()
{
	if ( ! m_view->is_edit_mode() ) // we are entering edit mode
	{
		if (refuse_edit_mode())
		{
			return ;
		}
		// user feedback
		m_window_listener->user_feedback( IDS_ENTERING_EDIT_MODE ) ;

		m_view->handle_enter_edit_mode_new_record_glossary() ;

		m_window_listener->user_feedback( IDS_IN_EDIT_MODE ) ;
	}
	else
	{
		if (discard_edits_if_locked())
		{
			return ;
		}
		m_window_listener->user_feedback( IDS_LEAVING_EDIT_MODE ) ;

		memory_pointer mem = get_new_record_memory() ;
		if (! mem)
		{
			m_view->put_edit_mode(false) ;
			this->show_content() ;
			m_window_listener->user_feedback(IDS_NO_MATCHES) ;
			return ;
		}

		record_pointer record = m_window_listener->get_new_record() ;
		if( false == m_view->handle_leave_edit_mode_new_record_glossary(mem, record) )
		{
			m_view->set_text( R2WSTR( IDS_POST_EDIT_ALL_DELETED ) ) ;
			m_window_listener->check_mousewheel() ;
			m_view->set_scroll_pos(0) ;
			m_window_listener->user_feedback( IDS_DELETED_ENTRY ) ;
			m_window_listener->set_new_record(record_pointer(new mem_engine::record_local)) ;
			m_window_listener->set_new_record_memory_id(0) ;	// the blank record isn't in a glossary
#ifndef UNIT_TEST
			logging::log_debug("New record: all records deleted") ;
#endif
		}
		else
		{
			if ( !  mem->add_record( m_window_listener->get_new_record() ) )
			{
				if ( mem->is_locked() )
				{
					m_window_listener->user_feedback( IDS_GLOSSARY_LOCKED ) ;
					return ;
				}
				else
				{
					ATLASSERT( mem->record_exists( m_window_listener->get_new_record() ) ) ;
					m_window_listener->user_feedback( IDS_ENTRY_EXISTED ) ; // Entry already existed. Updated with any new information. 
				}
			}
			else
			{
				CString content = system_message( IDS_CURRENT_SIZE, R2W(IDS_GLOSSARY), int_arg( mem->size() ) ) ;
				m_window_listener->user_feedback( content ) ;
			}

			m_window_listener->user_feedback( IDS_LEFT_EDIT_MODE ) ;
		}

		this->show_content() ;
		return ;
	}
}
void ViewStateNewGloss::show_content()
{
	m_view->ensure_document_complete() ;

	record_pointer new_rec = m_window_listener->get_new_record() ;

	const wstring tpl_text = cpptempl::get_template_text("gloss_match_new.txt") ;

	cpptempl::data_map data ;
	data[L"source"] = cpptempl::make_data(new_rec->get_source_rich()) ;
	data[L"trans"] = cpptempl::make_data(new_rec->get_trans_rich()) ;

	// context
	if ( new_rec->get_context_plain().empty() )
	{
		data[L"context"] = cpptempl::make_data(wstring(L"<b><font color=\"red\">") + R2W( IDS_NO_CONTEXT ) + L"</font></b>") ;
		data[L"context_id"] = cpptempl::make_data(L"context_tmp") ;
	}
	else
	{
		data[L"context"] = cpptempl::make_data(new_rec->get_context_rich()) ;
		data[L"context_id"] = cpptempl::make_data(R2W( IDS_CONTEXT_ID )) ;
	}

	cpptempl::data_map record ;

	record[L"num0"] = cpptempl::make_data(ulong2wstring(0u)) ;
	record[L"num"] = cpptempl::make_data(ulong2wstring(1u)) ;
	record[L"source"] = cpptempl::make_data(new_rec->get_source_rich()) ;
	record[L"trans"] = cpptempl::make_data(new_rec->get_trans_rich()) ;
	record[L"context"] = cpptempl::make_data(new_rec->get_context_rich()) ;
	record[L"created"] = cpptempl::make_data(new_rec->get_created().get_date_time_string()) ;
	record[L"modified"] = cpptempl::make_data(new_rec->get_modified().get_date_time_string()) ;
	record[L"reliability"] = cpptempl::make_data(ulong2wstring(new_rec->get_reliability())) ;
	record[L"validated"] = cpptempl::make_data(bool2wstring(new_rec->is_validated())) ;

	record[L"creator"] = cpptempl::make_data(new_rec->get_creator()) ;
	record[L"modified_by"] = cpptempl::make_data(new_rec->get_modified_by()) ;
	record[L"refcount"] = cpptempl::make_data(ulong2wstring(new_rec->get_refcount())) ;
	record[L"ref_count"] = cpptempl::make_data(ulong2wstring(new_rec->get_refcount())) ;

	data[L"record"] = cpptempl::make_data(record) ;

	m_view->set_text( cpptempl::parse(tpl_text, data) ) ;

	m_view->ensure_document_complete() ;

	m_window_listener->set_bg_color_if_needed() ;
	m_view->set_scroll_pos(0) ;
	m_window_listener->check_mousewheel() ;
}

mem_engine::search_match_ptr ViewStateNewGloss::get_current_match()
{
	search_match_ptr match(new search_match(m_window_listener->get_new_record())) ;
	match->set_values_to_record() ;
	match->set_base_score(1.0) ;
	const int mem_id = m_window_listener->get_new_record_memory_id() ;
	match->set_memory_id(mem_id ? mem_id : m_model->get_first_mem_id()) ;
	return match ;
}

void ViewStateNewGloss::activate()
{

}
