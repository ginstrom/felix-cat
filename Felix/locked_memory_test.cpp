/*!
	@brief Regression tests for locked memories (#83), record IDs (#75) and
	saving a locked memory (#108).
 */
#include "stdafx.h"

#ifdef UNIT_TEST

#include "App2.h"
#include "action_delete_entry.h"
#include "action_delete_matches.h"
#include "action_strip_tags.h"
#include "action_trim_spaces.h"
#include "fake_undoable_action.h"
#include "FelixApp.h"
#include "GlossaryWindowFrame.h"
#include "ManagerWindow.h"
#include "ManagerViewFake.h"
#include "MemoryWindowFrame.h"
#include "SearchWindow.h"
#include "document_wrapper_fake.h"
#include "element_wrapper_fake.h"
#include "felix_factory.h"
#include "frame_listener_fake.h"
#include "record_local.h"
#include "test_temp_dir.h"
#include "view_state_concordance.h"
#include "view_state_initial.h"
#include "view_state_match.h"
#include "view_state_new.h"
#include "view_state_review.h"
#include "view_state_test_utils.h"
#include <fstream>
#include <boost/type_traits/is_same.hpp>

#include <boost/test/unit_test.hpp>

namespace
{
	using namespace mem_engine ;

	record_pointer lock_test_record(const wstring &source, const wstring &trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(source) ;
		rec->set_trans(trans) ;
		return rec ;
	}

	record_pointer add_lock_test_record(memory_pointer mem, const wstring &source, const wstring &trans)
	{
		record_pointer rec = lock_test_record(source, trans) ;
		mem->add_record(rec) ;
		return rec ;
	}

	search_match_ptr lock_test_match(memory_pointer mem, record_pointer rec)
	{
		search_match_ptr match(new search_match(rec)) ;
		match->set_values_to_record() ;
		match->set_memory_id(mem->get_id()) ;
		return match ;
	}

	// The memory holds only `rec`, which still has this text and ID.
	void check_only_record(memory_pointer mem, record_pointer rec, size_t id,
		const string &source, const string &trans)
	{
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(mem->get_record_at(0) == rec) ;
		BOOST_CHECK_EQUAL(id, rec->get_id()) ;
		BOOST_CHECK_EQUAL(source, string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL(trans, string2string(rec->get_trans_rich())) ;
		BOOST_CHECK(mem->record_exists(rec)) ;
	}

	bool frame_said(frame_ptr frame, UINT id)
	{
		const string text(resource_string_a(id)) ;
		return std::find(frame->m_sensing_variable.begin(), frame->m_sensing_variable.end(), text)
			!= frame->m_sensing_variable.end() ;
	}

	// The match states keep a list of matches; the other states don't.
	void give_matches(ViewStateMatch &state, felix_query *matches) { state.set_search_matches(matches) ; }
	void give_matches(ViewStateConcordance &state, felix_query *matches) { state.set_search_matches(matches) ; }
	void give_matches(ViewStateReview &state, felix_query *matches) { state.set_search_matches(matches) ; }
	void give_matches(ViewStateInitial &, felix_query *) {}
	void give_matches(ViewStateNew &, felix_query *) {}

	template<class STATE>
	struct state_fixture
	{
		STATE state ;
		view_state_obj vso ;
		translation_match_query matches ;
		record_pointer rec ;
		size_t id ;

		state_fixture(bool is_memory) : vso(&state)
		{
			vso.mem->set_is_memory(is_memory) ;
			rec = add_lock_test_record(vso.mem, L"source", L"trans") ;
			id = rec->get_id() ;

			search_match_ptr match = lock_test_match(vso.mem, rec) ;
			search_match_container found ;
			found.insert(match) ;
			matches.set_matches(found) ;
			give_matches(state, &matches) ;

			vso.listener.item_under_edit = match ;
			vso.listener.review_match = match ;
			vso.listener.new_rec = rec ;
		}

		void check_refused(int message)
		{
			check_only_record(vso.mem, rec, id, "source", "trans") ;
			BOOST_REQUIRE_EQUAL(1u, vso.listener.m_feedback_int.size()) ;
			BOOST_CHECK_EQUAL(message, vso.listener.m_feedback_int[0]) ;
			BOOST_CHECK(vso.listener.item_under_edit->get_record() == rec) ;
			BOOST_CHECK(vso.listener.review_match->get_record() == rec) ;
			BOOST_CHECK(vso.listener.new_rec == rec) ;
			BOOST_CHECK_EQUAL(1u, matches.size()) ;
			BOOST_CHECK(vso.view.m_text.empty()) ;
		}
	} ;

	template<class STATE>
	void check_edit_refused(bool is_memory, bool is_add)
	{
		state_fixture<STATE> fix(is_memory) ;
		fix.vso.mem->set_locked_on() ;

		fix.state.retrieve_edit_record(fix.vso.mem->get_id(),
			lock_test_record(L"source", L"edited"), is_add) ;

		fix.check_refused(is_memory ? IDS_MEMORY_LOCKED : IDS_GLOSSARY_LOCKED) ;
	}

	template<class STATE>
	void check_delete_refused(bool is_memory)
	{
		state_fixture<STATE> fix(is_memory) ;
		fix.vso.mem->set_locked_on() ;

		fix.state.delete_match(0) ;

		fix.check_refused(is_memory ? IDS_MEMORY_LOCKED : IDS_GLOSSARY_LOCKED) ;
		const std::vector<string> &calls = fix.vso.listener.m_sensing_variable ;
		BOOST_CHECK(std::find(calls.begin(), calls.end(), string("check_delete")) == calls.end()) ;
	}

	template<class STATE>
	void check_unlocked_edit_and_delete(bool is_memory)
	{
		{
			state_fixture<STATE> fix(is_memory) ;
			record_pointer edited = lock_test_record(L"source", L"edited") ;
			edited->set_id(fix.id) ;
			fix.state.retrieve_edit_record(fix.vso.mem->get_id(), edited, false) ;
			check_only_record(fix.vso.mem, edited, fix.id, "source", "edited") ;
			BOOST_CHECK(fix.vso.listener.item_under_edit->get_record() == edited
				|| fix.vso.listener.new_rec == edited) ;
		}
		{
			state_fixture<STATE> fix(is_memory) ;
			fix.state.delete_match(0) ;
			BOOST_CHECK_EQUAL(0u, fix.vso.mem->size()) ;
			BOOST_REQUIRE(! fix.vso.listener.m_feedback_int.empty()) ;
			BOOST_CHECK_EQUAL(IDS_DELETED_ENTRY, fix.vso.listener.m_feedback_int.back()) ;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
// #83: a locked memory can't be changed
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestLockedMemory )

	BOOST_AUTO_TEST_CASE( replace_does_nothing )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;

		mem->replace(rec, lock_test_record(L"source", L"edited")) ;

		check_only_record(mem, rec, id, "source", "trans") ;
	}
	BOOST_AUTO_TEST_CASE( add_by_id_does_nothing )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;

		mem->add_by_id(id, L"new source", L"new trans") ;
		check_only_record(mem, rec, id, "source", "trans") ;

		mem->add_by_id(id + 100, L"new source", L"new trans") ;
		check_only_record(mem, rec, id, "source", "trans") ;
	}

	// Edit and Add from each view
	BOOST_AUTO_TEST_CASE( edit_match_main ) { check_edit_refused<ViewStateMatchMain>(true, false) ; }
	BOOST_AUTO_TEST_CASE( edit_match_gloss ) { check_edit_refused<ViewStateMatchGloss>(false, false) ; }
	BOOST_AUTO_TEST_CASE( edit_concordance_main ) { check_edit_refused<ViewStateConcordanceMain>(true, false) ; }
	BOOST_AUTO_TEST_CASE( edit_concordance_gloss ) { check_edit_refused<ViewStateConcordanceGloss>(false, false) ; }
	BOOST_AUTO_TEST_CASE( edit_initial_main ) { check_edit_refused<ViewStateInitialMain>(true, false) ; }
	BOOST_AUTO_TEST_CASE( edit_initial_gloss ) { check_edit_refused<ViewStateInitialGloss>(false, false) ; }
	BOOST_AUTO_TEST_CASE( edit_new_main ) { check_edit_refused<ViewStateNewMain>(true, false) ; }
	BOOST_AUTO_TEST_CASE( edit_new_gloss ) { check_edit_refused<ViewStateNewGloss>(false, false) ; }
	BOOST_AUTO_TEST_CASE( edit_review ) { check_edit_refused<ViewStateReview>(true, false) ; }
	BOOST_AUTO_TEST_CASE( add_from_dialog )
	{
		check_edit_refused<ViewStateMatchMain>(true, true) ;
		check_edit_refused<ViewStateMatchGloss>(false, true) ;
		check_edit_refused<ViewStateConcordanceMain>(true, true) ;
		check_edit_refused<ViewStateConcordanceGloss>(false, true) ;
		check_edit_refused<ViewStateInitialMain>(true, true) ;
		check_edit_refused<ViewStateInitialGloss>(false, true) ;
		check_edit_refused<ViewStateNewMain>(true, true) ;
		check_edit_refused<ViewStateNewGloss>(false, true) ;
		check_edit_refused<ViewStateReview>(true, true) ;
	}

