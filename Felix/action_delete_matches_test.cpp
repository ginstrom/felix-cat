#include "stdafx.h"
#include "action_delete_matches.h"
#include "memory_local.h"
#include "record_local.h"
#include "search_match.h"
#include "FelixModelInterface.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include "felix_model_fake.h"

BOOST_AUTO_TEST_SUITE(TestDeleteMatchesAction)

	using namespace mem_engine ;
	using namespace action ;
	typedef std::vector<search_match_ptr> match_vec ;

	record_pointer make_record(string source, string trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(string2wstring(source)) ;
		rec->set_trans(string2wstring(trans)) ;
		return rec ;
	}
	search_match_ptr make_match(memory_pointer mem, record_pointer rec)
	{
		search_match_ptr match(new search_match) ;
		match->set_record(rec) ;
		mem->add_record(rec) ;
		match->set_memory_id(mem->get_id()) ;
		return match ;
	}

	BOOST_AUTO_TEST_CASE(instantiate)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		match_vec matches ;

		ActionDeleteMatches deleter(model, matches) ;
		BOOST_CHECK_EQUAL(deleter.m_controller->size(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE(delete_one)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		memory_pointer mem = model->add_memory() ;

		record_pointer rec = make_record("foo", "bar") ;

		match_vec matches ;
		matches.push_back(make_match(mem, rec)) ;

		BOOST_CHECK_EQUAL(mem->size(), 1u) ;

		ActionDeleteMatches deleter(model, matches) ;
		deleter.redo() ;
		BOOST_CHECK_EQUAL(mem->size(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE(delete_two)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		memory_pointer mem = model->add_memory() ;

		record_pointer rec1 = make_record("foo1", "bar") ;
		record_pointer rec2 = make_record("foo2", "bar") ;

		match_vec matches ;
		matches.push_back(make_match(mem, rec1)) ;
		matches.push_back(make_match(mem, rec2)) ;

		BOOST_CHECK_EQUAL(mem->size(), 2u) ;

		ActionDeleteMatches deleter(model, matches) ;
		deleter.redo() ;
		BOOST_CHECK_EQUAL(mem->size(), 0u) ;
	}

	BOOST_AUTO_TEST_CASE(undo_delete_one)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		memory_pointer mem = model->add_memory() ;
		record_pointer rec = make_record("foo", "bar") ;

		match_vec matches ;
		matches.push_back(make_match(mem, rec)) ;

		BOOST_CHECK_EQUAL(mem->size(), 1u) ;

		ActionDeleteMatches deleter(model, matches) ;
		deleter.redo() ;
		deleter.undo() ;
		BOOST_CHECK_EQUAL(mem->size(), 1u) ;
	}

	BOOST_AUTO_TEST_CASE(undo_delete_two)
	{
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		memory_pointer mem = model->add_memory() ;
		record_pointer rec1 = make_record("foo1", "bar") ;
		record_pointer rec2 = make_record("foo2", "bar") ;

		match_vec matches ;
		matches.push_back(make_match(mem, rec1)) ;
		matches.push_back(make_match(mem, rec2)) ;

		BOOST_CHECK_EQUAL(mem->size(), 2u) ;

		ActionDeleteMatches deleter(model, matches) ;
		deleter.redo() ;
		deleter.undo() ;
		BOOST_CHECK_EQUAL(mem->size(), 2u) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #124, #136: what Undo and Redo of a delete do to the memories.
BOOST_AUTO_TEST_SUITE(TestUndoDeleteKeepsIds)

	using namespace mem_engine ;
	using namespace action ;

	struct deleted_two
	{
		model_iface_ptr model ;
		memory_pointer mem ;
		record_pointer first ;
		record_pointer second ;
		std::vector<search_match_ptr> matches ;
		size_t first_id ;
		size_t second_id ;

		deleted_two() : model(new FelixModelInterfaceFake)
		{
			mem = model->add_memory() ;
			first = add(mem, "one", "uno") ;
			second = add(mem, "two", "dos") ;
			first_id = first->get_id() ;
			second_id = second->get_id() ;
		}
		record_pointer add(memory_pointer to, string source, string trans)
		{
			record_pointer rec(new record_local) ;
			rec->set_source(string2wstring(source)) ;
			rec->set_trans(string2wstring(trans)) ;
			to->add_record(rec) ;
			search_match_ptr match(new search_match) ;
			match->set_record(rec) ;
			match->set_memory_id(to->get_id()) ;
			matches.push_back(match) ;
			return rec ;
		}
		// a record that isn't one of the search results
		record_pointer add_other(string source, string trans)
		{
			record_pointer rec = add(mem, source, trans) ;
			matches.pop_back() ;
			return rec ;
		}
	} ;

	BOOST_AUTO_TEST_CASE(undo_gives_the_records_their_ids_back)
	{
		deleted_two fix ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		deleter.undo() ;

		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(fix.first_id, fix.first->get_id()) ;
		BOOST_CHECK_EQUAL(fix.second_id, fix.second->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE(add_by_id_after_undo_updates_the_restored_record)
	{
		deleted_two fix ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		deleter.undo() ;

		record_pointer updated = fix.mem->add_by_id(fix.first_id, L"one", L"eins") ;

		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK(updated == fix.first) ;
		BOOST_CHECK(fix.first->get_trans_rich() == L"eins") ;
	}
	BOOST_AUTO_TEST_CASE(record_added_before_undo_shares_no_id)
	{
		deleted_two fix ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		record_pointer added = fix.add_other("three", "tres") ;
		record_pointer by_old_id = fix.mem->add_by_id(fix.first_id, L"four", L"cuatro") ;
		deleter.undo() ;

		BOOST_CHECK_EQUAL(4u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(fix.first_id, fix.first->get_id()) ;
		BOOST_CHECK_EQUAL(fix.second_id, fix.second->get_id()) ;
		BOOST_CHECK(added->get_id() != fix.first_id && added->get_id() != fix.second_id) ;
		BOOST_CHECK(by_old_id->get_id() != fix.first_id && by_old_id->get_id() != fix.second_id) ;
		BOOST_CHECK(added->get_id() != by_old_id->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE(undo_keeps_a_newer_record_with_the_same_text)
	{
		deleted_two fix ;
		fix.first->set_modified(misc_wrappers::date(2001, 2, 3)) ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		record_pointer newer = fix.add_other("one", "uno") ;
		const size_t newer_id = newer->get_id() ;
		deleter.undo() ;

		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		BOOST_CHECK(fix.mem->holds_record(newer)) ;
		BOOST_CHECK(fix.mem->holds_record(fix.first)) ;
		BOOST_CHECK_EQUAL(newer_id, newer->get_id()) ;
		BOOST_CHECK_EQUAL(fix.first_id, fix.first->get_id()) ;
		BOOST_CHECK_EQUAL(2001, fix.first->get_modified().wYear) ;
	}
	BOOST_AUTO_TEST_CASE(undo_puts_back_a_record_with_an_empty_translation)
	{
		deleted_two fix ;
		fix.first->set_trans(L"") ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;

		BOOST_CHECK_NO_THROW(deleter.undo()) ;
		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
	}
	BOOST_AUTO_TEST_CASE(undo_twice_adds_nothing)
	{
		deleted_two fix ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		deleter.undo() ;
		deleter.undo() ;

		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(fix.first_id, fix.first->get_id()) ;
		BOOST_CHECK_EQUAL(fix.second_id, fix.second->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE(undo_redo_undo_is_stable)
	{
		deleted_two fix ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		deleter.undo() ;
		deleter.redo() ;
		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
		deleter.undo() ;

		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(fix.first_id, fix.first->get_id()) ;
		BOOST_CHECK_EQUAL(fix.second_id, fix.second->get_id()) ;
	}
	BOOST_AUTO_TEST_CASE(restoring_an_id_that_another_record_has_gives_a_new_one)
	{
		deleted_two fix ;
		record_pointer twin(new record_local) ;
		twin->set_source(L"three") ;
		twin->set_trans(L"tres") ;
		twin->set_id(fix.first_id) ;

		fix.mem->restore_record(twin) ;

		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(fix.first_id, fix.first->get_id()) ;
		BOOST_CHECK(twin->get_id() != fix.first_id && twin->get_id() != fix.second_id) ;
	}
	// #136: a memory that was closed after the delete
	BOOST_AUTO_TEST_CASE(undo_and_redo_skip_a_closed_memory)
	{
		deleted_two fix ;
		memory_pointer closed = fix.model->add_memory() ;
		fix.add(closed, "three", "tres") ;
		// the closed memory's match comes first
		std::reverse(fix.matches.begin(), fix.matches.end()) ;
		ActionDeleteMatches deleter(fix.model, fix.matches) ;
		deleter.redo() ;
		fix.model->get_memories()->remove_memory_by_id(closed->get_id()) ;

		BOOST_CHECK(! deleter.locked_memory()) ;
		BOOST_CHECK_NO_THROW(deleter.undo()) ;
		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(0u, closed->size()) ;
		BOOST_CHECK_NO_THROW(deleter.redo()) ;
		BOOST_CHECK_EQUAL(0u, fix.mem->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
