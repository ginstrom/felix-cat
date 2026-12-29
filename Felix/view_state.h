#pragma once

#include "view_interface.h"
#include "FelixModelInterface.h"
#include "window_listener.h"
#include "search_match.h"
#include "document_wrapper.h"

wstring get_no_match_text() ;

//! Stores preferences for how records (translations) should be retrieved.
//! Some people want to retrieve (mostly gloss entries) as plain text
//! without HTML markup, or as all lowercase (especially glossary).
struct record_string_prefs 
{
	bool m_plain_text ;
	bool m_to_lower ;
	record_string_prefs(bool plain_text=false,
					    bool to_lower=false):
		m_plain_text(plain_text),
		m_to_lower(to_lower)
	{
	}
};

//! This represents the viewing state in one of the windows.
class ViewState
{
public:
	typedef mem_engine::search_match_ptr search_match_ptr ;
	typedef mem_engine::search_match search_match ;
	typedef mem_engine::record_pointer record_pointer ;

	DECLARE_SENSING_VAR ;

	view_interface *m_view ; //!< The view object. We manipulate this depending on our state.
	model_iface_ptr m_model ; //!< The TM/glossary collection
	WindowListener *m_window_listener ; //!< Listener to parent frame

	ViewState():
		m_view(NULL),
		m_window_listener(NULL)
	{
	}

	virtual ~ViewState(){}

	//! Set the view object
	void set_view(view_interface *view);
	//! Set the TM/gloss model
	void set_model(model_iface_ptr model);
	//! Set the listener to the parent frame
	void set_window_listener(WindowListener *listener);

	//! Shows the edit dialog for the record under edit
	void on_user_edit();

	//! Gets the translation string according to the string prefs.
	//! The prefs might be stripping HTML tags or converting to lowercase.
	wstring retrieve_record_trans(record_pointer rec, record_string_prefs prefs);
	//! Gets the record at `index`.
	record_pointer get_specified_record(size_t index);
	//! Sets the current record. 
	//! This makes the record at `num` the "record under edit".
	virtual void set_current(size_t num);
	//! Gets the current "record under edit"
	virtual size_t get_current();

	//! Gets the title string for the edit record dialog.
	//! Differs depending on whether this is a TM or glossary view state.
	virtual int get_edit_record_title();

