#include "stdafx.h"
#include "action_delete_entry.h"
#include "memory_local.h"
#include "record_local.h"
#include "search_match.h"
#include "felix_factory.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE(TestDeleteEntryAction)

	namespace me = mem_engine ;

	me::record_pointer add_record(me::memory_pointer &mem, string source, string trans)
	{
		me::record_pointer rec(new me::record_local) ;
		rec->set_source(string2wstring(source)) ;
		rec->set_trans(string2wstring(trans)) ;
		mem->add_record(rec) ;
		return rec ;
	}

	BOOST_AUTO_TEST_CASE(instantiate)
	{
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		me::record_pointer rec = add_record(mem, "foo", "blarg") ;
		action::ActionDeleteEntry deleter(mem, rec) ;
		BOOST_CHECK_EQUAL(deleter.m_mem->size(), 1u) ;
	}
	BOOST_AUTO_TEST_CASE(add_and_delete_one_record)
	{
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		me::record_pointer rec = add_record(mem, "foo", "blarg") ;

		action::ActionDeleteEntry deleter(mem, rec) ;
		BOOST_CHECK_EQUAL(deleter.m_mem->size(), 1u) ;
		deleter.redo() ;
		BOOST_CHECK_EQUAL(deleter.m_mem->size(), 0u) ;
	}
	BOOST_AUTO_TEST_CASE(delete_and_undelete_one_record)
	{
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		me::record_pointer rec = add_record(mem, "foo", "blarg") ;

		action::ActionDeleteEntry deleter(mem, rec) ;
		deleter.redo() ;
		BOOST_CHECK_EQUAL(deleter.m_mem->size(), 0u) ;
		deleter.undo() ;
		BOOST_CHECK_EQUAL(deleter.m_mem->size(), 1u) ;
	}
	BOOST_AUTO_TEST_CASE(get_name)
	{
		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		me::record_pointer rec = add_record(mem, "foo", "blarg") ;

		action::ActionDeleteEntry deleter(mem, rec) ;
		BOOST_CHECK_EQUAL(deleter.name(), wstring(L"Delete Entry")) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// #124
BOOST_AUTO_TEST_SUITE(TestUndoDeleteEntryKeepsId)

	namespace me = mem_engine ;

	BOOST_AUTO_TEST_CASE(undo_gives_the_record_its_id_back)
	{
		me::memory_pointer mem = FelixFactory().make_memory() ;
		me::record_pointer rec(new me::record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		const size_t id = rec->get_id() ;

		action::ActionDeleteEntry deleter(mem, rec) ;
		deleter.redo() ;
		deleter.undo() ;
		BOOST_CHECK_EQUAL(id, rec->get_id()) ;
		deleter.redo() ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
		deleter.undo() ;
		BOOST_CHECK_EQUAL(1u, mem->size()) ;
		BOOST_CHECK_EQUAL(id, rec->get_id()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
