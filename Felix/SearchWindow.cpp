#include "stdafx.h"
#include "SearchWindow.h"
#include "RegSettings.h"
#include "background_processor.h"
#include "text_templates.h"
#include "EditTransRecordDialogModal.h"
#include "replacer.h"
#include "record_local.h"
#include "WebPage.h"
#include "numberfmt.h"
#include "system_message.h"
#include "memory_local.h"
#include "matcher.h"
#include "action_delete_entry.h"
#include "action_delete_matches.h"

#include "FelixMemDocUIHandler.h"

#ifdef UNIT_TEST
#include "element_wrapper_fake.h"
#include "document_wrapper_fake.h"
#endif

using namespace mem_engine ;
using namespace mem_search ;

// for displaying search results in HTML view
wstring escape_entities(const wstring text)
{
	return boost::replace_all_copy(boost::replace_all_copy(text, L"&", L"&amp;"), L"<", L"&lt;") ;
}

wstring tows(const size_t i)
{
	return boost::lexical_cast<wstring>(i) ;
}

// The message above the search results. An empty result says so, instead
// of leaving a blank page (#26).
wstring results_message(const wstring message, const size_t num_matches, const bool has_terms)
{
	if (num_matches || ! has_terms)
	{
		return message ;
	}
	const wstring no_matches = R2WSTR(IDS_NO_MATCHES) ;
	if (message.empty())
	{
		return no_matches ;
	}
	return message + L" " + no_matches ;
}

// The message for a Replace value that a typed field can't hold (#25).
wstring invalid_value_message(const replacer::invalid_value &e, const size_t num_skipped)
{
	return escape_entities(wstring(static_cast<LPCWSTR>(system_message_w(IDS_REPLACE_REJECTED_MSG,
		static_cast<LPCWSTR>(int_arg_w(static_cast<int>(num_skipped))),
		e.m_value.c_str(),
		e.m_field.c_str())))) ;
}


LRESULT CSearchWindow::OnCreate( UINT, WPARAM, LPARAM )
{
	SENSE("OnCreate") ;

	logging::log_debug("Creating search window") ;

	SetIcon( LoadIcon( _Module.GetResourceInstance(), MAKEINTRESOURCE( IDR_MAINFRAME) ), FALSE ) ;
	const CString filename = cpptempl::get_template_filename(_T("start_search.html")) ;
	m_view.create(*this, filename) ;

	CWindowSettings ws;
	if( ws.Load( resource_string(IDS_REG_KEY), m_settings_key ) )
	{
		ws.ApplyTo( *this ) ;
	}
	m_view.set_listener(static_cast<CHtmlViewListener *>(this)) ;

	set_window_title(IDS_MSG_SEARCH);

	m_accelerator.LoadAccelerators(IDR_SEARCH_ACCEL) ;
	set_doc_ui_handler() ;
#ifndef UNIT_TEST
	_Module.GetMessageLoop()->AddMessageFilter(this) ;
#endif
	return 0L ;
}

// Title and location of window settings depend on whether it's a memory
// or glossary search
void CSearchWindow::set_mem_window( bool is_mem )
{
	if (is_mem)
	{
		m_settings_key = _T("MemorySearchWindow") ;
		m_title = R2WSTR(IDS_SEARCHWIN_TITLE_MEM).c_str();
	}
	else
	{
		m_settings_key = _T("GlossarySearchWindow") ;
		m_title = R2WSTR(IDS_SEARCHWIN_TITLE_GLOSS).c_str() ;
	}
}

void CSearchWindow::save_window_settings()
{
	CWindowSettings ws;
	ws.GetFrom(*this);
	ws.Save( resource_string(IDS_REG_KEY), m_settings_key );
}

LRESULT CSearchWindow::OnDestroy( UINT, WPARAM, LPARAM )
{
	SENSE("OnDestroy") ;
	save_window_settings() ;
	m_search_runner.clear_terms() ;

#ifndef UNIT_TEST
	m_accelerator.DestroyObject() ;
	_Module.GetMessageLoop()->RemoveMessageFilter(this) ;
#endif
	return 0L ;
}

LRESULT CSearchWindow::OnSize(UINT, WPARAM, LPARAM)
{
	SENSE("OnSize") ;
	// get the client rect
	CRect ClientRect ;
	ClientRect.SetRectEmpty() ;
	GetClientRect( &ClientRect ) ;

	// resize edit window
	m_view.MoveWindow( &ClientRect, TRUE ) ;
	return 0L ;
}

void CSearchWindow::wait_for_doc_complete()
{
	background_processor backer( 100, NULL, *this ) ;

	while ( ! m_view.is_document_complete() || ! m_view.is_navigation_complete() ) 
	{
		backer.perform_background_processing() ;
	}
}

// When we navigate from the replace page, or when the window is created
void CSearchWindow::show_search_page()
{
	SENSE("CSearchWindow::show_search_page") ;
	const wstring filename = (LPCWSTR)cpptempl::get_template_filename(_T("start_search.html")) ;
	m_view.navigate(filename) ;

	set_window_title(IDS_MSG_SEARCH);

	wait_for_doc_complete() ;
	if (! m_search_runner.get_terms().empty())
	{
		show_search_results_page() ;
	}
}

// When we navigate from the search page
void CSearchWindow::show_replace_page()
{
	SENSE("handle_gotoreplace") ;
	// a new page shows no match, and Find starts at the first one (#111)
	m_replace_shown.reset() ;
	m_current_match = 0 ;
	const wstring filename = (LPCWSTR)cpptempl::get_template_filename(_T("start_replace.html")) ;
	m_view.navigate(filename) ;

	set_window_title(IDS_MSG_REPLACE);

	wait_for_doc_complete() ;
	set_filterbox_text(get_doc3(),
		m_search_runner.get_terms()) ;
}