	//! Given a match, retrieves the containing TM
	mem_engine::memory_pointer get_memory_from_match( mem_engine::search_match_ptr match );
	//! Gets a memory, or the first one if `id` is 0 (not known). If the memory has
	//! been closed, returns NULL: another memory mustn't be changed instead.
	mem_engine::memory_pointer get_open_memory( size_t id );
	//! If `mem` is locked, tells the user and returns true
	bool refuse_if_locked( mem_engine::memory_pointer mem );
	//! The same for a match's memory. If no memories are open, it doesn't open one.
	bool refuse_match_if_locked( mem_engine::search_match_ptr match );
	//! The memories whose records Edit Mode could change
	virtual std::vector<mem_engine::memory_pointer> get_editable_memories() ;
	//! Adds the memories of all the matches
	void add_match_memories( std::vector<mem_engine::memory_pointer> &memories,
		mem_engine::felix_query *matches );
	mem_engine::memory_pointer get_locked_editable_memory();
	//! True if the page no longer shows what this view would edit. Another view can
	//! draw over it, and in compact view it isn't drawn.
	virtual bool is_page_out_of_date() { return false ; }
	//! True if Edit Mode would change a record whose memory has been closed. The
	//! record can't be saved, and its settings went with the memory.
	virtual bool has_closed_memory() { return false ; }
	//! True if Edit Mode would change a record that's been removed from its memory,
	//! even though the memory is still open. Edits to it wouldn't be saved.
	virtual bool has_removed_record() { return false ; }
	//! Call this after dropping edits, so that they aren't left on the page
	virtual void show_dropped_edits() { show_content() ; }
	typedef bool (view_interface::*save_rows_function)( model_iface_ptr, mem_engine::felix_query * ) ;
	//! Leaving Edit Mode on search results and glossary pages: saves the page with one of
	//! the view's functions. If that fails after a record has left the list, draws the
	//! page again. False if there are no records left.
	bool save_match_rows( mem_engine::felix_query *matches, save_rows_function save ) ;
	//! True if the memory is open, or any is if `id` is 0. It doesn't open one.
	bool is_memory_open( size_t id ) ;
	//! True if one of the matches is from a memory that has been closed. Rule matches
	//! aren't from a memory, so they don't count. It doesn't open a memory.
	bool has_closed_match_memory( mem_engine::felix_query *matches ) ;
	//! True if `id` is a memory that has been closed. Not for rule matches, or 0 (not
	//! known) while a memory is open. It doesn't open a memory.
	bool is_closed_memory( size_t id ) ;
	//! If the memory has been closed, tells the user and returns true. An ID of 0 (not
	//! known) is never refused, as before.
	bool refuse_if_closed( size_t id ) ;
	//! True if Delete and the Edit dialog are refused for a record whose memory has
	//! been closed. The match, review, search and glossary views do this.
	virtual bool checks_closed_records() { return false ; }
	//! Draws the page again if it's out of date. Then, if Edit Mode could change a
	//! locked memory or a closed one, tells the user and returns true. If the record
	//! has been removed, it does that first, and doesn't draw the page.
	bool refuse_edit_mode();
	//! If one of those memories has been locked or closed since Edit Mode started,
	//! the record has been removed, or the page is out of date, drops the edits, leaves Edit Mode, tells the
	//! user and returns true
	bool discard_edits_if_locked();
	//! Leaves Edit Mode on a match page or in review, and saves the page's text in its
	//! records. The memories of the records that changed then need saving.
	void save_match_page( const edit_page &page );
	//! The same for the page of a record that was just added. `mem` is the memory it
	//! was added to, or NULL if that memory isn't open.
	void save_new_record_page( mem_engine::memory_pointer mem, mem_engine::record_pointer &rec );
	//! Removes `match` from TM
	void erase_from_memory( mem_engine::search_match_ptr match );
	//! Retrieves a pointer to the HTML view
	doc3_wrapper_ptr get_doc3();
	//! Sets the content of the div element with name `div_name`
	void set_div_content(const wstring div_name, const wstring &div_content);

	//////////////////////////////////////////////////////////////////////////
	// pure virtual
	//////////////////////////////////////////////////////////////////////////

	//! This view has just become active
	virtual void activate() = 0 ;
	//! Edit mode has been toggled
	virtual void handle_toggle_edit_mode() = 0 ;
	//! Set view state's content in the HTML window
	virtual void show_content() = 0 ;
	//! Puts the edited record in the TM
	//! Returns false, and changes nothing, if the memory is locked
	virtual bool retrieve_edit_record(size_t mem_id, mem_engine::record_pointer new_rec, bool is_add) = 0 ;
	//! Gets the current match
	virtual mem_engine::search_match_ptr get_current_match() = 0 ;
	//! Deletes the match at `index`
	virtual void delete_match(size_t index) = 0 ;
};

//! Shows feedback when a match has been deleted.
//! View state is a template param so we can test with a fake object.
template<class VIEW_STATE>
void deleted_match_feedback(VIEW_STATE &view_state)
{
	view_state.m_window_listener->user_feedback( IDS_DELETED_ENTRY ) ;

	if ( view_state.m_search_matches->empty() )
	{
		const wstring feedback = get_no_match_text() ;
		view_state.m_view->set_text(feedback) ;
	}
	else
	{
		view_state.m_should_scroll = false ;
		view_state.show_content() ;
		view_state.m_should_scroll = true ;
	}
}

//! Deletes the search match at `index` from the TM
//! View state is a template param so we can test with a fake object.
template<class VIEW_STATE>
void erase_by_index(VIEW_STATE &view_state, size_t index)
{
	view_state.erase_from_memory(view_state.m_search_matches->at(index)) ;
	view_state.m_search_matches->erase_at(index) ;
}
