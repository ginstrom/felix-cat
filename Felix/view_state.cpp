#include "stdafx.h"
#include "view_state.h"

#ifdef UNIT_TEST
	#include "document_wrapper_fake.h"
#endif

namespace
{
	// What the user can change in a record in Edit Mode
	struct record_contents
	{
		wstring m_source ;
		wstring m_trans ;
		wstring m_context ;
		size_t m_reliability ;
		bool m_is_validated ;
		std::map<wstring, wstring> m_items ;
		wstring m_creator ;
		wstring m_modified_by ;

		explicit record_contents(mem_engine::record_pointer rec) :
			m_source(rec->get_source_rich()),
			m_trans(rec->get_trans_rich()),
			m_context(rec->get_context_rich()),
			m_reliability(rec->get_reliability()),
			m_is_validated(rec->is_validated()),
			m_items(rec->get_data_map()),
			m_creator(rec->get_creator()),
			m_modified_by(rec->get_modified_by())
		{
			// the full pages show these, so they're saved even if nothing was typed
			m_items.erase(L"mem") ;
			m_items.erase(L"created") ;
			m_items.erase(L"creator") ;
			m_items.erase(L"modified_by") ;
			m_items.erase(L"refcount") ;
		}
		// Saving any page can make the current user "Modified By". That isn't an edit.
		bool is_modified_by_edited(const record_contents &before) const
		{
			return m_modified_by != before.m_modified_by
				&& m_modified_by != mem_engine::get_record_username() ;
		}
		// Compares the record after Edit Mode with `rhs`, what it was before
		bool operator==(const record_contents &rhs) const
		{
			return m_source == rhs.m_source
				&& m_trans == rhs.m_trans
				&& m_context == rhs.m_context
				&& m_reliability == rhs.m_reliability
				&& m_is_validated == rhs.m_is_validated
				&& m_items == rhs.m_items
				&& m_creator == rhs.m_creator
				&& ! is_modified_by_edited(rhs) ;
		}
	} ;

	// Tells the memories which of their records changed, even if saving fails part way
	struct edit_tracker
	{
		struct entry
		{
			mem_engine::memory_pointer m_mem ;
			mem_engine::record_pointer m_rec ;
			record_contents m_before ;
			entry(mem_engine::memory_pointer mem, mem_engine::record_pointer rec) :
				m_mem(mem), m_rec(rec), m_before(rec) {}
		} ;
		std::vector<entry> m_entries ;

		void add(mem_engine::memory_pointer mem, mem_engine::record_pointer rec)
		{
			m_entries.push_back(entry(mem, rec)) ;
		}
		void update_memories()
		{
			FOREACH(const entry &e, m_entries)
			{
				if (! (record_contents(e.m_rec) == e.m_before))
				{
					e.m_mem->record_was_edited(e.m_rec) ;
				}
			}
		}
	} ;
}

wstring get_no_match_text() 
{
	return L"<center><h1>" + R2WSTR( IDS_NO_MATCHES ) + L"</h1></center>";
}


void ViewState::set_view( view_interface *view )
{
	m_view = view ;
}

void ViewState::set_model( model_iface_ptr model )
{
	m_model = model ;
}

void ViewState::set_window_listener( WindowListener *listener )
{
	m_window_listener = listener ;
}

void ViewState::on_user_edit()
{
	search_match_ptr match = this->get_current_match() ;
	// before the lock check, which would use the first open memory
	if (checks_closed_records() && refuse_if_closed(match->get_memory_id()))
	{
		return ;
	}
	if (refuse_match_if_locked(match))
	{
		return ;
	}
	m_window_listener->set_item_under_edit(match) ;
	ATLASSERT( match->get_memory_id() != 0 ) ;
	m_window_listener->show_edit_dialog( match->get_record(), match->get_memory_id(), get_edit_record_title() ) ;
}

void ViewState::set_current( size_t num )
{
	num ;
}

size_t ViewState::get_current()
{
	return 0 ;
}

int ViewState::get_edit_record_title()
{
	return IDS_EDIT_RECORD_TITLE;
}