void CSearchWindow::show_search_results_page()
{
	SENSE("CSearchWindow::show_search_results_page") ;
	doc3_wrapper_ptr doc = get_doc3();
	set_filterbox_text(doc, m_search_runner.get_terms()) ;

	retrieve_and_show_matches(doc);
}

void CSearchWindow::show_replace_results_page()
{
	SENSE("CSearchWindow::show_replace_results_page") ;
	set_filterbox_text(get_doc3(),
		m_search_runner.get_terms()) ;
}

BOOL CSearchWindow::PreTranslateMessage( LPMSG pMsg )
{

	ENSURE_FOCUS

	if ( IsWindow() && m_accelerator.TranslateAccelerator( *this, pMsg ) )
	{
		return TRUE ;
	}

	// prevent the view from eating our menu shortcut keys...
	if (::GetKeyState(VK_MENU) & 0x8000)
	{
		return FALSE ;
	}

	if (m_view.IsWindow())
	{
		if (m_view.PreTranslateMessage( pMsg ))
		{
			return TRUE ;
		}
	}

	return FALSE ;
}

/*
 This is a callback from the CHtmlView class. 
 If we handle the URL ourselves, then we cancel navigation.
 Returns true to cancel, false to allow navigation.
 */
bool CSearchWindow::OnBeforeNavigate2( _bstr_t burl )
{
	SENSE("CSearchWindow::OnBeforeNavigate2") ;

	try
	{
		const wstring url = BSTR2wstring(burl) ;

		std::vector<wstring> tokens ;
		boost::split(tokens, url, boost::is_any_of(L"/\\")) ;
		std::reverse(tokens.begin(), tokens.end()) ;


		// "#" is used for JavaScript links.
		if(boost::ends_with(url, L"#"))
		{
			return false ; // don't cancel
		}

		if (boost::ends_with(url, L"gotoreplace"))
		{
			show_replace_page() ;
			return true ;
		}
		if (boost::ends_with(url, L"gotosearch"))
		{
			show_search_page() ;
			return true ;
		}
		if (boost::ends_with(url, L"newsearch"))
		{
			m_search_runner.clear_terms() ;
			m_paginator.set_num_records(0) ;
			m_current_match = 0 ;
			show_search_page() ;
			return true ;
		}
		if (boost::ends_with(url, L"dosearch"))
		{
			perform_search(get_doc3());
			return true ;
		}
		// page navigation
		if (boost::ends_with(url, L"goto_page"))
		{
			m_paginator.goto_page(boost::lexical_cast<size_t>(tokens[1])-1) ;
			show_search_results(get_doc3(), m_matches) ;
			return true ;
		}
		if (boost::ends_with(url, L"save_results"))
		{
			save_results(m_matches);
			return true ;
		}
		if (boost::ends_with(url, L"delete_results"))
		{
			delete_results(m_matches);
			return true ;
		}
		if (boost::ends_with(url, L"deletefilter"))
		{
			handle_deletefilter(get_doc3(), url) ;
			return true ;
		}
		if (boost::ends_with(url, L"editrecord"))
		{
			handle_editrecord(get_doc3(), url) ;
			return true ;
		}
		if (boost::ends_with(url, L"deleterecord"))
		{
			handle_deleterecord(get_doc3(), url) ;
			return true ;
		}
		if (boost::ends_with(url, L"undodelete"))
		{
			handle_undodelete(get_doc3()) ;
			return true ;
		}
		if (tokens[0] == L"undo")
		{
			if (! refuse_locked_action(get_action_message(IDS_ACTION_UNDO_MSG, L"\"/start/undo\"")))
			{
				m_undo->undo() ;
				m_message = get_action_message(IDS_ACTION_REDO_MSG, L"\"/start/redo\"") ;
			}

			show_search_page() ;
			return true ;
		}
		if (tokens[0] == L"redo")
		{
			if (! refuse_locked_action(get_action_message(IDS_ACTION_REDO_MSG, L"\"/start/redo\"")))
			{
				m_undo->redo() ;
				m_message = get_action_message(IDS_ACTION_UNDO_MSG, L"\"/start/undo\"") ;
			}

			show_search_page() ;
			return true ;
		}
		// replace page links
		if (boost::ends_with(url, L"replace_find"))
		{
			handle_replace_find(get_doc3()) ;
			return true ;
		}
		if (boost::ends_with(url, L"replace_replace"))
		{
			handle_replace_replace(get_doc3()) ;
			return true ;
		}
		if (boost::ends_with(url, L"replace_all"))
		{
			handle_replace_all(get_doc3(), 
				cpptempl::get_template_text(_T("replace_match.txt")),
				cpptempl::get_template_text(_T("replacelinks.txt"))) ;
			return true ;
		}

		if (boost::ends_with(url, L".html"))
		{
			return false ;
		}
		return true ;
	}
	catch (except::CException& e)
	{
		logging::log_error("Program exception handling Search window event") ;
		logging::log_exception(e) ;
	}
	catch (_com_error& e)
	{
		logging::log_error("COM exception handling Search window event") ;
		logging::log_exception(e) ;
	}
	catch (std::exception& e)
	{
		logging::log_error("std library exception handling Search window event") ;
		logging::log_exception(e) ;
	}
	return true ;
}

