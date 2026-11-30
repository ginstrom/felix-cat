/*!
	@brief Regression tests for locked memories (#83), record IDs (#75) and
	saving a locked memory (#108).
 */
#include "stdafx.h"

#ifdef UNIT_TEST

#include "App2.h"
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
		fix.window.m_replace_matches.push_back(fix.match) ;
		fix.window.m_replace_matches.push_back(fix.match) ;
		fix.window.m_current_match = 1 ;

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

#endif