//! Accessing this method increments the record's "reference count."
//! Converts HTML entities to entity codes.
//!    <foo> ==> &amp;lt;foo&amp;gt;
wstring ViewState::retrieve_record_trans( record_pointer rec, record_string_prefs prefs )
{
	rec->increment_refcount() ;

	wstring trans ;
	if (prefs.m_plain_text)
	{
		trans = rec->get_trans_plain() ;
		boost::replace_all(trans, L"&", L"&amp;") ;
		boost::replace_all(trans, L">", L"&gt;") ;
		boost::replace_all(trans, L"<", L"&lt;") ;
	}
	else
	{
		trans = rec->get_trans_rich() ;
	}

	if (prefs.m_to_lower)
	{
		boost::to_lower(trans) ;
	}

	return trans ;
}

doc3_wrapper_ptr ViewState::get_doc3()
{
#ifndef UNIT_TEST
	return make_doc3_wrapper(m_view->get_document3());
#else
	return get_fake_search_doc(); 
#endif
}

void ViewState::set_div_content( const wstring div_name, const wstring &div_content )
{
	doc3_wrapper_ptr doc = get_doc3() ;
	element_wrapper_ptr div = doc->get_element_by_id(div_name) ;
	div->set_inner_text(div_content) ;
}

bool ViewState::refuse_if_locked( mem_engine::memory_pointer mem )
{
	if (! mem->is_locked())
	{
		return false ;
	}
	m_window_listener->user_feedback( mem_engine::locked_message_id(mem) ) ;
	return true ;
}

bool ViewState::refuse_match_if_locked( mem_engine::search_match_ptr match )
{
	// get_memory_from_match() can use get_first_memory(), which makes a memory if there are none
	return ! m_model->empty() && refuse_if_locked(get_memory_from_match(match)) ;
}

mem_engine::memory_pointer ViewState::get_open_memory( size_t id )
{
	if (id == 0)
	{
		return m_model->get_first_memory() ;
	}
	try
	{
		return m_model->get_memory_by_id(id) ;
	}
	catch (except::CProgramException& e)
	{
		logging::log_warn("The record's memory has been closed") ;
		logging::log_exception(e) ;
		return mem_engine::memory_pointer() ;
	}
}

std::vector<mem_engine::memory_pointer> ViewState::get_editable_memories()
{
	return std::vector<mem_engine::memory_pointer>() ;
}

void ViewState::add_match_memories( std::vector<mem_engine::memory_pointer> &memories,
	mem_engine::felix_query *matches )
{
	if (! matches || matches->empty())
	{
		return ;
	}
	for (size_t i = 0 ; i < matches->size() ; ++i)
	{
		// rule matches aren't from a memory, so no memory's lock applies (#127)
		if (matches->at(i)->get_memory_id() != mem_engine::RULE_MEMORY_ID)
		{
			memories.push_back(get_memory_from_match(matches->at(i))) ;
		}
	}
}

mem_engine::memory_pointer ViewState::get_locked_editable_memory()
{
	// looking up the memories can use get_first_memory(), which makes one if there are none
	if (m_model->empty())
	{
		return mem_engine::memory_pointer() ;
	}
	const std::vector<mem_engine::memory_pointer> memories = get_editable_memories() ;
	FOREACH(mem_engine::memory_pointer mem, memories)
	{
		if (mem && mem->is_locked())
		{
			return mem ;
		}
	}
	return mem_engine::memory_pointer() ;
}

bool ViewState::is_memory_open( size_t id )
{
	// get_open_memory() can use get_first_memory(), which makes a memory if there are none
	return ! m_model->empty() && get_open_memory(id) ;
}

bool ViewState::has_closed_match_memory( mem_engine::felix_query *matches )
{
	if (! matches)
	{
		return false ;
	}
	for (size_t i = 0 ; i < matches->size() ; ++i)
	{
		if (is_closed_memory(matches->at(i)->get_memory_id()))
		{
			return true ;
		}
	}
	return false ;
}