/*
 Perform the search based on the search form.
 Get the search term from the "searchbox" text box, add that to our list of search terms,
 and then retrieve and show the matches.
 Also show the list of terms in the "filterbox" div of the web page.
 */
void CSearchWindow::perform_search(doc3_wrapper_ptr doc)
{
	SENSE("CSearchWindow::perform_search") ;
	element_wrapper_ptr search_box = doc->get_element_by_id(L"searchbox") ;

	const wstring term = retrieve_input_value(search_box) ;
	if (term.empty())
	{
		ATLTRACE("Empty term in search box\n") ;
		return ;
	}
	// An invalid term (a bad regex, date or number) is not added; the page
	// says why instead of going blank (#26).
	const wstring error = get_search_term_error(term) ;
	if (! error.empty())
	{
		m_message = escape_entities(error) ;
		show_search_results(doc, m_matches) ;
		return ;
	}
	m_search_runner.add_term(term) ;

	const wstring unknown_tag = get_unknown_tag(term) ;
	if (! unknown_tag.empty())
	{
		m_message = escape_entities(wstring(static_cast<LPCWSTR>(
			system_message_w(IDS_SEARCH_UNKNOWN_TAG, unknown_tag.c_str())))) ;
	}

	set_filterbox_text(doc, m_search_runner.get_terms());

	retrieve_and_show_matches(doc);
}

/*
 Generate the list of search terms, and show the list in the "filterbox" div
 of the hosted web page.
 */
void CSearchWindow::set_filterbox_text( const doc3_wrapper_ptr doc, const std::vector<wstring> &terms )
{
	SENSE("CSearchWindow::set_filterbox_text") ;
	element_wrapper_ptr filter_box = doc->get_element_by_id(L"filterbox") ;
	filter_box->set_inner_text(get_filter_text(terms));
}

/*
 The memory window or glossary window will set this.
 It contains the list of memories/glossaries that we'll be searching.
 */
void CSearchWindow::set_mem_controller( model_iface_ptr  controller )
{
	m_controller = controller ;
}

/*
 Fills `matches` with the potential records for replacement.
 This is separate from the normal search function (`get_search_matches`), 
 because we also have to make sure that the "replace_from" is matched.
 */
void CSearchWindow::get_replace_matches( std::vector<mem_engine::search_match_ptr> &matches,
										const wstring replace_from)
{
	matches.clear() ;
	mem_engine::search_match_container matchset ;
	for (size_t i = 0 ; i < m_controller->size() ; ++i)
	{
		mem_engine::memory_pointer mem = m_controller->memory_at(i) ;
		if (mem->is_local())
		{
			get_replace_matches_mem(mem, replace_from, matchset);
		}
	}
	matches.assign(matchset.begin(), matchset.end()) ;
}

void CSearchWindow::get_replace_matches_mem( mem_engine::memory_pointer mem, 
											 const wstring replace_from, 
											 mem_engine::search_match_container &matchset )
{
	matcher_ptr matcher = get_matcher(replace_from) ;
	m_search_runner.set_matchers() ;
	FOREACH(record_pointer rec, mem->get_records() | boost::adaptors::map_values)
	{
		if (m_search_runner.is_match(rec) 
			&& matcher->is_match(rec))
		{
			search_match_ptr match(mem->make_match(rec)) ;
			match->get_markup()->SetTrans(rec->get_trans_rich()) ;
			matchset.insert(match) ;
		}
	}
}

/*
 Fills `matches` with the records that match our search terms.
 */
void CSearchWindow::get_search_matches( std::vector<mem_engine::search_match_ptr> &matches )
{
	matches.clear() ;
	mem_engine::search_match_container matchset ;
	for (size_t i = 0 ; i < m_controller->size() ; ++i)
	{
		mem_engine::memory_pointer mem = m_controller->memory_at(i) ;
		if (mem->is_local())
		{
			m_search_runner.get_matches(mem, matchset) ;
		}
		else
		{
			m_search_runner.get_remote_matches(mem, matchset) ;
		}
	}
	matches.assign(matchset.begin(), matchset.end()) ;
	m_paginator.set_num_records(matches.size()) ;
	m_current_match = 0 ;
}

/*
 Generates the HTML rendering of the search results, and places it in 
 the "searchresults" div on the hosted web page.

 Search results are paginated, so we only show the range given us by
 the paginator.
 */
