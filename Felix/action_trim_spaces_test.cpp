#include "stdafx.h"
#include "action_trim_spaces.h"
#include "action_strip_tags.h"
#include "record_local.h"
#include <boost/test/unit_test.hpp>
#include "felix_factory.h"

#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( TestTrimSpacesAction)

	namespace me = mem_engine ;
	using namespace app_props ;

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
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	action::ActionTrimSpaces trimmer(mem) ;
	BOOST_CHECK_EQUAL(trimmer.m_new->size(), 0u) ;
}

BOOST_AUTO_TEST_CASE(strip_one_record)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, " <b> foo </b> ", "blarg") ;

	action::ActionTrimSpaces trimmer(mem) ;
	trimmer.redo() ;
	me::record_pointer after = trimmer.m_new->get_record_at(0u) ;
	wstring expected = L"<b>foo</b>" ;
	BOOST_CHECK_EQUAL(expected, after->get_source_rich()) ;
}
BOOST_AUTO_TEST_CASE(strip_one_record_old_has_info)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, " <b> foo </b> ", "blarg") ;
	mem->get_memory_info()->set_field(L"PB Gargling") ;

	action::ActionTrimSpaces trimmer(mem) ;
	trimmer.redo() ;
	wstring actual = trimmer.m_old->get_memory_info()->get_field() ;
	wstring expected = L"PB Gargling" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE(strip_one_record_trans)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, " poop ", " <b> foo </b> ") ;

	action::ActionTrimSpaces trimmer(mem) ;
	trimmer.redo() ;
	me::record_pointer after = trimmer.m_new->get_record_at(0u) ;
	wstring expected = L"<b>foo</b>" ;
	BOOST_CHECK_EQUAL(expected, after->get_trans_rich()) ;
}
BOOST_AUTO_TEST_CASE(undo_strip_one_record)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, " <b> foo </b> ", "blarg") ;

	action::ActionTrimSpaces trimmer(mem) ;
	trimmer.redo() ;
	trimmer.undo() ;
	me::record_pointer after = trimmer.m_new->get_record_at(0u) ;
	wstring expected = L" <b> foo </b> " ;
	BOOST_CHECK_EQUAL(expected, after->get_source_rich()) ;
}
BOOST_AUTO_TEST_CASE(undo_trim_one_record_location)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, "<b>foo</b>", "blarg") ;
	mem->set_location("c:\\foo\\bar.ftm") ;

	action::ActionTrimSpaces stripper(mem) ;
	stripper.redo() ;
	stripper.undo() ;
	wstring actual = static_cast<LPCWSTR>(stripper.m_new->get_location()) ;
	wstring expected = L"c:\\foo\\bar.ftm" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE(undo_trim_one_record_location_new)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, "<b>foo</b>", "blarg") ;

	action::ActionTrimSpaces stripper(mem) ;
	stripper.redo() ;
	stripper.undo() ;
	wstring actual = static_cast<LPCWSTR>(stripper.m_new->get_location()) ;
	wstring expected = L"New" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE(undo_strip_field)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	add_record(mem, "<b>foo</b>", "blarg") ;
	mem->get_memory_info()->set_field(L"PB Gargling") ;

	action::ActionTrimSpaces trimmer(mem) ;
	trimmer.redo() ;
	trimmer.undo() ;
	wstring actual = trimmer.m_new->get_memory_info()->get_field() ;
	wstring expected = L"PB Gargling" ;
	BOOST_CHECK_EQUAL(expected, actual) ;
}
BOOST_AUTO_TEST_CASE(get_name)
{
	me::memory_pointer mem(new me::memory_local(get_props())) ;
	action::ActionTrimSpaces trimmer(mem) ;
	BOOST_CHECK_EQUAL(trimmer.name(), wstring(L"Trim Spaces")) ;
}
BOOST_AUTO_TEST_SUITE_END()

// #150: refilling a memory doesn't free the IDs of deleted records
BOOST_AUTO_TEST_SUITE( TestRefillKeepsUsedIds )

	namespace me = mem_engine ;
	using namespace app_props ;

	me::record_pointer add_one(me::memory_pointer mem, LPCWSTR source)
	{
		me::record_pointer rec(new me::record_local) ;
		rec->set_source(source) ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		return rec ;
	}
	// Records 1, 2 and 3, of which 3 is deleted
	struct one_deleted
	{
		me::memory_pointer mem ;
		me::record_pointer first ;
		me::record_pointer second ;
		size_t first_id ;
		size_t second_id ;
		size_t deleted_id ;

		one_deleted() : mem(new me::memory_local(get_props()))
		{
			first = add_one(mem, L" <b>one</b> ") ;
			second = add_one(mem, L" two ") ;
			me::record_pointer third = add_one(mem, L" three ") ;
			first_id = first->get_id() ;
			second_id = second->get_id() ;
			deleted_id = third->get_id() ;
			mem->erase(third) ;
		}
		void check_kept_ids()
		{
			BOOST_CHECK_EQUAL(first_id, first->get_id()) ;
			BOOST_CHECK_EQUAL(second_id, second->get_id()) ;
		}
		void check_new_id()
		{
			BOOST_CHECK(add_one(mem, L"new")->get_id() > deleted_id) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE(trim_spaces_does_not_free_a_deleted_id)
	{
		one_deleted fix ;
		action::ActionTrimSpaces trimmer(fix.mem) ;
		trimmer.redo() ;

		fix.check_kept_ids() ;
		fix.check_new_id() ;
	}
	BOOST_AUTO_TEST_CASE(undo_of_trim_spaces_does_not_free_a_deleted_id)
	{
		one_deleted fix ;
		action::ActionTrimSpaces trimmer(fix.mem) ;
		trimmer.redo() ;
		trimmer.undo() ;

		fix.check_kept_ids() ;
		fix.check_new_id() ;
	}
	BOOST_AUTO_TEST_CASE(trim_undo_redo_undo_keeps_ids)
	{
		one_deleted fix ;
		action::ActionTrimSpaces trimmer(fix.mem) ;
		trimmer.redo() ;
		trimmer.undo() ;
		trimmer.redo() ;
		fix.check_kept_ids() ;
		trimmer.undo() ;

		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		fix.check_kept_ids() ;
	}
	BOOST_AUTO_TEST_CASE(clear_does_not_free_used_ids)
	{
		one_deleted fix ;
		fix.mem->clear_memory() ;

		BOOST_CHECK(add_one(fix.mem, L"new")->get_id() > fix.deleted_id) ;
	}
	BOOST_AUTO_TEST_CASE(strip_tags_does_not_free_the_id_of_a_record_it_drops)
	{
		one_deleted fix ;
		me::record_pointer dropped = add_one(fix.mem, L"<b></b>") ;
		const size_t dropped_id = dropped->get_id() ;
		action::ActionStripTags stripper(fix.mem) ;
		stripper.redo() ;

		BOOST_CHECK_EQUAL(2u, fix.mem->size()) ;
		fix.check_kept_ids() ;
		me::record_pointer added = add_one(fix.mem, L"new") ;
		BOOST_CHECK(added->get_id() > dropped_id) ;

		stripper.undo() ;
		BOOST_CHECK_EQUAL(3u, fix.mem->size()) ;
		BOOST_CHECK_EQUAL(dropped_id, dropped->get_id()) ;
		BOOST_CHECK(add_one(fix.mem, L"newer")->get_id() > added->get_id()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