bool ViewState::is_closed_memory( size_t id )
{
	return id != mem_engine::RULE_MEMORY_ID && ! is_memory_open(id) ;
}

bool ViewState::refuse_if_closed( size_t id )
{
	// 0 (not known) still means the first memory, which can be made if there's none
	if (id == 0 || ! is_closed_memory(id))
	{
		return false ;
	}
	m_window_listener->user_feedback(IDS_NO_MATCHES) ;
	return true ;
}

bool ViewState::refuse_edit_mode()
{
	// first, because drawing the page would bring the record back
	if (has_removed_record())
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES) ;
		return true ;
	}
	if (is_page_out_of_date())
	{
		show_content() ;
	}
	if (has_closed_memory())
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES) ;
		return true ;
	}
	mem_engine::memory_pointer mem = get_locked_editable_memory() ;
	return mem && refuse_if_locked(mem) ;
}

bool ViewState::discard_edits_if_locked()
{
	const bool cannot_save = has_removed_record() || is_page_out_of_date() || has_closed_memory() ;
	mem_engine::memory_pointer mem ;
	if (! cannot_save)
	{
		mem = get_locked_editable_memory() ;
		if (! mem)
		{
			return false ;
		}
	}
	m_view->put_edit_mode(false) ;
	show_dropped_edits() ;
	// last, because show_content() can set the status text
	if (cannot_save)
	{
		m_window_listener->user_feedback(IDS_NO_MATCHES) ;
		return true ;
	}
	return refuse_if_locked(mem) ;
}

bool ViewState::save_match_rows( mem_engine::felix_query *matches, save_rows_function save )
{
	const size_t num_matches = matches->size() ;
	try
	{
		return (m_view->*save)(m_model, matches) ;
	}
	catch (...)
	{
		// The links use positions in the list. If it isn't shorter, they're still right,
		// and the page has the only copy of the text that wasn't saved.
		if (matches->size() != num_matches)
		{
			try
			{
				show_content() ;
			}
			catch (...)
			{
				// the first error is the one to report (#132)
				logging::log_error("Edit Mode: couldn't draw the page after an error") ;
			}
		}
		throw ;
	}
}

void ViewState::save_match_page( const edit_page &page )
{
	edit_tracker tracker ;
	FOREACH(mem_engine::search_match_ptr match, page.m_matches)
	{
		const size_t id = match->get_memory_id() ;
		if (is_memory_open(id))
		{
			mem_engine::memory_pointer mem = get_open_memory(id) ;
			if (mem->is_local())	// remote records are saved as they're changed
			{
				tracker.add(mem, match->get_record()) ;
			}
		}
	}

	try
	{
		m_view->handle_leave_edit_mode_match(page) ;
	}
	catch (...)
	{
		tracker.update_memories() ;
		throw ;
	}
	tracker.update_memories() ;
}

void ViewState::save_new_record_page( mem_engine::memory_pointer mem, mem_engine::record_pointer &rec )
{
	edit_tracker tracker ;
	if (mem && mem->is_local())
	{
		tracker.add(mem, rec) ;
	}

	try
	{
		m_view->handle_leave_edit_mode_new(rec) ;
	}
	catch (...)
	{
		tracker.update_memories() ;
		throw ;
	}
	tracker.update_memories() ;
}

void ViewState::erase_from_memory( mem_engine::search_match_ptr match )
{
	mem_engine::memory_pointer mem = get_memory_from_match(match);
	if (! mem)
	{
		logging::log_error("Failed to retrieve memory") ;
		return ;
	}
	mem->erase(match->get_record()) ;
}

mem_engine::memory_pointer ViewState::get_memory_from_match( mem_engine::search_match_ptr match )
{
	try
	{
		return m_model->get_memory_by_id(match->get_memory_id()) ;
	}
	catch (except::CProgramException& e)
	{
		logging::log_error("Program exception retrieving memory by ID") ;
		logging::log_exception(e) ;
		return m_model->get_first_memory() ;
	}
}

ViewState::record_pointer ViewState::get_specified_record( size_t index )
{
	set_current(index) ;
	return get_current_match()->get_record() ;
}