void CSearchWindow::show_search_results( doc3_wrapper_ptr doc, match_vec &matches )
{
	cpptempl::data_map data ;

	// message
	data[L"message"] = cpptempl::make_data(results_message(m_message, matches.size(),
		! m_search_runner.get_terms().empty())) ;
	m_message.clear() ;
	// page stuff
	data[L"pagination"] = cpptempl::make_data(get_pagination_text(m_paginator)) ;
	data[L"page"] = cpptempl::make_data(ulong2wstring(m_paginator.get_current_page()+1)) ;

	data[L"num_pages"] = cpptempl::make_data(fmt_num(m_paginator.get_num_pages())) ;

	data[L"num_matches"] = cpptempl::make_data(fmt_num(matches.size())) ;

	cpptempl::data_list items ;

	for (size_t i = m_paginator.get_start() ; i < m_paginator.get_end() ; ++i)
	{
		cpptempl::data_map item ;

		mem_engine::search_match_ptr match = matches[i] ;
		mem_engine::record_pointer record = match->get_record() ;

		item[L"num0"] = cpptempl::make_data(tows(i)) ;
		item[L"num"] = cpptempl::make_data(tows(i+1)) ;

		item[L"source"] = cpptempl::make_data(record->get_source_rich()) ;
		item[L"trans"] = cpptempl::make_data(record->get_trans_rich()) ;
		item[L"context"] = cpptempl::make_data(record->get_context_rich()) ;
		item[L"created"] = cpptempl::make_data(record->get_created().get_date_time_string()) ;
		item[L"modified"] = cpptempl::make_data(record->get_modified().get_date_time_string()) ;
		item[L"reliability"] = cpptempl::make_data(tows(record->get_reliability())) ;
		item[L"validated"] = cpptempl::make_data(bool2wstring(record->is_validated())) ;

		item[L"creator"] = cpptempl::make_data(record->get_creator()) ;
		item[L"modified_by"] = cpptempl::make_data(record->get_modified_by()) ;

		// other info
		const CString filename = match->get_memory_location().c_str() ;
		wstring loc ;
		if ( filename.IsEmpty() )
		{
			loc = R2WSTR( IDS_NEW ) ;
		}
		else
		{
			loc = (LPCTSTR)file::CPath(filename).FindFileName() ;		
		}

		item[L"mem"] = cpptempl::make_data(loc) ;
		item[L"memory"] = cpptempl::make_data(loc) ;
		item[L"ref_count"] = item[L"refcount"] = cpptempl::make_data(tows(record->get_refcount())) ;

		items.push_back(cpptempl::make_data(item)) ;
	}
	data[L"results"] = cpptempl::make_data(items) ;

	wstring text = cpptempl::parse(cpptempl::get_template_text(_T("search_matches.txt")), data) ;

	doc->get_element_by_id(L"searchresults")->set_inner_text(text) ;
}

void CSearchWindow::retrieve_and_show_matches( doc3_wrapper_ptr doc )
{
	SENSE("CSearchWindow::retrieve_and_show_matches") ;
	get_search_matches(m_matches);
	show_search_results(doc, m_matches) ;
}

/*
 The user has chosen to delete one of the search filters.
 Extract the filter pos number from the url, then delete it,
 and recalculate the matches.
 */
void CSearchWindow::handle_deletefilter(doc3_wrapper_ptr doc, wstring url)
{
	SENSE("handle_deletefilter") ;

	m_search_runner.remove_term(get_pos_arg(url)) ;

	set_filterbox_text(doc, m_search_runner.get_terms());

	if (m_search_runner.get_terms().empty())
	{
		m_paginator.set_num_records(0) ;
		m_current_match = 0 ;
		show_search_page() ;
		return ;
	}
	retrieve_and_show_matches(doc);
}

/*
 The user wants to edit a record.
 Extract the match pos from the url.
 Use a modal version of the Edit Record dialog to edit the record.
 */
void CSearchWindow::handle_editrecord( doc3_wrapper_ptr doc, wstring url )
{
	SENSE("handle_editrecord") ;
	CEditTransRecordDialogModal editdlg ;

	size_t pos = get_pos_arg(url) ;
	if (pos >= m_matches.size())
	{
		m_message = L"Edit parameter is out of bounds: " + ulong2wstring(pos) ;
		return ;
	}
	mem_engine::search_match_ptr match = m_matches[pos] ;
	// the dialog changes the stored record directly
	mem_engine::memory_pointer mem = m_controller->get_locked_memory(match->get_memory_id()) ;
	if (mem)
	{
		m_message = R2WSTR(mem_engine::locked_message_id(mem)) ;
		show_search_results(doc, m_matches) ;
		return ;
	}

	editdlg.set_record(match->get_record()) ;
	editdlg.set_memory_id(match->get_memory_id()) ;

#ifndef UNIT_TEST
	if (editdlg.DoModal(*this) == IDOK)
	{
#endif		
		show_search_results(doc, m_matches) ;
#ifndef UNIT_TEST
	}
#endif		
}

/*
 The user chose to delete the indicated record.
 Extract the match pos from the url.
 Add an undo link to recover the record.
 */
void CSearchWindow::handle_deleterecord( doc3_wrapper_ptr doc, wstring url )
{
	using namespace mem_engine ;

	SENSE("handle_deleterecord") ;

	size_t pos = get_pos_arg(url) ;
	if (pos >= m_matches.size())
	{
		m_message = L"Deletion parameter is out of bounds: " + ulong2wstring(pos) ;
		return ;
	}
	const bool was_deleted = delete_record(m_matches[pos]);
	// set the number of records, but don't reset the current page
	m_paginator.set_num_records(m_matches.size(), false) ;
	show_search_results(doc, m_matches) ;
	if (was_deleted && m_current_match)
	{
		--m_current_match ;
	}
}

void CSearchWindow::delete_results( match_vec &matches )
{
	SENSE("delete_results") ;

	// keep the results that can't be deleted
	match_vec deletable ;
	match_vec locked ;
	wstring locked_message ;
	FOREACH(search_match_ptr match, matches)
	{
		mem_engine::memory_pointer mem = m_controller->get_locked_memory(match->get_memory_id()) ;
		if (mem)
		{
			locked.push_back(match) ;
			locked_message = R2WSTR(mem_engine::locked_message_id(mem)) ;
		}
		else
		{
			deletable.push_back(match) ;
		}
	}
	if (deletable.empty() && ! locked.empty())
	{
		m_message = locked_message ;
		show_search_page() ;
		return ;
	}

	m_undo = action::undo_action_ptr(new action::ActionDeleteMatches(m_controller, deletable)) ;
	m_undo->redo() ;
	matches.swap(locked) ;

	string link = "\"/start/undo\"" ;
	CStringW msg = system_message_w(IDS_ACTION_UNDO_MSG, CString(m_undo->name().c_str()), CString(link.c_str()));
	m_message = wstring(static_cast<LPCWSTR>(msg)) ;
	if (! locked_message.empty())
	{
		m_message += L" " + locked_message ;
	}

	show_search_page() ;
}
/*
 Undo the deleted record and recover it.
 */