	// Delete from each view that can delete
	BOOST_AUTO_TEST_CASE( delete_match_main ) { check_delete_refused<ViewStateMatchMain>(true) ; }
	BOOST_AUTO_TEST_CASE( delete_match_gloss ) { check_delete_refused<ViewStateMatchGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( delete_concordance_main ) { check_delete_refused<ViewStateConcordanceMain>(true) ; }
	BOOST_AUTO_TEST_CASE( delete_concordance_gloss ) { check_delete_refused<ViewStateConcordanceGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( delete_new_main ) { check_delete_refused<ViewStateNewMain>(true) ; }
	BOOST_AUTO_TEST_CASE( delete_new_gloss ) { check_delete_refused<ViewStateNewGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( delete_review ) { check_delete_refused<ViewStateReview>(true) ; }

	// normal use
	BOOST_AUTO_TEST_CASE( unlocked_edit_and_delete_still_work )
	{
		check_unlocked_edit_and_delete<ViewStateMatchMain>(true) ;
		check_unlocked_edit_and_delete<ViewStateMatchGloss>(false) ;
		check_unlocked_edit_and_delete<ViewStateConcordanceMain>(true) ;
		check_unlocked_edit_and_delete<ViewStateConcordanceGloss>(false) ;
		check_unlocked_edit_and_delete<ViewStateNewMain>(true) ;
		check_unlocked_edit_and_delete<ViewStateNewGloss>(false) ;
		check_unlocked_edit_and_delete<ViewStateReview>(true) ;
	}

	// A refused edit must not redraw the window: that would hide the message.
	BOOST_AUTO_TEST_CASE( refused_edit_keeps_display_state )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;
		frame->set_item_under_edit(lock_test_match(mem, rec)) ;
		frame->m_editor->set_memory_id(mem->get_id()) ;
		frame->set_display_state(WindowListener::CONCORDANCE_DISPLAY_STATE) ;

		frame->edit_edit_record(lock_test_record(L"source", L"edited"), WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK_EQUAL((int)WindowListener::CONCORDANCE_DISPLAY_STATE, (int)frame->get_display_state()) ;

		frame->add_edit_record(lock_test_record(L"source", L"edited"), WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK_EQUAL((int)WindowListener::CONCORDANCE_DISPLAY_STATE, (int)frame->get_display_state()) ;

		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(! frame_said(frame, IDS_CORRECTED_TRANS)) ;
		check_only_record(mem, rec, id, "source", "trans") ;
	}

	BOOST_AUTO_TEST_CASE( refused_glossary_edit_keeps_display_state )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		mem->set_is_memory(false) ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;
		frame.set_item_under_edit(lock_test_match(mem, rec)) ;
		frame.m_editor->set_memory_id(mem->get_id()) ;
		frame.set_display_state(WindowListener::CONCORDANCE_DISPLAY_STATE) ;

		frame.edit_edit_record(lock_test_record(L"source", L"edited"), WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK_EQUAL((int)WindowListener::CONCORDANCE_DISPLAY_STATE, (int)frame.get_display_state()) ;
		frame.set_display_state(WindowListener::CONCORDANCE_DISPLAY_STATE) ;

		frame.add_edit_record(lock_test_record(L"source", L"edited"), WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK_EQUAL((int)WindowListener::CONCORDANCE_DISPLAY_STATE, (int)frame.get_display_state()) ;

		const string text(resource_string_a(IDS_GLOSSARY_LOCKED)) ;
		BOOST_CHECK(std::find(frame.m_sensing_variable.begin(), frame.m_sensing_variable.end(), text)
			!= frame.m_sensing_variable.end()) ;
		check_only_record(mem, rec, id, "source", "trans") ;
	}

	// ReflectChanges and ReviewTranslation
	BOOST_AUTO_TEST_CASE( frame_add_by_id )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;
		record_pointer shown = frame->m_review_match->get_record() ;
		const int state = frame->get_display_state() ;

		frame->add_by_id(id, L"new source", L"new trans") ;

		check_only_record(mem, rec, id, "source", "trans") ;
		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(! frame_said(frame, IDS_REFLECTED_TRANS)) ;
		BOOST_CHECK(frame->m_review_match->get_record() == shown) ;
		BOOST_CHECK_EQUAL(state, (int)frame->get_display_state()) ;
	}
	BOOST_AUTO_TEST_CASE( frame_view_by_id_shows_but_does_not_change )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;
		frame->m_review_match->set_memory_id(mem->get_id()) ;

		// same text: only shown
		frame->view_by_id(id, L"source", L"trans") ;
		BOOST_CHECK(frame->m_review_match->get_record() == rec) ;
		BOOST_CHECK(frame_said(frame, IDS_SHOW_TRANS)) ;
		BOOST_CHECK(! frame_said(frame, IDS_MEMORY_LOCKED)) ;

		// new text: shown as it is, and the change is refused
		frame->m_sensing_variable.clear() ;
		frame->view_by_id(id, L"new source", L"new trans") ;
		BOOST_CHECK(frame->m_review_match->get_record() == rec) ;
		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(! frame_said(frame, IDS_SHOW_TRANS)) ;
		check_only_record(mem, rec, id, "source", "trans") ;

		// unknown ID: nothing to show
		frame->m_sensing_variable.clear() ;
		frame->view_by_id(id + 100, L"new source", L"new trans") ;
		BOOST_CHECK(frame->m_review_match->get_record() == rec) ;
		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		check_only_record(mem, rec, id, "source", "trans") ;
	}

	// Correct Translation, in each of its three states
	void check_correct_trans_refused(WindowListener::DISPLAY_STATE state)
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		const size_t refcount = rec->get_refcount() ;
		search_match_ptr match = lock_test_match(mem, rec) ;
		trans_match_container found ;
		found.insert(match) ;
		frame->m_trans_matches.set_matches(found) ;
		frame->m_trans_matches.set_query(L"source") ;
		frame->m_review_match = match ;
		frame->set_new_record(rec) ;
		frame->set_display_state(state) ;
		mem->set_locked_on() ;

		BOOST_CHECK(! frame->correct_trans(L"corrected")) ;

		check_only_record(mem, rec, id, "source", "trans") ;
		BOOST_CHECK_EQUAL(refcount, rec->get_refcount()) ;
		BOOST_CHECK_EQUAL("source", string2string(frame->m_trans_matches.get_query_rich())) ;
		BOOST_CHECK_EQUAL((int)state, (int)frame->get_display_state()) ;
		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(! frame_said(frame, IDS_CORRECTED_TRANS)) ;
	}
	BOOST_AUTO_TEST_CASE( correct_trans_review ) { check_correct_trans_refused(WindowListener::TRANS_REVIEW_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_new ) { check_correct_trans_refused(WindowListener::NEW_RECORD_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_match ) { check_correct_trans_refused(WindowListener::MATCH_DISPLAY_STATE) ; }

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #83: the Search window and the Memory Manager
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestLockedMemoryWindows )

	struct search_fixture
	{
		CSearchWindow window ;
		model_iface_ptr model ;
		memory_pointer mem ;
		record_pointer rec ;
		size_t id ;
		search_match_ptr match ;

		search_fixture() : model(new FelixModelInterfaceFake)
		{
			mem = model->add_memory() ;
			mem->set_location(L"locked") ;
			window.set_mem_controller(model) ;
			rec = add_lock_test_record(mem, L"source", L"trans") ;
			id = rec->get_id() ;
			match = lock_test_match(mem, rec) ;
			window.m_matches.push_back(match) ;
			window.m_paginator.set_num_records(1) ;
			mem->set_locked_on() ;
		}
	} ;

	doc3_wrapper_ptr replace_doc(LPCWSTR from, LPCWSTR to)
	{
		doc3_wrapper_ptr doc = get_fake_search_doc() ;
		doc->get_element_by_id(L"replacefrom")->set_attribute(L"value", from) ;
		doc->get_element_by_id(L"replaceto")->set_attribute(L"value", to) ;
		return doc ;
	}

	wstring results_text(doc3_wrapper_ptr doc)
	{
		return doc->get_element_by_id(L"searchresults")->get_inner_text() ;
	}

	BOOST_AUTO_TEST_CASE( search_replace_one )
	{
		search_fixture fix ;
		BOOST_CHECK(! fix.window.replace_in_memory(fix.match, L"source:source", L"edited")) ;
		check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
	}
	BOOST_AUTO_TEST_CASE( search_replace_one_says_locked )
	{
		search_fixture fix ;
		doc3_wrapper_ptr doc = replace_doc(L"source:source", L"edited") ;
		// Find shows the record; Replace changes the record shown (#111)
		fix.window.handle_replace_find(doc) ;

		fix.window.handle_replace_replace(doc) ;

		check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
		BOOST_CHECK(results_text(doc).find(R2WSTR(IDS_MEMORY_LOCKED)) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( search_replace_all )
	{
		search_fixture fix ;
		doc3_wrapper_ptr doc = replace_doc(L"source:source", L"edited") ;

		fix.window.handle_replace_all(doc, L"{$message}", L"") ;

		check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
		const wstring none = (LPCWSTR)system_message_w(IDS_REPLACE_COMPLETE_MSG, int_arg_w(0)) ;
		BOOST_CHECK(results_text(doc).find(none) != wstring::npos) ;
		BOOST_CHECK(results_text(doc).find(R2WSTR(IDS_MEMORY_LOCKED)) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( search_delete_one_keeps_result )
	{
		search_fixture fix ;
		fix.window.m_current_match = 1 ;

		fix.window.handle_deleterecord(fix.window.get_doc3(), L"/0/deleterecord") ;

		check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
		BOOST_CHECK_EQUAL(1u, fix.window.m_matches.size()) ;
		BOOST_CHECK_EQUAL(1, (int)fix.window.m_current_match) ;
	}
	// Delete Results deletes what it can and keeps the locked results.
	BOOST_AUTO_TEST_CASE( search_delete_results_keeps_locked_results )
	{
		search_fixture fix ;
		memory_pointer open_mem = fix.model->add_memory() ;
		open_mem->set_location(L"open") ;
		record_pointer open_rec = add_lock_test_record(open_mem, L"other", L"record") ;
		fix.window.m_matches.push_back(lock_test_match(open_mem, open_rec)) ;

		fix.window.delete_results(fix.window.m_matches) ;

		check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
		BOOST_CHECK_EQUAL(0u, open_mem->size()) ;
		BOOST_REQUIRE_EQUAL(1u, fix.window.m_matches.size()) ;
		BOOST_CHECK(fix.window.m_matches[0] == fix.match) ;
		BOOST_CHECK(fix.window.m_message.find(R2WSTR(IDS_MEMORY_LOCKED)) != wstring::npos) ;
		BOOST_CHECK(fix.window.m_message.find(L"/start/undo") != wstring::npos) ;

		fix.window.m_undo->undo() ;
		BOOST_CHECK_EQUAL(1u, open_mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE( search_delete_results_all_locked_offers_no_undo )
	{
		search_fixture fix ;

		fix.window.delete_results(fix.window.m_matches) ;

		BOOST_CHECK_EQUAL(1u, fix.window.m_matches.size()) ;
		BOOST_CHECK(fix.window.m_message == R2WSTR(IDS_MEMORY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( search_edit_does_not_open_dialog )
	{
		search_fixture fix ;
		doc3_wrapper_ptr doc = get_fake_search_doc() ;

		fix.window.handle_editrecord(doc, L"/0/editrecord") ;

		BOOST_CHECK(results_text(doc).find(R2WSTR(IDS_MEMORY_LOCKED)) != wstring::npos) ;
	}

	struct manager_fixture
	{
		CManagerWindow window ;
		FrameListenerFake listener ;
		model_iface_ptr mem_model ;
		model_iface_ptr gloss_model ;
		memory_pointer mem ;
		record_pointer rec ;
		size_t id ;

		manager_fixture(bool is_memory) :
			window(app_props::props_ptr(new app_props::properties)),
			mem_model(new FelixModelInterfaceFake),
			gloss_model(new FelixModelInterfaceFake)
		{
			window.m_listener = &listener ;
			window.set_mem_model(mem_model) ;
			window.set_gloss_model(gloss_model) ;
			window.m_current_state = mgrview::mgr_ptr(new mgrview::ManagerViewFake) ;
			mem = (is_memory ? mem_model : gloss_model)->add_memory() ;
			mem->set_is_memory(is_memory) ;
			rec = add_lock_test_record(mem, L"source", L"trans") ;
			id = rec->get_id() ;
		}
		std::vector<string> tokens(string command, string memtype)
		{
			std::vector<string> tokens ;
			tokens.push_back(command) ;
			tokens.push_back("0") ;
			tokens.push_back(memtype) ;
			tokens.push_back("0") ;
			return tokens ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( manager_delete )
	{
		manager_fixture mem_fix(true) ;
		mem_fix.mem->set_locked_on() ;
		mem_fix.window.delete_record(mem_fix.tokens("deleterecord", "mem")) ;
		check_only_record(mem_fix.mem, mem_fix.rec, mem_fix.id, "source", "trans") ;
		BOOST_CHECK(mem_fix.window.m_message == R2WSTR(IDS_MEMORY_LOCKED)) ;

		manager_fixture gloss_fix(false) ;
		gloss_fix.mem->set_locked_on() ;
		gloss_fix.window.delete_record(gloss_fix.tokens("deleterecord", "gloss")) ;
		check_only_record(gloss_fix.mem, gloss_fix.rec, gloss_fix.id, "source", "trans") ;
		BOOST_CHECK(gloss_fix.window.m_message == R2WSTR(IDS_GLOSSARY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( manager_delete_qc )
	{
		manager_fixture fix(true) ;
		fix.window.m_qc_matches.push_back(lock_test_match(fix.mem, fix.rec)) ;
		fix.mem->set_locked_on() ;
		fix.window.delete_record_qc(fix.tokens("qcdeleterecord", "mem")) ;
		check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
		BOOST_CHECK(fix.window.m_message == R2WSTR(IDS_MEMORY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( manager_edit_does_not_open_dialog )
	{
		manager_fixture fix(true) ;
		fix.window.m_qc_matches.push_back(lock_test_match(fix.mem, fix.rec)) ;
		fix.mem->set_locked_on() ;

		fix.window.edit_record(fix.tokens("editrecord", "mem")) ;
		BOOST_CHECK(fix.window.m_message == R2WSTR(IDS_MEMORY_LOCKED)) ;

		fix.window.m_message.clear() ;
		fix.window.edit_record_qc(fix.tokens("qceditrecord", "mem")) ;
		BOOST_CHECK(fix.window.m_message == R2WSTR(IDS_MEMORY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( manager_unlocked_delete_still_works )
	{
		manager_fixture fix(true) ;
		fix.window.delete_record(fix.tokens("deleterecord", "mem")) ;
		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
		BOOST_CHECK(fix.window.m_message.find(L"/browse/undo_delete") != wstring::npos) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #75: an update keeps the record's ID
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestRecordIdsKept )

	BOOST_AUTO_TEST_CASE( add_by_id_twice )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;

		mem->add_by_id(id, L"second source", L"second trans") ;
		check_only_record(mem, rec, id, "second source", "second trans") ;
		mem->add_by_id(id, L"third source", L"third trans") ;
		check_only_record(mem, rec, id, "third source", "third trans") ;
		BOOST_CHECK(! mem->is_saved()) ;
	}
	// otherwise Felix could close without offering to save the update
	BOOST_AUTO_TEST_CASE( update_marks_memory_as_changed )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		mem->set_saved_flag(true) ;

		mem->add_by_id(rec->get_id(), L"new source", L"new trans") ;

		BOOST_CHECK(! mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_id_still_adds )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		add_lock_test_record(mem, L"source", L"trans") ;
		record_pointer added = mem->add_by_id(999, L"new source", L"new trans") ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK_EQUAL(999u, added->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE( deleted_id_is_not_reused )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		add_lock_test_record(mem, L"first", L"trans") ;
		record_pointer newest = add_lock_test_record(mem, L"second", L"trans") ;
		const size_t deleted_id = newest->get_id() ;
		mem->erase(newest) ;
		record_pointer added = add_lock_test_record(mem, L"third", L"trans") ;
		BOOST_CHECK(added->get_id() != deleted_id) ;
	}
	// The updated record replaces the one whose text it now matches.
	BOOST_AUTO_TEST_CASE( update_to_another_records_text )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		record_pointer other = add_lock_test_record(mem, L"other source", L"other trans") ;
		const size_t id = rec->get_id() ;
		const size_t other_id = other->get_id() ;

		BOOST_CHECK(mem->add_by_id(id, L"other source", L"other trans") == rec) ;

		check_only_record(mem, rec, id, "other source", "other trans") ;
		record_pointer added = add_lock_test_record(mem, L"new", L"new") ;
		BOOST_CHECK(added->get_id() != id) ;
		BOOST_CHECK(added->get_id() != other_id) ;
	}
	// Text that can't be stored must not lose the record.
	BOOST_AUTO_TEST_CASE( invalid_update_keeps_record )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;

		BOOST_CHECK_THROW(mem->add_by_id(id, L"new source", L""), except::CException) ;
		check_only_record(mem, rec, id, "source", "trans") ;
		BOOST_CHECK_THROW(mem->add_by_id(id, L"", L"new trans"), except::CException) ;
		check_only_record(mem, rec, id, "source", "trans") ;
	}

	BOOST_AUTO_TEST_CASE( com_reflect_and_review )
	{
		typedef CComObject< CApp2 > app2_obj ;
		app::get_app().clear_memory() ;
		CComPtr< app2_obj > application ;
		app2_obj::CreateInstance( &application ) ;
		BOOST_REQUIRE(application) ;
		record_pointer rec = lock_test_record(L"source", L"trans") ;
		app::get_app().add_record(rec) ;
		memory_pointer mem = app::get_app().get_memory_model()->get_first_memory() ;
		const size_t id = rec->get_id() ;

		application->ReflectChanges((ULONG)id, CComBSTR(L"second source"), CComBSTR(L"second trans")) ;
		check_only_record(mem, rec, id, "second source", "second trans") ;
		application->ReviewTranslation((ULONG)id, CComBSTR(L"third source"), CComBSTR(L"third trans")) ;
		check_only_record(mem, rec, id, "third source", "third trans") ;
		application->ReflectChanges((ULONG)id, CComBSTR(L"fourth source"), CComBSTR(L"fourth trans")) ;
		check_only_record(mem, rec, id, "fourth source", "fourth trans") ;
		app::get_app().clear_memory() ;
	}

	void check_correct_trans_twice(WindowListener::DISPLAY_STATE state)
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		search_match_ptr match = lock_test_match(mem, rec) ;
		trans_match_container found ;
		found.insert(match) ;
		frame->m_trans_matches.set_matches(found) ;
		frame->m_trans_matches.set_query(L"source") ;
		frame->m_review_match = match ;
		frame->set_new_record(rec) ;
		frame->set_display_state(state) ;

		BOOST_CHECK(frame->correct_trans(L"second")) ;
		check_only_record(mem, rec, id, "source", "second") ;
		BOOST_CHECK(frame->correct_trans(L"third")) ;
		check_only_record(mem, rec, id, "source", "third") ;
		BOOST_CHECK(frame_said(frame, IDS_CORRECTED_TRANS)) ;
		if (state == WindowListener::MATCH_DISPLAY_STATE)
		{
			BOOST_CHECK_EQUAL(1u, rec->get_refcount()) ;
		}
	}
	BOOST_AUTO_TEST_CASE( correct_trans_review ) { check_correct_trans_twice(WindowListener::TRANS_REVIEW_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_new ) { check_correct_trans_twice(WindowListener::NEW_RECORD_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_match ) { check_correct_trans_twice(WindowListener::MATCH_DISPLAY_STATE) ; }

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #108: Save and Save As on a locked memory
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestSaveLockedMemory )

	std::string file_text(const CString &path)
	{
		std::ifstream in(static_cast<LPCWSTR>(path), std::ios::binary) ;
		return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) ;
	}

	bool file_has(const CString &path, const std::string &text)
	{
		return file_text(path).find(text) != std::string::npos ;
	}

	// A saved memory that another user created.
	memory_pointer others_memory(const CString &path, bool is_locked)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->get_memory_info()->set_creator(L"other-test-user") ;
		add_lock_test_record(mem, L"source", L"trans") ;
		mem->set_location(path) ;
		if (is_locked)
		{
			mem->set_locked_on() ;
		}
		mem->save_memory() ;
		return mem ;
	}

	BOOST_AUTO_TEST_CASE( save_writes_record_count )
	{
		TestTempDir temp ;
		const CString path = temp.path(_T("locked.ftm")) ;
		memory_pointer mem = others_memory(path, true) ;
		BOOST_CHECK(file_has(path, "<num_records>1</num_records>")) ;
		BOOST_CHECK(file_has(path, "<locked>true</locked>")) ;
		BOOST_CHECK(file_has(path, "<creator>other-test-user</creator>")
			|| file_has(path, "other-test-user")) ;
		BOOST_CHECK(mem->is_locked()) ;
	}

	void check_save_as_new_name(bool is_locked)
	{
		TestTempDir temp ;
		frame_ptr frame = make_frame() ;
		memory_pointer mem = others_memory(temp.path(_T("old.ftm")), is_locked) ;
		const CString path = temp.path(_T("new.ftm")) ;

		BOOST_CHECK(frame->save_memory_as_file(mem, path)) ;

		memory_pointer reloaded = FelixFactory().make_memory() ;
		reloaded->load(path) ;
		BOOST_CHECK_EQUAL(string2string(mem->get_memory_info()->get_current_user()),
			string2string(reloaded->get_memory_info()->get_creator())) ;
		BOOST_CHECK_EQUAL(is_locked, reloaded->is_locked()) ;
		BOOST_CHECK_EQUAL(is_locked, mem->is_locked()) ;
		BOOST_CHECK(file_has(path, "<num_records>1</num_records>")) ;
	}
	BOOST_AUTO_TEST_CASE( save_as_new_name_locked ) { check_save_as_new_name(true) ; }
	BOOST_AUTO_TEST_CASE( save_as_new_name_unlocked ) { check_save_as_new_name(false) ; }

	BOOST_AUTO_TEST_CASE( save_as_same_name_keeps_creator )
	{
		TestTempDir temp ;
		frame_ptr frame = make_frame() ;
		const CString path = temp.path(_T("old.ftm")) ;
		memory_pointer mem = others_memory(path, true) ;

		BOOST_CHECK(frame->save_memory_as_file(mem, path)) ;

		BOOST_CHECK_EQUAL("other-test-user", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK(mem->is_locked()) ;
		BOOST_CHECK(file_has(path, "<num_records>1</num_records>")) ;
	}

	BOOST_AUTO_TEST_CASE( failed_save_as_restores_creator )
	{
		TestTempDir temp ;
		frame_ptr frame = make_frame() ;
		const CString old_path = temp.path(_T("old.ftm")) ;
		memory_pointer mem = others_memory(old_path, true) ;

		// hold the new file open so that it can't be written
		const CString held_path = temp.path(_T("held.ftm")) ;
		HANDLE held = ::CreateFile(held_path, GENERIC_READ | GENERIC_WRITE, 0, NULL,
			CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL) ;
		BOOST_REQUIRE(held != INVALID_HANDLE_VALUE) ;
		const bool saved = frame->save_memory_as_file(mem, held_path) ;
		::CloseHandle(held) ;

		BOOST_CHECK(! saved) ;
		BOOST_CHECK_EQUAL("other-test-user", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK(mem->is_locked()) ;
		BOOST_CHECK(mem->get_location() == old_path) ;
	}

	// Only the save code may change these; other header changes stay blocked.
	BOOST_AUTO_TEST_CASE( other_header_changes_stay_blocked )
	{
		TestTempDir temp ;
		frame_ptr frame = make_frame() ;
		memory_pointer mem = others_memory(temp.path(_T("old.ftm")), true) ;
		BOOST_CHECK(frame->save_memory_as_file(mem, temp.path(_T("new.ftm")))) ;
		MemoryInfo *info = mem->get_memory_info() ;
		const wstring creator = info->get_creator() ;
		const wstring client = info->get_client() ;

		info->set_creator(L"someone-else") ;
		info->set_client(L"someone-else") ;
		info->set_count(50) ;

		BOOST_CHECK(creator == info->get_creator()) ;
		BOOST_CHECK(client == info->get_client()) ;
		BOOST_CHECK(info->get_count() != 50) ;
	}

	// Files that earlier versions saved with the wrong count still open.
	BOOST_AUTO_TEST_CASE( wrong_count_still_loads )
	{
		TestTempDir temp ;
		const CString path = temp.path(_T("good.ftm")) ;
		others_memory(path, false) ;
		std::string text = file_text(path) ;
		const std::string good = "<num_records>1</num_records>" ;
		const size_t pos = text.find(good) ;
		BOOST_REQUIRE(pos != std::string::npos) ;
		text.replace(pos, good.size(), "<num_records>4294967295</num_records>") ;
		const CString bad_path = temp.write_file(_T("bad.ftm"), text.c_str(), text.size()) ;

		memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK(mem->load(bad_path)) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// Problems found when the first fix was reviewed
//////////////////////////////////////////////////////////////////////////
namespace
{
	bool has_call(const std::vector<string> &calls, const string &prefix)
	{
		for (size_t i = 0 ; i < calls.size() ; ++i)
		{
			if (boost::starts_with(calls[i], prefix))
			{
				return true ;
			}
		}
		return false ;
	}

	bool frame_said(GlossaryWindowFrame &frame, UINT id)
	{
		const string text(resource_string_a(id)) ;
		return std::find(frame.m_sensing_variable.begin(), frame.m_sensing_variable.end(), text)
			!= frame.m_sensing_variable.end() ;
	}

	// The glossary views need their settings to show anything.
	template<class STATE> void give_settings(STATE &, app_props::properties_glossary *) {}
	void give_settings(ViewStateMatchGloss &state, app_props::properties_glossary *props) { state.set_app_props(props) ; }
	void give_settings(ViewStateConcordanceGloss &state, app_props::properties_glossary *props) { state.set_app_props(props) ; }

	// The stored record with this ID, or NULL.
	record_pointer stored_with_id(memory_pointer mem, size_t id)
	{
		for (size_t i = 0 ; i < mem->size() ; ++i)
		{
			if (mem->get_record_at(i)->get_id() == id)
			{
				return mem->get_record_at(i) ;
			}
		}
		return record_pointer() ;
	}

	void check_text(record_pointer rec, const string &source, const string &trans)
	{
		BOOST_REQUIRE(rec) ;
		BOOST_CHECK_EQUAL(source, string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL(trans, string2string(rec->get_trans_rich())) ;
	}
}

// Trim Spaces and Strip Tags emptied a locked memory, and Undo couldn't restore it.
BOOST_AUTO_TEST_SUITE( TestLockedBulkActions )

	template<class ACTION>
	void check_refused_when_locked()
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L" <b>source</b> ", L" <i>trans</i> ") ;
		const size_t id = rec->get_id() ;
		mem->set_saved_flag(true) ;
		mem->set_locked_on() ;

		ACTION action(mem) ;
		action.redo() ;
		check_only_record(mem, rec, id, " <b>source</b> ", " <i>trans</i> ") ;
		action.undo() ;
		check_only_record(mem, rec, id, " <b>source</b> ", " <i>trans</i> ") ;
		BOOST_CHECK(mem->is_saved()) ;
		BOOST_CHECK(mem->is_locked()) ;
	}
	BOOST_AUTO_TEST_CASE( trim_spaces ) { check_refused_when_locked<action::ActionTrimSpaces>() ; }
	BOOST_AUTO_TEST_CASE( strip_tags ) { check_refused_when_locked<action::ActionStripTags>() ; }

	template<class ACTION>
	void check_undo_refused_when_locked()
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		add_lock_test_record(mem, L" <b>source</b> ", L" <i>trans</i> ") ;
		ACTION action(mem) ;
		action.redo() ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		record_pointer changed = mem->get_record_at(0) ;
		const wstring source = changed->get_source_rich() ;
		BOOST_CHECK(source != L" <b>source</b> ") ;

		mem->set_locked_on() ;
		action.undo() ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(mem->get_record_at(0) == changed) ;
		BOOST_CHECK(changed->get_source_rich() == source) ;

		// it can still be undone once the memory is unlocked
		mem->set_locked_off() ;
		action.undo() ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		check_text(mem->get_record_at(0), " <b>source</b> ", " <i>trans</i> ") ;
	}
	BOOST_AUTO_TEST_CASE( undo_trim_spaces ) { check_undo_refused_when_locked<action::ActionTrimSpaces>() ; }
	BOOST_AUTO_TEST_CASE( undo_strip_tags ) { check_undo_refused_when_locked<action::ActionStripTags>() ; }

	struct bulk_fixture
	{
		CManagerWindow window ;
		FrameListenerFake listener ;
		model_iface_ptr mem_model ;
		model_iface_ptr gloss_model ;
		memory_pointer mem ;

		bulk_fixture() :
			window(app_props::props_ptr(new app_props::properties)),
			mem_model(new FelixModelInterfaceFake),
			gloss_model(new FelixModelInterfaceFake)
		{
			window.m_listener = &listener ;
			window.set_mem_model(mem_model) ;
			window.set_gloss_model(gloss_model) ;
			window.m_current_state = mgrview::mgr_ptr(new mgrview::ManagerViewFake) ;
			mem = mem_model->add_memory() ;
		}
		std::vector<string> tokens(string command)
		{
			std::vector<string> tokens ;
			tokens.push_back(command) ;
			tokens.push_back("mem") ;
			tokens.push_back("0") ;
			return tokens ;
		}
		bool says(const wstring &text) { return window.m_message.find(text) != wstring::npos ; }
		// A successful action shows a real page, which uses up the next message.
		void use_fake_page() { window.m_current_state = mgrview::mgr_ptr(new mgrview::ManagerViewFake) ; }
	} ;

	BOOST_AUTO_TEST_CASE( manager_refuses_action )
	{
		bulk_fixture fix ;
		action::FakeUndoableAction *fake = new action::FakeUndoableAction ;
		fix.window.m_undo = action::undo_action_ptr(fake) ;
		fix.mem->set_locked_on() ;

		std::vector<string> tokens = fix.tokens("perform_action") ;
		tokens.insert(tokens.begin() + 1, "trim") ;
		fix.window.perform_action(tokens) ;

		BOOST_CHECK(fake->m_sensing_variable.empty()) ;
		BOOST_CHECK(fix.window.m_message == R2WSTR(IDS_MEMORY_LOCKED)) ;
	}
	// A refused Undo or Redo keeps its link, so it can be tried again.
	BOOST_AUTO_TEST_CASE( manager_refuses_undo_and_redo )
	{
		bulk_fixture fix ;
		add_lock_test_record(fix.mem, L" source ", L"trans") ;
		fix.window.m_undo = action::undo_action_ptr(new action::ActionTrimSpaces(fix.mem)) ;
		fix.window.redo(fix.tokens("redo")) ;
		check_text(fix.mem->get_record_at(0), "source", "trans") ;

		fix.mem->set_locked_on() ;
		fix.use_fake_page() ;
		fix.window.m_message.clear() ;
		fix.window.undo(fix.tokens("undo")) ;
		BOOST_REQUIRE_EQUAL(1u, fix.mem->size()) ;
		check_text(fix.mem->get_record_at(0), "source", "trans") ;
		BOOST_CHECK(fix.says(R2WSTR(IDS_MEMORY_LOCKED))) ;
		BOOST_CHECK(fix.says(L"/0/mem/undo")) ;
		BOOST_CHECK(! fix.says(L"/0/mem/redo")) ;

		fix.mem->set_locked_off() ;
		fix.window.undo(fix.tokens("undo")) ;
		check_text(fix.mem->get_record_at(0), " source ", "trans") ;

		fix.mem->set_locked_on() ;
		fix.use_fake_page() ;
		fix.window.m_message.clear() ;
		fix.window.redo(fix.tokens("redo")) ;
		check_text(fix.mem->get_record_at(0), " source ", "trans") ;
		BOOST_CHECK(fix.says(R2WSTR(IDS_MEMORY_LOCKED))) ;
		BOOST_CHECK(fix.says(L"/0/mem/redo")) ;
		BOOST_CHECK(! fix.says(L"/0/mem/undo")) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Undo and Redo of a delete said they had worked, even if the memory was now locked.
BOOST_AUTO_TEST_SUITE( TestLockedUndoDelete )

	struct undo_fixture
	{
		CSearchWindow window ;
		model_iface_ptr model ;
		memory_pointer mem ;
		record_pointer rec ;

		undo_fixture() : model(new FelixModelInterfaceFake)
		{
			mem = model->add_memory() ;
			mem->set_location(L"mem") ;
			window.set_mem_controller(model) ;
			rec = add_lock_test_record(mem, L"source", L"trans") ;
			window.m_undo = action::undo_action_ptr(new action::ActionDeleteEntry(mem, rec)) ;
		}
		bool says(const wstring &text) { return window.m_message.find(text) != wstring::npos ; }
	} ;

	BOOST_AUTO_TEST_CASE( search_undo )
	{
		undo_fixture fix ;
		fix.window.m_undo->redo() ;
		fix.mem->set_locked_on() ;

		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;

		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
		BOOST_CHECK(fix.says(R2WSTR(IDS_MEMORY_LOCKED))) ;
		BOOST_CHECK(fix.says(L"/start/undo")) ;
		BOOST_CHECK(! fix.says(L"/start/redo")) ;

		fix.mem->set_locked_off() ;
		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;
		BOOST_CHECK_EQUAL(1u, fix.mem->size()) ;
		BOOST_CHECK(fix.says(L"/start/redo")) ;
	}
	BOOST_AUTO_TEST_CASE( search_redo )
	{
		undo_fixture fix ;
		fix.mem->set_locked_on() ;

		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/redo")) ;

		BOOST_CHECK_EQUAL(1u, fix.mem->size()) ;
		BOOST_CHECK(fix.says(R2WSTR(IDS_MEMORY_LOCKED))) ;
		BOOST_CHECK(fix.says(L"/start/redo")) ;
		BOOST_CHECK(! fix.says(L"/start/undo")) ;
	}
	BOOST_AUTO_TEST_CASE( search_undelete )
	{
		undo_fixture fix ;
		fix.window.m_undo->redo() ;
		fix.mem->set_locked_on() ;
		doc3_wrapper_ptr doc = get_fake_search_doc() ;

		fix.window.handle_undodelete(doc) ;

		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
		const wstring text = doc->get_element_by_id(L"searchresults")->get_inner_text() ;
		BOOST_CHECK(text.find(R2WSTR(IDS_MEMORY_LOCKED)) != wstring::npos) ;
		BOOST_CHECK(text.find(L"/undodelete") != wstring::npos) ;
	}
	// All or nothing: one locked memory stops the whole undo.
	BOOST_AUTO_TEST_CASE( search_undo_of_several_memories )
	{
		undo_fixture fix ;
		memory_pointer other = fix.model->add_memory() ;
		other->set_location(L"other") ;
		record_pointer other_rec = add_lock_test_record(other, L"other", L"record") ;
		std::vector<search_match_ptr> matches ;
		matches.push_back(lock_test_match(fix.mem, fix.rec)) ;
		matches.push_back(lock_test_match(other, other_rec)) ;
		fix.window.m_undo = action::undo_action_ptr(new action::ActionDeleteMatches(fix.model, matches)) ;
		fix.window.m_undo->redo() ;
		other->set_locked_on() ;

		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;

		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(0u, other->size()) ;
		BOOST_CHECK(fix.says(R2WSTR(IDS_MEMORY_LOCKED))) ;
	}
	BOOST_AUTO_TEST_CASE( manager_undo_and_redo )
	{
		CManagerWindow window(app_props::props_ptr(new app_props::properties)) ;
		window.m_current_state = mgrview::mgr_ptr(new mgrview::ManagerViewFake) ;
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_is_memory(false) ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		window.m_undo = action::undo_action_ptr(new action::ActionDeleteEntry(mem, rec)) ;

		mem->set_locked_on() ;
		window.redo_delete_record() ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(window.m_message.find(R2WSTR(IDS_GLOSSARY_LOCKED)) != wstring::npos) ;
		BOOST_CHECK(window.m_message.find(L"/browse/redo_delete") != wstring::npos) ;

		mem->set_locked_off() ;
		window.redo_delete_record() ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;

		mem->set_locked_on() ;
		window.undo_delete_record() ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
		BOOST_CHECK(window.m_message.find(R2WSTR(IDS_GLOSSARY_LOCKED)) != wstring::npos) ;
		BOOST_CHECK(window.m_message.find(L"/browse/undo_delete") != wstring::npos) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Edit Mode changed locked records.
BOOST_AUTO_TEST_SUITE( TestLockedEditMode )

	template<class STATE>
	void check_enter_refused(bool is_memory)
	{
		app_props::properties_glossary props ;
		state_fixture<STATE> fix(is_memory) ;
		give_settings(fix.state, &props) ;
		fix.vso.mem->set_locked_on() ;

		fix.state.handle_toggle_edit_mode() ;

		fix.check_refused(is_memory ? IDS_MEMORY_LOCKED : IDS_GLOSSARY_LOCKED) ;
		BOOST_CHECK(! has_call(fix.vso.view.m_sensing_variable, "handle_enter_edit_mode")) ;
	}

	// Locked while the user was editing: the edits are dropped.
	template<class STATE>
	void check_leave_drops_edits(bool is_memory)
	{
		app_props::properties_glossary props ;
		state_fixture<STATE> fix(is_memory) ;
		give_settings(fix.state, &props) ;
		fix.vso.view.m_is_edit_mode = true ;
		fix.vso.mem->set_locked_on() ;

		fix.state.handle_toggle_edit_mode() ;

		const std::vector<int> &said = fix.vso.listener.m_feedback_int ;
		BOOST_CHECK(! has_call(fix.vso.view.m_sensing_variable, "handle_leave_edit_mode")) ;
		BOOST_CHECK(! fix.vso.view.m_is_edit_mode) ;
		BOOST_CHECK(! fix.vso.view.m_text.empty()) ;
		BOOST_REQUIRE(! said.empty()) ;
		BOOST_CHECK_EQUAL(is_memory ? IDS_MEMORY_LOCKED : IDS_GLOSSARY_LOCKED, said.back()) ;
		BOOST_CHECK(std::find(said.begin(), said.end(), (int)IDS_LEFT_EDIT_MODE) == said.end()) ;
		BOOST_CHECK(std::find(said.begin(), said.end(), (int)IDS_DELETED_ENTRY) == said.end()) ;
		BOOST_CHECK_EQUAL(1u, fix.matches.size()) ;
		check_only_record(fix.vso.mem, fix.rec, fix.id, "source", "trans") ;
	}

	template<class STATE>
	void check_unlocked(bool is_memory)
	{
		app_props::properties_glossary props ;
		state_fixture<STATE> fix(is_memory) ;
		give_settings(fix.state, &props) ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(has_call(fix.vso.view.m_sensing_variable, "handle_enter_edit_mode")) ;
		fix.vso.view.m_is_edit_mode = true ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(has_call(fix.vso.view.m_sensing_variable, "handle_leave_edit_mode")) ;
	}

	BOOST_AUTO_TEST_CASE( enter_match_main ) { check_enter_refused<ViewStateMatchMain>(true) ; }
	BOOST_AUTO_TEST_CASE( enter_match_gloss ) { check_enter_refused<ViewStateMatchGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( enter_concordance_main ) { check_enter_refused<ViewStateConcordanceMain>(true) ; }
	BOOST_AUTO_TEST_CASE( enter_concordance_gloss ) { check_enter_refused<ViewStateConcordanceGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( enter_new_main ) { check_enter_refused<ViewStateNewMain>(true) ; }
	BOOST_AUTO_TEST_CASE( enter_new_gloss ) { check_enter_refused<ViewStateNewGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( enter_review ) { check_enter_refused<ViewStateReview>(true) ; }

	BOOST_AUTO_TEST_CASE( leave_match_main ) { check_leave_drops_edits<ViewStateMatchMain>(true) ; }
	BOOST_AUTO_TEST_CASE( leave_match_gloss ) { check_leave_drops_edits<ViewStateMatchGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( leave_concordance_main ) { check_leave_drops_edits<ViewStateConcordanceMain>(true) ; }
	BOOST_AUTO_TEST_CASE( leave_concordance_gloss ) { check_leave_drops_edits<ViewStateConcordanceGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( leave_new_main ) { check_leave_drops_edits<ViewStateNewMain>(true) ; }
	BOOST_AUTO_TEST_CASE( leave_new_gloss ) { check_leave_drops_edits<ViewStateNewGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( leave_review ) { check_leave_drops_edits<ViewStateReview>(true) ; }

	BOOST_AUTO_TEST_CASE( unlocked_edit_mode_still_works )
	{
		check_unlocked<ViewStateMatchMain>(true) ;
		check_unlocked<ViewStateMatchGloss>(false) ;
		check_unlocked<ViewStateConcordanceMain>(true) ;
		check_unlocked<ViewStateConcordanceGloss>(false) ;
		check_unlocked<ViewStateNewMain>(true) ;
		check_unlocked<ViewStateNewGloss>(false) ;
		check_unlocked<ViewStateReview>(true) ;
	}

	// Two matches: the first (current) is in an unlocked memory, the second in a locked one.
	template<class STATE>
	bool can_enter_with_second_match_locked(bool is_memory, bool is_single_page)
	{
		app_props::properties_glossary props ;
		state_fixture<STATE> fix(is_memory) ;
		give_settings(fix.state, &props) ;
		fix.vso.listener.m_is_single_page = is_single_page ;
		memory_pointer locked = fix.vso.model->add_memory() ;
		locked->set_is_memory(is_memory) ;
		search_match_ptr first = lock_test_match(fix.vso.mem, fix.rec) ;
		first->set_base_score(1.0) ;
		search_match_ptr second = lock_test_match(locked, add_lock_test_record(locked, L"second", L"trans")) ;
		second->set_base_score(0.5) ;
		locked->set_locked_on() ;
		trans_match_container found ;
		found.insert(first) ;
		found.insert(second) ;
		fix.matches.set_matches(found) ;
		BOOST_REQUIRE_EQUAL(2u, fix.matches.size()) ;
		BOOST_REQUIRE(fix.matches.current() == first) ;

		fix.state.handle_toggle_edit_mode() ;

		return has_call(fix.vso.view.m_sensing_variable, "handle_enter_edit_mode") ;
	}
	BOOST_AUTO_TEST_CASE( any_locked_record_shown_is_enough )
	{
		BOOST_CHECK(! can_enter_with_second_match_locked<ViewStateMatchMain>(true, true)) ;
		BOOST_CHECK(! can_enter_with_second_match_locked<ViewStateMatchGloss>(false, false)) ;
		BOOST_CHECK(! can_enter_with_second_match_locked<ViewStateConcordanceMain>(true, false)) ;
		BOOST_CHECK(! can_enter_with_second_match_locked<ViewStateConcordanceGloss>(false, false)) ;
	}
	// This view shows only the current match, so the others don't matter.
	BOOST_AUTO_TEST_CASE( hidden_locked_match_does_not_matter )
	{
		BOOST_CHECK(can_enter_with_second_match_locked<ViewStateMatchMain>(true, false)) ;
	}
	// Review's Edit Mode used to write to the matches. Now it changes only the record in review.
	BOOST_AUTO_TEST_CASE( review_ignores_locked_current_match )
	{
		state_fixture<ViewStateReview> fix(true) ;
		memory_pointer open_mem = fix.vso.model->add_memory() ;
		fix.vso.listener.review_match =
			lock_test_match(open_mem, add_lock_test_record(open_mem, L"review", L"trans")) ;
		fix.vso.mem->set_locked_on() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(has_call(fix.vso.view.m_sensing_variable, "handle_enter_edit_mode")) ;
	}

	BOOST_AUTO_TEST_CASE( review_checks_review_record )
	{
		state_fixture<ViewStateReview> fix(true) ;
		memory_pointer locked = fix.vso.model->add_memory() ;
		fix.vso.listener.review_match =
			lock_test_match(locked, add_lock_test_record(locked, L"review", L"trans")) ;
		locked->set_locked_on() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(! has_call(fix.vso.view.m_sensing_variable, "handle_enter_edit_mode")) ;
	}
	BOOST_AUTO_TEST_CASE( review_ignores_locked_matches_on_one_page )
	{
		BOOST_CHECK(can_enter_with_second_match_locked<ViewStateReview>(true, true)) ;
		BOOST_CHECK(can_enter_with_second_match_locked<ViewStateReview>(true, false)) ;
	}

	// The windows must check before they change the menu and the Find dialogs.
	BOOST_AUTO_TEST_CASE( memory_window_checks_first )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		frame->add_record(lock_test_record(L"source", L"trans")) ;
		mem->set_locked_on() ;
		frame->m_sensing_variable.clear() ;
		WindowsMessage message ;
		frame->on_view_edit_mode(message) ;
		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_window_checks_first )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		mem->set_is_memory(false) ;
		frame.add_record(mem, lock_test_record(L"source", L"trans")) ;
		mem->set_locked_on() ;
		frame.m_sensing_variable.clear() ;
		WindowsMessage message ;
		frame.on_view_edit_mode(message) ;
		BOOST_CHECK(frame_said(frame, IDS_GLOSSARY_LOCKED)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Some edits change a stored record directly, so its key no longer matches its text.
BOOST_AUTO_TEST_SUITE( TestDirectlyEditedRecords )

	BOOST_AUTO_TEST_CASE( add_by_id_twice )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		rec->set_trans(L"edited") ;

		mem->add_by_id(id, L"second source", L"second trans") ;
		check_only_record(mem, rec, id, "second source", "second trans") ;
		mem->add_by_id(id, L"third source", L"third trans") ;
		check_only_record(mem, rec, id, "third source", "third trans") ;
	}

	// The record was edited to have the same text as another one.
	struct same_text_fixture
	{
		memory_pointer mem ;
		record_pointer rec ;
		record_pointer other ;
		size_t id ;
		size_t other_id ;

		same_text_fixture() : mem(FelixFactory().make_memory())
		{
			rec = add_lock_test_record(mem, L"source", L"trans") ;
			other = add_lock_test_record(mem, L"other", L"record") ;
			id = rec->get_id() ;
			other_id = other->get_id() ;
			rec->set_source(L"other") ;
			rec->set_trans(L"record") ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( update_keeps_other_record )
	{
		same_text_fixture fix ;
		fix.mem->add_by_id(fix.id, L"new source", L"new trans") ;
		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK(stored_with_id(fix.mem, fix.id) == fix.rec) ;
		check_text(fix.rec, "new source", "new trans") ;
		BOOST_CHECK(stored_with_id(fix.mem, fix.other_id) == fix.other) ;
		check_text(fix.other, "other", "record") ;
	}
	BOOST_AUTO_TEST_CASE( replace_keeps_other_record )
	{
		same_text_fixture fix ;
		record_pointer edited = lock_test_record(L"new source", L"new trans") ;
		edited->set_id(fix.id) ;
		BOOST_CHECK(fix.mem->replace(fix.rec, edited)) ;
		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK(stored_with_id(fix.mem, fix.id) == edited) ;
		BOOST_CHECK(stored_with_id(fix.mem, fix.other_id) == fix.other) ;
	}
	BOOST_AUTO_TEST_CASE( erase_keeps_other_record )
	{
		same_text_fixture fix ;
		BOOST_CHECK(fix.mem->erase(fix.rec)) ;
		check_only_record(fix.mem, fix.other, fix.other_id, "other", "record") ;
	}
	BOOST_AUTO_TEST_CASE( erase )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		rec->set_trans(L"edited") ;
		BOOST_CHECK(mem->erase(rec)) ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE( replace )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		rec->set_trans(L"edited") ;
		record_pointer edited = lock_test_record(L"source", L"edited again") ;
		edited->set_id(id) ;
		mem->replace(rec, edited) ;
		check_only_record(mem, edited, id, "source", "edited again") ;
	}
	// A copy with the same text can still be used to delete a record.
	BOOST_AUTO_TEST_CASE( erase_by_text_still_works )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		add_lock_test_record(mem, L"source", L"trans") ;
		BOOST_CHECK(mem->erase(lock_test_record(L"source", L"trans"))) ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
	}

	void check_one_trans_changed(BOOL before, BOOL after)
	{
		app_props::props_ptr props(new app_props::properties) ;
		props->m_mem_props.m_data.m_one_trans_per_source = before ;
		memory_pointer mem(new memory_local(props)) ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		props->m_mem_props.m_data.m_one_trans_per_source = after ;

		mem->add_by_id(id, L"source", L"second") ;
		check_only_record(mem, rec, id, "source", "second") ;
		mem->add_by_id(id, L"source", L"third") ;
		check_only_record(mem, rec, id, "source", "third") ;
	}
	BOOST_AUTO_TEST_CASE( one_trans_per_source_turned_on ) { check_one_trans_changed(FALSE, TRUE) ; }
	BOOST_AUTO_TEST_CASE( one_trans_per_source_turned_off ) { check_one_trans_changed(TRUE, FALSE) ; }

	// An old pointer to a record whose text has since changed: its ID isn't enough to
	// say it's the same record, so the stored record is kept.
	BOOST_AUTO_TEST_CASE( update_through_old_pointer )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer old_rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = old_rec->get_id() ;
		record_pointer edited = lock_test_record(L"source", L"edited") ;
		edited->set_id(id) ;
		mem->replace(old_rec, edited) ;

		mem->update_record(old_rec, L"source", L"corrected") ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK(stored_with_id(mem, id) == edited) ;
		check_text(edited, "source", "edited") ;
		check_text(old_rec, "source", "corrected") ;
		BOOST_CHECK(old_rec->get_id() != id) ;
	}
	// An unstored record with the same current text, but another ID, is the same entry
	// to the user: it's updated, and keeps the stored ID.
	BOOST_AUTO_TEST_CASE( update_of_unstored_record_with_same_text )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		const size_t id = add_lock_test_record(mem, L"source", L"trans")->get_id() ;
		record_pointer other = add_lock_test_record(mem, L"other", L"record") ;
		record_pointer unstored = lock_test_record(L"source", L"trans") ;
		unstored->set_id(id + 100) ;

		mem->update_record(unstored, L"new source", L"new trans") ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK(stored_with_id(mem, id) == unstored) ;
		check_text(unstored, "new source", "new trans") ;
		BOOST_CHECK(stored_with_id(mem, other->get_id()) == other) ;
	}
	// With one translation per source, records with the same source are the same entry,
	// even if their translations are different.
	BOOST_AUTO_TEST_CASE( update_of_unstored_record_with_one_trans_per_source )
	{
		app_props::props_ptr props(new app_props::properties) ;
		props->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		memory_pointer mem(new memory_local(props)) ;
		const size_t id = add_lock_test_record(mem, L"source", L"stored")->get_id() ;
		record_pointer other = add_lock_test_record(mem, L"other", L"record") ;
		record_pointer unstored = lock_test_record(L"source", L"shown") ;
		unstored->set_id(id + 100) ;

		mem->update_record(unstored, L"source", L"corrected") ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK(stored_with_id(mem, id) == unstored) ;
		check_text(unstored, "source", "corrected") ;
		BOOST_CHECK(stored_with_id(mem, other->get_id()) == other) ;
	}
	// A record with no ID, such as one that Set found was already there, is known only by its text.
	BOOST_AUTO_TEST_CASE( update_of_record_without_id )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		const size_t id = add_lock_test_record(mem, L"source", L"trans")->get_id() ;
		record_pointer same = lock_test_record(L"source", L"trans") ;

		mem->update_record(same, L"source", L"corrected") ;

		check_only_record(mem, same, id, "source", "corrected") ;
	}

	void check_correct_trans(WindowListener::DISPLAY_STATE state)
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		search_match_ptr match = lock_test_match(mem, rec) ;
		trans_match_container found ;
		found.insert(match) ;
		frame->m_trans_matches.set_matches(found) ;
		frame->m_trans_matches.set_query(L"source") ;
		frame->m_review_match = match ;
		frame->set_new_record(rec) ;
		frame->set_display_state(state) ;
		rec->set_trans(L"edited") ;

		BOOST_CHECK(frame->correct_trans(L"second")) ;
		check_only_record(mem, rec, id, "source", "second") ;
		rec->set_trans(L"edited again") ;
		BOOST_CHECK(frame->correct_trans(L"third")) ;
		check_only_record(mem, rec, id, "source", "third") ;
	}
	BOOST_AUTO_TEST_CASE( correct_trans_review ) { check_correct_trans(WindowListener::TRANS_REVIEW_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_new ) { check_correct_trans(WindowListener::NEW_RECORD_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_match ) { check_correct_trans(WindowListener::MATCH_DISPLAY_STATE) ; }

BOOST_AUTO_TEST_SUITE_END()

// Review and new-record views used the first memory, not the record's own.
BOOST_AUTO_TEST_SUITE( TestRecordsOwnMemory )

	// A record shown in the memory window. Another memory was opened afterwards,
	// so that one is now first.
	struct own_memory_fixture
	{
		frame_ptr frame ;
		memory_pointer mem ;
		memory_pointer newer ;
		record_pointer rec ;
		size_t id ;

		own_memory_fixture(bool is_review) : frame(make_frame())
		{
			mem = frame->get_model()->add_memory() ;
			rec = lock_test_record(L"source", L"trans") ;
			frame->add_record(rec) ;
			id = rec->get_id() ;
			if (is_review)
			{
				frame->add_by_id(id, L"source", L"trans") ;
			}
			newer = frame->get_model()->add_memory() ;
			BOOST_REQUIRE(frame->get_model()->get_first_memory() == newer) ;
			frame->m_sensing_variable.clear() ;
		}
		void edit(const wstring &trans)
		{
			search_match_ptr match = frame->get_current_match() ;
			frame->set_item_under_edit(match) ;
			frame->m_editor->set_memory_id(match->get_memory_id()) ;
			record_pointer edited = lock_test_record(L"source", trans) ;
			edited->set_id(id) ;
			frame->edit_edit_record(edited, frame->get_display_state()) ;
		}
	} ;

	void check_delete(bool is_review)
	{
		{
			own_memory_fixture fix(is_review) ;
			fix.mem->set_locked_on() ;
			fix.frame->on_user_delete(0) ;
			check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
			BOOST_CHECK(frame_said(fix.frame, IDS_MEMORY_LOCKED)) ;
			BOOST_CHECK(! frame_said(fix.frame, IDS_DELETED_ENTRY)) ;
		}
		{
			own_memory_fixture fix(is_review) ;
			fix.newer->set_locked_on() ;
			fix.frame->on_user_delete(0) ;
			BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
			BOOST_CHECK(frame_said(fix.frame, IDS_DELETED_ENTRY)) ;
		}
	}
	BOOST_AUTO_TEST_CASE( delete_review ) { check_delete(true) ; }
	BOOST_AUTO_TEST_CASE( delete_new ) { check_delete(false) ; }

	void check_edit(bool is_review)
	{
		{
			own_memory_fixture fix(is_review) ;
			fix.mem->set_locked_on() ;
			fix.edit(L"edited") ;
			check_only_record(fix.mem, fix.rec, fix.id, "source", "trans") ;
			BOOST_CHECK_EQUAL(0u, fix.newer->size()) ;
			BOOST_CHECK(frame_said(fix.frame, IDS_MEMORY_LOCKED)) ;
		}
		{
			own_memory_fixture fix(is_review) ;
			fix.newer->set_locked_on() ;
			fix.edit(L"edited") ;
			BOOST_CHECK_EQUAL(0u, fix.newer->size()) ;
			BOOST_REQUIRE_EQUAL(1u, fix.mem->size()) ;
			BOOST_CHECK_EQUAL(fix.id, fix.mem->get_record_at(0)->get_id()) ;
			check_text(fix.mem->get_record_at(0), "source", "edited") ;
			// and it can be edited again
			fix.edit(L"edited again") ;
			BOOST_REQUIRE_EQUAL(1u, fix.mem->size()) ;
			check_text(fix.mem->get_record_at(0), "source", "edited again") ;
		}
	}
	BOOST_AUTO_TEST_CASE( edit_review ) { check_edit(true) ; }
	BOOST_AUTO_TEST_CASE( edit_new ) { check_edit(false) ; }

	BOOST_AUTO_TEST_CASE( correct_new )
	{
		own_memory_fixture fix(false) ;
		fix.frame->m_trans_matches.set_query(L"source") ;
		BOOST_CHECK(fix.frame->correct_trans(L"corrected")) ;
		check_only_record(fix.mem, fix.rec, fix.id, "source", "corrected") ;
		BOOST_CHECK_EQUAL(0u, fix.newer->size()) ;

		fix.mem->set_locked_on() ;
		BOOST_CHECK(! fix.frame->correct_trans(L"refused")) ;
		check_only_record(fix.mem, fix.rec, fix.id, "source", "corrected") ;
		BOOST_CHECK_EQUAL(0u, fix.newer->size()) ;
	}

	// If the record's memory was closed, no other memory may be changed instead.
	void check_closed(bool is_review, bool is_edit)
	{
		own_memory_fixture fix(is_review) ;
		record_pointer same_text = add_lock_test_record(fix.newer, L"source", L"trans") ;
		const size_t same_id = same_text->get_id() ;
		search_match_ptr match = fix.frame->get_current_match() ;
		match->set_memory_id(fix.mem->get_id()) ;
		fix.frame->set_item_under_edit(match) ;
		fix.frame->m_editor->set_memory_id(fix.mem->get_id()) ;
		fix.frame->get_model()->remove_memory_by_id(fix.mem->get_id()) ;

		if (is_edit)
		{
			fix.frame->edit_edit_record(lock_test_record(L"source", L"edited"), fix.frame->get_display_state()) ;
		}
		else
		{
			fix.frame->on_user_delete(0) ;
		}

		check_only_record(fix.newer, same_text, same_id, "source", "trans") ;
		BOOST_CHECK(! frame_said(fix.frame, IDS_DELETED_ENTRY)) ;
		BOOST_CHECK(! frame_said(fix.frame, IDS_CORRECTED_TRANS)) ;
	}
	BOOST_AUTO_TEST_CASE( closed_delete_review ) { check_closed(true, false) ; }
	BOOST_AUTO_TEST_CASE( closed_delete_new ) { check_closed(false, false) ; }
	BOOST_AUTO_TEST_CASE( closed_edit_review ) { check_closed(true, true) ; }
	BOOST_AUTO_TEST_CASE( closed_edit_new ) { check_closed(false, true) ; }

	BOOST_AUTO_TEST_CASE( glossary_delete_new )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		mem->set_is_memory(false) ;
		record_pointer rec = lock_test_record(L"source", L"trans") ;
		frame.add_record(mem, rec) ;
		const size_t id = rec->get_id() ;
		frame.get_model()->add_memory() ;
		mem->set_locked_on() ;

		frame.on_user_delete(0) ;
		check_only_record(mem, rec, id, "source", "trans") ;
		BOOST_CHECK(frame_said(frame, IDS_GLOSSARY_LOCKED)) ;
		BOOST_CHECK(! frame_said(frame, IDS_DELETED_ENTRY)) ;

		mem->set_locked_off() ;
		frame.on_user_delete(0) ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
	}

	BOOST_AUTO_TEST_CASE( glossary_edit_new )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		frame.add_record(mem, lock_test_record(L"source", L"trans")) ;
		memory_pointer newer = frame.get_model()->add_memory() ;
		BOOST_REQUIRE(frame.get_model()->get_first_memory() == newer) ;
		BOOST_CHECK_EQUAL((int)mem->get_id(), (int)frame.m_view_state_new.get_current_match()->get_memory_id()) ;
	}

	// Each view remembers which memory the edited record is in.
	template<class STATE>
	void check_remembers_memory(bool is_memory, bool is_add)
	{
		state_fixture<STATE> fix(is_memory) ;
		memory_pointer newer = fix.vso.model->add_memory() ;
		BOOST_REQUIRE(fix.vso.model->get_first_memory() == newer) ;
		fix.vso.listener.set_new_record_memory_id(newer->get_id()) ;
		BOOST_CHECK(fix.state.retrieve_edit_record(fix.vso.mem->get_id(), lock_test_record(L"source", L"edited"), is_add)) ;
		BOOST_CHECK_EQUAL((int)fix.vso.mem->get_id(), fix.vso.listener.get_new_record_memory_id()) ;
	}
	BOOST_AUTO_TEST_CASE( views_remember_memory )
	{
		for (int i = 0 ; i < 2 ; ++i)
		{
			const bool is_add = i == 1 ;
			check_remembers_memory<ViewStateMatchMain>(true, is_add) ;
			check_remembers_memory<ViewStateMatchGloss>(false, is_add) ;
			check_remembers_memory<ViewStateConcordanceMain>(true, is_add) ;
			check_remembers_memory<ViewStateConcordanceGloss>(false, is_add) ;
			check_remembers_memory<ViewStateInitialMain>(true, is_add) ;
			check_remembers_memory<ViewStateNewMain>(true, is_add) ;
		}
	}

	// Erases the record and changes its text, as the real view does.
	struct editing_view_fake : public view_interface_fake
	{
		bool handle_leave_edit_mode_new_record_glossary(memory_pointer mem, rec_ptr &record)
		{
			mem->erase(record) ;
			record->set_trans(L"edited") ;
			return true ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( edit_mode_new_gloss_changed_text )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		record_pointer rec = lock_test_record(L"source", L"trans") ;
		frame.add_record(mem, rec) ;
		memory_pointer newer = frame.get_model()->add_memory() ;
		editing_view_fake view ;
		view.m_is_edit_mode = true ;
		frame.m_view_state_new.set_view(&view) ;

		frame.m_view_state_new.handle_toggle_edit_mode() ;

		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(mem->get_record_at(0) == rec) ;
		check_text(rec, "source", "edited") ;
		BOOST_CHECK(mem->record_exists(rec)) ;
		BOOST_CHECK_EQUAL(0u, newer->size()) ;
	}
	BOOST_AUTO_TEST_CASE( edit_mode_closed_memory )
	{
		{
			app_props::props_ptr props(new app_props::properties) ;
			GlossaryWindowFrame frame(props) ;
			memory_pointer mem = frame.get_model()->add_memory() ;
			frame.add_record(mem, lock_test_record(L"source", L"trans")) ;
			memory_pointer newer = frame.get_model()->add_memory() ;
			frame.get_model()->remove_memory_by_id(mem->get_id()) ;
			editing_view_fake view ;
			view.m_is_edit_mode = true ;
			frame.m_view_state_new.set_view(&view) ;

			frame.m_view_state_new.handle_toggle_edit_mode() ;

			BOOST_CHECK(! view.m_is_edit_mode) ;
			BOOST_CHECK_EQUAL(0u, newer->size()) ;
			BOOST_CHECK(frame_said(frame, IDS_NO_MATCHES)) ;
		}
		{
			own_memory_fixture fix(false) ;
			record_pointer same_text = add_lock_test_record(fix.newer, L"source", L"trans") ;
			fix.frame->get_model()->remove_memory_by_id(fix.mem->get_id()) ;
			view_interface_fake view ;
			view.m_is_edit_mode = true ;
			fix.frame->m_view_state_new.set_view(&view) ;
			fix.rec->set_trans(L"") ;

			fix.frame->m_view_state_new.handle_toggle_edit_mode() ;

			BOOST_CHECK_EQUAL(1u, fix.newer->size()) ;
			BOOST_CHECK(frame_said(fix.frame, IDS_NO_MATCHES)) ;
		}
	}

	// Leaving Edit Mode
	BOOST_AUTO_TEST_CASE( edit_mode_new_gloss )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		mem->set_is_memory(false) ;
		record_pointer rec = lock_test_record(L"source", L"trans") ;
		frame.add_record(mem, rec) ;
		memory_pointer newer = frame.get_model()->add_memory() ;
		view_interface_fake view ;
		view.m_is_edit_mode = true ;
		frame.m_view_state_new.set_view(&view) ;

		frame.m_view_state_new.handle_toggle_edit_mode() ;

		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(mem->get_record_at(0) == rec) ;
		BOOST_CHECK_EQUAL(0u, newer->size()) ;
	}
	BOOST_AUTO_TEST_CASE( edit_mode_new_main_emptied_record )
	{
		own_memory_fixture fix(false) ;
		view_interface_fake view ;
		view.m_is_edit_mode = true ;
		fix.frame->m_view_state_new.set_view(&view) ;
		fix.rec->set_trans(L"") ;

		fix.frame->m_view_state_new.handle_toggle_edit_mode() ;

		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// ReviewTranslation on a locked memory looked for the record's text, not its ID.
BOOST_AUTO_TEST_SUITE( TestLockedReviewTranslation )

	BOOST_AUTO_TEST_CASE( directly_edited_record_is_shown )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		rec->set_trans(L"edited") ;
		mem->set_locked_on() ;
		frame->m_review_match->set_memory_id(mem->get_id()) ;

		frame->view_by_id(rec->get_id(), L"source", L"edited") ;

		BOOST_CHECK(frame->m_review_match->get_record() == rec) ;
		BOOST_CHECK(frame_said(frame, IDS_SHOW_TRANS)) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_id_with_stored_text_is_not_shown )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = rec->get_id() ;
		mem->set_locked_on() ;
		frame->m_review_match->set_memory_id(mem->get_id()) ;
		record_pointer shown = frame->m_review_match->get_record() ;

		frame->view_by_id(id + 100, L"source", L"trans") ;

		BOOST_CHECK(frame->m_review_match->get_record() == shown) ;
		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(! frame_said(frame, IDS_SHOW_TRANS)) ;
		check_only_record(mem, rec, id, "source", "trans") ;
	}

BOOST_AUTO_TEST_SUITE_END()

// The Edit dialog opened for a locked memory, and then lost what the user typed.
BOOST_AUTO_TEST_SUITE( TestLockedEditDialog )

	template<class STATE>
	void check_does_not_open(bool is_memory)
	{
		{
			state_fixture<STATE> fix(is_memory) ;
			search_match_ptr under_edit = fix.vso.listener.item_under_edit ;
			fix.vso.mem->set_locked_on() ;
			fix.state.on_user_edit() ;
			fix.check_refused(is_memory ? IDS_MEMORY_LOCKED : IDS_GLOSSARY_LOCKED) ;
			BOOST_CHECK(! has_call(fix.vso.listener.m_sensing_variable, "show_edit_dialog")) ;
			BOOST_CHECK(fix.vso.listener.item_under_edit == under_edit) ;
		}
	}
	template<class STATE>
	void check_opens(bool is_memory)
	{
		state_fixture<STATE> fix(is_memory) ;
		fix.state.on_user_edit() ;
		BOOST_CHECK(has_call(fix.vso.listener.m_sensing_variable, "show_edit_dialog")) ;
	}
	BOOST_AUTO_TEST_CASE( unlocked_still_opens )
	{
		check_opens<ViewStateMatchMain>(true) ;
		check_opens<ViewStateMatchGloss>(false) ;
		check_opens<ViewStateConcordanceMain>(true) ;
		check_opens<ViewStateConcordanceGloss>(false) ;
		check_opens<ViewStateInitialMain>(true) ;
		check_opens<ViewStateInitialGloss>(false) ;
		check_opens<ViewStateNewMain>(true) ;
		check_opens<ViewStateNewGloss>(false) ;
		check_opens<ViewStateReview>(true) ;
	}
	BOOST_AUTO_TEST_CASE( match_main ) { check_does_not_open<ViewStateMatchMain>(true) ; }
	BOOST_AUTO_TEST_CASE( match_gloss ) { check_does_not_open<ViewStateMatchGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( concordance_main ) { check_does_not_open<ViewStateConcordanceMain>(true) ; }
	BOOST_AUTO_TEST_CASE( concordance_gloss ) { check_does_not_open<ViewStateConcordanceGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( initial_main ) { check_does_not_open<ViewStateInitialMain>(true) ; }
	BOOST_AUTO_TEST_CASE( initial_gloss ) { check_does_not_open<ViewStateInitialGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( new_main ) { check_does_not_open<ViewStateNewMain>(true) ; }
	BOOST_AUTO_TEST_CASE( new_gloss ) { check_does_not_open<ViewStateNewGloss>(false) ; }
	BOOST_AUTO_TEST_CASE( review ) { check_does_not_open<ViewStateReview>(true) ; }

	// What the dialog does with the window's answer
	struct edit_interface_fake : public EditRecordInterface
	{
		bool m_accepts ;
		int m_num_adds ;
		int m_num_edits ;

		explicit edit_interface_fake(bool accepts) : m_accepts(accepts), m_num_adds(0), m_num_edits(0) {}
		bool add_edit_record(record_pointer, LPARAM) { ++m_num_adds ; return m_accepts ; }
		bool edit_edit_record(record_pointer, LPARAM) { ++m_num_edits ; return m_accepts ; }
	} ;
	void check_dialog(bool is_add, bool accepts)
	{
		edit_interface_fake window(accepts) ;
		CEditTransRecordDialog dialog ;
		dialog.m_interface = &window ;
		dialog.m_is_add = is_add ;
		record_pointer typed = lock_test_record(L"typed source", L"typed trans") ;
		dialog.set_new_record(typed) ;

		dialog.send_record() ;

		BOOST_CHECK_EQUAL(is_add ? 1 : 0, window.m_num_adds) ;
		BOOST_CHECK_EQUAL(is_add ? 0 : 1, window.m_num_edits) ;
		BOOST_CHECK_EQUAL(accepts, has_call(dialog.m_sensing_variable, "hide_dialog")) ;
		BOOST_CHECK(dialog.get_new_record() == typed) ;
	}
	BOOST_AUTO_TEST_CASE( refused_edit_keeps_dialog_open ) { check_dialog(false, false) ; }
	BOOST_AUTO_TEST_CASE( refused_add_keeps_dialog_open ) { check_dialog(true, false) ; }
	BOOST_AUTO_TEST_CASE( accepted_edit_closes_dialog )
	{
		check_dialog(false, true) ;
		check_dialog(true, true) ;
	}

	// The windows' answers
	template<class FRAME>
	void check_window_answers(FRAME &frame, memory_pointer mem)
	{
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		frame.set_item_under_edit(lock_test_match(mem, rec)) ;
		frame.m_editor->set_memory_id(mem->get_id()) ;
		const LPARAM state = WindowListener::NEW_RECORD_DISPLAY_STATE ;

		mem->set_locked_on() ;
		BOOST_CHECK(! frame.edit_edit_record(lock_test_record(L"source", L"edited"), state)) ;
		BOOST_CHECK(! frame.add_edit_record(lock_test_record(L"added", L"added"), state)) ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;

		mem->set_locked_off() ;
		BOOST_CHECK(frame.edit_edit_record(lock_test_record(L"source", L"edited"), state)) ;
		BOOST_CHECK(frame.add_edit_record(lock_test_record(L"added", L"added"), state)) ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE( memory_window_answers )
	{
		frame_ptr frame = make_frame() ;
		check_window_answers(*frame, frame->get_model()->add_memory()) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_window_answers )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		check_window_answers(frame, frame.get_model()->add_memory()) ;
	}

	// A refused Add or Edit must not affect a dialog that is already open.
	BOOST_AUTO_TEST_CASE( memory_window_add_does_not_open )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		search_match_ptr under_edit = frame->get_item_under_edit() ;
		mem->set_locked_on() ;
		frame->m_editor->m_is_add = false ;
		WindowsMessage message ;

		frame->on_add(message) ;

		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(! frame->m_editor->m_is_add) ;
		BOOST_CHECK(frame->get_item_under_edit() == under_edit) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_window_add_does_not_open )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		mem->set_is_memory(false) ;
		search_match_ptr under_edit = frame.get_item_under_edit() ;
		mem->set_locked_on() ;
		frame.m_editor->m_is_add = true ;

		frame.on_add() ;

		BOOST_CHECK(frame_said(frame, IDS_GLOSSARY_LOCKED)) ;
		BOOST_CHECK(frame.m_editor->m_is_add) ;
		BOOST_CHECK(frame.get_item_under_edit() == under_edit) ;

		// the same when the open dialog is editing a record
		frame.m_editor->m_is_add = false ;
		frame.on_add() ;
		BOOST_CHECK(! frame.m_editor->m_is_add) ;
	}
	BOOST_AUTO_TEST_CASE( unlocked_add_still_opens )
	{
		frame_ptr frame = make_frame() ;
		frame->get_model()->add_memory() ;
		search_match_ptr under_edit = frame->get_item_under_edit() ;
		frame->m_editor->m_is_add = false ;
		WindowsMessage message ;
		frame->on_add(message) ;
		BOOST_CHECK(frame->m_editor->m_is_add) ;
		BOOST_CHECK(frame->get_item_under_edit() != under_edit) ;
	}
	BOOST_AUTO_TEST_CASE( memory_window_edit_leaves_open_add_dialog_alone )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		frame->add_record(lock_test_record(L"source", L"trans")) ;
		mem->set_locked_on() ;
		frame->m_editor->m_is_add = true ;
		WindowsMessage message(NULL, 0, 0, 0) ;

		frame->on_user_edit(message) ;

		BOOST_CHECK(frame_said(frame, IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(frame->m_editor->m_is_add) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// Problems found when the fixes above were reviewed
//////////////////////////////////////////////////////////////////////////
namespace
{
	// Shows a stored record in one of the states that Correct Translation works in.
	void show_in_frame(frame_ptr frame, memory_pointer mem, record_pointer rec, WindowListener::DISPLAY_STATE state)
	{
		search_match_ptr match = lock_test_match(mem, rec) ;
		trans_match_container found ;
		found.insert(match) ;
		frame->m_trans_matches.set_matches(found) ;
		frame->m_trans_matches.set_query(L"query") ;
		frame->m_review_match = match ;
		frame->set_new_record(rec) ;
		frame->set_new_record_memory_id(mem->get_id()) ;
		frame->set_display_state(state) ;
	}

	void check_stored(memory_pointer mem, size_t id, const string &source, const string &trans)
	{
		record_pointer rec = stored_with_id(mem, id) ;
		BOOST_CHECK_MESSAGE(rec, "no record with ID " << id) ;
		if (rec)
		{
			BOOST_CHECK_EQUAL(source, string2string(rec->get_source_rich())) ;
			BOOST_CHECK_EQUAL(trans, string2string(rec->get_trans_rich())) ;
		}
	}
}

// Undoing Trim Spaces or Strip Tags put copies with other IDs in the memory. Correcting
// a record that was still shown could then delete an unrelated one.
BOOST_AUTO_TEST_SUITE( TestBulkUndoKeepsRecords )

	template<class ACTION>
	void check_undo_then_correct(const wstring &source, WindowListener::DISPLAY_STATE state)
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer zebra = add_lock_test_record(mem, source, L"shimauma") ;
		record_pointer apple = add_lock_test_record(mem, L"apple", L"ringo") ;
		const size_t zebra_id = zebra->get_id() ;
		const size_t apple_id = apple->get_id() ;
		show_in_frame(frame, mem, zebra, state) ;

		ACTION action(mem) ;
		action.redo() ;
		action.undo() ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		check_stored(mem, zebra_id, string2string(source), "shimauma") ;
		check_stored(mem, apple_id, "apple", "ringo") ;

		BOOST_CHECK(frame->correct_trans(L"corrected")) ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		check_stored(mem, zebra_id, string2string(source), "corrected") ;
		check_stored(mem, apple_id, "apple", "ringo") ;
	}
	template<class ACTION>
	void check_all_states(const wstring &source)
	{
		check_undo_then_correct<ACTION>(source, WindowListener::MATCH_DISPLAY_STATE) ;
		check_undo_then_correct<ACTION>(source, WindowListener::NEW_RECORD_DISPLAY_STATE) ;
		check_undo_then_correct<ACTION>(source, WindowListener::TRANS_REVIEW_STATE) ;
	}
	BOOST_AUTO_TEST_CASE( trim_unchanged_text ) { check_all_states<action::ActionTrimSpaces>(L"zebra") ; }
	BOOST_AUTO_TEST_CASE( trim_changed_text ) { check_all_states<action::ActionTrimSpaces>(L" zebra ") ; }
	BOOST_AUTO_TEST_CASE( strip_unchanged_text ) { check_all_states<action::ActionStripTags>(L"zebra") ; }
	BOOST_AUTO_TEST_CASE( strip_changed_text ) { check_all_states<action::ActionStripTags>(L"<b>zebra</b>") ; }

	// The ID that the shown record had is no longer used by any record.
	BOOST_AUTO_TEST_CASE( gap_in_ids )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer first = add_lock_test_record(mem, L"first", L"one") ;
		record_pointer zebra = add_lock_test_record(mem, L"zebra", L"shimauma") ;
		const size_t id = zebra->get_id() ;
		mem->erase(first) ;
		show_in_frame(frame, mem, zebra, WindowListener::MATCH_DISPLAY_STATE) ;
		action::ActionTrimSpaces action(mem) ;
		action.redo() ;
		action.undo() ;

		BOOST_CHECK(frame->correct_trans(L"corrected")) ;

		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		check_stored(mem, id, "zebra", "corrected") ;
	}

	// A deleted record is still shown, and another record has its ID. Felix no longer
	// gives a used ID out (#150), so the tests set it.
	BOOST_AUTO_TEST_CASE( reused_id_after_trim )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		add_lock_test_record(mem, L"first", L"one") ;
		record_pointer gone = add_lock_test_record(mem, L"gone", L"two") ;
		show_in_frame(frame, mem, gone, WindowListener::MATCH_DISPLAY_STATE) ;
		mem->erase(gone) ;
		action::ActionTrimSpaces(mem).redo() ;
		record_pointer later = add_lock_test_record(mem, L"later", L"three") ;
		later->set_id(gone->get_id()) ;

		frame->correct_trans(L"corrected") ;

		check_stored(mem, later->get_id(), "later", "three") ;
		BOOST_CHECK(mem->record_exists(later)) ;
	}
	BOOST_AUTO_TEST_CASE( reused_id_after_clear )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer old_rec = add_lock_test_record(mem, L"zebra", L"shimauma") ;
		mem->clear_memory() ;
		record_pointer unrelated = add_lock_test_record(mem, L"unrelated", L"record") ;
		unrelated->set_id(old_rec->get_id()) ;

		mem->update_record(old_rec, L"zebra", L"corrected") ;

		check_stored(mem, unrelated->get_id(), "unrelated", "record") ;
	}

	// Undo must still put everything back, more than once.
	BOOST_AUTO_TEST_CASE( undo_restores_all_fields )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L" source ", L" trans ") ;
		rec->set_context(L" context ") ;
		rec->set_reliability(5) ;
		rec->set_validated_on() ;
		rec->set_refcount(3) ;
		rec->set_created(misc_wrappers::date(2001, 2, 3)) ;
		rec->set_modified(misc_wrappers::date(2002, 3, 4)) ;
		rec->set_creator(L"creator-test") ;
		rec->set_modified_by(L"modifier-test") ;
		const size_t id = rec->get_id() ;
		action::ActionTrimSpaces action(mem) ;

		for (int i = 0 ; i < 2 ; ++i)
		{
			action.redo() ;
			BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
			BOOST_CHECK_EQUAL("source", string2string(mem->get_record_at(0)->get_source_rich())) ;
			action.undo() ;

			BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
			record_pointer undone = mem->get_record_at(0) ;
			BOOST_CHECK(undone == rec) ;
			BOOST_CHECK_EQUAL(id, undone->get_id()) ;
			BOOST_CHECK_EQUAL(" source ", string2string(undone->get_source_rich())) ;
			BOOST_CHECK_EQUAL(" trans ", string2string(undone->get_trans_rich())) ;
			BOOST_CHECK_EQUAL(" context ", string2string(undone->get_context_rich())) ;
			BOOST_CHECK_EQUAL(5, (int)undone->get_reliability()) ;
			BOOST_CHECK(undone->is_validated()) ;
			BOOST_CHECK_EQUAL(3, (int)undone->get_refcount()) ;
			BOOST_CHECK_EQUAL(2001, (int)undone->get_created().wYear) ;
			BOOST_CHECK_EQUAL(2002, (int)undone->get_modified().wYear) ;
			BOOST_CHECK_EQUAL("creator-test", string2string(undone->get_creator())) ;
			BOOST_CHECK_EQUAL("modifier-test", string2string(undone->get_modified_by())) ;
		}
	}
	// Trim Spaces can make two records the same, so that only one is kept.
	BOOST_AUTO_TEST_CASE( undo_restores_merged_records )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		const size_t first = add_lock_test_record(mem, L"source", L"trans")->get_id() ;
		const size_t second = add_lock_test_record(mem, L" source", L"trans")->get_id() ;
		action::ActionTrimSpaces action(mem) ;
		action.redo() ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		action.undo() ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		check_stored(mem, first, "source", "trans") ;
		check_stored(mem, second, " source", "trans") ;
	}
	// As before, Undo goes back to how the memory was before the action.
	BOOST_AUTO_TEST_CASE( undo_drops_later_changes )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec = add_lock_test_record(mem, L" source ", L"trans") ;
		const size_t id = rec->get_id() ;
		rec->set_creator(L"first-creator") ;
		action::ActionTrimSpaces action(mem) ;
		action.redo() ;
		mem->update_record(rec, L"later", L"change") ;
		rec->set_creator(L"later-creator") ;
		add_lock_test_record(mem, L"added", L"later") ;
		action.undo() ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		check_stored(mem, id, " source ", "trans") ;
		BOOST_CHECK_EQUAL("first-creator", string2string(rec->get_creator())) ;
	}

	// Each run starts a new backup, so a record deleted before it doesn't come back.
	BOOST_AUTO_TEST_CASE( second_undo_uses_second_backup )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer deleted = add_lock_test_record(mem, L"deleted", L"record") ;
		const size_t id = add_lock_test_record(mem, L" source ", L"trans")->get_id() ;
		action::ActionTrimSpaces action(mem) ;
		action.redo() ;
		action.undo() ;
		BOOST_CHECK(mem->erase(deleted)) ;
		action.redo() ;
		action.undo() ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		check_stored(mem, id, " source ", "trans") ;
	}

	// An ID alone never identifies a record that isn't stored.
	BOOST_AUTO_TEST_CASE( same_text_and_id_is_the_same_record )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer old_rec = add_lock_test_record(mem, L"source", L"trans") ;
		const size_t id = old_rec->get_id() ;
		record_pointer edited = lock_test_record(L"source", L"trans") ;
		edited->set_id(id) ;
		edited->set_reliability(5) ;
		mem->replace(old_rec, edited) ;

		mem->update_record(old_rec, L"source", L"corrected") ;

		check_only_record(mem, old_rec, id, "source", "corrected") ;
	}
	BOOST_AUTO_TEST_CASE( same_id_with_other_text_is_kept )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer stored = add_lock_test_record(mem, L"stored", L"record") ;
		record_pointer other = lock_test_record(L"other", L"record") ;
		other->set_id(stored->get_id()) ;

		mem->update_record(other, L"new", L"text") ;

		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		check_stored(mem, stored->get_id(), "stored", "record") ;
		BOOST_CHECK(other->get_id() != stored->get_id()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// A directly edited record is still stored under its old text. Storing another record
// with that text deleted it.
BOOST_AUTO_TEST_SUITE( TestStaleKeyIsKept )

	struct stale_fixture
	{
		frame_ptr frame ;
		memory_pointer mem ;
		record_pointer a ;	// stored under "T1", but its translation is now "T2"
		record_pointer b ;
		size_t a_id ;
		size_t b_id ;

		stale_fixture() : frame(make_frame()), mem(frame->get_model()->add_memory())
		{
			a = add_lock_test_record(mem, L"press", L"T1") ;
			b = add_lock_test_record(mem, L"press", L"T3") ;
			a_id = a->get_id() ;
			b_id = b->get_id() ;
			a->set_trans(L"T2") ;
		}
		void check_both(size_t stored_b_id)
		{
			BOOST_CHECK_EQUAL(2u, mem->size()) ;
			BOOST_CHECK(stored_with_id(mem, a_id) == a) ;
			check_stored(mem, a_id, "press", "T2") ;
			check_stored(mem, stored_b_id, "press", "T1") ;
			// A is now found by its own text
			BOOST_CHECK(mem->record_exists(lock_test_record(L"press", L"T2"))) ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( add_by_id )
	{
		stale_fixture fix ;
		fix.mem->add_by_id(fix.b_id, L"press", L"T1") ;
		fix.check_both(fix.b_id) ;
	}
	BOOST_AUTO_TEST_CASE( add_by_unknown_id )
	{
		stale_fixture fix ;
		fix.mem->erase(fix.b) ;
		fix.mem->add_by_id(999, L"press", L"T1") ;
		fix.check_both(999) ;
	}
	void check_correct_trans(WindowListener::DISPLAY_STATE state)
	{
		stale_fixture fix ;
		show_in_frame(fix.frame, fix.mem, fix.b, state) ;
		BOOST_CHECK(fix.frame->correct_trans(L"T1")) ;
		fix.check_both(fix.b_id) ;
	}
	BOOST_AUTO_TEST_CASE( correct_trans_match ) { check_correct_trans(WindowListener::MATCH_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_new ) { check_correct_trans(WindowListener::NEW_RECORD_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( correct_trans_review ) { check_correct_trans(WindowListener::TRANS_REVIEW_STATE) ; }
	BOOST_AUTO_TEST_CASE( replace )
	{
		stale_fixture fix ;
		record_pointer edited = lock_test_record(L"press", L"T1") ;
		edited->set_id(fix.b_id) ;
		fix.mem->replace(fix.b, edited) ;
		fix.check_both(fix.b_id) ;
	}
	// Even if the directly edited record is the newer one
	BOOST_AUTO_TEST_CASE( add_record )
	{
		stale_fixture fix ;
		fix.mem->erase(fix.b) ;
		record_pointer added = lock_test_record(L"press", L"T1") ;
		added->set_modified(misc_wrappers::date(2001, 2, 3)) ;
		BOOST_CHECK(fix.mem->add_record(added)) ;
		fix.check_both(added->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE( erase_by_text )
	{
		stale_fixture fix ;
		BOOST_CHECK(! fix.mem->erase(lock_test_record(L"press", L"T1"))) ;
		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		check_stored(fix.mem, fix.a_id, "press", "T2") ;
	}
	BOOST_AUTO_TEST_CASE( update_without_id )
	{
		stale_fixture fix ;
		fix.mem->update_record(lock_test_record(L"press", L"T1"), L"press", L"T4") ;
		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		check_stored(fix.mem, fix.a_id, "press", "T2") ;
	}
	// Another record is already stored under A's own text.
	BOOST_AUTO_TEST_CASE( own_text_is_taken )
	{
		stale_fixture fix ;
		record_pointer c = add_lock_test_record(fix.mem, L"press", L"T2") ;
		fix.mem->add_by_id(fix.b_id, L"press", L"T1") ;
		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		BOOST_CHECK(stored_with_id(fix.mem, fix.a_id) == fix.a) ;
		check_stored(fix.mem, fix.a_id, "press", "T2") ;
		check_stored(fix.mem, fix.b_id, "press", "T1") ;
		check_stored(fix.mem, c->get_id(), "press", "T2") ;

		// and each one can still be updated or deleted on its own
		fix.mem->add_by_id(fix.a_id, L"press", L"T5") ;
		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		check_stored(fix.mem, fix.a_id, "press", "T5") ;
		BOOST_CHECK(fix.mem->erase(c)) ;
		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		check_stored(fix.mem, fix.a_id, "press", "T5") ;
		check_stored(fix.mem, fix.b_id, "press", "T1") ;
	}
	// Normal use: a record that really has the same text is still replaced.
	BOOST_AUTO_TEST_CASE( same_text_is_still_replaced )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		add_lock_test_record(mem, L"press", L"T1") ;
		record_pointer b = add_lock_test_record(mem, L"press", L"T3") ;
		const size_t b_id = b->get_id() ;
		mem->add_by_id(b_id, L"press", L"T1") ;
		check_only_record(mem, b, b_id, "press", "T1") ;

		record_pointer older = lock_test_record(L"press", L"T1") ;
		older->set_modified(misc_wrappers::date(2001, 2, 3)) ;
		BOOST_CHECK(! mem->add_record(older)) ;
		check_only_record(mem, b, b_id, "press", "T1") ;
	}

BOOST_AUTO_TEST_SUITE_END()

// After a new record's memory was closed, Set and Correct Translation showed an error
// box, and Set lost the translation.
BOOST_AUTO_TEST_SUITE( TestClosedMemorySet )

	struct closed_fixture
	{
		frame_ptr frame ;
		memory_pointer mem ;
		memory_pointer newer ;
		size_t mem_id ;
		size_t old_max_add ;

		explicit closed_fixture(bool is_review) : frame(make_frame())
		{
			old_max_add = frame->m_props->m_gloss_props.m_data.m_max_add ;
			mem = frame->get_model()->add_memory() ;
			mem_id = mem->get_id() ;
			frame->m_props->m_gloss_props.m_data.m_max_add = 0 ;	// Set adds nothing to a glossary
			frame->m_trans_matches.set_query(L"source") ;
			record_pointer rec = lock_test_record(L"source", L"trans") ;
			frame->add_record(rec) ;
			if (is_review)
			{
				frame->add_by_id(rec->get_id(), L"source", L"trans") ;
			}
			newer = frame->get_model()->add_memory() ;
			frame->m_sensing_variable.clear() ;
		}
		~closed_fixture() { frame->m_props->m_gloss_props.m_data.m_max_add = old_max_add ; }
		void close() { frame->get_model()->remove_memory_by_id(mem_id) ; }
		bool showed_error() { return has_call(frame->m_sensing_variable, "notify_user") ; }
	} ;

	BOOST_AUTO_TEST_CASE( set_adds_to_first_memory )
	{
		closed_fixture fix(false) ;
		fix.close() ;
		BOOST_CHECK(fix.frame->set_translation(L"new trans")) ;
		BOOST_CHECK(! fix.showed_error()) ;
		BOOST_REQUIRE_EQUAL(1u, fix.newer->size()) ;
		check_text(fix.newer->get_record_at(0), "source", "new trans") ;
		BOOST_CHECK_EQUAL((int)fix.newer->get_id(), fix.frame->get_new_record_memory_id()) ;

		// the next Set corrects that record
		BOOST_CHECK(fix.frame->set_translation(L"corrected")) ;
		BOOST_REQUIRE_EQUAL(1u, fix.newer->size()) ;
		check_text(fix.newer->get_record_at(0), "source", "corrected") ;
	}
	void check_correct(bool is_review)
	{
		closed_fixture fix(is_review) ;
		fix.close() ;
		BOOST_CHECK(! fix.frame->correct_trans(L"corrected")) ;
		BOOST_CHECK(! fix.showed_error()) ;
		BOOST_CHECK(frame_said(fix.frame, IDS_NO_MATCHES)) ;
		BOOST_CHECK(! frame_said(fix.frame, IDS_CORRECTED_TRANS)) ;
		BOOST_CHECK_EQUAL(0u, fix.newer->size()) ;
	}
	BOOST_AUTO_TEST_CASE( correct_new ) { check_correct(false) ; }
	BOOST_AUTO_TEST_CASE( correct_review ) { check_correct(true) ; }

	// Normal use
	BOOST_AUTO_TEST_CASE( set_still_corrects_in_open_memory )
	{
		closed_fixture fix(false) ;
		BOOST_CHECK(fix.frame->set_translation(L"corrected")) ;
		BOOST_REQUIRE_EQUAL(1u, fix.mem->size()) ;
		check_text(fix.mem->get_record_at(0), "source", "corrected") ;
		BOOST_CHECK_EQUAL(0u, fix.newer->size()) ;
	}
	// As before, Set doesn't make a new memory if every memory was closed.
	BOOST_AUTO_TEST_CASE( set_with_no_memories )
	{
		closed_fixture fix(false) ;
		fix.close() ;
		fix.frame->get_model()->remove_memory_by_id(fix.newer->get_id()) ;
		BOOST_CHECK(! fix.frame->set_translation(L"new trans")) ;
		BOOST_CHECK(! fix.showed_error()) ;
		BOOST_CHECK(fix.frame->get_model()->empty()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Correct Translation kept the old translation and added another record, if the stored
// record had been replaced by one with the same text and another ID.
// Since #121, Search Replace keeps the record's ID, so the Search Replace cases expect the
// stored copy to have the shown record's ID. The merge cases still cover a stored record
// with another ID.
BOOST_AUTO_TEST_SUITE( TestCorrectReplacedRecord )

	struct replaced_fixture
	{
		frame_ptr frame ;
		memory_pointer mem ;
		record_pointer shown ;
		record_pointer other ;

		explicit replaced_fixture(WindowListener::DISPLAY_STATE state) :
			frame(make_frame()), mem(frame->get_model()->add_memory())
		{
			shown = add_lock_test_record(mem, L"source", L"trans") ;
			shown->set_created(misc_wrappers::date(2001, 2, 3)) ;
			shown->set_modified(misc_wrappers::date(2001, 2, 3)) ;
			other = add_lock_test_record(mem, L"other", L"record") ;
			show_in_frame(frame, mem, shown, state) ;
		}
		record_pointer find(const wstring &trans)
		{
			for (size_t i = 0 ; i < mem->size() ; ++i)
			{
				record_pointer rec = mem->get_record_at(i) ;
				if (rec->get_source_rich() == L"source" && rec->get_trans_rich() == trans)
				{
					return rec ;
				}
			}
			return record_pointer() ;
		}
		// same_id: the stored copy has the shown record's ID (Search Replace, #121);
		// otherwise it has another ID (merge).
		void correct_and_check(bool same_id)
		{
			record_pointer stored = find(L"trans") ;
			BOOST_REQUIRE(stored) ;
			BOOST_REQUIRE(stored != shown) ;
			BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
			const size_t stored_id = stored->get_id() ;
			if (same_id)
			{
				BOOST_REQUIRE(stored_id != 0) ;
				BOOST_REQUIRE_EQUAL(shown->get_id(), stored_id) ;
			}
			else
			{
				BOOST_REQUIRE(stored_id != shown->get_id()) ;
			}

			BOOST_CHECK(frame->correct_trans(L"corrected")) ;

			BOOST_CHECK_EQUAL(2u, mem->size()) ;
			BOOST_CHECK(! find(L"trans")) ;
			record_pointer corrected = find(L"corrected") ;
			BOOST_REQUIRE(corrected) ;
			if (stored_id)
			{
				BOOST_CHECK_EQUAL(stored_id, corrected->get_id()) ;
			}
			BOOST_CHECK(corrected->get_id() != 0) ;
			BOOST_CHECK(corrected->get_id() != other->get_id()) ;
			check_stored(mem, other->get_id(), "other", "record") ;
		}
	} ;

	void check_after_search_replace(const wstring &from, const wstring &to, WindowListener::DISPLAY_STATE state)
	{
		replaced_fixture fix(state) ;
		CSearchWindow window ;
		window.set_mem_controller(fix.frame->get_model()) ;
		BOOST_REQUIRE(window.replace_in_memory(lock_test_match(fix.mem, fix.shown), from, to)) ;
		fix.correct_and_check(true) ;
	}
	BOOST_AUTO_TEST_CASE( replaced_reliability_match ) { check_after_search_replace(L"reliability:0", L"5", WindowListener::MATCH_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( replaced_reliability_new ) { check_after_search_replace(L"reliability:0", L"5", WindowListener::NEW_RECORD_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( replaced_reliability_review ) { check_after_search_replace(L"reliability:0", L"5", WindowListener::TRANS_REVIEW_STATE) ; }
	BOOST_AUTO_TEST_CASE( replaced_validated ) { check_after_search_replace(L"validated:false", L"true", WindowListener::MATCH_DISPLAY_STATE) ; }

	void check_after_merge(WindowListener::DISPLAY_STATE state)
	{
		TestTempDir temp ;
		const CString path = temp.path(_T("newer.ftm")) ;
		{
			memory_pointer file_mem = FelixFactory().make_memory() ;
			record_pointer newer = add_lock_test_record(file_mem, L"source", L"trans") ;
			newer->set_modified(misc_wrappers::date(2020, 2, 3)) ;
			file_mem->set_location(path) ;
			file_mem->save_memory() ;
		}
		replaced_fixture fix(state) ;
		BOOST_REQUIRE(fix.frame->merge_file_into(fix.mem, path)) ;
		fix.correct_and_check(false) ;
	}
	BOOST_AUTO_TEST_CASE( merged_newer_copy_match ) { check_after_merge(WindowListener::MATCH_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( merged_newer_copy_new ) { check_after_merge(WindowListener::NEW_RECORD_DISPLAY_STATE) ; }
	BOOST_AUTO_TEST_CASE( merged_newer_copy_review ) { check_after_merge(WindowListener::TRANS_REVIEW_STATE) ; }

	// Correct Translation showed an error box if the match's memory had been closed.
	BOOST_AUTO_TEST_CASE( correct_match_in_closed_memory )
	{
		replaced_fixture fix(WindowListener::MATCH_DISPLAY_STATE) ;
		memory_pointer newer = fix.frame->get_model()->add_memory() ;
		record_pointer same_text = add_lock_test_record(newer, L"source", L"trans") ;
		const size_t same_id = same_text->get_id() ;
		fix.frame->get_model()->remove_memory_by_id(fix.mem->get_id()) ;
		fix.frame->m_sensing_variable.clear() ;

		BOOST_CHECK(! fix.frame->correct_trans(L"corrected")) ;

		BOOST_CHECK(! has_call(fix.frame->m_sensing_variable, "notify_user")) ;
		BOOST_CHECK(frame_said(fix.frame, IDS_NO_MATCHES)) ;
		BOOST_CHECK(! frame_said(fix.frame, IDS_CORRECTED_TRANS)) ;
		check_only_record(newer, same_text, same_id, "source", "trans") ;
	}

BOOST_AUTO_TEST_SUITE_END()

// A lock check mustn't fail, or open a memory, because a memory has been closed.
BOOST_AUTO_TEST_SUITE( TestLockChecksOnClosedMemories )

	// A search found a record in each of two memories. The open one's comes first.
	struct results_fixture
	{
		frame_ptr frame ;
		CSearchWindow window ;
		model_iface_ptr model ;
		memory_pointer open_mem ;
		memory_pointer closed_mem ;

		explicit results_fixture(bool open_is_first = true) : frame(make_frame()), model(frame->get_model())
		{
			open_mem = model->add_memory() ;
			open_mem->set_location(L"open") ;
			closed_mem = model->add_memory() ;
			closed_mem->set_location(L"closed") ;
			window.set_mem_controller(model) ;
			// more reliable results come first
			add_lock_test_record(open_mem, L"term a", L"first")->set_reliability(open_is_first ? 5 : 1) ;
			add_lock_test_record(closed_mem, L"term b", L"second")->set_reliability(open_is_first ? 1 : 5) ;
			window.m_search_runner.add_term(L"term") ;
			window.get_search_matches(window.m_matches) ;
			BOOST_REQUIRE_EQUAL(2u, window.m_matches.size()) ;
			BOOST_REQUIRE_EQUAL(open_is_first, window.m_matches[0]->get_memory_id() == (int)open_mem->get_id()) ;
		}
		void close() { model->remove_memory_by_id(closed_mem->get_id()) ; }
		bool says_locked() { return window.m_message.find(R2WSTR(IDS_MEMORY_LOCKED)) != wstring::npos ; }
	} ;

	BOOST_AUTO_TEST_CASE( undo_delete_results )
	{
		results_fixture fix ;
		fix.window.delete_results(fix.window.m_matches) ;
		BOOST_REQUIRE_EQUAL(0u, fix.open_mem->size()) ;
		fix.close() ;

		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;

		BOOST_REQUIRE_EQUAL(1u, fix.open_mem->size()) ;
		check_text(fix.open_mem->get_record_at(0), "term a", "first") ;
	}
	BOOST_AUTO_TEST_CASE( redo_delete_results )
	{
		results_fixture fix ;
		fix.window.delete_results(fix.window.m_matches) ;
		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;
		BOOST_REQUIRE_EQUAL(1u, fix.open_mem->size()) ;
		fix.close() ;

		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/redo")) ;

		BOOST_CHECK_EQUAL(0u, fix.open_mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE( delete_results )
	{
		results_fixture fix ;
		fix.close() ;
		fix.window.OnBeforeNavigate2(_bstr_t(L"/delete_results")) ;
		BOOST_CHECK_EQUAL(0u, fix.open_mem->size()) ;
	}
	// An open, locked memory still stops everything, wherever its result comes.
	void check_locked_memory_still_stops_undo(bool open_is_first)
	{
		results_fixture fix(open_is_first) ;
		fix.window.delete_results(fix.window.m_matches) ;
		fix.window.m_search_runner.clear_terms() ;	// otherwise the results page uses up the message
		fix.close() ;
		fix.open_mem->set_locked_on() ;

		fix.window.OnBeforeNavigate2(_bstr_t(L"/start/undo")) ;

		BOOST_CHECK_EQUAL(0u, fix.open_mem->size()) ;
		BOOST_CHECK(fix.says_locked()) ;
		BOOST_CHECK(fix.window.m_message.find(L"/start/undo") != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( locked_before_closed_stops_undo ) { check_locked_memory_still_stops_undo(true) ; }
	BOOST_AUTO_TEST_CASE( closed_before_locked_stops_undo ) { check_locked_memory_still_stops_undo(false) ; }

	// As at d6bb737, a closed memory doesn't stop these dialogs opening.
	// (Test builds don't show them.)
	BOOST_AUTO_TEST_CASE( search_edit )
	{
		results_fixture fix ;
		fix.close() ;
		doc3_wrapper_ptr doc = get_fake_search_doc() ;
		BOOST_CHECK_NO_THROW(fix.window.handle_editrecord(doc, L"/1/editrecord")) ;
		// the page shows the message, and then clears it
		const wstring page = doc->get_element_by_id(L"searchresults")->get_inner_text() ;
		BOOST_CHECK(! page.empty()) ;
		BOOST_CHECK(page.find(R2WSTR(IDS_MEMORY_LOCKED)) == wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( manager_qc_edit )
	{
		results_fixture fix ;
		FrameListenerFake listener ;
		CManagerWindow manager(app_props::props_ptr(new app_props::properties)) ;
		manager.m_listener = &listener ;
		manager.set_mem_model(fix.model) ;
		manager.set_gloss_model(model_iface_ptr(new FelixModelInterfaceFake)) ;
		manager.m_current_state = mgrview::mgr_ptr(new mgrview::ManagerViewFake) ;
		manager.m_qc_matches.push_back(fix.window.m_matches[1]) ;
		fix.close() ;
		std::vector<string> tokens ;
		tokens.push_back("qceditrecord") ;
		tokens.push_back("0") ;
		BOOST_CHECK_NO_THROW(manager.edit_record_qc(tokens)) ;
		BOOST_CHECK(manager.m_message.empty()) ;
	}
	BOOST_AUTO_TEST_CASE( search_locked_message )
	{
		results_fixture fix ;
		fix.close() ;
		BOOST_CHECK_NO_THROW(BOOST_CHECK(fix.window.get_locked_message(fix.window.m_matches[1]).empty())) ;
		fix.open_mem->set_locked_on() ;
		BOOST_CHECK(fix.window.get_locked_message(fix.window.m_matches[0]) == R2WSTR(IDS_MEMORY_LOCKED)) ;
	}

	// Glossary pages need their settings to be drawn again when edits are dropped
	void give_glossary_props(ViewState &) {}
	void give_glossary_props(ViewStateMatchGloss &state)
	{
		static app_props::properties_glossary props ;
		state.set_app_props(&props) ;
	}
	void give_glossary_props(ViewStateConcordanceGloss &state)
	{
		static app_props::properties_glossary props ;
		state.set_app_props(&props) ;
	}

	// Edit Mode's checks, in every view, after every memory was closed. The match,
	// search and glossary views and review refuse it (search and glossary since G5),
	// because the records on the page can't be saved or safely changed.
	// The new-entry pages refuse it too (#163), unless the memory is not known (ID 0).
	template<class STATE>
	void check_edit_mode_opens_nothing(bool is_memory, bool is_refused = false, bool is_known_refused = false)
	{
		for (int i = 0 ; i < 2 ; ++i)
		{
			state_fixture<STATE> fix(is_memory) ;
			give_glossary_props(fix.state) ;
			const int id = i ? (int)fix.vso.mem->get_id() : 0 ;	// 0: the memory isn't known
			fix.vso.listener.set_new_record_memory_id(id) ;
			fix.vso.listener.review_match->set_memory_id(id) ;
			fix.vso.model->remove_memory_by_id(fix.vso.mem->get_id()) ;
			BOOST_REQUIRE(fix.vso.model->empty()) ;

			const bool refused = is_refused || (is_known_refused && i == 1) ;
			BOOST_CHECK_EQUAL(refused, fix.state.refuse_edit_mode()) ;
			BOOST_CHECK(fix.vso.model->empty()) ;
			BOOST_CHECK_EQUAL(refused, fix.state.discard_edits_if_locked()) ;
			BOOST_CHECK(fix.vso.model->empty()) ;
		}
	}
	BOOST_AUTO_TEST_CASE( edit_mode_match_main ) { check_edit_mode_opens_nothing<ViewStateMatchMain>(true, true) ; }
	BOOST_AUTO_TEST_CASE( edit_mode_match_gloss ) { check_edit_mode_opens_nothing<ViewStateMatchGloss>(false, true) ; }
	BOOST_AUTO_TEST_CASE( edit_mode_concordance_main ) { check_edit_mode_opens_nothing<ViewStateConcordanceMain>(true, true) ; }
	BOOST_AUTO_TEST_CASE( edit_mode_concordance_gloss ) { check_edit_mode_opens_nothing<ViewStateConcordanceGloss>(false, true) ; }
	BOOST_AUTO_TEST_CASE( edit_mode_new_main ) { check_edit_mode_opens_nothing<ViewStateNewMain>(true, false, true) ; }
	BOOST_AUTO_TEST_CASE( edit_mode_new_gloss ) { check_edit_mode_opens_nothing<ViewStateNewGloss>(false, false, true) ; }
	BOOST_AUTO_TEST_CASE( edit_mode_review ) { check_edit_mode_opens_nothing<ViewStateReview>(true, true) ; }

	BOOST_AUTO_TEST_CASE( memory_window_edit_mode )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer rec = add_lock_test_record(mem, L"source", L"trans") ;
		show_in_frame(frame, mem, rec, WindowListener::MATCH_DISPLAY_STATE) ;
		mem->set_saved_flag(true) ;
		WindowsMessage message ;
		frame->on_memory_close(message) ;
		BOOST_REQUIRE(frame->get_model()->empty()) ;

		frame->on_view_edit_mode(message) ;

		BOOST_CHECK(frame->get_model()->empty()) ;
	}

	bool frame_said_fake(const WindowListenerFake &listener, int id)
	{
		return std::find(listener.m_feedback_int.begin(), listener.m_feedback_int.end(), id)
			!= listener.m_feedback_int.end() ;
	}

	// A cancelled Delete, and the check before the Edit dialog opens. The match, search
	// and glossary views refuse both for a record whose memory was closed (since the
	// fixes for Delete and Edit with a closed memory).
	template<class STATE>
	void check_delete_and_edit_open_nothing(bool is_memory, bool is_refused = false)
	{
		{
			state_fixture<STATE> fix(is_memory) ;
			fix.vso.listener.m_should_delete = false ;
			fix.vso.model->remove_memory_by_id(fix.vso.mem->get_id()) ;
			fix.state.delete_match(0) ;
			BOOST_CHECK_EQUAL(! is_refused, has_call(fix.vso.listener.m_sensing_variable, "check_delete")) ;
			BOOST_CHECK_EQUAL(is_refused, frame_said_fake(fix.vso.listener, IDS_NO_MATCHES)) ;
			BOOST_CHECK(fix.vso.model->empty()) ;
		}
		{
			state_fixture<STATE> fix(is_memory) ;
			fix.vso.model->remove_memory_by_id(fix.vso.mem->get_id()) ;
			fix.state.on_user_edit() ;
			BOOST_CHECK_EQUAL(! is_refused, has_call(fix.vso.listener.m_sensing_variable, "show_edit_dialog")) ;
			BOOST_CHECK_EQUAL(is_refused, frame_said_fake(fix.vso.listener, IDS_NO_MATCHES)) ;
			BOOST_CHECK(fix.vso.model->empty()) ;
		}
	}
	BOOST_AUTO_TEST_CASE( delete_and_edit_match_main ) { check_delete_and_edit_open_nothing<ViewStateMatchMain>(true, true) ; }
	BOOST_AUTO_TEST_CASE( delete_and_edit_match_gloss ) { check_delete_and_edit_open_nothing<ViewStateMatchGloss>(false, true) ; }
	BOOST_AUTO_TEST_CASE( delete_and_edit_concordance_main ) { check_delete_and_edit_open_nothing<ViewStateConcordanceMain>(true, true) ; }
	BOOST_AUTO_TEST_CASE( delete_and_edit_concordance_gloss ) { check_delete_and_edit_open_nothing<ViewStateConcordanceGloss>(false, true) ; }

BOOST_AUTO_TEST_SUITE_END()

// If adding a record failed, the record still shown was linked to the wrong memory.
BOOST_AUTO_TEST_SUITE( TestFailedAddKeepsMemory )

	struct failed_add_fixture
	{
		frame_ptr frame ;
		memory_pointer a ;	// holds the record that's shown
		memory_pointer b ;	// opened later, so it's first
		record_pointer shown ;
		size_t id ;
		size_t old_max_add ;

		failed_add_fixture() : frame(make_frame()), a(frame->get_model()->add_memory())
		{
			old_max_add = frame->m_props->m_gloss_props.m_data.m_max_add ;
			frame->m_props->m_gloss_props.m_data.m_max_add = 0 ;
			frame->m_trans_matches.set_query(L"source") ;
			shown = lock_test_record(L"source", L"trans") ;
			frame->add_record(shown) ;
			id = shown->get_id() ;
			b = frame->get_model()->add_memory() ;
			BOOST_REQUIRE(frame->get_model()->get_first_memory() == b) ;
		}
		~failed_add_fixture() { frame->m_props->m_gloss_props.m_data.m_max_add = old_max_add ; }
		// COM AddMemoryEntry with no translation. (add_record has an assertion first.)
		void fail()
		{
			BOOST_CHECK_THROW(frame->add_record_to_memory(lock_test_record(L"source", L"")), except::CException) ;
			frame->m_sensing_variable.clear() ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( keeps_memory )
	{
		failed_add_fixture fix ;
		fix.fail() ;
		BOOST_CHECK(fix.frame->get_new_record() == fix.shown) ;
		BOOST_CHECK_EQUAL((int)fix.a->get_id(), fix.frame->get_new_record_memory_id()) ;
	}
	BOOST_AUTO_TEST_CASE( then_delete )
	{
		failed_add_fixture fix ;
		record_pointer same_text = add_lock_test_record(fix.b, L"source", L"trans") ;
		const size_t same_id = same_text->get_id() ;
		fix.fail() ;
		fix.frame->on_user_delete(0) ;
		BOOST_CHECK_EQUAL(0u, fix.a->size()) ;
		check_only_record(fix.b, same_text, same_id, "source", "trans") ;
	}
	BOOST_AUTO_TEST_CASE( then_delete_with_nothing_in_first_memory )
	{
		failed_add_fixture fix ;
		fix.fail() ;
		fix.frame->on_user_delete(0) ;
		BOOST_CHECK_EQUAL(0u, fix.a->size()) ;
	}
	BOOST_AUTO_TEST_CASE( then_correct )
	{
		failed_add_fixture fix ;
		fix.fail() ;
		BOOST_CHECK(fix.frame->correct_trans(L"corrected")) ;
		check_only_record(fix.a, fix.shown, fix.id, "source", "corrected") ;
		BOOST_CHECK_EQUAL(0u, fix.b->size()) ;
	}
	BOOST_AUTO_TEST_CASE( then_correct_in_locked_memory )
	{
		failed_add_fixture fix ;
		fix.fail() ;
		fix.a->set_locked_on() ;
		BOOST_CHECK(! fix.frame->correct_trans(L"corrected")) ;
		check_only_record(fix.a, fix.shown, fix.id, "source", "trans") ;
		BOOST_CHECK_EQUAL(0u, fix.b->size()) ;
		BOOST_CHECK(frame_said(fix.frame, IDS_MEMORY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( then_close_and_correct )
	{
		failed_add_fixture fix ;
		fix.fail() ;
		fix.frame->get_model()->remove_memory_by_id(fix.b->get_id()) ;
		BOOST_CHECK(fix.frame->correct_trans(L"corrected")) ;
		check_only_record(fix.a, fix.shown, fix.id, "source", "corrected") ;
	}
	BOOST_AUTO_TEST_CASE( then_close_and_set )
	{
		failed_add_fixture fix ;
		fix.fail() ;
		fix.frame->get_model()->remove_memory_by_id(fix.b->get_id()) ;
		BOOST_CHECK(fix.frame->set_translation(L"corrected")) ;
		check_only_record(fix.a, fix.shown, fix.id, "source", "corrected") ;
	}

	// The same if Set adds the record to the memory, but not to the glossary
	struct failing_glossary : public memory_local
	{
		failing_glossary(app_props::props_ptr props) : memory_local(props) {}
		bool add_record(record_pointer)
		{
			throw except::CException(IDS_TRANS_SET_FAILED) ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( failed_glossary_add )
	{
		failed_add_fixture fix ;
		fix.frame->m_props->m_gloss_props.m_data.m_max_add = 15 ;
		fix.frame->get_glossary_window()->get_model()->insert_memory(
			memory_pointer(new failing_glossary(fix.frame->m_props))) ;
		fix.frame->set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;

		BOOST_CHECK(! fix.frame->set_translation(L"new trans")) ;

		BOOST_CHECK(has_call(fix.frame->m_sensing_variable, "notify_user")) ;
		BOOST_CHECK_EQUAL(1u, fix.b->size()) ;	// it was added to the memory first
		BOOST_CHECK(fix.frame->get_new_record() == fix.shown) ;
		BOOST_CHECK_EQUAL((int)fix.a->get_id(), fix.frame->get_new_record_memory_id()) ;
	}

	// Normal use: a successful add or Set links the new record to the first memory.
	BOOST_AUTO_TEST_CASE( successful_add_and_set )
	{
		failed_add_fixture fix ;
		record_pointer added = lock_test_record(L"added", L"record") ;
		fix.frame->add_record(added) ;
		BOOST_CHECK(fix.frame->get_new_record() == added) ;
		BOOST_CHECK_EQUAL((int)fix.b->get_id(), fix.frame->get_new_record_memory_id()) ;

		memory_pointer c = fix.frame->get_model()->add_memory() ;
		fix.frame->set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK(fix.frame->set_translation(L"set trans")) ;
		BOOST_REQUIRE_EQUAL(1u, c->size()) ;
		BOOST_CHECK(fix.frame->get_new_record() == c->get_record_at(0)) ;
		BOOST_CHECK_EQUAL((int)c->get_id(), fix.frame->get_new_record_memory_id()) ;
	}
	// Set adds a copy to the glossary, so changing one doesn't change the other.
	BOOST_AUTO_TEST_CASE( set_does_not_share_record_with_glossary )
	{
		failed_add_fixture fix ;
		fix.frame->m_props->m_gloss_props.m_data.m_max_add = 15 ;
		memory_pointer gloss = fix.frame->get_glossary_window()->get_model()->add_memory() ;
		fix.frame->set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK(fix.frame->set_translation(L"set trans")) ;
		BOOST_REQUIRE_EQUAL(1u, fix.b->size()) ;
		BOOST_REQUIRE_EQUAL(1u, gloss->size()) ;
		BOOST_CHECK(gloss->get_record_at(0) != fix.b->get_record_at(0)) ;

		gloss->set_locked_on() ;
		BOOST_CHECK(fix.frame->correct_trans(L"corrected")) ;
		check_text(fix.b->get_record_at(0), "source", "corrected") ;
		check_text(gloss->get_record_at(0), "source", "set trans") ;
	}

BOOST_AUTO_TEST_SUITE_END()

// An empty record used to stop Trim Spaces' or Strip Tags' backup partway, so Undo failed,
// lost the memory's location and lost the records that weren't backed up (#122). The backup
// no longer stops at an empty record, so nothing here is interrupted any more: the action
// finishes and Undo puts back all three. A backup that does fail partway is tested by
// check_failed_backup in TestBulkActionKeepsRecords.
BOOST_AUTO_TEST_SUITE( TestUndoAfterInterruptedBackup )

	template<class ACTION>
	void check_undo(size_t size_after_action)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		const CString location = _T("C:\\felix-test\\mem.ftm") ;
		add_lock_test_record(mem, L"a", L"1") ;
		record_pointer b = add_lock_test_record(mem, L"b", L"2") ;
		add_lock_test_record(mem, L"c", L"3") ;
		mem->set_location(location) ;
		b->set_trans(L"") ;	// as a direct edit can
		ACTION action(mem) ;
		BOOST_CHECK_NO_THROW(action.redo()) ;
		BOOST_CHECK_EQUAL(size_after_action, mem->size()) ;

		BOOST_CHECK_NO_THROW(action.undo()) ;

		BOOST_CHECK(mem->get_location() == location) ;
		BOOST_REQUIRE_EQUAL(3u, mem->size()) ;
		check_text(mem->get_record_at(0), "a", "1") ;
		BOOST_CHECK(mem->get_record_at(1) == b) ;
		check_text(b, "b", "") ;
		check_text(mem->get_record_at(2), "c", "3") ;
	}
	// Trim Spaces leaves the empty record as it was; Strip Tags drops it
	BOOST_AUTO_TEST_CASE( trim_spaces ) { check_undo<action::ActionTrimSpaces>(3u) ; }
	BOOST_AUTO_TEST_CASE( strip_tags ) { check_undo<action::ActionStripTags>(2u) ; }

BOOST_AUTO_TEST_SUITE_END()

// Leaving Edit Mode deleted a new glossary record before it read the page, so an error
// there lost the record.
BOOST_AUTO_TEST_SUITE( TestLeaveEditModeError )

	// The page can't be read. (The real view erases the record only after that.)
	struct unreadable_view_fake : public view_interface_fake
	{
		bool handle_leave_edit_mode_new_record_glossary(memory_pointer, rec_ptr &)
		{
			throw except::CException(IDS_TRANS_SET_FAILED) ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( new_glossary_record_is_kept )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame frame(props) ;
		memory_pointer mem = frame.get_model()->add_memory() ;
		record_pointer rec = lock_test_record(L"source", L"trans") ;
		frame.add_record(mem, rec) ;
		const size_t id = rec->get_id() ;
		unreadable_view_fake view ;
		view.m_is_edit_mode = true ;
		frame.m_view_state_new.set_view(&view) ;

		BOOST_CHECK_THROW(frame.m_view_state_new.handle_toggle_edit_mode(), except::CException) ;

		check_only_record(mem, rec, id, "source", "trans") ;
	}

BOOST_AUTO_TEST_SUITE_END()

// A blank glossary record was still linked to the glossary of the record before it.
BOOST_AUTO_TEST_SUITE( TestBlankGlossaryRecord )

	struct blank_fixture
	{
		GlossaryWindowFrame frame ;
		memory_pointer a ;	// held the record that was shown
		memory_pointer b ;	// opened later, so it's first

		blank_fixture() : frame(app_props::props_ptr(new app_props::properties))
		{
			a = frame.get_model()->add_memory() ;
			a->set_is_memory(false) ;
			frame.add_record(a, lock_test_record(L"source", L"trans")) ;
			b = frame.get_model()->add_memory() ;
			b->set_is_memory(false) ;
			BOOST_REQUIRE(frame.get_model()->get_first_memory() == b) ;
			BOOST_REQUIRE_EQUAL((int)a->get_id(), frame.get_new_record_memory_id()) ;
		}
		// Closes A, then edits the blank record. It must go to the first glossary.
		void check_blank()
		{
			BOOST_CHECK(! frame.get_new_record()->is_valid_record()) ;
			BOOST_CHECK_EQUAL(0, frame.get_new_record_memory_id()) ;

			frame.get_model()->remove_memory_by_id(a->get_id()) ;
			search_match_ptr match = frame.m_view_state_new.get_current_match() ;
			BOOST_CHECK_EQUAL((int)b->get_id(), (int)match->get_memory_id()) ;
			frame.set_item_under_edit(match) ;
			frame.m_editor->set_memory_id(match->get_memory_id()) ;

			BOOST_CHECK(frame.edit_edit_record(lock_test_record(L"typed", L"text"),
				WindowListener::NEW_RECORD_DISPLAY_STATE)) ;
			BOOST_REQUIRE_EQUAL(1u, b->size()) ;
			check_text(b->get_record_at(0), "typed", "text") ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( after_clear )
	{
		blank_fixture fix ;
		fix.frame.clear_memory() ;
		BOOST_CHECK_EQUAL(1u, fix.a->size()) ;	// only the first glossary is cleared
		fix.check_blank() ;
	}

	// The user deleted the record's text in Edit Mode.
	struct emptying_view_fake : public view_interface_fake
	{
		bool handle_leave_edit_mode_new_record_glossary(memory_pointer mem, rec_ptr &record)
		{
			mem->erase(record) ;
			return false ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( after_emptying_in_edit_mode )
	{
		blank_fixture fix ;
		emptying_view_fake view ;
		view.m_is_edit_mode = true ;
		fix.frame.m_view_state_new.set_view(&view) ;

		fix.frame.m_view_state_new.handle_toggle_edit_mode() ;

		BOOST_CHECK_EQUAL(0u, fix.a->size()) ;
		fix.check_blank() ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// #122: Undo and Trim Spaces could lose records
//////////////////////////////////////////////////////////////////////////
namespace
{
	// A record that can't be copied, so a backup fails when it reaches it.
	struct unclonable_record : public record_local
	{
		bool m_refuse ;
		unclonable_record() : m_refuse(true) {}
		record_pointer clone()
		{
			if (m_refuse)
			{
				throw except::CException(IDS_TRANS_SET_FAILED) ;
			}
			return record_local::clone() ;
		}
	} ;

	// A memory whose add_record() fails on the given call, counting from when it's set.
	struct failing_add_memory : public memory_local
	{
		int m_fail_at ;
		int m_calls ;
		failing_add_memory() : memory_local(app_props::get_props()), m_fail_at(0), m_calls(0) {}
		bool add_record(record_pointer rec)
		{
			if (m_fail_at && ++m_calls == m_fail_at)
			{
				throw except::CException(IDS_TRANS_SET_FAILED) ;
			}
			return memory_local::add_record(rec) ;
		}
	} ;

	// Three records and how they were before the action.
	struct bulk_records
	{
		memory_pointer mem ;
		std::vector<record_pointer> recs ;
		std::vector<size_t> ids ;
		std::vector<wstring> sources ;
		std::vector<wstring> transes ;
		CString location ;

		bulk_records(memory_pointer m = FelixFactory().make_memory()) : mem(m)
		{
			location = _T("C:\\felix-test\\bulk.ftm") ;
			mem->set_location(location) ;
		}
		record_pointer add(const wstring &source, const wstring &trans, record_pointer rec = record_pointer())
		{
			if (! rec)
			{
				rec = record_pointer(new record_local) ;
			}
			rec->set_source(source) ;
			rec->set_trans(trans) ;
			mem->add_record(rec) ;
			recs.push_back(rec) ;
			return rec ;
		}
		// Takes the "before" picture, after any direct edits.
		void snapshot()
		{
			FOREACH(record_pointer rec, recs)
			{
				ids.push_back(rec->get_id()) ;
				sources.push_back(rec->get_source_rich()) ;
				transes.push_back(rec->get_trans_rich()) ;
			}
		}
		// Record i is in the memory, as itself, with its ID.
		void check_held(size_t i)
		{
			BOOST_CHECK_MESSAGE(mem->holds_record(recs[i]), "record " << i << " isn't in the memory") ;
			BOOST_CHECK_EQUAL(ids[i], recs[i]->get_id()) ;
			BOOST_CHECK(stored_with_id(mem, ids[i]) == recs[i]) ;
		}
		void check_unchanged(size_t i)
		{
			check_held(i) ;
			BOOST_CHECK_EQUAL(string2string(sources[i]), string2string(recs[i]->get_source_rich())) ;
			BOOST_CHECK_EQUAL(string2string(transes[i]), string2string(recs[i]->get_trans_rich())) ;
		}
		// Everything is as it was before the action.
		void check_all_unchanged()
		{
			BOOST_CHECK_EQUAL(recs.size(), mem->size()) ;
			for (size_t i = 0 ; i < recs.size() ; ++i)
			{
				check_unchanged(i) ;
			}
			BOOST_CHECK(mem->get_location() == location) ;
		}
	} ;

	enum position { FIRST, MIDDLE, LAST } ;
	enum emptied_field { EMPTY_SOURCE, EMPTY_TRANS } ;

	// Adds three records whose text the action changes. The one at `pos` then has its
	// source or translation emptied directly, as a script can.
	template<class ACTION>
	size_t add_with_empty(bulk_records &recs, position pos, emptied_field field)
	{
		const bool trim = boost::is_same<ACTION, action::ActionTrimSpaces>::value ;
		const wchar_t *sources[] = { L"apple", L"banana", L"cherry" } ;
		for (size_t i = 0 ; i < 3 ; ++i)
		{
			const wstring source = trim ? wstring(sources[i]) + L"  " : L"<b>" + wstring(sources[i]) + L"</b>" ;
			recs.add(source, trim ? L" trans " : L"<i>trans</i>") ;
		}
		const size_t empty = pos == FIRST ? 0 : (pos == MIDDLE ? 1 : 2) ;
		BOOST_REQUIRE(recs.mem->get_record_at(empty) == recs.recs[empty]) ;
		if (field == EMPTY_SOURCE)
		{
			recs.recs[empty]->set_source(L"") ;
		}
		else
		{
			recs.recs[empty]->set_trans(L"") ;
		}
		recs.snapshot() ;
		return empty ;
	}

	// Trim Spaces leaves the empty record as it was, and trims the others.
	void check_trim_with_empty(position pos, emptied_field field)
	{
		bulk_records recs ;
		const size_t empty = add_with_empty<action::ActionTrimSpaces>(recs, pos, field) ;
		action::ActionTrimSpaces action(recs.mem) ;

		BOOST_REQUIRE_NO_THROW(action.redo()) ;

		BOOST_CHECK_EQUAL(3u, recs.mem->size()) ;
		BOOST_CHECK_EQUAL(1u, action.m_num_left) ;
		for (size_t i = 0 ; i < 3 ; ++i)
		{
			if (i == empty)
			{
				recs.check_unchanged(i) ;
			}
			else
			{
				recs.check_held(i) ;
				BOOST_CHECK_EQUAL(string2string(boost::trim_copy(recs.sources[i])), string2string(recs.recs[i]->get_source_rich())) ;
				BOOST_CHECK_EQUAL("trans", string2string(recs.recs[i]->get_trans_rich())) ;
			}
		}
		BOOST_CHECK(recs.mem->get_location() == recs.location) ;

		BOOST_REQUIRE_NO_THROW(action.undo()) ;
		recs.check_all_unchanged() ;
	}

	// Strip Tags still drops the empty record, but Undo puts it back.
	void check_strip_with_empty(position pos, emptied_field field)
	{
		bulk_records recs ;
		const size_t empty = add_with_empty<action::ActionStripTags>(recs, pos, field) ;
		action::ActionStripTags action(recs.mem) ;

		BOOST_REQUIRE_NO_THROW(action.redo()) ;

		BOOST_CHECK_EQUAL(2u, recs.mem->size()) ;
		BOOST_CHECK(! recs.mem->holds_record(recs.recs[empty])) ;
		for (size_t i = 0 ; i < 3 ; ++i)
		{
			if (i != empty)
			{
				recs.check_held(i) ;
				BOOST_CHECK_EQUAL("trans", string2string(recs.recs[i]->get_trans_rich())) ;
			}
		}

		BOOST_REQUIRE_NO_THROW(action.undo()) ;
		recs.check_all_unchanged() ;
	}

	// A source or a translation of only spaces would be empty after trimming.
	void check_trim_only_spaces(const wstring &source, const wstring &trans, size_t left)
	{
		bulk_records recs ;
		recs.add(L"  apple  ", L" ringo ") ;
		recs.add(source, trans) ;
		recs.add(L"  cherry  ", L" sakuranbo ") ;
		recs.snapshot() ;
		BOOST_REQUIRE(recs.mem->get_record_at(left) == recs.recs[1]) ;
		action::ActionTrimSpaces action(recs.mem) ;

		BOOST_REQUIRE_NO_THROW(action.redo()) ;

		BOOST_CHECK_EQUAL(3u, recs.mem->size()) ;
		BOOST_CHECK_EQUAL(1u, action.m_num_left) ;
		recs.check_unchanged(1) ;
		recs.check_held(0) ;
		recs.check_held(2) ;
		check_text(recs.recs[0], "apple", "ringo") ;
		check_text(recs.recs[2], "cherry", "sakuranbo") ;

		BOOST_REQUIRE_NO_THROW(action.undo()) ;
		recs.check_all_unchanged() ;
	}

	// The backup fails at the record in position `pos`.
	template<class ACTION>
	void check_failed_backup(position pos)
	{
		bulk_records recs ;
		const wchar_t *sources[] = { L" apple ", L" banana ", L" cherry " } ;
		const size_t bad = pos == FIRST ? 0 : (pos == MIDDLE ? 1 : 2) ;
		for (size_t i = 0 ; i < 3 ; ++i)
		{
			recs.add(sources[i], L" <b>trans</b> ",
				i == bad ? record_pointer(new unclonable_record) : record_pointer()) ;
		}
		recs.snapshot() ;
		BOOST_REQUIRE(recs.mem->get_record_at(bad) == recs.recs[bad]) ;
		recs.mem->set_saved_flag(true) ;
		ACTION action(recs.mem) ;

		BOOST_CHECK_THROW(action.redo(), except::CException) ;
		recs.check_all_unchanged() ;
		BOOST_CHECK(recs.mem->is_saved()) ;

		// there is nothing to undo
		action.undo() ;
		recs.check_all_unchanged() ;
	}

	// Adding the changed records back fails at the given call.
	template<class ACTION>
	void check_failed_add(int fail_at)
	{
		failing_add_memory *failing = new failing_add_memory ;
		bulk_records recs((memory_pointer(failing))) ;
		recs.add(L" apple ", L" <b>ringo</b> ") ;
		recs.add(L" banana ", L" <b>banana</b> ") ;
		recs.add(L" cherry ", L" <b>sakuranbo</b> ") ;
		// a record deleted before the action: its ID stays used (#150)
		record_pointer gone = add_lock_test_record(recs.mem, L"gone", L"two") ;
		const size_t gone_id = gone->get_id() ;
		recs.mem->erase(gone) ;
		recs.snapshot() ;
		failing->m_fail_at = fail_at ;
		recs.mem->set_saved_flag(true) ;
		ACTION action(recs.mem) ;

		BOOST_CHECK_THROW(action.redo(), except::CException) ;
		recs.check_all_unchanged() ;
		BOOST_CHECK(recs.mem->is_saved()) ;

		action.undo() ;
		recs.check_all_unchanged() ;

		record_pointer later = add_lock_test_record(recs.mem, L"later", L"three") ;
		BOOST_CHECK(later->get_id() > gone_id) ;
	}
}

BOOST_AUTO_TEST_SUITE( TestBulkActionKeepsRecords )

	// A record that's already empty: Trim Spaces leaves it as it was
	BOOST_AUTO_TEST_CASE( trim_empty_trans_first ) { check_trim_with_empty(FIRST, EMPTY_TRANS) ; }
	BOOST_AUTO_TEST_CASE( trim_empty_trans_middle ) { check_trim_with_empty(MIDDLE, EMPTY_TRANS) ; }
	BOOST_AUTO_TEST_CASE( trim_empty_trans_last ) { check_trim_with_empty(LAST, EMPTY_TRANS) ; }
	BOOST_AUTO_TEST_CASE( trim_empty_source_first ) { check_trim_with_empty(FIRST, EMPTY_SOURCE) ; }
	BOOST_AUTO_TEST_CASE( trim_empty_source_middle ) { check_trim_with_empty(MIDDLE, EMPTY_SOURCE) ; }
	BOOST_AUTO_TEST_CASE( trim_empty_source_last ) { check_trim_with_empty(LAST, EMPTY_SOURCE) ; }

	// Strip Tags drops it, and Undo puts it back
	BOOST_AUTO_TEST_CASE( strip_empty_trans_first ) { check_strip_with_empty(FIRST, EMPTY_TRANS) ; }
	BOOST_AUTO_TEST_CASE( strip_empty_trans_middle ) { check_strip_with_empty(MIDDLE, EMPTY_TRANS) ; }
	BOOST_AUTO_TEST_CASE( strip_empty_trans_last ) { check_strip_with_empty(LAST, EMPTY_TRANS) ; }
	BOOST_AUTO_TEST_CASE( strip_empty_source_first ) { check_strip_with_empty(FIRST, EMPTY_SOURCE) ; }
	BOOST_AUTO_TEST_CASE( strip_empty_source_middle ) { check_strip_with_empty(MIDDLE, EMPTY_SOURCE) ; }
	BOOST_AUTO_TEST_CASE( strip_empty_source_last ) { check_strip_with_empty(LAST, EMPTY_SOURCE) ; }

	// A record that would become empty: Trim Spaces leaves it as it was
	BOOST_AUTO_TEST_CASE( trim_source_only_spaces ) { check_trim_only_spaces(L"   ", L" kara ", 0) ; }
	BOOST_AUTO_TEST_CASE( trim_trans_only_spaces ) { check_trim_only_spaces(L" banana ", L"   ", 2) ; }

	// With one translation per source, a record left as it was can have the same key as
	// a trimmed one: both are kept
	BOOST_AUTO_TEST_CASE( trim_one_trans_per_source_keeps_left_record )
	{
		app_props::props_ptr props(new app_props::properties) ;
		props->m_mem_props.m_data.m_one_trans_per_source = TRUE ;
		bulk_records recs(memory_pointer(new memory_local(props))) ;
		recs.add(L"x", L"   ") ;
		recs.add(L" x ", L"y") ;
		recs.snapshot() ;
		action::ActionTrimSpaces action(recs.mem) ;

		BOOST_REQUIRE_NO_THROW(action.redo()) ;

		BOOST_CHECK_EQUAL(2u, recs.mem->size()) ;
		recs.check_unchanged(0) ;
		recs.check_held(1) ;
		check_text(recs.recs[1], "x", "y") ;
		action.undo() ;
		recs.check_all_unchanged() ;
	}

	// strip_makes_empty, with Undo
	BOOST_AUTO_TEST_CASE( strip_makes_empty_then_undo )
	{
		bulk_records recs ;
		recs.add(L"<b></b>", L"blarg") ;
		recs.add(L"bip", L"blarg") ;
		recs.snapshot() ;
		action::ActionStripTags action(recs.mem) ;
		action.redo() ;
		BOOST_CHECK_EQUAL(1u, recs.mem->size()) ;
		action.undo() ;
		recs.check_all_unchanged() ;
	}

	// If the backup fails, nothing is changed and there is nothing to undo
	BOOST_AUTO_TEST_CASE( trim_backup_fails_first ) { check_failed_backup<action::ActionTrimSpaces>(FIRST) ; }
	BOOST_AUTO_TEST_CASE( trim_backup_fails_middle ) { check_failed_backup<action::ActionTrimSpaces>(MIDDLE) ; }
	BOOST_AUTO_TEST_CASE( trim_backup_fails_last ) { check_failed_backup<action::ActionTrimSpaces>(LAST) ; }
	BOOST_AUTO_TEST_CASE( strip_backup_fails_first ) { check_failed_backup<action::ActionStripTags>(FIRST) ; }
	BOOST_AUTO_TEST_CASE( strip_backup_fails_middle ) { check_failed_backup<action::ActionStripTags>(MIDDLE) ; }
	BOOST_AUTO_TEST_CASE( strip_backup_fails_last ) { check_failed_backup<action::ActionStripTags>(LAST) ; }

	// If adding a changed record back fails, the memory is put back as it was
	BOOST_AUTO_TEST_CASE( trim_add_fails_first ) { check_failed_add<action::ActionTrimSpaces>(1) ; }
	BOOST_AUTO_TEST_CASE( trim_add_fails_last ) { check_failed_add<action::ActionTrimSpaces>(3) ; }
	BOOST_AUTO_TEST_CASE( strip_add_fails_first ) { check_failed_add<action::ActionStripTags>(1) ; }
	BOOST_AUTO_TEST_CASE( strip_add_fails_last ) { check_failed_add<action::ActionStripTags>(3) ; }

	// A Redo that fails after an Undo leaves nothing to undo either
	BOOST_AUTO_TEST_CASE( failed_redo_after_undo )
	{
		bulk_records recs ;
		unclonable_record *bad = new unclonable_record ;
		bad->m_refuse = false ;
		recs.add(L" apple ", L" ringo ") ;
		recs.add(L" banana ", L" banana ", record_pointer(bad)) ;
		recs.snapshot() ;
		action::ActionTrimSpaces action(recs.mem) ;
		action.redo() ;
		action.undo() ;
		recs.check_all_unchanged() ;

		bad->m_refuse = true ;
		BOOST_CHECK_THROW(action.redo(), except::CException) ;
		recs.check_all_unchanged() ;

		recs.mem->erase(recs.recs[0]) ;
		action.undo() ;	// must not bring back the record deleted since
		BOOST_CHECK_EQUAL(1u, recs.mem->size()) ;
		recs.check_unchanged(1) ;
	}

	// A record still on screen is still the one in the memory after Undo
	BOOST_AUTO_TEST_CASE( shown_record_after_undo )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		bulk_records recs(mem) ;
		recs.add(L" apple ", L" ringo ") ;
		recs.add(L"banana", L" ") ;
		recs.add(L" cherry ", L" sakuranbo ") ;
		recs.recs[1]->set_trans(L"") ;
		recs.snapshot() ;
		show_in_frame(frame, mem, recs.recs[2], WindowListener::MATCH_DISPLAY_STATE) ;
		action::ActionTrimSpaces action(mem) ;
		action.redo() ;
		action.undo() ;
		recs.check_all_unchanged() ;

		BOOST_CHECK(frame->correct_trans(L"corrected")) ;

		BOOST_CHECK_EQUAL(3u, mem->size()) ;
		check_stored(mem, recs.ids[2], " cherry ", "corrected") ;
		recs.check_unchanged(0) ;
		recs.check_unchanged(1) ;
	}

	// The Manager window: the message says how many records were left; a failed action
	// offers no Undo
	// Keeps the messages that pages show (showing one uses it up).
	struct message_recording_window : public CManagerWindow
	{
		std::vector<wstring> m_shown ;
		message_recording_window() : CManagerWindow(app_props::props_ptr(new app_props::properties)) {}
		wstring get_message()
		{
			const wstring message = CManagerWindow::get_message() ;
			m_shown.push_back(message) ;
			return message ;
		}
	} ;
	struct manager_fixture
	{
		message_recording_window window ;
		FrameListenerFake listener ;
		model_iface_ptr mem_model ;
		model_iface_ptr gloss_model ;
		memory_pointer mem ;

		manager_fixture() :
			mem_model(new FelixModelInterfaceFake),
			gloss_model(new FelixModelInterfaceFake)
		{
			window.m_listener = &listener ;
			window.set_mem_model(mem_model) ;
			window.set_gloss_model(gloss_model) ;
			window.m_current_state = mgrview::mgr_ptr(new mgrview::ManagerViewFake) ;
			mem = mem_model->add_memory() ;
		}
		std::vector<string> tokens(string command)
		{
			std::vector<string> tokens ;
			tokens.push_back(command) ;
			tokens.push_back("mem") ;
			tokens.push_back("0") ;
			return tokens ;
		}
		// The message waiting to be shown, or else the last one shown
		wstring message()
		{
			if (! window.m_message.empty() || window.m_shown.empty())
			{
				return window.m_message ;
			}
			return window.m_shown.back() ;
		}
		bool says(const wstring &text) { return message().find(text) != wstring::npos ; }
	} ;
	wstring left_notice(size_t num)
	{
		return wstring(static_cast<LPCWSTR>(system_message_w(IDS_TRIM_SPACES_LEFT, int_arg_w(num)))) ;
	}
	BOOST_AUTO_TEST_CASE( manager_says_how_many_were_left )
	{
		manager_fixture fix ;
		add_lock_test_record(fix.mem, L" apple ", L"   ") ;
		add_lock_test_record(fix.mem, L" banana ", L" banana ") ;
		add_lock_test_record(fix.mem, L"   ", L" kara ") ;
		fix.window.m_undo = action::undo_action_ptr(new action::ActionTrimSpaces(fix.mem)) ;

		BOOST_REQUIRE_NO_THROW(fix.window.redo(fix.tokens("redo"))) ;

		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		BOOST_CHECK(fix.says(L"/0/mem/undo")) ;
		BOOST_CHECK(fix.says(left_notice(2))) ;
		BOOST_CHECK(left_notice(2).find(L"2") != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( manager_says_nothing_when_none_left )
	{
		manager_fixture fix ;
		add_lock_test_record(fix.mem, L" banana ", L" banana ") ;
		action::ActionTrimSpaces *action = new action::ActionTrimSpaces(fix.mem) ;
		fix.window.m_undo = action::undo_action_ptr(action) ;

		fix.window.redo(fix.tokens("redo")) ;

		BOOST_CHECK_EQUAL(0u, action->m_num_left) ;
		BOOST_CHECK(fix.message() == fix.window.create_undo_msg(fix.tokens("redo"))) ;
	}
	template<class ACTION>
	void check_manager_failed_action()
	{
		manager_fixture fix ;
		bulk_records recs(fix.mem) ;
		recs.add(L" apple ", L" <b>ringo</b> ") ;
		recs.add(L" banana ", L" <b>banana</b> ", record_pointer(new unclonable_record)) ;
		recs.add(L" cherry ", L" <b>sakuranbo</b> ") ;
		recs.snapshot() ;
		fix.window.m_undo = action::undo_action_ptr(new ACTION(fix.mem)) ;

		BOOST_CHECK_THROW(fix.window.redo(fix.tokens("redo")), except::CException) ;

		recs.check_all_unchanged() ;
		BOOST_CHECK(! fix.says(L"/0/mem/undo")) ;
		BOOST_CHECK(fix.window.m_shown.empty()) ;

		// the link isn't shown, but following it anyway changes nothing
		fix.window.undo(fix.tokens("undo")) ;
		recs.check_all_unchanged() ;
	}
	BOOST_AUTO_TEST_CASE( manager_failed_trim ) { check_manager_failed_action<action::ActionTrimSpaces>() ; }
	BOOST_AUTO_TEST_CASE( manager_failed_strip ) { check_manager_failed_action<action::ActionStripTags>() ; }

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #120: saving search results changed the stored records' IDs
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestSaveSearchResults )

	struct results_fixture
	{
		FrameListenerFake listener ;
		CSearchWindow window ;
		model_iface_ptr model ;
		memory_pointer first ;
		memory_pointer second ;
		std::vector<record_pointer> stored ;
		std::vector<size_t> ids ;
		std::vector<search_match_ptr> matches ;

		// Two memories whose records have the same IDs, as records in different memories can.
		// The IDs aren't the ones a new memory would give (1, 2, 3).
		results_fixture(bool is_locked) : window(&listener), model(new FelixModelInterfaceFake)
		{
			window.set_mem_controller(model) ;
			first = model->add_memory() ;
			second = model->add_memory() ;
			add(first, L"apple", L"ringo", 5) ;
			add(first, L"banana", L"banana", 9) ;
			add(second, L"cherry", L"sakuranbo", 5) ;
			BOOST_REQUIRE_EQUAL(ids[0], ids[2]) ;
			BOOST_REQUIRE(ids[0] != ids[1]) ;
			if (is_locked)
			{
				first->set_locked_on() ;
				second->set_locked_on() ;
			}
		}
		void add(memory_pointer mem, const wstring &source, const wstring &trans, size_t id)
		{
			record_pointer rec = lock_test_record(source, trans) ;
			rec->set_id(id) ;
			mem->add_record(rec) ;
			BOOST_REQUIRE_EQUAL(id, rec->get_id()) ;
			stored.push_back(rec) ;
			ids.push_back(rec->get_id()) ;
			matches.push_back(mem->make_match(rec)) ;
		}
		// The stored records are unchanged and still in their memories.
		void check_stored_unchanged()
		{
			for (size_t i = 0 ; i < stored.size() ; ++i)
			{
				BOOST_CHECK_EQUAL(ids[i], stored[i]->get_id()) ;
				memory_pointer mem = i < 2 ? first : second ;
				BOOST_CHECK(stored_with_id(mem, ids[i]) == stored[i]) ;
			}
			BOOST_CHECK_EQUAL(2u, first->size()) ;
			BOOST_CHECK_EQUAL(1u, second->size()) ;
		}
		// The saved memory holds copies, not the stored records, with their IDs. Only
		// the copy of a record whose ID another result has may have another ID.
		void check_saved_copies(memory_pointer saved)
		{
			BOOST_REQUIRE(saved) ;
			BOOST_REQUIRE_EQUAL(3u, saved->size()) ;
			for (size_t i = 0 ; i < saved->size() ; ++i)
			{
				record_pointer rec = saved->get_record_at(i) ;
				BOOST_CHECK(std::find(stored.begin(), stored.end(), rec) == stored.end()) ;
			}
			check_stored(saved, ids[0], "apple", "ringo") ;
			check_stored(saved, ids[1], "banana", "banana") ;
			record_pointer cherry = saved->get_record_at(2) ;
			check_text(cherry, "cherry", "sakuranbo") ;
			BOOST_CHECK(cherry->get_id() != ids[0]) ;
			BOOST_CHECK(cherry->get_id() != ids[1]) ;
			BOOST_CHECK(cherry->get_id() != 0) ;
		}
	} ;

	// The user cancels the Save As dialog (the fake saves nothing).
	void check_cancel(bool is_locked)
	{
		results_fixture fix(is_locked) ;
		fix.window.save_results(fix.matches) ;
		fix.check_stored_unchanged() ;
		fix.check_saved_copies(fix.listener.m_saved_as) ;
		fix.listener.m_saved_as.reset() ;	// the temporary memory is gone
		fix.check_stored_unchanged() ;
		BOOST_CHECK_EQUAL(is_locked, fix.first->is_locked()) ;
	}
	BOOST_AUTO_TEST_CASE( cancel_unlocked ) { check_cancel(false) ; }
	BOOST_AUTO_TEST_CASE( cancel_locked ) { check_cancel(true) ; }

	// The results are saved to a file, which keeps the IDs.
	void check_save(bool is_locked)
	{
		results_fixture fix(is_locked) ;
		fix.window.save_results(fix.matches) ;
		TestTempDir temp ;
		const CString path = temp.path(_T("results.ftm")) ;
		frame_ptr frame = make_frame() ;
		BOOST_REQUIRE(fix.listener.m_saved_as) ;
		BOOST_CHECK(frame->save_memory_as_file(fix.listener.m_saved_as, path)) ;
		fix.check_stored_unchanged() ;

		memory_pointer reloaded = FelixFactory().make_memory() ;
		reloaded->load(path) ;
		fix.check_saved_copies(reloaded) ;
		BOOST_CHECK_EQUAL(fix.listener.m_saved_as->get_record_at(2)->get_id(),
			reloaded->get_record_at(2)->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE( save_unlocked ) { check_save(false) ; }
	BOOST_AUTO_TEST_CASE( save_locked ) { check_save(true) ; }

	// #158: the page says that the results were saved only if they were
	struct readable_search_window : public CSearchWindow
	{
		doc3_wrapper_ptr m_doc ;
		readable_search_window(FrameListener *listener) : CSearchWindow(listener), m_doc(get_fake_search_doc()) {}
		doc3_wrapper_ptr get_doc3() { return m_doc ; }
	} ;
	void check_saved_message(bool is_saved)
	{
		results_fixture fix(false) ;
		readable_search_window window(&fix.listener) ;
		window.set_mem_controller(fix.model) ;
		window.m_paginator.set_num_records(fix.matches.size()) ;
		fix.listener.m_save_as_result = is_saved ;
		window.save_results(fix.matches) ;
		const wstring page = window.m_doc->get_element_by_id(L"searchresults")->get_inner_text() ;
		BOOST_CHECK_EQUAL(is_saved, page.find(R2WSTR(IDS_SAVED_RESULTS)) != wstring::npos) ;
		BOOST_CHECK(page.find(L"apple") != wstring::npos) ;	// the results are still there
	}
	BOOST_AUTO_TEST_CASE( message_if_saved ) { check_saved_message(true) ; }
	BOOST_AUTO_TEST_CASE( no_message_if_cancelled ) { check_saved_message(false) ; }

	// Saving through the page link does the same.
	BOOST_AUTO_TEST_CASE( save_through_link )
	{
		results_fixture fix(true) ;
		fix.window.m_matches = fix.matches ;
		fix.window.OnBeforeNavigate2(_bstr_t(L"/save_results")) ;
		fix.check_stored_unchanged() ;
		fix.check_saved_copies(fix.listener.m_saved_as) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #121: Replace, and editing a blank glossary record, stored ID 0
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestReplaceKeepsIds )

	// A record with no ID gets one that no other record has.
	BOOST_AUTO_TEST_CASE( replace_gives_unused_id )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer old_rec = add_lock_test_record(mem, L"source", L"trans") ;
		record_pointer other = add_lock_test_record(mem, L"other", L"record") ;
		record_pointer new_rec = lock_test_record(L"new", L"text") ;
		BOOST_REQUIRE_EQUAL(0u, new_rec->get_id()) ;

		BOOST_CHECK(mem->replace(old_rec, new_rec)) ;
		record_pointer added = add_lock_test_record(mem, L"added", L"later") ;

		BOOST_CHECK_EQUAL(2u + 1u, mem->size()) ;
		BOOST_CHECK(new_rec->get_id() != 0) ;
		BOOST_CHECK(new_rec->get_id() != other->get_id()) ;
		BOOST_CHECK(new_rec->get_id() != added->get_id()) ;
		BOOST_CHECK(stored_with_id(mem, new_rec->get_id()) == new_rec) ;
	}
	// A record that has an ID keeps it, and a later record doesn't get it.
	BOOST_AUTO_TEST_CASE( replace_keeps_id )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer old_rec = add_lock_test_record(mem, L"source", L"trans") ;
		record_pointer new_rec = lock_test_record(L"new", L"text") ;
		const size_t id = old_rec->get_id() + 1 ;	// not used yet
		new_rec->set_id(id) ;

		BOOST_CHECK(mem->replace(old_rec, new_rec)) ;
		BOOST_CHECK_EQUAL(id, new_rec->get_id()) ;
		record_pointer added = add_lock_test_record(mem, L"added", L"later") ;

		BOOST_CHECK_EQUAL(id, new_rec->get_id()) ;
		BOOST_CHECK(added->get_id() != id) ;
		BOOST_CHECK(stored_with_id(mem, id) == new_rec) ;
	}
	// #75: a deleted record's ID isn't given to the new record
	BOOST_AUTO_TEST_CASE( replace_does_not_reuse_deleted_id )
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer old_rec = add_lock_test_record(mem, L"source", L"trans") ;
		record_pointer deleted = add_lock_test_record(mem, L"deleted", L"record") ;
		const size_t deleted_id = deleted->get_id() ;
		BOOST_REQUIRE(mem->erase(deleted)) ;
		record_pointer new_rec = lock_test_record(L"new", L"text") ;

		BOOST_CHECK(mem->replace(old_rec, new_rec)) ;

		BOOST_CHECK(new_rec->get_id() != 0) ;
		BOOST_CHECK(new_rec->get_id() != deleted_id) ;
		BOOST_CHECK(new_rec->get_id() != old_rec->get_id()) ;
	}

	// An edit in each view keeps the ID. A new record with no ID, as when a blank
	// glossary record is edited, gets an unused one.
	template<class STATE>
	void check_edit_ids(bool is_memory)
	{
		{
			state_fixture<STATE> fix(is_memory) ;
			record_pointer edited = lock_test_record(L"source", L"edited") ;
			edited->set_id(fix.id) ;
			fix.state.retrieve_edit_record(fix.vso.mem->get_id(), edited, false) ;
			check_only_record(fix.vso.mem, edited, fix.id, "source", "edited") ;
		}
		{
			state_fixture<STATE> fix(is_memory) ;
			record_pointer edited = lock_test_record(L"source", L"edited") ;
			fix.state.retrieve_edit_record(fix.vso.mem->get_id(), edited, false) ;
			BOOST_REQUIRE_EQUAL(1u, fix.vso.mem->size()) ;
			BOOST_CHECK(fix.vso.mem->get_record_at(0) == edited) ;
			BOOST_CHECK(edited->get_id() != 0) ;
			record_pointer added = add_lock_test_record(fix.vso.mem, L"added", L"later") ;
			BOOST_CHECK(added->get_id() != edited->get_id()) ;
		}
	}
	BOOST_AUTO_TEST_CASE( edit_in_each_view )
	{
		check_edit_ids<ViewStateMatchMain>(true) ;
		check_edit_ids<ViewStateMatchGloss>(false) ;
		check_edit_ids<ViewStateConcordanceMain>(true) ;
		check_edit_ids<ViewStateConcordanceGloss>(false) ;
		check_edit_ids<ViewStateNewMain>(true) ;
		check_edit_ids<ViewStateNewGloss>(false) ;
		check_edit_ids<ViewStateReview>(true) ;
		check_edit_ids<ViewStateInitialMain>(true) ;
		check_edit_ids<ViewStateInitialGloss>(false) ;
	}

	// Search Replace keeps the record's ID, so ReflectChanges with that ID still
	// updates it instead of adding another record.
	struct replace_fixture
	{
		CSearchWindow window ;
		CComPtr< CComObject< CApp2 > > application ;
		memory_pointer mem ;
		record_pointer rec ;
		size_t id ;

		replace_fixture()
		{
			app::get_app().clear_memory() ;
			CComObject< CApp2 >::CreateInstance( &application ) ;
			BOOST_REQUIRE(application) ;
			rec = lock_test_record(L"aaa source", L"aaa trans") ;
			app::get_app().add_record(rec) ;
			mem = app::get_app().get_memory_model()->get_first_memory() ;
			id = rec->get_id() ;
			BOOST_REQUIRE(id != 0) ;
			window.set_mem_controller(app::get_app().get_memory_model()) ;
		}
		~replace_fixture()
		{
			app::get_app().clear_memory() ;
		}
		doc3_wrapper_ptr make_doc(const wstring &from, const wstring &to)
		{
			doc3_wrapper_fake *wrapper = new doc3_wrapper_fake() ;
			const wchar_t *names[] = { L"filterbox", L"replacelinks", L"searchresults", L"replacefrom", L"replaceto" } ;
			FOREACH(const wchar_t *name, names)
			{
				wrapper->add_element(name, element_wrapper_ptr(new element_wrapper_fake())) ;
			}
			wrapper->get_element_by_id(L"replacefrom")->set_attribute(L"value", from) ;
			wrapper->get_element_by_id(L"replaceto")->set_attribute(L"value", to) ;
			return doc3_wrapper_ptr(wrapper) ;
		}
		void check_reflect_changes()
		{
			BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
			BOOST_CHECK_EQUAL(id, mem->get_record_at(0)->get_id()) ;
			check_text(mem->get_record_at(0), "bbb source", "aaa trans") ;

			application->ReflectChanges((ULONG)id, CComBSTR(L"reflected source"), CComBSTR(L"reflected trans")) ;

			BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
			BOOST_CHECK_EQUAL(id, mem->get_record_at(0)->get_id()) ;
			check_text(mem->get_record_at(0), "reflected source", "reflected trans") ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( replace_then_reflect_changes )
	{
		replace_fixture fix ;
		search_match_ptr match = lock_test_match(fix.mem, fix.rec) ;
		BOOST_CHECK(fix.window.replace_in_memory(match, L"source:aaa", L"bbb")) ;
		fix.check_reflect_changes() ;
	}
	// The Replace link on the Replace page
	BOOST_AUTO_TEST_CASE( replace_page_then_reflect_changes )
	{
		replace_fixture fix ;
		doc3_wrapper_ptr doc = fix.make_doc(L"source:aaa", L"bbb") ;
		// Find shows the record; Replace changes the record shown (#111)
		fix.window.handle_replace_find(doc) ;
		fix.window.handle_replace_replace(doc) ;
		fix.check_reflect_changes() ;
	}
	BOOST_AUTO_TEST_CASE( replace_all_then_reflect_changes )
	{
		replace_fixture fix ;
		doc3_wrapper_ptr doc = fix.make_doc(L"source:aaa", L"bbb") ;
		fix.window.handle_replace_all(doc, L"{$message}", L"") ;
		fix.check_reflect_changes() ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