void CSearchWindow::handle_undodelete( doc3_wrapper_ptr doc )
{
	SENSE("handle_undodelete") ;
	if (! refuse_locked_action(R2WSTR(IDS_DELETED_RECORD_MSG)))
	{
		m_undo->undo() ;
	}
	retrieve_and_show_matches(doc);
}

/*
 Extract the pos argument from the URL.
 */
size_t CSearchWindow::get_pos_arg( const wstring url )
{
	std::vector<wstring> tokens ;
	boost::split(tokens, url, boost::is_any_of(L"/\\")) ;
	ATLASSERT(! tokens.empty()) ;
	std::reverse(tokens.begin(), tokens.end()) ;
	return boost::lexical_cast<size_t>(tokens[1]) ;
}

/*
 Get the match at the indicated position.

 Recalculates the matches each time.
 */
mem_engine::search_match_ptr CSearchWindow::get_match_at( const size_t i )
{
	match_vec matches; 
	get_search_matches(matches);
	ATLASSERT(i < matches.size()) ;
	return matches[i] ;
}

/*
 Get the document element from the web browser.
 We use this to get and set text in various elements by id.
 We serve up a fake doc3 element if we're unit testing.
 */
doc3_wrapper_ptr CSearchWindow::get_doc3()
{
#ifndef UNIT_TEST
	return make_doc3_wrapper(m_view.get_document3());
#else
	return get_fake_search_doc(); 
#endif
}

/*
 Delete the record from the appropriate memory.
 If we failed to delete it, check if the memory is locked.
 Give appropriate feedback.
 */
bool CSearchWindow::delete_record( search_match_ptr match )
{
	memory_pointer mem = m_controller->get_memory_by_id(match->get_memory_id()) ;
	if (mem->is_locked())
	{
		m_message = R2WSTR(IDS_DELETE_FAILED_MEM_LOCKED_MSG) ;
		return false ;
	}

	m_undo = action::undo_action_ptr(new action::ActionDeleteEntry(mem, match->get_record())) ;

	m_matches.erase( std::remove(m_matches.begin(), m_matches.end(), match), // the erase-remove idiom
		m_matches.end());

	m_undo->redo() ;
	m_message = R2WSTR(IDS_DELETED_RECORD_MSG) ;
	return true ;
}

/*
 Find the next candidate for replacement.
 */
void CSearchWindow::handle_replace_find( doc3_wrapper_ptr doc )
{
	SENSE("handle_replace_find") ;

	find_replace_matches(doc) ;
	show_replace_results(doc, m_replace_matches) ;
}

/*
 Gets the records that match the Replace page's "From" text.
 */
void CSearchWindow::find_replace_matches( doc3_wrapper_ptr doc )
{
	element_wrapper_ptr search_box = doc->get_element_by_id(L"replacefrom") ;
	const wstring replace_from = search_box->get_attribute(L"value") ;
	const wstring error = get_search_term_error(replace_from) ;
	if (! error.empty())
	{
		m_replace_matches.clear() ;
		m_message = escape_entities(error) ;
	}
	else
	{
		this->get_replace_matches(m_replace_matches, replace_from) ;
	}

	std::vector<record_pointer> records ;
	FOREACH(const search_match_ptr &match, m_replace_matches)
	{
		records.push_back(match->get_record()) ;
	}

	const wstring criteria = get_replace_criteria(replace_from) ;
	// handle_replace_replace() finds its own place after its change
	if (criteria != m_replace_criteria || records != m_replace_records)
	{
		m_replace_criteria = criteria ;
		m_replace_records.swap(records) ;
		m_current_match = 0 ;
		m_replace_shown.reset() ;
	}
}

/*
 The From text and the filters, to tell when they change (app check s39).
 */
wstring CSearchWindow::get_replace_criteria( const wstring &replace_from )
{
	wstring criteria = replace_from ;
	FOREACH(const wstring &term, m_search_runner.get_terms())
	{
		criteria += L"\n" + term ;
	}
	return criteria ;
}

/*
 Show the match at m_current_match, and what it will look like
 after we do the replacement. Past the last match, shows none, says so,
 and goes back to the first match for the next Find (#111).
 */
void CSearchWindow::show_replace_results( doc3_wrapper_ptr doc, match_vec &matches )
{
	cpptempl::data_map data ;

	// message
	wstring message = results_message(m_message, matches.size(), true) ;
	m_message.clear() ;

	if (m_current_match >= matches.size())
	{
		data[L"found"] = cpptempl::make_data(L"") ;
		data[L"result"] = cpptempl::make_data(L"") ;
		m_replace_shown.reset() ;
		m_current_match = 0 ;
		if (! matches.empty())
		{
			const wstring no_more = R2WSTR(IDS_REPLACE_NO_MORE_MATCHES) ;
			message = message.empty() ? no_more : message + L" " + no_more ;
			// The template says "No records match your criteria" when there
			// is no result; records do match, so give it one that shows
			// nothing (the table needs "found") (app check s39).
			data[L"result"] = cpptempl::make_data(L"past the last match") ;
		}
	}
	else
	{
		m_replace_shown = matches[m_current_match] ;
		data[L"match_num"] = cpptempl::make_data(ulong2wstring(m_current_match+1)) ;
		data[L"num_matches"] = cpptempl::make_data(ulong2wstring(matches.size())) ;

		cpptempl::data_map found ;
		cpptempl::data_map result ;

		mem_engine::record_pointer record = matches[m_current_match]->get_record() ;
		// found
		found[L"source"] = cpptempl::make_data(record->get_source_rich()) ;
		found[L"trans"] = cpptempl::make_data(record->get_trans_rich()) ;
		found[L"context"] = cpptempl::make_data(record->get_context_rich()) ;
		found[L"created"] = cpptempl::make_data(record->get_created().get_date_time_string()) ;
		found[L"date_created"] = cpptempl::make_data(record->get_created().get_date_time_string()) ;
		found[L"modified"] = cpptempl::make_data(record->get_modified().get_date_time_string()) ;
		found[L"last_modified"] = cpptempl::make_data(record->get_modified().get_date_time_string()) ;
		found[L"reliability"] = cpptempl::make_data(tows(record->get_reliability())) ;
		found[L"validated"] = cpptempl::make_data(bool2wstring(record->is_validated())) ;

		found[L"creator"] = cpptempl::make_data(record->get_creator()) ;
		found[L"created_by"] = cpptempl::make_data(record->get_creator()) ;
		found[L"modified_by"] = cpptempl::make_data(record->get_modified_by()) ;
		found[L"ref_count"] = found[L"refcount"] = cpptempl::make_data(tows(record->get_refcount())) ;

		// result: made the same way as the commit (replace_in_memory), so
		// fields such as Created by are shown as they will be saved (#40)
		mem_engine::record_pointer replaced = record ;
		try
		{
			replaced = make_replace_preview(doc, record) ;
		}
		catch (replacer::invalid_value &e)
		{
			message = invalid_value_message(e, matches.size()) ;
		}

		result[L"source"] = cpptempl::make_data(replaced->get_source_rich()) ;
		result[L"trans"] = cpptempl::make_data(replaced->get_trans_rich()) ;
		result[L"context"] = cpptempl::make_data(replaced->get_context_rich()) ;
		result[L"created"] = cpptempl::make_data(replaced->get_created().get_date_time_string()) ;
		result[L"date_created"] = cpptempl::make_data(replaced->get_created().get_date_time_string()) ;
		result[L"modified"] = cpptempl::make_data(replaced->get_modified().get_date_time_string()) ;
		result[L"last_modified"] = cpptempl::make_data(replaced->get_modified().get_date_time_string()) ;
		result[L"reliability"] = cpptempl::make_data(tows(replaced->get_reliability())) ;
		result[L"validated"] = cpptempl::make_data(bool2wstring(replaced->is_validated())) ;

		result[L"creator"] = cpptempl::make_data(replaced->get_creator()) ;
		result[L"created_by"] = cpptempl::make_data(replaced->get_creator()) ;
		result[L"modified_by"] = cpptempl::make_data(replaced->get_modified_by()) ;
		result[L"ref_count"] = result[L"refcount"] = cpptempl::make_data(tows(replaced->get_refcount())) ;

		data[L"found"] = cpptempl::make_data(found) ;
		data[L"result"] = cpptempl::make_data(result) ;

		++m_current_match ;
	}
	data[L"message"] = cpptempl::make_data(message) ;

	const wstring text = cpptempl::parse(cpptempl::get_template_text(_T("replace_match.txt")), data) ;

	doc->get_element_by_id(L"searchresults")->set_inner_text(text) ;

	wstring replacelinks = cpptempl::parse(cpptempl::get_template_text(_T("replacelinks.txt")), data) ;
	doc->get_element_by_id(L"replacelinks")->set_inner_text(replacelinks) ;
}

/*
 Replace the record shown on the page, then show the match after it.
 If no match is shown, change nothing (#111).
 */
void CSearchWindow::handle_replace_replace( doc3_wrapper_ptr doc )
{
	SENSE("handle_replace_replace") ;

	if (! m_replace_shown)
	{
		return;
	}
	element_wrapper_ptr replacefrom_box = doc->get_element_by_id(L"replacefrom") ;
	const wstring replace_from = replacefrom_box->get_attribute(L"value") ;
	// The From text or a filter changed since the last Find: the record shown
	// isn't a match of this search. Change nothing and show the first match,
	// as Find does (#111).
	if (get_replace_criteria(replace_from) != m_replace_criteria)
	{
		handle_replace_find(doc) ;
		return ;
	}
	search_match_ptr match = m_replace_shown ;
	// The match after the shown one. The list is found again after the
	// replacement, and the replaced record may leave it or move in it.
	const size_t shown_pos = m_current_match ? m_current_match - 1 : 0 ;
	record_pointer next ;
	if (m_current_match < m_replace_matches.size())
	{
		next = m_replace_matches[m_current_match]->get_record() ;
	}

	element_wrapper_ptr replaceto_box = doc->get_element_by_id(L"replaceto") ;
	const wstring replace_to = replaceto_box->get_attribute(L"value") ;

	try
	{
		if (! replace_in_memory(match, replace_from, replace_to))
		{
			m_message = get_locked_message(match) ;
		}
	}
	catch (replacer::invalid_value &e)
	{
		// the record is left as it was (#25)
		m_message = invalid_value_message(e, 1) ;
	}

	find_replace_matches(doc) ;
	m_current_match = (next && shown_pos < m_replace_matches.size()) ? shown_pos : m_replace_matches.size() ;
	for (size_t i = 0 ; next && i < m_replace_matches.size() ; ++i)
	{
		if (m_replace_matches[i]->get_record() == next)
		{
			m_current_match = i ;
			break ;
		}
	}
	show_replace_results(doc, m_replace_matches) ;
}

/*
 Do replacement on all found records.
 */
void CSearchWindow::handle_replace_all(doc3_wrapper_ptr doc, 
									   wstring search_template,
									   wstring replace_template)
{
	element_wrapper_ptr search_box = doc->get_element_by_id(L"replacefrom") ;
	const wstring replace_from = search_box->get_attribute(L"value") ;
	this->get_replace_matches(m_replace_matches, replace_from) ;

	element_wrapper_ptr replaceto_box = doc->get_element_by_id(L"replaceto") ;
	const wstring replace_to = replaceto_box->get_attribute(L"value") ;

	size_t num_replaced = 0 ;
	size_t num_rejected = 0 ;
	wstring locked_message ;
	boost::shared_ptr<replacer::invalid_value> rejection ;
	const wstring error = get_search_term_error(replace_from) ;
	if (! error.empty())
	{
		m_replace_matches.clear() ;
	}
	FOREACH(search_match_ptr match, m_replace_matches)
	{
		try
		{
			if (replace_in_memory(match, replace_from, replace_to))
			{
				num_replaced++;
			}
			else if (locked_message.empty())
			{
				locked_message = get_locked_message(match) ;
			}
		}
		catch (replacer::invalid_value &e)
		{
			// the record is left as it was (#25)
			num_rejected++ ;
			rejection.reset(new replacer::invalid_value(e)) ;
		}
	}

	m_message = (LPCWSTR)system_message(IDS_REPLACE_COMPLETE_MSG, int_arg(num_replaced)) ;
	if (! locked_message.empty())
	{
		m_message += L" " + locked_message ;
	}
	if (! error.empty())
	{
		m_message = escape_entities(error) ;
	}
	if (rejection)
	{
		m_message += L" " + invalid_value_message(*rejection, num_rejected) ;
	}

	m_replace_matches.clear() ;
	m_current_match = 0 ;
	m_replace_shown.reset() ;

	cpptempl::data_map data ;

	// message
	data[L"message"] = cpptempl::make_data(m_message) ;
	m_message.clear() ;

	data[L"found"] = cpptempl::make_data(L"") ;
	data[L"result"] = cpptempl::make_data(L"None") ;

	doc->get_element_by_id(L"searchresults")->set_inner_text(cpptempl::parse(search_template, data)) ;
	doc->get_element_by_id(L"replacelinks")->set_inner_text(cpptempl::parse(replace_template, data)) ;
	doc->get_element_by_id(L"filterbox")->set_inner_text(L"") ;
}

/*
 Do the actual replacement.
 Get the replace_from and replace_to from the appropriate text boxes in the 
 hosted web page.
 */
void CSearchWindow::perform_replace(doc3_wrapper_ptr doc, record_pointer rec)
{
	element_wrapper_ptr replacefrom_box = doc->get_element_by_id(L"replacefrom") ;
	wstring replace_from = replacefrom_box->get_attribute(L"value") ;

	element_wrapper_ptr replaceto_box = doc->get_element_by_id(L"replaceto") ;
	wstring replace_to = replaceto_box->get_attribute(L"value") ;

	if (replace_from.empty())
	{
		return ;
	}
	replacer::do_replace(rec, replace_from, replace_to) ;
}

wstring CSearchWindow::get_action_message( UINT id, const wstring &link )
{
	CStringW msg = system_message_w(id, CString(m_undo->name().c_str()), CString(link.c_str())) ;
	return wstring(static_cast<LPCWSTR>(msg)) ;
}

bool CSearchWindow::refuse_locked_action( const wstring &link_message )
{
	mem_engine::memory_pointer mem = m_undo->locked_memory() ;
	if (! mem)
	{
		return false ;
	}
	m_message = wstring(R2WSTR(mem_engine::locked_message_id(mem))) + L" " + link_message ;
	return true ;
}

/*
 The message for a match whose memory is locked, or empty if it isn't locked.
 */
wstring CSearchWindow::get_locked_message( search_match_ptr match )
{
	mem_engine::memory_pointer mem = m_controller->get_locked_memory(match->get_memory_id()) ;
	return mem ? wstring(R2WSTR(mem_engine::locked_message_id(mem))) : wstring() ;
}

/*
 Do the replacement in the memory.
 */
bool CSearchWindow::replace_in_memory( search_match_ptr match, const wstring replace_from, const wstring replace_to )
{
	if (replace_from.empty())
	{
		return false ;
	}

	record_pointer record = match->get_record() ;
	// throws replacer::invalid_value before anything is changed
	record_pointer modified = replacer::replaced_copy(record, replace_from, replace_to) ;
	modified->set_id(record->get_id()) ;	// a copy has no ID (#121)
	const int memid = match->get_memory_id() ;
	return m_controller->get_memory_by_id(memid)->replace(record, modified) ;
}

/*
 The "Will Become" record for the Replace preview. It is made by
 replacer::replaced_copy, as the commit in replace_in_memory is.
 */
record_pointer CSearchWindow::make_replace_preview(doc3_wrapper_ptr doc, record_pointer rec)
{
	const wstring replace_from = doc->get_element_by_id(L"replacefrom")->get_attribute(L"value") ;
	const wstring replace_to = doc->get_element_by_id(L"replaceto")->get_attribute(L"value") ;
	if (replace_from.empty())
	{
		return rec->clone() ;
	}
	return replacer::replaced_copy(rec, replace_from, replace_to) ;
}

// Clear the filters and load a new search page
LRESULT CSearchWindow::OnNewSearch()
{
	m_search_runner.clear_terms() ;
	m_paginator.set_num_records(0) ;
	m_current_match = 0 ;
	show_search_page() ;

	return 0L ;
}

// Navigate to the search page
LRESULT CSearchWindow::OnSearch()
{
	show_search_page() ;
	return 0L ;
}

// Navigate to the replace page
LRESULT CSearchWindow::OnReplace()
{
	show_replace_page() ;
	return 0L ;
}

// Call the toggleHelp JavaScript function
LRESULT CSearchWindow::OnToggleHelp()
{
	html::CWebPage page ;
	page.SetDocument(m_view.get_document()) ;
	page.CallJScript("toggleHelp") ;

	return 0L ;
}

void CSearchWindow::save_results( match_vec &matches )
{
	SENSE("save_results") ;
	memory_pointer mem(new memory_local(m_listener->get_properties())) ;

	FOREACH(mem_engine::search_match_ptr match, matches)
	{
		// Add a copy with the record's ID: adding the record itself could change its ID,
		// even in a locked memory (#120). Only a copy whose ID is already used gets another.
		record_pointer copy = match->get_record()->clone() ;
		copy->set_id(match->get_record()->get_id()) ;
		mem->add_record(copy) ;
	}
	if (m_listener->save_memory_as(mem))
	{
		m_message = R2WSTR(IDS_SAVED_RESULTS) ;
	}

	show_search_results(get_doc3(), matches) ;
}

void CSearchWindow::set_window_title( UINT pagetype )
{
	CString search ;
	if(! search.LoadString(pagetype))
	{
		logging::log_warn("Failed to load page type " + int2string(pagetype)) ;
	}
	CString brackets ;
	brackets.Format(_T(" [%s]"), search) ;
#ifndef UNIT_TEST
	SetWindowText(m_title + brackets) ;
#endif
}

void CSearchWindow::set_doc_ui_handler()
{
#ifdef UNIT_TEST
	return ;
#else
	logging::log_debug("Setting the doc UI handler") ;
	CComObject<CFelixMemDocUIHandler> *pUIH = NULL;
	HRESULT hr = CComObject<CFelixMemDocUIHandler>::CreateInstance (&pUIH);
	if (SUCCEEDED(hr))
	{
		pUIH->m_get_menu = boost::bind(&CSearchWindow::show_doc_context_menu, this) ;
		// Make our custom DocHostUIHandler the window.external handler
		CComQIPtr<IDocHostUIHandlerDispatch> pIUIH = pUIH;
		hr = m_view.SetExternalUIHandler(pIUIH) ;
	}
	if (FAILED(hr))
	{
		except::CComException com_exception(hr) ;
		logging::log_error("Failed to set doc UI handler") ;
		logging::log_exception(com_exception) ;
	}
	ATLASSERT(SUCCEEDED(hr)) ;
#endif
}

HRESULT CSearchWindow::show_doc_context_menu()
{
	BANNER("CMainFrame::show_doc_context_menu") ;
	CMenu menu ;

	menu.CreatePopupMenu() ;
	MenuWrapper wrapper(menu, m_hWnd) ;
	wrapper.add_item(ID_EDIT_COPY, "&Copy (CTRL+C)") ;
	wrapper.add_separator() ;
	wrapper.add_item(ID_NEW_SEARCH, "&New Search (CTRL+N)") ;
	if (! m_matches.empty())
	{
		wrapper.add_separator() ;
		wrapper.add_item(ID_CMD_SAVE_MATCHES, "&Save Matches") ;
		wrapper.add_item(ID_CMD_DELETE_MATCHES, "&Delete Matches") ;
	}
	wrapper.add_separator() ;
	wrapper.add_item(ID_CMD_SEARCH_PAGE, "S&earch Page") ;
	wrapper.add_item(ID_CMD_REPLACE_PAGE, "&Replace Page") ;
	wrapper.add_item(ID_TOGGLE_HELP, "Toggle &Help") ;

	// Show the menu at the cursor position
	wrapper.show() ;
	return S_OK ;
}

LRESULT CSearchWindow::OnSaveMatches()
{
	save_results(m_matches) ;
	return 0L ;
}

LRESULT CSearchWindow::OnDeleteMatches()
{
	delete_results(m_matches) ;
	return 0L ;
}

LRESULT CSearchWindow::OnViewSearchPage()
{
	return OnSearch() ;
}

LRESULT CSearchWindow::OnViewReplacePage()
{
	return OnReplace() ;
}

LRESULT CSearchWindow::OnEditCopy()
{
	return m_view.OnEditCopy() ;
}

/*
 Get the value of the specified input box, and clear that value
 afterward.
 */
const wstring retrieve_input_value( element_wrapper_ptr input_box )
{
	const wstring val = input_box->get_attribute(L"value") ;
	input_box->set_attribute(L"value", L"") ;
	return val ;
}

/*
 Generate the list of filter terms for HTML rendering.
 */
wstring get_filter_text( const std::vector<wstring> & terms ) 
{
	cpptempl::data_map data ;
	cpptempl::data_list filters ;

	FOREACH(wstring term, terms)
	{
		filters.push_back(cpptempl::make_data(term)) ;
	}
	data[L"filters"] = cpptempl::make_data(filters) ;

	return cpptempl::parse(cpptempl::get_template_text(_T("filter_list.txt")), data) ;
}
