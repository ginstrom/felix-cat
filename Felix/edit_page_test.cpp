/*!
	@brief Regression tests for Edit Mode on match pages and the review page:
	it must save to the records on the page, and check only their locks.
	(#83, #123)

	Some of these bugs read past the end of a list, which can crash, so those
	tests are in their own suites.
 */
#include "stdafx.h"

#ifdef UNIT_TEST

#include "data_converter.h"
#include "edit_page.h"
#include "element_wrapper_fake.h"
#include "fake_transport.h"
#include "felix_factory.h"
#include "Felix_properties.h"
#include "GlossaryWindowFrame.h"
#include "memory_local.h"
#include "memory_remote.h"
#include "MemoryWindowFrame.h"
#include "output_device_fake.h"
#include "record_local.h"
#include "view_state_concordance.h"
#include "view_state_match.h"
#include "view_state_new.h"
#include "view_state_review.h"
#include "ViewCollectionWalker.h"
#include "view_state_test_utils.h"
#include <atlsafe.h>
#include <boost/regex.hpp>

#include <boost/test/unit_test.hpp>

namespace
{
	using namespace mem_engine ;

	element_wrapper_ptr page_element(const wstring &tag, const wstring &id, const wstring &text)
	{
		element_wrapper_fake *element = new element_wrapper_fake ;
		element->m_tag = tag ;
		element->m_id = id ;
		element->m_inner_text = text ;
		return element_wrapper_ptr(element) ;
	}

	// Reads the page that the state drew, and runs the real code on it.
	struct page_view_fake : public view_interface_fake
	{
		element_list m_elements ;

		void set_text(const wstring text)
		{
			view_interface_fake::set_text(text) ;
			m_elements.clear() ;
			boost::wsregex_iterator it(text.begin(), text.end(), with_id()), end ;
			size_t cell_end = 0 ;
			// A glossary match's hidden details, and where they end. Their cells have
			// no ID, so what's in them is added here.
			element_wrapper_ptr details ;
			size_t details_end = 0 ;
			for ( ; it != end ; ++it)
			{
				const size_t pos = static_cast<size_t>(it->position()) ;
				if (pos < cell_end)
				{
					continue ;	// it's inside a cell, so it's added below
				}
				if (pos >= details_end)
				{
					details.reset() ;
				}
				const wstring tag = (*it)[1] ;
				const wstring id = (*it)[2] ;
				wstring contents = (*it)[3] ;
				if (tag == L"td")
				{
					// cells can have tags in them
					const size_t start = (*it).position(3) ;
					contents = text.substr(start, text.find(L"</td>", start) - start) ;
					cell_end = start + contents.size() ;
				}
				element_wrapper_ptr element = page_element(tag, id, contents) ;
				static_cast<element_wrapper_fake *>(element.get())->m_parent = details ;
				m_elements.push_back(element) ;
				if (! details && id.find(L"item_") == 0)
				{
					details = element ;
					details_end = find_end(text, tag, pos) ;
				}
			}
			update_nested() ;
		}
		// Where the element that starts at `start` ends, allowing for others like it inside
		static size_t find_end(const wstring &text, const wstring &tag, size_t start)
		{
			const boost::wregex tags(L"<(/?)" + tag + L"\\b", boost::regex::icase) ;
			size_t depth = 0 ;
			boost::wsregex_iterator it(text.begin() + start, text.end(), tags), end ;
			for ( ; it != end ; ++it)
			{
				if ((*it)[1].length() == 0)
				{
					++depth ;
				}
				else if (--depth == 0)
				{
					return start + static_cast<size_t>(it->position()) ;
				}
			}
			return text.size() ;
		}
		static const boost::wregex &with_id()
		{
			static const boost::wregex pattern(L"<(\\w+)[^>]*\\sid=\"([^\"]*)\"[^>]*>([^<]*)") ;
			return pattern ;
		}
		static element_wrapper_ptr parent_of(element_wrapper_ptr element)
		{
			return static_cast<element_wrapper_fake *>(element.get())->m_parent ;
		}
		// Inside a cell or the glossary details
		static bool is_nested(element_wrapper_ptr element)
		{
			return parent_of(element) != NULL ;
		}
		static bool is_in_cell(element_wrapper_ptr element)
		{
			return is_nested(element) && parent_of(element)->get_tag() == L"td" ;
		}
		// Finds the tags that are now inside the cells
		void update_nested()
		{
			element_list updated ;
			FOREACH(element_wrapper_ptr element, m_elements)
			{
				if (is_in_cell(element))
				{
					continue ;
				}
				updated.push_back(element) ;
				if (element->get_tag() != L"td")
				{
					continue ;
				}
				const wstring text = element->get_inner_text() ;
				boost::wsregex_iterator it(text.begin(), text.end(), with_id()), end ;
				for ( ; it != end ; ++it)
				{
					element_wrapper_ptr nested = page_element((*it)[1], (*it)[2], (*it)[3]) ;
					static_cast<element_wrapper_fake *>(nested.get())->m_parent = element ;
					updated.push_back(nested) ;
				}
			}
			m_elements.swap(updated) ;
		}
		void handle_enter_edit_mode_match(const edit_page &page)
		{
			view_interface_fake::handle_enter_edit_mode_match(page) ;
			fill_edit_page(m_elements, page) ;
			update_nested() ;
			m_is_edit_mode = true ;
		}
		void fill_page(const edit_page &page)
		{
			view_interface_fake::fill_page(page) ;
			fill_edit_page(m_elements, page) ;
			update_nested() ;
		}
		void handle_enter_edit_mode_concordance(felix_query *matches)
		{
			view_interface_fake::handle_enter_edit_mode_concordance(matches) ;
			fill_edit_page(m_elements, make_rows_page(matches)) ;
			update_nested() ;
			m_is_edit_mode = true ;
		}
		bool handle_leave_edit_mode_concordance(MemoryControllerType memories, felix_query *matches)
		{
			view_interface_fake::handle_leave_edit_mode_concordance(memories, matches) ;
			// like the real one, which then shows that every record was deleted
			if (memories->empty())
			{
				return false ;
			}
			return save_rows(memories, matches) ;
		}
		bool save_rows(MemoryControllerType memories, felix_query *matches)
		{
			if (matches->empty())
			{
				return false ;
			}
			update_nested() ;
			save_rows_page(m_elements, memories->get_memories(), matches) ;
			return ! matches->empty() ;
		}
		void handle_leave_edit_mode_match(const edit_page &page)
		{
			view_interface_fake::handle_leave_edit_mode_match(page) ;
			m_is_edit_mode = false ;
			update_nested() ;
			save_edit_page(m_elements, page) ;
		}

		// The nth element with this ID that isn't inside a cell
		element_wrapper_ptr get(const wstring &id, size_t n = 0)
		{
			FOREACH(element_wrapper_ptr element, m_elements)
			{
				if (element->get_id() == id && ! is_nested(element) && n-- == 0)
				{
					return element ;
				}
			}
			BOOST_FAIL("not on the page: " + string2string(id)) ;
			return element_wrapper_ptr() ;
		}
		size_t count(const wstring &id)
		{
			size_t n = 0 ;
			FOREACH(element_wrapper_ptr element, m_elements)
			{
				n += element->get_id() == id && ! is_nested(element) ? 1 : 0 ;
			}
			return n ;
		}
		void type(const wstring &id, const wstring &text, size_t n = 0)
		{
			get(id, n)->set_inner_text(text) ;
		}
	} ;

	// Like the real lookup, this updates the text that the page shows.
	struct page_listener_fake : public WindowListenerFake
	{
		void redo_lookup(search_match_ptr match, bool do_gloss)
		{
			WindowListenerFake::redo_lookup(match, do_gloss) ;
			match->set_values_to_record() ;
		}
	} ;

	// Three records, each in its own memory. The first two can be matches.
	template<class STATE>
	struct page_fixture
	{
		STATE state ;
		view_state_obj vso ;
		page_view_fake view ;
		page_listener_fake listener ;
		translation_match_query matches ;
		std::vector<memory_pointer> mems ;
		std::vector<record_pointer> recs ;
		std::vector<search_match_ptr> found ;
		const int old_setting ;

		page_fixture() : vso(&state),
			old_setting(app_props::get_props()->m_view_props.m_data.m_single_screen_matches)
		{
			state.set_view(&view) ;
			state.set_window_listener(&listener) ;
			state.set_search_matches(&matches) ;
			matches.set_query(L"lookup") ;
			const wstring names[] = { L"first", L"second", L"third" } ;
			for (size_t i = 0 ; i < 3 ; ++i)
			{
				mems.push_back(i == 0 ? vso.mem : vso.model->add_memory()) ;
				record_pointer rec(new record_local) ;
				rec->set_source(names[i] + L" source") ;
				rec->set_trans(names[i] + L" trans") ;
				mems[i]->add_record(rec) ;
				recs.push_back(rec) ;
				search_match_ptr match(new search_match(rec)) ;
				match->set_values_to_record() ;
				match->set_memory_id(mems[i]->get_id()) ;
				match->set_base_score(i == 0 ? 1.0 : 0.96) ;
				found.push_back(match) ;
			}
			listener.review_match = found[2] ;
			set_all_on_page(false) ;
		}
		~page_fixture()
		{
			app_props::get_props()->m_view_props.m_data.m_single_screen_matches = old_setting ;
		}
		// The setting can be read in two ways
		void set_all_on_page(bool setting)
		{
			listener.m_is_single_page = setting ;
			app_props::get_props()->m_view_props.m_data.m_single_screen_matches = setting ;
		}
		// Uses the first `num` records as the matches
		void look_up(size_t num, size_t current = 0)
		{
			matches.set_matches(edit_page::match_list(found.begin(), found.begin() + num)) ;
			matches.set_current(current) ;
		}
		void show()
		{
			state.show_content() ;
		}
		// Pages can mark the differences between the query and the match.
		// The marks must never be saved.
		void mark_up()
		{
			for (size_t i = 0 ; i < found.size() ; ++i)
			{
				found[i]->get_markup()->SetSource(L"marked source") ;
				found[i]->get_markup()->SetTrans(L"marked trans") ;
			}
		}
		void enter()
		{
			BOOST_REQUIRE(! view.m_is_edit_mode) ;
			state.handle_toggle_edit_mode() ;
			BOOST_REQUIRE(view.m_is_edit_mode) ;
		}
		void leave()
		{
			BOOST_REQUIRE(view.m_is_edit_mode) ;
			state.handle_toggle_edit_mode() ;
			BOOST_REQUIRE(! view.m_is_edit_mode) ;
		}
		void check(size_t i, const string &source, const string &trans)
		{
			BOOST_CHECK_EQUAL(source, string2string(recs[i]->get_source_rich())) ;
			BOOST_CHECK_EQUAL(trans, string2string(recs[i]->get_trans_rich())) ;
		}
		void check_unchanged(size_t i)
		{
			const string names[] = { "first", "second", "third" } ;
			check(i, names[i] + " source", names[i] + " trans") ;
		}
		void check_on_page(size_t n, const string &source, const string &trans)
		{
			BOOST_CHECK_EQUAL(source, string2string(view.get(L"source", n)->get_inner_text())) ;
			BOOST_CHECK_EQUAL(trans, string2string(view.get(L"trans", n)->get_inner_text())) ;
		}
		bool can_enter()
		{
			state.handle_toggle_edit_mode() ;
			return view.m_is_edit_mode ;
		}
		// The view that the state draws in
		page_view_fake &shown()
		{
			return view ;
		}
	} ;

	typedef page_fixture<ViewStateMatchMain> match_fixture ;
	typedef page_fixture<ViewStateReview> review_fixture ;
}

// One match is shown at a time.
BOOST_AUTO_TEST_SUITE( TestEditPageOneMatch )

	// All four pages have a row numbered 0, even for the second match.
	void check_second_match(bool is_perfect, bool is_short, bool is_typed, bool is_first_locked)
	{
		match_fixture fix ;
		fix.found[1]->set_base_score(is_perfect ? 1.0 : 0.96) ;
		fix.listener.m_is_short_format = is_short ;
		fix.look_up(2, 1) ;
		if (is_first_locked)
		{
			fix.mems[0]->set_locked_on() ;
		}
		fix.show() ;
		BOOST_REQUIRE_EQUAL(1u, fix.view.count(L"0")) ;
		BOOST_REQUIRE_EQUAL(0u, fix.view.count(L"1")) ;
		BOOST_REQUIRE_EQUAL(is_perfect ? 0u : 1u, fix.view.count(L"query")) ;

		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		if (is_typed)
		{
			fix.view.type(L"trans", L"second trans TYPED") ;
		}
		fix.leave() ;

		fix.check_unchanged(0) ;
		fix.check(1, "second source", is_typed ? "second trans TYPED" : "second trans") ;
		BOOST_CHECK_EQUAL(2u, fix.matches.size()) ;
		fix.check_on_page(0, "second source", is_typed ? "second trans TYPED" : "second trans") ;
	}
	BOOST_AUTO_TEST_CASE( fuzzy_nothing_typed ) { check_second_match(false, true, false, false) ; }
	BOOST_AUTO_TEST_CASE( fuzzy_typed ) { check_second_match(false, true, true, false) ; }
	BOOST_AUTO_TEST_CASE( fuzzy_full_typed ) { check_second_match(false, false, true, false) ; }
	BOOST_AUTO_TEST_CASE( perfect_typed ) { check_second_match(true, true, true, false) ; }
	BOOST_AUTO_TEST_CASE( perfect_full_typed ) { check_second_match(true, false, true, false) ; }
	BOOST_AUTO_TEST_CASE( first_locked_nothing_typed ) { check_second_match(false, true, false, true) ; }
	BOOST_AUTO_TEST_CASE( first_locked_typed ) { check_second_match(false, true, true, true) ; }

	BOOST_AUTO_TEST_CASE( first_match )
	{
		match_fixture fix ;
		fix.look_up(2) ;
		fix.mems[1]->set_locked_on() ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"source", L"typed source") ;
		fix.view.type(L"trans", L"typed trans") ;
		fix.leave() ;
		fix.check(0, "typed source", "typed trans") ;
		fix.check_unchanged(1) ;
	}
	BOOST_AUTO_TEST_CASE( locked_shown_match_is_refused )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.mems[1]->set_locked_on() ;
		fix.show() ;
		BOOST_CHECK(! fix.can_enter()) ;
	}
	BOOST_AUTO_TEST_CASE( locked_during_edit_mode )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.mems[1]->set_locked_on() ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
	}

	// Some commands (such as adding a match to the glossary) change the
	// current match, but don't redraw the page.
	BOOST_AUTO_TEST_CASE( current_match_changed_before_edit_mode )
	{
		match_fixture fix ;
		fix.look_up(2, 0) ;
		fix.mems[1]->set_locked_on() ;
		fix.show() ;
		fix.state.get_specified_record(1) ;
		fix.enter() ;
		fix.check_on_page(0, "first source", "first trans") ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check(0, "first source", "typed") ;
		fix.check_unchanged(1) ;
	}
	BOOST_AUTO_TEST_CASE( current_match_changed_during_edit_mode )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.mems[0]->set_locked_on() ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.state.get_specified_record(0) ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
	}
	BOOST_AUTO_TEST_CASE( shown_match_is_locked_but_current_is_not )
	{
		match_fixture fix ;
		fix.look_up(2, 0) ;
		fix.mems[0]->set_locked_on() ;
		fix.show() ;
		fix.state.get_specified_record(1) ;
		BOOST_CHECK(! fix.can_enter()) ;
	}

	// A lookup, or the Next link, redraws the page during Edit Mode.
	BOOST_AUTO_TEST_CASE( page_redrawn_during_edit_mode )
	{
		match_fixture fix ;
		fix.look_up(2, 0) ;
		fix.show() ;
		fix.enter() ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.mems[0]->set_locked_on() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
	}

	BOOST_AUTO_TEST_CASE( lookup_text )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.enter() ;
		BOOST_CHECK_EQUAL("lookup", string2string(fix.view.get(L"query")->get_inner_text())) ;
		fix.view.type(L"query", L"new lookup") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("new lookup", string2string(fix.matches.get_query_rich())) ;
	}

	BOOST_AUTO_TEST_CASE( marks_are_not_saved )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.mark_up() ;
		fix.show() ;
		fix.check_on_page(0, "marked source", "marked trans") ;
		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
	}

	// The standard pages number the row 0, but a user's own page might not.
	BOOST_AUTO_TEST_CASE( row_number_means_nothing )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.mark_up() ;
		fix.show() ;
		static_cast<element_wrapper_fake *>(fix.view.get(L"0").get())->m_id = L"1" ;
		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
	}

	// A record that was already empty is removed from the matches.
	BOOST_AUTO_TEST_CASE( empty_shown_record_is_removed )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.recs[1]->set_trans(L"") ;
		fix.enter() ;
		fix.leave() ;
		BOOST_REQUIRE_EQUAL(1u, fix.matches.size()) ;
		BOOST_CHECK(fix.matches.at(0) == fix.found[0]) ;
		fix.check_unchanged(0) ;
	}
	BOOST_AUTO_TEST_CASE( other_empty_record_is_kept )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.recs[0]->set_trans(L"") ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL(2u, fix.matches.size()) ;
		fix.check(0, "first source", "") ;
		fix.check_unchanged(1) ;
	}

	BOOST_AUTO_TEST_CASE( no_matches )
	{
		for (int all = 0 ; all < 2 ; ++all)
		{
			match_fixture fix ;
			fix.set_all_on_page(all == 1) ;
			fix.look_up(0) ;
			fix.show() ;
			fix.mems[0]->set_locked_on() ;
			fix.enter() ;
			fix.view.type(L"query", L"new lookup") ;
			fix.leave() ;
			BOOST_CHECK_EQUAL("new lookup", string2string(fix.matches.get_query_rich())) ;
			fix.check_unchanged(0) ;
		}
	}
	// The old page's match must not be used after the matches have gone.
	BOOST_AUTO_TEST_CASE( matches_cleared_after_page_was_drawn )
	{
		match_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.mems[0]->set_locked_on() ;
		fix.look_up(0) ;
		BOOST_CHECK(fix.state.get_edit_page().m_matches.empty()) ;
		BOOST_CHECK(fix.state.get_editable_memories().empty()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// All the matches are on one page.
BOOST_AUTO_TEST_SUITE( TestEditPageAllMatches )

	void check_each_row(bool is_one_at_a_time_now)
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(3, 1) ;
		fix.show() ;
		fix.set_all_on_page(! is_one_at_a_time_now) ;
		fix.enter() ;
		fix.check_on_page(0, "first source", "first trans") ;
		fix.check_on_page(1, "second source", "second trans") ;
		fix.check_on_page(2, "third source", "third trans") ;
		fix.view.type(L"trans", L"typed 1", 0) ;
		fix.view.type(L"trans", L"typed 3", 2) ;
		fix.leave() ;
		fix.check(0, "first source", "typed 1") ;
		fix.check_unchanged(1) ;
		fix.check(2, "third source", "typed 3") ;
		BOOST_CHECK_EQUAL(3u, fix.matches.size()) ;
	}
	BOOST_AUTO_TEST_CASE( each_row_has_its_own_match ) { check_each_row(false) ; }

	// Changing this setting doesn't redraw the page.
	BOOST_AUTO_TEST_CASE( setting_turned_off_after_drawing ) { check_each_row(true) ; }
	BOOST_AUTO_TEST_CASE( setting_turned_off_still_checks_every_lock )
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2) ;
		fix.show() ;
		fix.set_all_on_page(false) ;
		fix.mems[1]->set_locked_on() ;
		BOOST_CHECK(! fix.can_enter()) ;
	}
	BOOST_AUTO_TEST_CASE( setting_turned_on_after_drawing )
	{
		match_fixture fix ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.set_all_on_page(true) ;
		fix.mems[0]->set_locked_on() ;
		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
	}

	BOOST_AUTO_TEST_CASE( marks_are_not_saved )
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(3, 1) ;
		fix.mark_up() ;
		fix.show() ;
		fix.check_on_page(2, "marked source", "marked trans") ;
		fix.enter() ;
		fix.check_on_page(0, "first source", "first trans") ;
		fix.check_on_page(1, "second source", "second trans") ;
		fix.check_on_page(2, "third source", "third trans") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
		fix.check_unchanged(2) ;
	}

	BOOST_AUTO_TEST_CASE( empty_records_are_removed )
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(3) ;
		fix.show() ;
		fix.recs[0]->set_trans(L"") ;
		fix.recs[2]->set_trans(L"") ;
		fix.enter() ;
		fix.leave() ;
		BOOST_REQUIRE_EQUAL(1u, fix.matches.size()) ;
		BOOST_CHECK(fix.matches.at(0) == fix.found[1]) ;
		fix.check_unchanged(1) ;
	}

	BOOST_AUTO_TEST_CASE( lookup_text )
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"query", L"new lookup", 1) ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("new lookup", string2string(fix.matches.get_query_rich())) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Review edits the record in review, whatever the last lookup found.
BOOST_AUTO_TEST_SUITE( TestEditPageReview )

	void check_review(size_t num_matches, size_t current, bool all_on_page, bool is_short, bool is_typed,
		bool are_matches_locked = false)
	{
		review_fixture fix ;
		fix.set_all_on_page(all_on_page) ;
		fix.listener.m_is_short_format = is_short ;
		fix.look_up(num_matches, current) ;
		if (are_matches_locked)
		{
			fix.mems[0]->set_locked_on() ;
			fix.mems[1]->set_locked_on() ;
		}
		fix.show() ;
		BOOST_REQUIRE_EQUAL(1u, fix.view.count(L"0")) ;

		fix.enter() ;
		fix.check_on_page(0, "third source", "third trans") ;
		if (is_typed)
		{
			fix.view.type(L"trans", L"typed") ;
		}
		fix.leave() ;

		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
		fix.check(2, "third source", is_typed ? "typed" : "third trans") ;
		fix.check_on_page(0, "third source", is_typed ? "typed" : "third trans") ;
		BOOST_CHECK_EQUAL(num_matches, fix.matches.size()) ;
		BOOST_CHECK_EQUAL("lookup", string2string(fix.matches.get_query_rich())) ;
	}
	BOOST_AUTO_TEST_CASE( one_match ) { check_review(1, 0, false, true, true) ; }
	BOOST_AUTO_TEST_CASE( one_match_all_on_page ) { check_review(1, 0, true, true, true) ; }
	BOOST_AUTO_TEST_CASE( second_match_current ) { check_review(2, 1, false, true, true) ; }
	BOOST_AUTO_TEST_CASE( second_match_current_nothing_typed ) { check_review(2, 1, false, true, false) ; }
	BOOST_AUTO_TEST_CASE( two_matches_all_on_page ) { check_review(2, 1, true, true, true) ; }
	BOOST_AUTO_TEST_CASE( full_page ) { check_review(2, 1, false, false, true) ; }
	BOOST_AUTO_TEST_CASE( matches_locked ) { check_review(2, 1, false, true, true, true) ; }
	BOOST_AUTO_TEST_CASE( matches_locked_all_on_page ) { check_review(2, 1, true, true, true, true) ; }

	// Review used to check the matches too, because it could change them.
	BOOST_AUTO_TEST_CASE( only_review_record_is_checked )
	{
		review_fixture fix ;
		fix.look_up(2) ;
		fix.show() ;
		fix.mems[2]->set_locked_on() ;
		BOOST_CHECK(! fix.can_enter()) ;
		const std::vector<memory_pointer> mems = fix.state.get_editable_memories() ;
		BOOST_REQUIRE_EQUAL(1u, mems.size()) ;
		BOOST_CHECK(mems[0] == fix.mems[2]) ;
	}

	BOOST_AUTO_TEST_CASE( matches_are_never_removed )
	{
		review_fixture fix ;
		fix.look_up(3, 2) ;	// the record in review is also the current match
		fix.show() ;
		fix.recs[0]->set_trans(L"") ;
		fix.recs[2]->set_trans(L"") ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL(3u, fix.matches.size()) ;
	}

	// The standard review pages don't show the lookup, but a user's own page might.
	BOOST_AUTO_TEST_CASE( lookup_text_is_not_changed )
	{
		review_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.view.m_elements.push_back(page_element(L"td", L"query", L"on the page")) ;
		fix.enter() ;
		BOOST_CHECK_EQUAL("on the page", string2string(fix.view.get(L"query")->get_inner_text())) ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("lookup", string2string(fix.matches.get_query_rich())) ;
		fix.check_unchanged(2) ;
	}

BOOST_AUTO_TEST_SUITE_END()

namespace
{
	void check_review_without_matches(bool all_on_page)
	{
		review_fixture fix ;
		fix.set_all_on_page(all_on_page) ;
		fix.look_up(0) ;
		fix.show() ;
		fix.enter() ;
		fix.check_on_page(0, "third source", "third trans") ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check(2, "third source", "typed") ;
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
	}

	// The row's fields must not be saved anywhere.
	void check_bad_row(const wstring &row)
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.view.m_elements.push_back(page_element(L"tr", row, L"")) ;
		fix.view.m_elements.push_back(page_element(L"td", L"trans", L"wrong")) ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
		BOOST_CHECK_EQUAL(2u, fix.matches.size()) ;
	}
	// Nor may they be filled with another record's text.
	void check_bad_row_is_not_filled(const wstring &row)
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2) ;
		fix.show() ;
		fix.view.m_elements.push_back(page_element(L"tr", row, L"")) ;
		fix.view.m_elements.push_back(page_element(L"td", L"trans", L"as drawn")) ;
		fix.enter() ;
		fix.check_on_page(1, "second source", "second trans") ;
		BOOST_CHECK_EQUAL("as drawn", string2string(fix.view.get(L"trans", 2)->get_inner_text())) ;
	}
}

// These read past the end of the list of matches.
BOOST_AUTO_TEST_SUITE( TestEditPageReviewNoMatches )
	BOOST_AUTO_TEST_CASE( leave ) { check_review_without_matches(false) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageReviewNoMatchesAllOnPage )
	BOOST_AUTO_TEST_CASE( enter ) { check_review_without_matches(true) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageRowPastEnd )
	BOOST_AUTO_TEST_CASE( save ) { check_bad_row(L"2") ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageFillRowPastEnd )
	BOOST_AUTO_TEST_CASE( fill ) { check_bad_row_is_not_filled(L"2") ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageNegativeRow )
	BOOST_AUTO_TEST_CASE( save ) { check_bad_row(L"-1") ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageHugeRow )
	BOOST_AUTO_TEST_CASE( save ) { check_bad_row(L"99999999999") ; }
	BOOST_AUTO_TEST_CASE( fill ) { check_bad_row_is_not_filled(L"99999999999") ; }
BOOST_AUTO_TEST_SUITE_END()

// Fields before the first row don't belong to any match.
BOOST_AUTO_TEST_SUITE( TestEditPageFieldBeforeRows )

	BOOST_AUTO_TEST_CASE( is_ignored )
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.view.m_elements.insert(fix.view.m_elements.begin(), page_element(L"td", L"context", L"as drawn")) ;
		fix.enter() ;
		BOOST_CHECK_EQUAL("as drawn", string2string(fix.view.get(L"context")->get_inner_text())) ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("", string2string(fix.recs[0]->get_context_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(fix.recs[1]->get_context_rich())) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Another view can draw over the page, and in compact view the main page isn't
// drawn. Edit Mode must not use a page that's out of date.
namespace
{
	// The match view and review share one page, as they do in the memory window.
	struct shared_page_fixture : public match_fixture
	{
		ViewStateReview review ;

		shared_page_fixture()
		{
			review.set_view(&view) ;
			review.set_window_listener(&listener) ;
			review.set_model(vso.model) ;
			review.set_search_matches(&matches) ;
		}
		// What a lookup in compact view does: the main page isn't drawn
		void look_up_undrawn(size_t i)
		{
			matches.set_matches(edit_page::match_list(1, found[i])) ;
		}
	} ;

	bool said(const WindowListenerFake &listener, int id)
	{
		return std::find(listener.m_feedback_int.begin(), listener.m_feedback_int.end(), id)
			!= listener.m_feedback_int.end() ;
	}

	// The edits were dropped: nothing changed, and the last message says why.
	template<class FIXTURE>
	void check_dropped(FIXTURE &fix, int message)
	{
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
		fix.check_unchanged(2) ;
		BOOST_REQUIRE(! fix.listener.m_feedback_int.empty()) ;
		BOOST_CHECK_EQUAL(message, fix.listener.m_feedback_int.back()) ;
		BOOST_CHECK(! said(fix.listener, IDS_LEFT_EDIT_MODE)) ;
	}
}

BOOST_AUTO_TEST_SUITE( TestEditPageOutOfDate )

	// A match is drawn, then the record in review. Then a lookup in compact view
	// finds another match, and the main page isn't drawn.
	void check_review_drawn_over_match(bool is_typed, bool is_short, bool is_first_locked = false)
	{
		shared_page_fixture fix ;
		fix.listener.m_is_short_format = is_short ;
		fix.recs[2]->set_validated_on() ;
		fix.recs[2]->set_reliability(5) ;
		fix.look_up(1) ;
		fix.show() ;
		fix.review.show_content() ;
		fix.look_up_undrawn(1) ;
		if (is_first_locked)	// it's not on the new page, so it doesn't matter
		{
			fix.mems[0]->set_locked_on() ;
		}

		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		if (is_typed)
		{
			fix.view.type(L"trans", L"typed") ;
		}
		fix.leave() ;

		fix.check_unchanged(0) ;
		fix.check(1, "second source", is_typed ? "typed" : "second trans") ;
		fix.check_unchanged(2) ;
		for (size_t i = 0 ; i < 2 ; ++i)
		{
			BOOST_CHECK(! fix.recs[i]->is_validated()) ;
			BOOST_CHECK_EQUAL(0u, fix.recs[i]->get_reliability()) ;
		}
	}
	BOOST_AUTO_TEST_CASE( review_drawn_over_match ) { check_review_drawn_over_match(false, false) ; }
	BOOST_AUTO_TEST_CASE( review_drawn_over_match_typed ) { check_review_drawn_over_match(true, true) ; }
	BOOST_AUTO_TEST_CASE( old_match_locked ) { check_review_drawn_over_match(true, true, true) ; }

	BOOST_AUTO_TEST_CASE( locked_match_on_new_page_is_refused )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.review.show_content() ;
		fix.look_up_undrawn(1) ;
		fix.mems[1]->set_locked_on() ;
		BOOST_CHECK(! fix.can_enter()) ;
		BOOST_CHECK_EQUAL(IDS_MEMORY_LOCKED, fix.listener.m_feedback_int.back()) ;
	}
	BOOST_AUTO_TEST_CASE( match_drawn_over_review )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.review.show_content() ;
		fix.show() ;
		BOOST_REQUIRE(! fix.view.m_is_edit_mode) ;
		fix.review.handle_toggle_edit_mode() ;
		BOOST_REQUIRE(fix.view.m_is_edit_mode) ;
		BOOST_CHECK(fix.view.m_text.find(L"Review Translation") != wstring::npos) ;
		fix.check_on_page(0, "third source", "third trans") ;
	}
	BOOST_AUTO_TEST_CASE( never_drawn )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.view.set_text(L"another view's page") ;
		fix.enter() ;
		fix.check_on_page(0, "first source", "first trans") ;
	}

	BOOST_AUTO_TEST_CASE( new_matches_not_drawn )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.look_up_undrawn(1) ;
		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
	}
	// Text typed on the old page used to be lost, with no message.
	BOOST_AUTO_TEST_CASE( no_matches_not_drawn )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.look_up(0) ;
		fix.enter() ;
		BOOST_CHECK_EQUAL(0u, fix.view.count(L"trans")) ;
		BOOST_CHECK_EQUAL(1u, fix.view.count(L"query")) ;
	}
	BOOST_AUTO_TEST_CASE( first_matches_not_drawn )
	{
		shared_page_fixture fix ;
		fix.look_up(0) ;
		fix.show() ;
		fix.look_up(1) ;
		fix.enter() ;
		BOOST_REQUIRE_EQUAL(1u, fix.view.count(L"trans")) ;
		fix.check_on_page(0, "first source", "first trans") ;
	}
	BOOST_AUTO_TEST_CASE( extra_match_not_drawn )
	{
		shared_page_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2) ;
		fix.show() ;
		fix.look_up(3) ;
		fix.enter() ;
		BOOST_REQUIRE_EQUAL(3u, fix.view.count(L"trans")) ;
		fix.check_on_page(2, "third source", "third trans") ;
	}
	BOOST_AUTO_TEST_CASE( review_record_not_drawn )
	{
		review_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.listener.review_match = fix.found[1] ;
		fix.enter() ;
		fix.check_on_page(0, "second source", "second trans") ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check(1, "second source", "typed") ;
		fix.check_unchanged(2) ;
	}
	// Edit Mode fills in the text, but the rest would come from the old record's page.
	BOOST_AUTO_TEST_CASE( old_review_record_is_not_copied )
	{
		review_fixture fix ;
		fix.listener.m_is_short_format = false ;
		fix.recs[2]->set_validated_on() ;
		fix.recs[2]->set_reliability(5) ;
		fix.look_up(1) ;
		fix.show() ;
		fix.listener.review_match = fix.found[1] ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check(1, "second source", "typed") ;
		BOOST_CHECK(! fix.recs[1]->is_validated()) ;
		BOOST_CHECK_EQUAL(0u, fix.recs[1]->get_reliability()) ;
		fix.check_unchanged(2) ;
	}

	// If the page goes out of date during Edit Mode, the edits are dropped.
	BOOST_AUTO_TEST_CASE( review_drawn_during_edit_mode )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.review.show_content() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		check_dropped(fix, IDS_NO_MATCHES) ;
		fix.check_on_page(0, "first source", "first trans") ;
	}
	BOOST_AUTO_TEST_CASE( match_drawn_during_review_edit_mode )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.review.show_content() ;
		fix.review.handle_toggle_edit_mode() ;
		fix.show() ;
		fix.view.type(L"trans", L"typed") ;
		fix.review.handle_toggle_edit_mode() ;
		BOOST_CHECK(! fix.view.m_is_edit_mode) ;
		check_dropped(fix, IDS_NO_MATCHES) ;
		fix.check_on_page(0, "third source", "third trans") ;
	}
	BOOST_AUTO_TEST_CASE( review_record_changed_during_edit_mode )
	{
		review_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.listener.review_match = fix.found[1] ;
		fix.leave() ;
		check_dropped(fix, IDS_NO_MATCHES) ;
		fix.check_on_page(0, "second source", "second trans") ;
	}
	BOOST_AUTO_TEST_CASE( new_matches_during_edit_mode )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.found[0]->set_base_score(0.96) ;	// so the page has the lookup text
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.view.type(L"query", L"typed lookup") ;
		fix.look_up_undrawn(1) ;
		fix.leave() ;
		check_dropped(fix, IDS_NO_MATCHES) ;
		BOOST_CHECK_EQUAL("lookup", string2string(fix.matches.get_query_rich())) ;
		fix.check_on_page(0, "second source", "second trans") ;
	}
	BOOST_AUTO_TEST_CASE( locked_during_edit_mode )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.mems[0]->set_locked_on() ;
		fix.leave() ;
		check_dropped(fix, IDS_MEMORY_LOCKED) ;
	}

	// Normal use: a page that's up to date isn't drawn again.
	BOOST_AUTO_TEST_CASE( page_up_to_date )
	{
		for (int all = 0 ; all < 2 ; ++all)
		{
			shared_page_fixture fix ;
			fix.set_all_on_page(all == 1) ;
			fix.look_up(2, 1) ;
			fix.show() ;
			const size_t page_id = fix.view.get_page_id() ;
			BOOST_CHECK(! fix.state.is_page_out_of_date()) ;
			fix.enter() ;
			BOOST_CHECK_EQUAL(page_id, fix.view.get_page_id()) ;
			fix.leave() ;
			BOOST_CHECK(said(fix.listener, IDS_LEFT_EDIT_MODE)) ;
			BOOST_CHECK(! said(fix.listener, IDS_NO_MATCHES)) ;
		}
		review_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		const size_t page_id = fix.view.get_page_id() ;
		fix.enter() ;
		BOOST_CHECK_EQUAL(page_id, fix.view.get_page_id()) ;
		fix.leave() ;
		BOOST_CHECK(said(fix.listener, IDS_LEFT_EDIT_MODE)) ;
	}
	// The memory window draws some review pages itself.
	BOOST_AUTO_TEST_CASE( review_page_drawn_by_window )
	{
		shared_page_fixture fix ;
		fix.look_up(1) ;
		fix.review.show_content() ;
		const wstring page = fix.view.m_text ;
		fix.show() ;
		fix.view.set_text(page) ;
		BOOST_CHECK(fix.review.is_page_out_of_date()) ;
		fix.review.set_drawn() ;
		BOOST_CHECK(! fix.review.is_page_out_of_date()) ;
		BOOST_CHECK(fix.state.is_page_out_of_date()) ;
	}
	BOOST_AUTO_TEST_CASE( another_review_record_drawn_by_window )
	{
		review_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.listener.review_match = fix.found[1] ;
		fix.view.set_text(L"the second record") ;
		fix.state.set_drawn() ;
		BOOST_CHECK(! fix.state.is_page_out_of_date()) ;
		fix.listener.review_match = fix.found[0] ;
		BOOST_CHECK(fix.state.is_page_out_of_date()) ;
	}

	// These work without a browser, so its pages can be counted.
	BOOST_AUTO_TEST_CASE( real_view_counts_pages )
	{
		frame_view view ;
		const size_t first = view.get_page_id() ;
		view.set_text(L"page") ;
		const size_t second = view.get_page_id() ;
		view.navigate(_T("page")) ;
		const size_t third = view.get_page_id() ;
		view.load_resource(_T("page")) ;
		const size_t fourth = view.get_page_id() ;
		BOOST_CHECK(first != second) ;
		BOOST_CHECK(second != third) ;
		BOOST_CHECK(third != fourth) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// A record keeps a pointer to settings in its memory, and can outlive it. Each of
// these can crash, so most are in their own suites.
namespace
{
	// The memory can't be read once it has been destroyed, so using it always fails.
	void destroy_and_protect(memory_local *mem)
	{
		mem->~memory_local() ;
		DWORD old = 0 ;
		::VirtualProtect(mem, sizeof(memory_local), PAGE_NOACCESS, &old) ;
	}

	// BASE can be another page_fixture, like the glossary or search results ones
	template<class STATE, class BASE = page_fixture<STATE> >
	struct closing_fixture : public BASE
	{
		// Moves record `i` to a new memory that can be closed
		explicit closing_fixture(size_t i)
		{
			void *where = ::VirtualAlloc(NULL, sizeof(memory_local), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE) ;
			BOOST_REQUIRE(where != NULL) ;
			memory_pointer mem(::new (where) memory_local(app_props::get_props()), destroy_and_protect) ;
			record_pointer rec(new record_local) ;
			rec->set_source(this->recs[i]->get_source_rich()) ;
			rec->set_trans(this->recs[i]->get_trans_rich()) ;
			mem->add_record(rec) ;
			this->vso.model->insert_memory(mem) ;
			this->recs[i] = rec ;
			this->found[i]->set_record(rec) ;
			this->found[i]->set_values_to_record() ;
			this->found[i]->set_memory_id(mem->get_id()) ;
			this->mems[i] = mem ;
		}
		void close(size_t i)
		{
			const size_t id = this->mems[i]->get_id() ;
			this->mems[i].reset() ;
			BOOST_REQUIRE(this->vso.model->remove_memory_by_id(id)) ;
		}
		void close_all()
		{
			this->mems.clear() ;
			this->vso.mem.reset() ;
			this->vso.model->clear() ;
			BOOST_REQUIRE(this->vso.model->empty()) ;
		}
		void check_refused()
		{
			this->state.handle_toggle_edit_mode() ;
			BOOST_CHECK(! this->view.m_is_edit_mode) ;
			if (! this->view.m_is_edit_mode)
			{
				BOOST_REQUIRE_EQUAL(1u, this->listener.m_feedback_int.size()) ;
				BOOST_CHECK_EQUAL(IDS_NO_MATCHES, this->listener.m_feedback_int[0]) ;
				return ;
			}
			this->view.type(L"trans", L"typed") ;
			this->state.handle_toggle_edit_mode() ;
		}
	} ;

	template<class STATE>
	void check_closed_before(size_t i, size_t num_matches, size_t current, bool all_on_page)
	{
		closing_fixture<STATE> fix(i) ;
		fix.set_all_on_page(all_on_page) ;
		fix.look_up(num_matches, current) ;
		fix.show() ;
		fix.close(i) ;
		fix.check_refused() ;
	}
	template<class STATE>
	void check_closed_during(size_t i, size_t num_matches, size_t current, bool all_on_page)
	{
		closing_fixture<STATE> fix(i) ;
		fix.set_all_on_page(all_on_page) ;
		fix.look_up(num_matches, current) ;
		fix.show() ;
		fix.enter() ;
		for (size_t n = 0 ; n < fix.view.count(L"trans") ; ++n)
		{
			fix.view.type(L"trans", L"typed", n) ;
		}
		fix.close(i) ;
		fix.leave() ;
		check_dropped(fix, IDS_NO_MATCHES) ;
		BOOST_CHECK_EQUAL(num_matches, fix.matches.size()) ;
	}
}

BOOST_AUTO_TEST_SUITE( TestEditPageClosedReviewBefore )
	BOOST_AUTO_TEST_CASE( refused ) { check_closed_before<ViewStateReview>(2, 1, 0, false) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageClosedReviewDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_during<ViewStateReview>(2, 1, 0, false) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageClosedMatchBefore )
	BOOST_AUTO_TEST_CASE( refused ) { check_closed_before<ViewStateMatchMain>(1, 2, 1, false) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageClosedMatchDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_during<ViewStateMatchMain>(1, 2, 1, false) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageClosedRowBefore )
	BOOST_AUTO_TEST_CASE( refused ) { check_closed_before<ViewStateMatchMain>(1, 2, 0, true) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestEditPageClosedRowDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_during<ViewStateMatchMain>(1, 2, 0, true) ; }
BOOST_AUTO_TEST_SUITE_END()

// These don't leave Edit Mode, so they can't crash.
BOOST_AUTO_TEST_SUITE( TestEditPageClosedMemory )

	// A closed memory is refused, even if the first open one is locked.
	// It used to be confused with that one, and the message was wrong.
	template<class STATE>
	void check_other_memory_locked(size_t i)
	{
		closing_fixture<STATE> fix(i) ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.close(i) ;
		fix.vso.model->get_first_memory()->set_locked_on() ;
		BOOST_CHECK(! fix.can_enter()) ;
		BOOST_REQUIRE_EQUAL(1u, fix.listener.m_feedback_int.size()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.listener.m_feedback_int[0]) ;
	}
	BOOST_AUTO_TEST_CASE( other_memory_locked_match ) { check_other_memory_locked<ViewStateMatchMain>(1) ; }
	BOOST_AUTO_TEST_CASE( other_memory_locked_review ) { check_other_memory_locked<ViewStateReview>(2) ; }

	// If the memory is closed during Edit Mode, the message is about that too.
	BOOST_AUTO_TEST_CASE( other_memory_locked_during_edit_mode )
	{
		closing_fixture<ViewStateMatchMain> fix(1) ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.enter() ;
		fix.close(1) ;
		fix.vso.model->get_first_memory()->set_locked_on() ;
		fix.leave() ;
		check_dropped(fix, IDS_NO_MATCHES) ;
	}

	// The check must not open a memory.
	template<class STATE>
	void check_all_closed(bool is_known)
	{
		closing_fixture<STATE> fix(2) ;
		fix.look_up(1) ;
		if (! is_known)
		{
			fix.found[0]->set_memory_id(0) ;
			fix.found[2]->set_memory_id(0) ;
		}
		fix.show() ;
		fix.close_all() ;
		BOOST_CHECK(! fix.can_enter()) ;
		BOOST_CHECK(fix.vso.model->empty()) ;
		BOOST_REQUIRE_EQUAL(1u, fix.listener.m_feedback_int.size()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.listener.m_feedback_int[0]) ;
	}
	BOOST_AUTO_TEST_CASE( all_closed )
	{
		check_all_closed<ViewStateMatchMain>(true) ;
		check_all_closed<ViewStateMatchMain>(false) ;
		check_all_closed<ViewStateReview>(true) ;
		check_all_closed<ViewStateReview>(false) ;
	}

	// Nor may drawing the page again, when the edits are dropped or the page is old
	template<class STATE>
	void check_drawing_opens_nothing(bool is_known, bool is_edit_mode)
	{
		closing_fixture<STATE> fix(2) ;
		fix.look_up(1) ;
		if (! is_known)
		{
			fix.found[0]->set_memory_id(0) ;
			fix.found[2]->set_memory_id(0) ;
		}
		fix.show() ;
		if (is_edit_mode)
		{
			fix.enter() ;
			fix.view.type(L"trans", L"typed") ;
		}
		else
		{
			fix.view.set_text(L"another view's page") ;
		}
		fix.close_all() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(! fix.view.m_is_edit_mode) ;
		BOOST_CHECK(fix.vso.model->empty()) ;
		check_dropped(fix, IDS_NO_MATCHES) ;
	}
	BOOST_AUTO_TEST_CASE( drawing_opens_nothing )
	{
		for (int i = 0 ; i < 4 ; ++i)
		{
			check_drawing_opens_nothing<ViewStateMatchMain>((i & 1) == 0, (i & 2) == 0) ;
			check_drawing_opens_nothing<ViewStateReview>((i & 1) == 0, (i & 2) == 0) ;
		}
	}

	// Normal use: other memories don't matter, or an ID of 0 (not known)
	BOOST_AUTO_TEST_CASE( hidden_match_closed )
	{
		closing_fixture<ViewStateMatchMain> fix(1) ;
		fix.look_up(2, 0) ;
		fix.show() ;
		fix.close(1) ;
		BOOST_CHECK(fix.can_enter()) ;
	}
	BOOST_AUTO_TEST_CASE( match_closed_in_review )
	{
		closing_fixture<ViewStateReview> fix(1) ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.close(1) ;
		BOOST_CHECK(fix.can_enter()) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_memory )
	{
		match_fixture fix ;
		fix.look_up(1) ;
		fix.found[0]->set_memory_id(0) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check(0, "first source", "typed") ;
	}
	// With ID 0, the first open memory's lock is checked, as before.
	BOOST_AUTO_TEST_CASE( unknown_memory_locked )
	{
		match_fixture fix ;
		fix.look_up(1) ;
		fix.found[0]->set_memory_id(0) ;
		fix.show() ;
		fix.vso.model->get_first_memory()->set_locked_on() ;
		BOOST_CHECK(! fix.can_enter()) ;
		BOOST_CHECK_EQUAL(IDS_MEMORY_LOCKED, fix.listener.m_feedback_int.back()) ;
	}
	BOOST_AUTO_TEST_CASE( no_matches_and_no_memories )
	{
		closing_fixture<ViewStateMatchMain> fix(2) ;
		fix.look_up(0) ;
		fix.show() ;
		fix.close_all() ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK(fix.vso.model->empty()) ;
		BOOST_CHECK(said(fix.listener, IDS_LEFT_EDIT_MODE)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Pages can show text that isn't in the record, like marked differences. If a page
// is drawn again during Edit Mode, it must have the records' own text, or the rest
// is saved too.
BOOST_AUTO_TEST_SUITE( TestEditPageDrawnAgain )

	// Two fuzzy matches, with everything on the page marked
	struct marked_fixture : public match_fixture
	{
		marked_fixture()
		{
			found[0]->set_base_score(0.97) ;
			mark_up() ;
			for (size_t i = 0 ; i < found.size() ; ++i)
			{
				found[i]->get_markup()->SetQuery(L"marked lookup") ;
			}
		}
		void check_lookup(const string &text, size_t n = 0)
		{
			BOOST_CHECK_EQUAL(text, string2string(view.get(L"query", n)->get_inner_text())) ;
		}
		void check_nothing_saved()
		{
			check_unchanged(0) ;
			check_unchanged(1) ;
			check_unchanged(2) ;
			BOOST_CHECK_EQUAL("lookup", string2string(matches.get_query_rich())) ;
		}
	} ;

	// Next or Previous during Edit Mode
	void check_other_match(size_t from, size_t to, bool is_short, bool is_typed)
	{
		const string sources[] = { "first source", "second source" } ;
		const string translations[] = { "first trans", "second trans" } ;
		marked_fixture fix ;
		fix.listener.m_is_short_format = is_short ;
		fix.look_up(2, from) ;
		fix.show() ;
		fix.check_on_page(0, "marked source", "marked trans") ;
		fix.enter() ;

		fix.matches.set_current(to) ;
		fix.show() ;
		BOOST_REQUIRE(fix.view.m_is_edit_mode) ;
		fix.check_on_page(0, sources[to], translations[to]) ;
		fix.check_lookup("lookup") ;

		if (! is_typed)
		{
			fix.leave() ;
			fix.check_nothing_saved() ;
			return ;
		}
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_unchanged(from) ;
		fix.check(to, sources[to], "typed") ;
		BOOST_CHECK_EQUAL("lookup", string2string(fix.matches.get_query_rich())) ;
	}
	BOOST_AUTO_TEST_CASE( next_match ) { check_other_match(0, 1, true, false) ; }
	BOOST_AUTO_TEST_CASE( next_match_full ) { check_other_match(0, 1, false, false) ; }
	BOOST_AUTO_TEST_CASE( next_match_typed ) { check_other_match(0, 1, true, true) ; }
	BOOST_AUTO_TEST_CASE( previous_match ) { check_other_match(1, 0, true, false) ; }
	BOOST_AUTO_TEST_CASE( previous_match_full_typed ) { check_other_match(1, 0, false, true) ; }

	BOOST_AUTO_TEST_CASE( marking_off_and_on )
	{
		marked_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.matches.set_marking_off() ;
		fix.show() ;
		fix.matches.set_marking_on() ;
		fix.show() ;
		fix.check_on_page(0, "first source", "first trans") ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}
	BOOST_AUTO_TEST_CASE( marking_turned_on )
	{
		marked_fixture fix ;
		fix.matches.set_marking_off() ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.matches.set_marking_on() ;
		fix.show() ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}
	// More and Less
	BOOST_AUTO_TEST_CASE( more_shown )
	{
		marked_fixture fix ;
		fix.listener.m_is_short_format = true ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.listener.m_is_short_format = false ;
		fix.show() ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}
	BOOST_AUTO_TEST_CASE( all_on_page )
	{
		marked_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(3) ;
		fix.show() ;
		fix.enter() ;
		fix.show() ;
		fix.check_on_page(0, "first source", "first trans") ;
		fix.check_on_page(1, "second source", "second trans") ;
		fix.check_on_page(2, "third source", "third trans") ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}

	// With no matches, glossary terms in the lookup text can be marked.
	BOOST_AUTO_TEST_CASE( no_matches )
	{
		marked_fixture fix ;
		app_props::props_ptr props(new app_props::properties) ;
		props->m_view_props.m_data.m_show_gloss_matches = TRUE ;
		record_pointer term(new record_local) ;
		term->set_source(L"lookup") ;
		translation_match_query terms ;
		terms.add_match(search_match_ptr(new search_match(term))) ;
		fix.state.set_props(props) ;
		fix.state.set_gloss_matches(&terms) ;
		fix.show() ;
		BOOST_REQUIRE(fix.view.m_text.find(L"gloss_match") != wstring::npos) ;
		fix.enter() ;
		fix.show() ;
		fix.check_lookup("lookup") ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}

	// Outside Edit Mode, the marks should still be shown.
	BOOST_AUTO_TEST_CASE( marks_shown_outside_edit_mode )
	{
		marked_fixture fix ;
		fix.look_up(2) ;
		fix.show() ;
		fix.show() ;
		fix.check_on_page(0, "marked source", "marked trans") ;
		fix.check_lookup("marked lookup") ;
	}
	BOOST_AUTO_TEST_CASE( marks_shown_after_edits_are_dropped )
	{
		marked_fixture fix ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.mems[0]->set_locked_on() ;
		fix.leave() ;
		fix.check_on_page(0, "marked source", "marked trans") ;
		fix.check_nothing_saved() ;
	}

	// Review doesn't show marks, even if the record in review is a marked match.
	BOOST_AUTO_TEST_CASE( review )
	{
		review_fixture fix ;
		fix.mark_up() ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.show() ;
		fix.check_on_page(0, "third source", "third trans") ;
		fix.leave() ;
		fix.check_unchanged(2) ;
	}

	// Concordance pages mark the search text, and show an empty context as a space.
	// The real save code needs a browser, so these check only the page.
	struct concordance_fixture : public page_fixture<ViewStateConcordanceMain>
	{
		search_query_mainframe results ;

		concordance_fixture()
		{
			state.set_search_matches(&results) ;
			mark_up() ;
			found[1]->get_markup()->SetContext(L"marked context") ;
			recs[1]->set_context(L"second context") ;
			results.set_matches(edit_page::match_list(found.begin(), found.begin() + 2)) ;
		}
		void check_context(size_t n, const string &context)
		{
			BOOST_CHECK_EQUAL(context, string2string(view.get(L"context", n)->get_inner_text())) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( concordance )
	{
		concordance_fixture fix ;
		fix.show() ;
		fix.check_on_page(1, "marked source", "marked trans") ;
		fix.view.m_is_edit_mode = true ;
		fix.show() ;
		fix.check_on_page(0, "first source", "first trans") ;
		fix.check_on_page(1, "second source", "second trans") ;
		fix.check_context(0, "") ;
		fix.check_context(1, "second context") ;
	}
	BOOST_AUTO_TEST_CASE( concordance_outside_edit_mode )
	{
		concordance_fixture fix ;
		fix.show() ;
		fix.show() ;
		fix.check_on_page(0, "marked source", "marked trans") ;
		fix.check_on_page(1, "marked source", "marked trans") ;
		fix.check_context(0, "&nbsp;") ;
		fix.check_context(1, "marked context") ;
	}
	BOOST_AUTO_TEST_CASE( concordance_without_matches )
	{
		concordance_fixture fix ;
		fix.results.clear() ;
		fix.view.m_is_edit_mode = true ;
		fix.show() ;
		BOOST_CHECK_EQUAL(0u, fix.view.count(L"source")) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Glossary pages can show fuzzy marks or search marks, and a space for an empty
// context. Edit Mode must replace them with the records' own text, or they're saved.
BOOST_AUTO_TEST_SUITE( TestGlossaryEditMode )

	struct glossary_view_fake : public page_view_fake
	{
		void handle_enter_edit_mode_new_record()
		{
			page_view_fake::handle_enter_edit_mode_new_record() ;
			m_is_edit_mode = true ;
		}
		bool handle_leave_edit_mode_concordance_glossary(MemoryControllerType memories, felix_query *matches)
		{
			page_view_fake::handle_leave_edit_mode_concordance_glossary(memories, matches) ;
			return save_rows(memories, matches) ;
		}
	} ;

	template<class STATE>
	struct glossary_fixture : public page_fixture<STATE>
	{
		glossary_view_fake gloss_view ;
		search_query_glossary results ;
		app_props::properties_glossary props ;

		glossary_fixture()
		{
			this->state.set_view(&gloss_view) ;
			this->state.set_search_matches(&results) ;
			props.m_data.m_numbering = 1 ;
			props.m_data.m_simple_view = FALSE ;
			this->state.set_app_props(&props) ;
			this->mark_up() ;
			this->recs[1]->set_context(L"second context") ;
			this->found[1]->get_markup()->SetContext(L"marked context") ;
			set_results(2) ;
		}
		void set_results(size_t num)
		{
			results.set_matches(edit_page::match_list(this->found.begin(), this->found.begin() + num)) ;
		}
		void set_layout(size_t numbering, BOOL is_simple)
		{
			props.m_data.m_numbering = numbering ;
			props.m_data.m_simple_view = is_simple ;
			results.set_start_numbering(numbering) ;
		}
		page_view_fake &shown()
		{
			return gloss_view ;
		}
		void enter()
		{
			BOOST_REQUIRE(! gloss_view.m_is_edit_mode) ;
			this->state.handle_toggle_edit_mode() ;
			BOOST_REQUIRE(gloss_view.m_is_edit_mode) ;
		}
		void leave()
		{
			BOOST_REQUIRE(gloss_view.m_is_edit_mode) ;
			this->state.handle_toggle_edit_mode() ;
			BOOST_REQUIRE(! gloss_view.m_is_edit_mode) ;
		}
		void check_text(const wstring &id, size_t n, const string &text)
		{
			BOOST_CHECK_EQUAL(text, string2string(gloss_view.get(id, n)->get_inner_text())) ;
		}
		void check_marked()
		{
			for (size_t i = 0 ; i < 2 ; ++i)
			{
				check_text(L"source", i, "marked source") ;
				check_text(L"trans", i, "marked trans") ;
			}
		}
		void check_own_text()
		{
			check_text(L"source", 0, "first source") ;
			check_text(L"trans", 0, "first trans") ;
			check_text(L"source", 1, "second source") ;
			check_text(L"trans", 1, "second trans") ;
		}
		void check_contexts(const string &first, const string &second)
		{
			BOOST_CHECK_EQUAL(first, string2string(this->recs[0]->get_context_rich())) ;
			BOOST_CHECK_EQUAL(second, string2string(this->recs[1]->get_context_rich())) ;
		}
		void check_nothing_saved()
		{
			this->check_unchanged(0) ;
			this->check_unchanged(1) ;
			check_contexts("", "second context") ;
		}
	} ;
	typedef glossary_fixture<ViewStateMatchGloss> gloss_match_fixture ;
	typedef glossary_fixture<ViewStateConcordanceGloss> gloss_search_fixture ;

	template<class FIXTURE>
	void check_nothing_typed(size_t numbering, BOOL is_simple)
	{
		FIXTURE fix ;
		fix.set_layout(numbering, is_simple) ;
		fix.show() ;
		fix.check_marked() ;
		fix.enter() ;
		fix.check_own_text() ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}
	BOOST_AUTO_TEST_CASE( matches ) { check_nothing_typed<gloss_match_fixture>(1, FALSE) ; }
	BOOST_AUTO_TEST_CASE( matches_from_0 ) { check_nothing_typed<gloss_match_fixture>(0, FALSE) ; }
	BOOST_AUTO_TEST_CASE( matches_simple ) { check_nothing_typed<gloss_match_fixture>(1, TRUE) ; }
	BOOST_AUTO_TEST_CASE( matches_simple_from_0 ) { check_nothing_typed<gloss_match_fixture>(0, TRUE) ; }
	BOOST_AUTO_TEST_CASE( search ) { check_nothing_typed<gloss_search_fixture>(1, FALSE) ; }
	BOOST_AUTO_TEST_CASE( search_from_0 ) { check_nothing_typed<gloss_search_fixture>(0, FALSE) ; }

	template<class FIXTURE>
	void check_typed(bool is_drawn_again)
	{
		FIXTURE fix ;
		fix.show() ;
		fix.enter() ;
		if (is_drawn_again)
		{
			fix.show() ;
		}
		fix.gloss_view.type(L"trans", L"typed", 1) ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
		fix.check_contexts("", "second context") ;
	}
	BOOST_AUTO_TEST_CASE( matches_typed ) { check_typed<gloss_match_fixture>(false) ; }
	BOOST_AUTO_TEST_CASE( matches_drawn_again_typed ) { check_typed<gloss_match_fixture>(true) ; }
	BOOST_AUTO_TEST_CASE( search_typed ) { check_typed<gloss_search_fixture>(false) ; }
	BOOST_AUTO_TEST_CASE( search_drawn_again_typed ) { check_typed<gloss_search_fixture>(true) ; }

	// Switching views during Edit Mode draws the other page, so this doesn't
	// turn Edit Mode on from the page that's drawn.
	template<class FIXTURE>
	void check_drawn_in_edit_mode()
	{
		FIXTURE fix ;
		fix.gloss_view.m_is_edit_mode = true ;
		fix.show() ;
		fix.check_own_text() ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}
	BOOST_AUTO_TEST_CASE( matches_drawn_in_edit_mode ) { check_drawn_in_edit_mode<gloss_match_fixture>() ; }
	BOOST_AUTO_TEST_CASE( search_drawn_in_edit_mode ) { check_drawn_in_edit_mode<gloss_search_fixture>() ; }

	BOOST_AUTO_TEST_CASE( simple_view_changed_during_edit_mode )
	{
		gloss_match_fixture fix ;
		fix.show() ;
		fix.enter() ;
		fix.set_layout(1, TRUE) ;
		fix.show() ;
		fix.leave() ;
		fix.check_nothing_saved() ;
	}

	BOOST_AUTO_TEST_CASE( search_contexts_on_page )
	{
		gloss_search_fixture fix ;
		fix.show() ;
		fix.check_text(L"context", 0, "&nbsp;") ;
		fix.check_text(L"context", 1, "marked context") ;
		fix.enter() ;
		fix.check_text(L"context", 0, "") ;
		fix.check_text(L"context", 1, "second context") ;
	}

	// Real search marks, which replace the record's formatting
	BOOST_AUTO_TEST_CASE( real_search_marks )
	{
		gloss_search_fixture fix ;
		const wstring source = L"A <B>green</B> apple" ;
		fix.recs[0]->set_source(source) ;
		search_query_params params ;
		params.m_source = L"green" ;
		params.m_ignore_case = true ;
		search_match_container found ;
		fix.mems[0]->perform_search(found, params) ;
		BOOST_REQUIRE_EQUAL(1u, found.size()) ;
		fix.results.set_matches(found) ;

		fix.show() ;
		const wstring shown = fix.gloss_view.get(L"source")->get_inner_text() ;
		BOOST_REQUIRE(shown.find(L"concordance_match") != wstring::npos) ;
		BOOST_REQUIRE(shown.find(L"<B>") == wstring::npos) ;
		fix.enter() ;
		fix.leave() ;
		fix.check(0, string2string(source), "first trans") ;
		fix.check_contexts("", "second context") ;
	}

	// Real fuzzy marks. There are three kinds, for different scores.
	void check_real_fuzzy_marks(const wstring &lookup, const wstring &mark)
	{
		gloss_match_fixture fix ;
		const wstring source = L"<B>abcdefghij</B>" ;
		app_props::properties_glossary fuzzy_props ;
		fuzzy_props.set_min_score(50) ;
		memory_pointer open_mem(new memory_local(app_props::get_props(), 0.0f)) ;
		memory_local &mem = static_cast<memory_local &>(*open_mem) ;
		fix.vso.model->insert_memory(open_mem) ;
		mem.set_properties_glossary(&fuzzy_props) ;
		record_pointer rec(new record_local) ;
		rec->set_source(source) ;
		rec->set_trans(L"fuzzy trans") ;
		mem.add_record(rec) ;
		search_query_params params ;
		params.m_rich_source = lookup ;
		params.m_source = lookup ;
		params.m_ignore_case = true ;
		search_match_container found ;
		mem.get_gloss_fuzzy(found, params) ;
		BOOST_REQUIRE_EQUAL(1u, found.size()) ;
		fix.results.set_matches(found) ;

		fix.show() ;
		const wstring shown = fix.gloss_view.get(L"source")->get_inner_text() ;
		BOOST_REQUIRE_MESSAGE(shown.find(mark) != wstring::npos, string2string(shown)) ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL(string2string(source), string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL("fuzzy trans", string2string(rec->get_trans_rich())) ;
	}
	BOOST_AUTO_TEST_CASE( real_fuzzy_marks_high ) { check_real_fuzzy_marks(L"abcdefghix", L"\"nomatch\"") ; }
	BOOST_AUTO_TEST_CASE( real_fuzzy_marks_middle ) { check_real_fuzzy_marks(L"abcdefghxy", L"\"partial_match1\"") ; }
	BOOST_AUTO_TEST_CASE( real_fuzzy_marks_low ) { check_real_fuzzy_marks(L"abcdefwxyz", L"\"partial_match2\"") ; }

	// Outside Edit Mode, the marks should still be shown.
	template<class FIXTURE>
	void check_marks_shown()
	{
		FIXTURE fix ;
		fix.show() ;
		fix.show() ;
		fix.check_marked() ;
	}
	BOOST_AUTO_TEST_CASE( matches_outside_edit_mode ) { check_marks_shown<gloss_match_fixture>() ; }
	BOOST_AUTO_TEST_CASE( search_outside_edit_mode ) { check_marks_shown<gloss_search_fixture>() ; }

	template<class FIXTURE>
	void check_edits_dropped()
	{
		FIXTURE fix ;
		fix.show() ;
		fix.enter() ;
		fix.gloss_view.type(L"trans", L"typed") ;
		fix.mems[0]->set_locked_on() ;
		fix.leave() ;
		fix.check_marked() ;
		fix.check_nothing_saved() ;
	}
	BOOST_AUTO_TEST_CASE( matches_edits_dropped ) { check_edits_dropped<gloss_match_fixture>() ; }
	BOOST_AUTO_TEST_CASE( search_edits_dropped ) { check_edits_dropped<gloss_search_fixture>() ; }

	template<class FIXTURE>
	void check_no_matches()
	{
		FIXTURE fix ;
		fix.results.clear() ;
		fix.show() ;
		fix.enter() ;
		fix.show() ;
		BOOST_CHECK_EQUAL(0u, fix.gloss_view.count(L"source")) ;
	}
	BOOST_AUTO_TEST_CASE( no_matches ) { check_no_matches<gloss_match_fixture>() ; }
	BOOST_AUTO_TEST_CASE( no_search_results ) { check_no_matches<gloss_search_fixture>() ; }

	// The page can have more rows than there are matches, if it wasn't drawn again.
	template<class FIXTURE>
	void check_extra_row()
	{
		FIXTURE fix ;
		fix.show() ;
		fix.set_results(1) ;
		fix.enter() ;
		fix.check_text(L"source", 0, "first source") ;
		fix.check_text(L"source", 1, "marked source") ;
	}
	BOOST_AUTO_TEST_CASE( matches_extra_row ) { check_extra_row<gloss_match_fixture>() ; }
	BOOST_AUTO_TEST_CASE( search_extra_row ) { check_extra_row<gloss_search_fixture>() ; }

BOOST_AUTO_TEST_SUITE_END()


// The record in review can be removed from its memory while the memory stays open.
// Edit Mode must not bring it back, because edits to it aren't saved anywhere.
BOOST_AUTO_TEST_SUITE( TestEditPageRemovedRecord )

	struct removed_fixture : public review_fixture
	{
		size_t m_page_id ;

		removed_fixture() : m_page_id(0)
		{
			look_up(1) ;
			show() ;
			m_page_id = view.get_page_id() ;
		}
		void delete_record()
		{
			state.delete_match(0) ;
			BOOST_REQUIRE_EQUAL(0u, mems[2]->size()) ;
			BOOST_REQUIRE_EQUAL(0u, view.count(L"trans")) ;
			m_page_id = view.get_page_id() ;
		}
		// What the memory window does when it clears a memory
		void clear_record()
		{
			mems[2]->clear_memory() ;
			view.set_text(L"") ;
			m_page_id = view.get_page_id() ;
		}
		void check_message()
		{
			BOOST_REQUIRE(! listener.m_feedback_int.empty()) ;
			BOOST_CHECK_EQUAL(IDS_NO_MATCHES, listener.m_feedback_int.back()) ;
		}
		// Refused, and the page hasn't been drawn again
		void check_refused()
		{
			listener.m_feedback_int.clear() ;
			BOOST_CHECK(! can_enter()) ;
			check_message() ;
			BOOST_CHECK(! said(listener, IDS_IN_EDIT_MODE)) ;
			BOOST_CHECK_EQUAL(m_page_id, view.get_page_id()) ;
		}
		void enter_and_type()
		{
			enter() ;
			view.type(L"trans", L"typed") ;
		}
		void leave_and_check_dropped()
		{
			leave() ;
			check_message() ;
			BOOST_CHECK(! said(listener, IDS_LEFT_EDIT_MODE)) ;
			check_unchanged(2) ;
		}
		void check_can_edit(size_t i, const wstring &text)
		{
			enter() ;
			view.type(L"trans", text) ;
			leave() ;
			BOOST_CHECK_EQUAL(string2string(text), string2string(recs[i]->get_trans_rich())) ;
			BOOST_CHECK_EQUAL(IDS_LEFT_EDIT_MODE, listener.m_feedback_int.back()) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( deleted )
	{
		removed_fixture fix ;
		fix.delete_record() ;
		fix.check_refused() ;
		fix.check_refused() ;
	}
	BOOST_AUTO_TEST_CASE( cleared )
	{
		removed_fixture fix ;
		fix.clear_record() ;
		fix.check_refused() ;
		BOOST_CHECK(fix.view.m_text.empty()) ;
	}
	// The page still shows the record
	BOOST_AUTO_TEST_CASE( removed_but_still_shown )
	{
		removed_fixture fix ;
		fix.mems[2]->erase(fix.recs[2]) ;
		fix.check_refused() ;
	}
	BOOST_AUTO_TEST_CASE( replaced_by_identical_record )
	{
		removed_fixture fix ;
		record_pointer other(new record_local) ;
		other->set_source(L"third source") ;
		other->set_trans(L"third trans") ;
		fix.mems[2]->erase(fix.recs[2]) ;
		fix.mems[2]->add_record(other) ;
		BOOST_REQUIRE(fix.mems[2]->record_exists(fix.recs[2])) ;
		fix.check_refused() ;
	}

	// Deleted or cleared during Edit Mode: the page must stay as it is.
	BOOST_AUTO_TEST_CASE( deleted_during_edit_mode )
	{
		removed_fixture fix ;
		fix.enter_and_type() ;
		fix.delete_record() ;
		fix.leave_and_check_dropped() ;
		BOOST_CHECK_EQUAL(fix.m_page_id, fix.view.get_page_id()) ;
		BOOST_CHECK_EQUAL(0u, fix.view.count(L"trans")) ;
		fix.check_refused() ;
	}
	BOOST_AUTO_TEST_CASE( cleared_during_edit_mode )
	{
		removed_fixture fix ;
		fix.enter_and_type() ;
		fix.clear_record() ;
		fix.leave_and_check_dropped() ;
		BOOST_CHECK_EQUAL(fix.m_page_id, fix.view.get_page_id()) ;
	}
	// The typed text is still on the page, so it must be drawn again.
	BOOST_AUTO_TEST_CASE( removed_during_edit_mode_but_still_shown )
	{
		removed_fixture fix ;
		fix.enter_and_type() ;
		fix.mems[2]->erase(fix.recs[2]) ;
		fix.leave_and_check_dropped() ;
		fix.check_on_page(0, "third source", "third trans") ;
	}

	// Remote memories can't tell whether they hold a record.
	struct unsure_memory : public memory_local
	{
		unsure_memory() : memory_local(app_props::get_props()) {}
		bool holds_record(record_pointer) { return true ; }
	} ;
	struct unsure_fixture : public removed_fixture
	{
		unsure_fixture()
		{
			memory_pointer mem(new unsure_memory) ;
			mem->add_record(recs[2]) ;
			vso.model->insert_memory(mem) ;
			found[2]->set_memory_id(mem->get_id()) ;
			mems[2] = mem ;
			show() ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( deleted_from_memory_that_cannot_tell )
	{
		unsure_fixture fix ;
		fix.delete_record() ;
		fix.check_refused() ;
	}
	BOOST_AUTO_TEST_CASE( deleted_during_edit_mode_from_memory_that_cannot_tell )
	{
		unsure_fixture fix ;
		fix.enter_and_type() ;
		fix.delete_record() ;
		fix.leave_and_check_dropped() ;
		BOOST_CHECK_EQUAL(fix.m_page_id, fix.view.get_page_id()) ;
	}
	BOOST_AUTO_TEST_CASE( old_page_from_memory_that_cannot_tell )
	{
		unsure_fixture fix ;
		fix.view.set_text(L"another page") ;
		fix.check_can_edit(2, L"typed") ;
	}
	BOOST_AUTO_TEST_CASE( another_record_after_delete_from_memory_that_cannot_tell )
	{
		unsure_fixture fix ;
		fix.delete_record() ;
		fix.listener.review_match = fix.found[1] ;
		fix.check_can_edit(1, L"typed") ;
	}

	// Real windows: these don't need a browser.
	BOOST_AUTO_TEST_CASE( cleared_by_window )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		frame->add_by_id(7, L"source", L"trans") ;
		BOOST_REQUIRE(! frame->m_view_state_review.refuse_edit_mode()) ;
		frame->clear_memory() ;
		BOOST_REQUIRE_EQUAL(0u, mem->size()) ;
		const size_t page_id = frame->m_view_interface.get_page_id() ;
		BOOST_CHECK(frame->m_view_state_review.refuse_edit_mode()) ;
		BOOST_CHECK_EQUAL(page_id, frame->m_view_interface.get_page_id()) ;
	}
	// The memory already has a newer record with the same text, so this one isn't added.
	BOOST_AUTO_TEST_CASE( not_added_by_window )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		record_pointer stored(new record_local) ;
		stored->set_source(L"source") ;
		stored->set_trans(L"trans") ;
		stored->set_modified(L"2099/01/01 00:00:00") ;
		mem->add_record(stored) ;
		frame->add_by_id(stored->get_id() + 100, L"source", L"trans") ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_REQUIRE(mem->get_record_at(0) == stored) ;
		BOOST_REQUIRE(frame->get_review_match()->get_record() != stored) ;
		BOOST_CHECK(frame->m_view_state_review.refuse_edit_mode()) ;
	}

	// These must still work. Edit Mode changes a record's text, but not the text that
	// its memory stores it under.
	BOOST_AUTO_TEST_CASE( edited_twice )
	{
		removed_fixture fix ;
		fix.check_can_edit(2, L"typed") ;
		BOOST_REQUIRE(! fix.mems[2]->record_exists(fix.recs[2])) ;
		fix.check_can_edit(2, L"typed again") ;
	}
	BOOST_AUTO_TEST_CASE( added_back )
	{
		removed_fixture fix ;
		fix.delete_record() ;
		fix.mems[2]->add_record(fix.recs[2]) ;
		fix.show() ;
		fix.check_can_edit(2, L"typed") ;
	}
	BOOST_AUTO_TEST_CASE( another_record_after_delete )
	{
		removed_fixture fix ;
		fix.delete_record() ;
		fix.listener.review_match = fix.found[1] ;
		fix.check_can_edit(1, L"typed") ;
	}
	BOOST_AUTO_TEST_CASE( unknown_memory )
	{
		removed_fixture fix ;
		// 0 can mean the first memory, so use a record that isn't in it
		BOOST_REQUIRE(fix.vso.model->get_first_memory() != fix.mems[0]) ;
		fix.found[0]->set_memory_id(0) ;
		fix.listener.review_match = fix.found[0] ;
		fix.check_can_edit(0, L"typed") ;
	}

	// The memory's own check
	BOOST_AUTO_TEST_CASE( local_memory_holds_record )
	{
		memory_local mem(app_props::get_props()) ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		BOOST_CHECK(! mem.holds_record(rec)) ;
		mem.add_record(rec) ;
		BOOST_CHECK(mem.holds_record(rec)) ;
		BOOST_CHECK(! mem.holds_record(rec->clone())) ;
		rec->set_trans(L"changed") ;
		BOOST_CHECK(mem.holds_record(rec)) ;
		mem.erase(rec) ;
		BOOST_CHECK(! mem.holds_record(rec)) ;
	}

BOOST_AUTO_TEST_SUITE_END()


// Search results and glossary pages: saving must use only Felix's own rows, and
// must never lose a record.
namespace
{
	// Two records, in the first two memories
	struct rows_fixture : public page_fixture<ViewStateConcordanceMain>
	{
		search_query_mainframe results ;
		element_list page ;

		rows_fixture()
		{
			state.set_search_matches(&results) ;
			set_results() ;
		}
		void set_results()
		{
			results.set_matches(edit_page::match_list(found.begin(), found.begin() + 2)) ;
		}
		element_wrapper_ptr add(const wstring &tag, const wstring &id, const wstring &text = L"",
			element_wrapper_ptr parent = element_wrapper_ptr())
		{
			element_wrapper_ptr element = page_element(tag, id, text) ;
			static_cast<element_wrapper_fake *>(element.get())->m_parent = parent ;
			page.push_back(element) ;
			return element ;
		}
		void add_row(const wstring &row, const wstring &name)
		{
			add(L"tr", row) ;
			add(L"td", L"source", name + L" source") ;
			add(L"td", L"trans", name + L" trans") ;
		}
		void save()
		{
			save_rows_page(page, vso.model->get_memories(), &results) ;
		}
		// Each memory still has one record: the same object as before
		void check_stored()
		{
			for (size_t i = 0 ; i < 3 ; ++i)
			{
				BOOST_CHECK_EQUAL(1u, mems[i]->size()) ;
				BOOST_CHECK(mems[i]->holds_record(recs[i])) ;
			}
		}
		void check_all_unchanged()
		{
			check_stored() ;
			check_unchanged(0) ;
			check_unchanged(1) ;
			check_unchanged(2) ;
		}
	} ;
}

BOOST_AUTO_TEST_SUITE( TestRowsPage )

	BOOST_AUTO_TEST_CASE( saved )
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"new first") ;
		fix.add_row(L"1", L"second") ;
		fix.save() ;
		fix.check(0, "new first source", "new first trans") ;
		fix.check_unchanged(1) ;
		fix.check_stored() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	// The user can empty a record to delete it
	BOOST_AUTO_TEST_CASE( emptied_record_is_deleted )
	{
		rows_fixture fix ;
		fix.add(L"tr", L"0") ;
		fix.add(L"td", L"source") ;
		fix.add(L"td", L"trans") ;
		fix.add_row(L"1", L"second") ;
		fix.save() ;
		BOOST_CHECK_EQUAL(0u, fix.mems[0]->size()) ;
		BOOST_CHECK_EQUAL(1u, fix.results.size()) ;
	}

	// A record's text can have numbered elements in it, like <SPAN id=0>.
	template<class FIXTURE>
	void check_number_in_text(FIXTURE &fix, page_view_fake &view, felix_query &matches, const wstring &number)
	{
		const wstring sources[] = { L"first <SPAN id=\"" + number + L"\">source</SPAN>",
			L"second <SPAN id=\"" + number + L"\">source</SPAN>" } ;
		for (size_t i = 0 ; i < 2 ; ++i)
		{
			fix.recs[i]->set_source(sources[i]) ;
			fix.found[i]->set_values_to_record() ;
		}
		fix.show() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_REQUIRE(view.m_is_edit_mode) ;
		BOOST_CHECK_EQUAL("first trans", string2string(view.get(L"trans", 0)->get_inner_text())) ;
		BOOST_CHECK_EQUAL("second trans", string2string(view.get(L"trans", 1)->get_inner_text())) ;
		view.type(L"trans", L"typed", 1) ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_REQUIRE(! view.m_is_edit_mode) ;
		fix.check(0, string2string(sources[0]), "first trans") ;
		fix.check(1, string2string(sources[1]), "typed") ;
		BOOST_CHECK_EQUAL(2u, matches.size()) ;
		BOOST_CHECK_EQUAL(1u, fix.mems[0]->size()) ;
		BOOST_CHECK_EQUAL(1u, fix.mems[1]->size()) ;
	}
	BOOST_AUTO_TEST_CASE( number_in_text_of_search_results )
	{
		rows_fixture fix ;
		check_number_in_text(fix, fix.view, fix.results, L"0") ;
	}
	BOOST_AUTO_TEST_CASE( other_number_in_text_of_search_results )
	{
		rows_fixture fix ;
		check_number_in_text(fix, fix.view, fix.results, L"1") ;
	}
	BOOST_AUTO_TEST_CASE( number_in_text_of_glossary_matches )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		check_number_in_text(fix, fix.gloss_view, fix.results, L"0") ;
	}
	BOOST_AUTO_TEST_CASE( number_in_text_of_glossary_search )
	{
		TestGlossaryEditMode::gloss_search_fixture fix ;
		check_number_in_text(fix, fix.gloss_view, fix.results, L"0") ;
	}
	// Glossary matches have the record's text again in their hidden details. Row 0's
	// number there would be ignored anyway, because that row has already been used,
	// so these use a later row's number.
	BOOST_AUTO_TEST_CASE( later_number_in_text_of_glossary_matches )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		check_number_in_text(fix, fix.gloss_view, fix.results, L"1") ;
	}
	BOOST_AUTO_TEST_CASE( later_number_in_text_of_glossary_search )
	{
		TestGlossaryEditMode::gloss_search_fixture fix ;
		check_number_in_text(fix, fix.gloss_view, fix.results, L"1") ;
	}
	// The test page must put what's in the details inside them, as a browser does
	BOOST_AUTO_TEST_CASE( test_page_nests_glossary_details )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		fix.recs[0]->set_source(L"first <SPAN id=\"7\">source</SPAN>") ;
		fix.found[0]->set_values_to_record() ;
		fix.show() ;
		element_wrapper_ptr details = fix.gloss_view.get(L"item_1") ;
		size_t in_details = 0 ;
		FOREACH(element_wrapper_ptr element, fix.gloss_view.m_elements)
		{
			if (element->get_id() == L"7")
			{
				in_details += details->contains(element) ? 1 : 0 ;
			}
		}
		BOOST_CHECK_EQUAL(1u, in_details) ;
		BOOST_CHECK_EQUAL(0u, fix.gloss_view.count(L"7")) ;
	}
	BOOST_AUTO_TEST_CASE( number_in_text_of_all_matches )
	{
		match_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(2) ;
		check_number_in_text(fix, fix.view, fix.matches, L"0") ;
	}
	// Filling a page replaces its cells' contents. What was in them must be ignored too.
	BOOST_AUTO_TEST_CASE( number_in_text_when_filled )
	{
		rows_fixture fix ;
		fix.add(L"tr", L"0") ;
		fix.add(L"span", L"1", L"old", fix.add(L"td", L"source", L"old")) ;
		element_wrapper_ptr trans = fix.add(L"td", L"trans", L"old") ;
		fill_edit_page(fix.page, make_rows_page(&fix.results)) ;
		BOOST_CHECK_EQUAL("first trans", string2string(trans->get_inner_text())) ;
	}

	// Copied rows can be pasted into a field, so the tag isn't enough to tell.
	BOOST_AUTO_TEST_CASE( row_in_a_field )
	{
		rows_fixture fix ;
		fix.add(L"tr", L"0") ;
		element_wrapper_ptr source = fix.add(L"td", L"source", L"first source") ;
		fix.add(L"tr", L"1", L"", source) ;
		fix.add(L"td", L"source", L"pasted source", source) ;
		fix.add(L"td", L"trans", L"pasted trans", source) ;
		fix.add(L"td", L"trans", L"first trans") ;
		fix.add_row(L"1", L"second") ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	BOOST_AUTO_TEST_CASE( number_in_each_kind_of_field )
	{
		const wstring fields[] = { L"source", L"trans", L"context", L"validated", L"reliability", L"query",
			L"dummy_source", L"dummy_trans" } ;
		for (size_t i = 0 ; i < 8 ; ++i)
		{
			BOOST_TEST_MESSAGE(string2string(fields[i])) ;
			rows_fixture fix ;
			fix.add_row(L"0", L"first") ;
			const wstring text = fields[i] == L"reliability" ? L"0" :
				fields[i].find(L"source") != wstring::npos ? L"first source" :
				fields[i].find(L"trans") != wstring::npos ? L"first trans" : L"" ;
			element_wrapper_ptr field = fix.add(L"td", fields[i], text) ;
			// A row can be used only once, so if this one counted, the real one wouldn't
			fix.add(L"span", L"1", L"", field) ;
			fix.add(L"td", L"trans", L"pasted", field) ;
			fix.add_row(L"1", L"second") ;
			fix.save() ;
			fix.check_all_unchanged() ;
			BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
		}
	}
	// Glossary matches have hidden details, with the record's text in them again.
	BOOST_AUTO_TEST_CASE( number_in_glossary_details )
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"first") ;
		fix.add_row(L"1", L"second") ;
		element_wrapper_ptr details = fix.add(L"tr", L"item_2") ;
		fix.add(L"tr", L"item_1", L"", details) ;
		fix.add(L"tr", L"0", L"", details) ;
		fix.add(L"td", L"source", L"pasted", details) ;
		fix.add(L"td", L"trans", L"pasted", details) ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	BOOST_AUTO_TEST_CASE( number_of_later_row_in_glossary_details )
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"first") ;
		element_wrapper_ptr details = fix.add(L"tr", L"item_1") ;
		fix.add(L"tr", L"item_5", L"", details) ;
		fix.add(L"tr", L"1", L"", details) ;
		fix.add(L"td", L"source", L"pasted", details) ;
		fix.add(L"td", L"trans", L"pasted", details) ;
		fix.add_row(L"1", L"second") ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	// Only Felix's own fields count, and its templates have none in the details. The
	// cells there have no ID, so what's in them can't be told from a user's own field.
	// (Before the G5, H2 and H4 fixes, a field there counted if the row didn't have one.)
	BOOST_AUTO_TEST_CASE( fields_in_glossary_details_ignored )
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"first") ;
		element_wrapper_ptr details = fix.add(L"tr", L"item_1") ;
		fix.add(L"td", L"context", L"typed context", details) ;
		fix.add(L"td", L"client", L"typed client", details) ;
		fix.add_row(L"1", L"second") ;
		details = fix.add(L"tr", L"item_2") ;
		fix.add(L"td", L"context", L"other context", details) ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK_EQUAL("", string2string(fix.recs[0]->get_context_rich())) ;
		BOOST_CHECK_EQUAL("", string2string(fix.recs[1]->get_context_rich())) ;
		BOOST_CHECK(fix.recs[0]->get_item(L"client").empty()) ;
	}
	// H2: elements in a record's own text, shown again in the details
	BOOST_AUTO_TEST_CASE( field_ids_in_record_text_in_glossary_details )
	{
		rows_fixture fix ;
		fix.recs[0]->set_validated_on() ;
		fix.recs[0]->set_reliability(5) ;
		fix.add_row(L"0", L"first") ;
		element_wrapper_ptr details = fix.add(L"tr", L"item_1") ;
		// <td>first <SPAN id="validated">no</SPAN> ...</td>: the cell has no ID
		fix.add(L"span", L"validated", L"no", details) ;
		fix.add(L"span", L"reliability", L"0", details) ;
		fix.add(L"span", L"context", L"wrong", details) ;
		fix.add_row(L"1", L"second") ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK(fix.recs[0]->is_validated()) ;
		BOOST_CHECK_EQUAL(5u, fix.recs[0]->get_reliability()) ;
		BOOST_CHECK_EQUAL("", string2string(fix.recs[0]->get_context_rich())) ;
	}
	// The same, on a real glossary page. Nothing is typed.
	BOOST_AUTO_TEST_CASE( field_ids_in_text_of_glossary_matches )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		const wstring source = L"first <SPAN id=\"validated\">no</SPAN> <SPAN id=\"reliability\">0</SPAN> "
			L"<SPAN id=\"context\">wrong</SPAN> source" ;
		for (size_t i = 0 ; i < 2 ; ++i)
		{
			fix.recs[i]->set_validated_on() ;
			fix.recs[i]->set_reliability(5) ;
		}
		fix.recs[0]->set_source(source) ;
		fix.found[0]->set_values_to_record() ;
		fix.found[1]->set_values_to_record() ;
		fix.show() ;
		fix.enter() ;
		fix.leave() ;
		fix.check(0, string2string(source), "first trans") ;
		fix.check_unchanged(1) ;
		for (size_t i = 0 ; i < 2 ; ++i)
		{
			BOOST_CHECK(fix.recs[i]->is_validated()) ;
			BOOST_CHECK_EQUAL(5u, fix.recs[i]->get_reliability()) ;
		}
		fix.check_contexts("", "second context") ;
	}
	BOOST_AUTO_TEST_CASE( row_repeated )
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"first") ;
		fix.add_row(L"1", L"second") ;
		fix.add_row(L"0", L"pasted") ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	BOOST_AUTO_TEST_CASE( fields_before_the_first_row )
	{
		rows_fixture fix ;
		fix.add(L"td", L"source", L"stray source") ;
		fix.add(L"td", L"trans", L"stray trans") ;
		fix.add_row(L"0", L"first") ;
		fix.add_row(L"1", L"second") ;
		fix.save() ;
		fix.check_all_unchanged() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}

	// Reliability
	void check_reliability(const wstring &text, size_t expected)
	{
		rows_fixture fix ;
		fix.recs[0]->set_reliability(3) ;
		fix.add_row(L"0", L"new first") ;
		fix.add(L"td", L"reliability", text) ;
		fix.add(L"td", L"context", L"new context") ;
		fix.add_row(L"1", L"new second") ;
		BOOST_CHECK_NO_THROW(fix.save()) ;
		fix.check_stored() ;
		BOOST_CHECK_EQUAL(expected, fix.recs[0]->get_reliability()) ;
		fix.check(0, "new first source", "new first trans") ;
		BOOST_CHECK_EQUAL("new context", string2string(fix.recs[0]->get_context_rich())) ;
		fix.check(1, "new second source", "new second trans") ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	BOOST_AUTO_TEST_CASE( reliability ) { check_reliability(L"5", 5) ; }
	BOOST_AUTO_TEST_CASE( reliability_too_big ) { check_reliability(L"12", 9) ; }
	BOOST_AUTO_TEST_CASE( reliability_empty ) { check_reliability(L"", 3) ; }
	BOOST_AUTO_TEST_CASE( reliability_html_space ) { check_reliability(L"5&nbsp;", 5) ; }
	BOOST_AUTO_TEST_CASE( reliability_spaces ) { check_reliability(L"&nbsp; \x00A0" L"5 \r\n", 5) ; }
	BOOST_AUTO_TEST_CASE( reliability_not_a_number ) { check_reliability(L"spam", 3) ; }
	BOOST_AUTO_TEST_CASE( reliability_only_spaces ) { check_reliability(L"&nbsp;", 3) ; }
	BOOST_AUTO_TEST_CASE( reliability_on_match_page )
	{
		match_fixture fix ;
		fix.recs[0]->set_reliability(3) ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.view.type(L"reliability", L"spam") ;
		BOOST_CHECK_NO_THROW(fix.leave()) ;
		fix.check(0, "first source", "typed") ;
		BOOST_CHECK_EQUAL(3u, fix.recs[0]->get_reliability()) ;
	}

	// Any error must leave every record in its memory.
	struct bad_element : public element_wrapper_fake
	{
		wstring get_inner_text()
		{
			throw std::runtime_error("the page can't be read") ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( error_puts_record_back )
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"new first") ;
		fix.add(L"tr", L"1") ;
		fix.add(L"td", L"source", L"new second source") ;
		bad_element *bad = new bad_element ;
		bad->m_tag = L"td" ;
		bad->m_id = L"trans" ;
		fix.page.push_back(element_wrapper_ptr(bad)) ;
		BOOST_CHECK_THROW(fix.save(), std::runtime_error) ;
		fix.check_stored() ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	// Records without a source or translation can't be added
	void check_error_after_emptying(const wstring &emptied, const wstring &unreadable)
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"first") ;
		fix.add(L"tr", L"1") ;
		fix.add(L"td", emptied) ;
		bad_element *bad = new bad_element ;
		bad->m_tag = L"td" ;
		bad->m_id = unreadable ;
		fix.page.push_back(element_wrapper_ptr(bad)) ;
		BOOST_CHECK_THROW(fix.save(), std::runtime_error) ;
		fix.check_all_unchanged() ;
	}
	BOOST_AUTO_TEST_CASE( error_after_source_emptied ) { check_error_after_emptying(L"source", L"trans") ; }
	BOOST_AUTO_TEST_CASE( error_after_trans_emptied ) { check_error_after_emptying(L"trans", L"source") ; }

BOOST_AUTO_TEST_SUITE_END()

// These can read past the end of the list, so each is in its own suite.
namespace
{
	void check_unusable_row(const wstring &row)
	{
		rows_fixture fix ;
		fix.add_row(L"0", L"new first") ;
		fix.add_row(row, L"stray") ;
		fix.add_row(L"1", L"new second") ;
		fix.save() ;
		fix.check_stored() ;
		fix.check(0, "new first source", "new first trans") ;
		fix.check(1, "new second source", "new second trans") ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
}
BOOST_AUTO_TEST_SUITE( TestRowsPagePastEnd )
	BOOST_AUTO_TEST_CASE( save ) { check_unusable_row(L"7") ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestRowsPageNegative )
	BOOST_AUTO_TEST_CASE( save ) { check_unusable_row(L"-1") ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestRowsPageHuge )
	BOOST_AUTO_TEST_CASE( save ) { check_unusable_row(L"99999999999999999999") ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestRowsPageNotANumber )
	BOOST_AUTO_TEST_CASE( save ) { check_unusable_row(L"-") ; }
BOOST_AUTO_TEST_SUITE_END()

// G5: search results and glossary pages, when a record's memory has been closed. As
// on match pages, Edit Mode must be refused, or the edits dropped, with "No Matches".
// Saving would read the closed memory's settings, so most of these can crash, and
// each of those is in its own suite.
namespace
{
	typedef closing_fixture<ViewStateConcordanceMain, rows_fixture> closing_search_fixture ;
	typedef closing_fixture<ViewStateConcordanceGloss, TestGlossaryEditMode::gloss_search_fixture> closing_gloss_search_fixture ;
	typedef closing_fixture<ViewStateMatchGloss, TestGlossaryEditMode::gloss_match_fixture> closing_gloss_match_fixture ;

	template<class FIXTURE>
	void check_rows_unchanged(FIXTURE &fix)
	{
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
		fix.check_unchanged(2) ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
	}
	// Edit Mode was refused, or the edits were dropped, and the message says why
	template<class FIXTURE>
	void check_no_matches_message(FIXTURE &fix)
	{
		BOOST_CHECK(! fix.shown().m_is_edit_mode) ;
		BOOST_REQUIRE(! fix.listener.m_feedback_int.empty()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.listener.m_feedback_int.back()) ;
		BOOST_CHECK(! said(fix.listener, IDS_LEFT_EDIT_MODE)) ;
		BOOST_CHECK(! said(fix.listener, IDS_DELETED_ENTRY)) ;
	}

	template<class FIXTURE>
	void check_closed_rows_before()
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.close(1) ;
		fix.listener.m_feedback_int.clear() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(! said(fix.listener, IDS_ENTERING_EDIT_MODE)) ;
		if (fix.shown().m_is_edit_mode)
		{
			// saving reads the closed memory
			fix.shown().type(L"trans", L"typed", 0) ;
			fix.state.handle_toggle_edit_mode() ;
		}
		check_no_matches_message(fix) ;
		check_rows_unchanged(fix) ;
	}
	template<class FIXTURE>
	void check_closed_rows_during(bool is_all_closed)
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.enter() ;
		fix.shown().type(L"trans", L"typed", 0) ;
		fix.shown().type(L"trans", L"typed", 1) ;
		if (is_all_closed)
		{
			fix.close_all() ;
		}
		else
		{
			fix.close(1) ;
		}
		fix.leave() ;
		check_no_matches_message(fix) ;
		check_rows_unchanged(fix) ;
		// not left on the page, as if it had been saved
		BOOST_CHECK(fix.shown().get(L"trans", 0)->get_inner_text() != L"typed") ;
		BOOST_CHECK(fix.shown().get(L"trans", 1)->get_inner_text() != L"typed") ;
		BOOST_CHECK_EQUAL(is_all_closed, fix.vso.model->empty()) ;
	}
}

BOOST_AUTO_TEST_SUITE( TestClosedSearchBefore )
	BOOST_AUTO_TEST_CASE( refused ) { check_closed_rows_before<closing_search_fixture>() ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedSearchDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_rows_during<closing_search_fixture>(false) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedSearchAllDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_rows_during<closing_search_fixture>(true) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedGlossSearchBefore )
	BOOST_AUTO_TEST_CASE( refused ) { check_closed_rows_before<closing_gloss_search_fixture>() ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedGlossSearchDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_rows_during<closing_gloss_search_fixture>(false) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedGlossSearchAllDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_rows_during<closing_gloss_search_fixture>(true) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedGlossMatchesBefore )
	BOOST_AUTO_TEST_CASE( refused ) { check_closed_rows_before<closing_gloss_match_fixture>() ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedGlossMatchesDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_rows_during<closing_gloss_match_fixture>(false) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedGlossMatchesAllDuring )
	BOOST_AUTO_TEST_CASE( dropped ) { check_closed_rows_during<closing_gloss_match_fixture>(true) ; }
BOOST_AUTO_TEST_SUITE_END()

// These don't leave Edit Mode, so they can't crash.
BOOST_AUTO_TEST_SUITE( TestClosedRowsPages )

	// The closed memory's record mustn't be confused with the first open memory's
	template<class FIXTURE>
	void check_other_memory_locked()
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.close(1) ;
		fix.vso.model->get_first_memory()->set_locked_on() ;
		fix.listener.m_feedback_int.clear() ;
		fix.state.handle_toggle_edit_mode() ;
		check_no_matches_message(fix) ;
	}
	BOOST_AUTO_TEST_CASE( other_memory_locked_search ) { check_other_memory_locked<closing_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( other_memory_locked_gloss_search ) { check_other_memory_locked<closing_gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( other_memory_locked_gloss_matches ) { check_other_memory_locked<closing_gloss_match_fixture>() ; }

	// The check must not open a memory
	template<class FIXTURE>
	void check_all_closed()
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.close_all() ;
		fix.listener.m_feedback_int.clear() ;
		fix.state.handle_toggle_edit_mode() ;
		check_no_matches_message(fix) ;
		BOOST_CHECK(fix.vso.model->empty()) ;
	}
	BOOST_AUTO_TEST_CASE( all_closed_search ) { check_all_closed<closing_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( all_closed_gloss_search ) { check_all_closed<closing_gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( all_closed_gloss_matches ) { check_all_closed<closing_gloss_match_fixture>() ; }

	// Normal use: an ID of 0 (not known) means the first open memory, as before
	template<class FIXTURE>
	void check_unknown_memory()
	{
		FIXTURE fix(2) ;
		fix.found[0]->set_memory_id(0) ;
		fix.show() ;
		fix.enter() ;
	}
	BOOST_AUTO_TEST_CASE( unknown_memory_search ) { check_unknown_memory<closing_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( unknown_memory_gloss_search ) { check_unknown_memory<closing_gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( unknown_memory_gloss_matches ) { check_unknown_memory<closing_gloss_match_fixture>() ; }

	// Rule matches aren't from a memory, so they don't count as closed
	BOOST_AUTO_TEST_CASE( rule_match )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"rule source") ;
		rec->set_trans(L"rule trans") ;
		search_match_ptr rule(new search_match) ;
		rule->set_memory_id(RULE_MEMORY_ID) ;
		rule->set_record(rec) ;
		rule->set_values_to_record() ;
		edit_page::match_list found(1, fix.found[0]) ;
		found.push_back(rule) ;
		fix.results.set_matches(found) ;
		fix.show() ;
		fix.enter() ;
		BOOST_CHECK(! said(fix.listener, IDS_NO_MATCHES)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Delete and the Edit dialog on the same pages, for a record whose memory has been
// closed. They used the first open memory instead (F4): its lock, and its records.
namespace
{
	bool called(const WindowListenerFake &listener, const string &name)
	{
		return std::find(listener.m_sensing_variable.begin(), listener.m_sensing_variable.end(), name)
			!= listener.m_sensing_variable.end() ;
	}
	// Call this after closing the memory. The first open memory, which Delete and Edit
	// used instead, gets a record with the closed one's text, which they could change.
	struct same_text_record
	{
		memory_pointer m_mem ;
		record_pointer m_rec ;
		size_t m_size ;
	} ;
	template<class FIXTURE>
	same_text_record add_same_text(FIXTURE &fix)
	{
		same_text_record same ;
		same.m_mem = fix.vso.model->get_first_memory() ;
		same.m_rec = record_pointer(new record_local) ;
		same.m_rec->set_source(L"second source") ;
		same.m_rec->set_trans(L"second trans") ;
		same.m_mem->add_record(same.m_rec) ;
		same.m_size = same.m_mem->size() ;
		return same ;
	}
	// Nothing was changed, and "No Matches" was the last message
	template<class FIXTURE>
	void check_closed_refused(FIXTURE &fix, const same_text_record &same)
	{
		BOOST_REQUIRE(! fix.listener.m_feedback_int.empty()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.listener.m_feedback_int.back()) ;
		BOOST_CHECK_EQUAL(same.m_size, same.m_mem->size()) ;
		BOOST_CHECK(same.m_mem->holds_record(same.m_rec)) ;
		BOOST_CHECK(fix.mems[0]->holds_record(fix.recs[0])) ;
		BOOST_CHECK(fix.mems[2]->holds_record(fix.recs[2])) ;
		check_rows_unchanged(fix) ;
		BOOST_CHECK(fix.found[1]->get_record() == fix.recs[1]) ;
	}

	template<class FIXTURE>
	void check_delete_closed()
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.close(1) ;
		const same_text_record same_text = add_same_text(fix) ;
		fix.listener.m_feedback_int.clear() ;
		fix.state.delete_match(1) ;
		BOOST_CHECK(! called(fix.listener, "check_delete")) ;
		check_closed_refused(fix, same_text) ;
	}
	// The Edit dialog's OK, after the memory was closed while it was open
	template<class FIXTURE>
	void check_edit_ok_closed(bool is_add)
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.listener.item_under_edit = fix.found[1] ;
		const size_t id = fix.mems[1]->get_id() ;
		fix.close(1) ;
		const same_text_record same_text = add_same_text(fix) ;
		fix.listener.m_feedback_int.clear() ;
		record_pointer edited(new record_local) ;
		edited->set_source(L"edited source") ;
		edited->set_trans(L"edited trans") ;
		BOOST_CHECK(! fix.state.retrieve_edit_record(id, edited, is_add)) ;
		check_closed_refused(fix, same_text) ;
	}
}

// These can read the closed memory, so each is in its own suite.
BOOST_AUTO_TEST_SUITE( TestClosedDeleteSearch )
	BOOST_AUTO_TEST_CASE( refused ) { check_delete_closed<closing_search_fixture>() ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedDeleteGlossSearch )
	BOOST_AUTO_TEST_CASE( refused ) { check_delete_closed<closing_gloss_search_fixture>() ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedDeleteGlossMatches )
	BOOST_AUTO_TEST_CASE( refused ) { check_delete_closed<closing_gloss_match_fixture>() ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedEditOkSearch )
	BOOST_AUTO_TEST_CASE( refused ) { check_edit_ok_closed<closing_search_fixture>(false) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedEditOkGlossSearch )
	BOOST_AUTO_TEST_CASE( refused ) { check_edit_ok_closed<closing_gloss_search_fixture>(false) ; }
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestClosedEditOkGlossMatches )
	BOOST_AUTO_TEST_CASE( refused ) { check_edit_ok_closed<closing_gloss_match_fixture>(false) ; }
BOOST_AUTO_TEST_SUITE_END()

// These stop before anything reads the closed memory.
BOOST_AUTO_TEST_SUITE( TestClosedDeleteAndEdit )

	// The first open memory's lock doesn't matter
	template<class FIXTURE>
	void check_delete_other_locked()
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.close(1) ;
		const same_text_record same_text = add_same_text(fix) ;
		same_text.m_mem->set_locked_on() ;
		fix.listener.m_feedback_int.clear() ;
		fix.state.delete_match(1) ;
		check_closed_refused(fix, same_text) ;
	}
	BOOST_AUTO_TEST_CASE( delete_other_locked_search ) { check_delete_other_locked<closing_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( delete_other_locked_gloss_search ) { check_delete_other_locked<closing_gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( delete_other_locked_gloss_matches ) { check_delete_other_locked<closing_gloss_match_fixture>() ; }

	// The dialog doesn't open
	template<class FIXTURE>
	void check_edit_closed(bool is_locked)
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.state.set_current(1) ;
		fix.close(1) ;
		const same_text_record same_text = add_same_text(fix) ;
		if (is_locked)
		{
			same_text.m_mem->set_locked_on() ;
		}
		fix.listener.m_feedback_int.clear() ;
		fix.state.on_user_edit() ;
		BOOST_CHECK(! called(fix.listener, "show_edit_dialog")) ;
		check_closed_refused(fix, same_text) ;
	}
	BOOST_AUTO_TEST_CASE( edit_search ) { check_edit_closed<closing_search_fixture>(false) ; }
	BOOST_AUTO_TEST_CASE( edit_gloss_search ) { check_edit_closed<closing_gloss_search_fixture>(false) ; }
	BOOST_AUTO_TEST_CASE( edit_gloss_matches ) { check_edit_closed<closing_gloss_match_fixture>(false) ; }
	BOOST_AUTO_TEST_CASE( edit_other_locked_search ) { check_edit_closed<closing_search_fixture>(true) ; }
	BOOST_AUTO_TEST_CASE( edit_other_locked_gloss_search ) { check_edit_closed<closing_gloss_search_fixture>(true) ; }
	BOOST_AUTO_TEST_CASE( edit_other_locked_gloss_matches ) { check_edit_closed<closing_gloss_match_fixture>(true) ; }

	// Adding from the dialog, to a memory closed while it was open
	BOOST_AUTO_TEST_CASE( add_search ) { check_edit_ok_closed<closing_search_fixture>(true) ; }
	BOOST_AUTO_TEST_CASE( add_gloss_search ) { check_edit_ok_closed<closing_gloss_search_fixture>(true) ; }
	BOOST_AUTO_TEST_CASE( add_gloss_matches ) { check_edit_ok_closed<closing_gloss_match_fixture>(true) ; }

	// Normal use: an unknown memory (ID 0) and rule matches still go ahead
	template<class FIXTURE>
	void check_delete_goes_ahead(size_t memory_id)
	{
		FIXTURE fix(2) ;
		fix.found[0]->set_memory_id(memory_id) ;
		fix.show() ;
		fix.listener.m_should_delete = false ;
		fix.state.delete_match(0) ;
		BOOST_CHECK(called(fix.listener, "check_delete")) ;
		// on_user_edit() asserts that the ID is known
		if (memory_id != 0)
		{
			fix.state.set_current(0) ;
			fix.state.on_user_edit() ;
			BOOST_CHECK(called(fix.listener, "show_edit_dialog")) ;
		}
		BOOST_CHECK(! said(fix.listener, IDS_NO_MATCHES)) ;
	}
	BOOST_AUTO_TEST_CASE( unknown_memory_search ) { check_delete_goes_ahead<closing_search_fixture>(0) ; }
	BOOST_AUTO_TEST_CASE( unknown_memory_gloss_search ) { check_delete_goes_ahead<closing_gloss_search_fixture>(0) ; }
	BOOST_AUTO_TEST_CASE( unknown_memory_gloss_matches ) { check_delete_goes_ahead<closing_gloss_match_fixture>(0) ; }
	BOOST_AUTO_TEST_CASE( rule_match_gloss_matches ) { check_delete_goes_ahead<closing_gloss_match_fixture>(RULE_MEMORY_ID) ; }

	// With every memory closed, adding with an ID of 0 still makes a memory for the
	// record, as before
	template<class FIXTURE>
	void check_add_unknown_with_none_open()
	{
		FIXTURE fix(1) ;
		fix.show() ;
		fix.close_all() ;
		record_pointer added(new record_local) ;
		added->set_source(L"added source") ;
		added->set_trans(L"added trans") ;
		BOOST_CHECK(fix.state.retrieve_edit_record(0, added, true)) ;
		BOOST_REQUIRE_EQUAL(1u, fix.vso.model->size()) ;
		BOOST_CHECK(fix.vso.model->get_first_memory()->holds_record(added)) ;
		BOOST_CHECK(! said(fix.listener, IDS_NO_MATCHES)) ;
	}
	BOOST_AUTO_TEST_CASE( add_unknown_search ) { check_add_unknown_with_none_open<closing_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( add_unknown_gloss_search ) { check_add_unknown_with_none_open<closing_gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( add_unknown_gloss_matches ) { check_add_unknown_with_none_open<closing_gloss_match_fixture>() ; }

BOOST_AUTO_TEST_SUITE_END()

// The same for the match view (Delete and the Edit dialog), and review (the Edit dialog)
namespace
{
	typedef closing_fixture<ViewStateMatchMain> closing_match_fixture ;
	typedef closing_fixture<ViewStateReview> closing_review_fixture ;

	// Nothing was changed, and "No Matches" was the last message. Record `closed`'s
	// memory was closed.
	template<class FIXTURE>
	void check_match_refused(FIXTURE &fix, const same_text_record &same, size_t closed)
	{
		BOOST_REQUIRE(! fix.listener.m_feedback_int.empty()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.listener.m_feedback_int.back()) ;
		BOOST_CHECK_EQUAL(same.m_size, same.m_mem->size()) ;
		BOOST_CHECK(same.m_mem->holds_record(same.m_rec)) ;
		for (size_t i = 0 ; i < 3 ; ++i)
		{
			fix.check_unchanged(i) ;
			if (i != closed)
			{
				BOOST_CHECK(fix.mems[i]->holds_record(fix.recs[i])) ;
			}
		}
		BOOST_CHECK_EQUAL(2u, fix.matches.size()) ;
	}
	void check_match_delete_closed(bool is_locked)
	{
		closing_match_fixture fix(1) ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.close(1) ;
		const same_text_record same = add_same_text(fix) ;
		if (is_locked)
		{
			same.m_mem->set_locked_on() ;
		}
		fix.listener.m_feedback_int.clear() ;
		fix.state.delete_match(1) ;
		BOOST_CHECK(! called(fix.listener, "check_delete")) ;
		check_match_refused(fix, same, 1) ;
	}
	template<class FIXTURE>
	void check_match_edit_closed(size_t closed, bool is_locked)
	{
		FIXTURE fix(closed) ;
		fix.look_up(2, 1) ;
		fix.show() ;
		fix.close(closed) ;
		const same_text_record same = add_same_text(fix) ;
		if (is_locked)
		{
			same.m_mem->set_locked_on() ;
		}
		fix.listener.m_feedback_int.clear() ;
		fix.state.on_user_edit() ;
		BOOST_CHECK(! called(fix.listener, "show_edit_dialog")) ;
		check_match_refused(fix, same, closed) ;
	}
}

// This can read the closed memory, so it's in its own suite.
BOOST_AUTO_TEST_SUITE( TestClosedDeleteMatch )
	BOOST_AUTO_TEST_CASE( refused ) { check_match_delete_closed(false) ; }
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestClosedMatchDeleteAndEdit )

	BOOST_AUTO_TEST_CASE( delete_other_locked ) { check_match_delete_closed(true) ; }
	BOOST_AUTO_TEST_CASE( edit_match ) { check_match_edit_closed<closing_match_fixture>(1, false) ; }
	BOOST_AUTO_TEST_CASE( edit_match_other_locked ) { check_match_edit_closed<closing_match_fixture>(1, true) ; }
	// review: the record in review is the third
	BOOST_AUTO_TEST_CASE( edit_review ) { check_match_edit_closed<closing_review_fixture>(2, false) ; }
	BOOST_AUTO_TEST_CASE( edit_review_other_locked ) { check_match_edit_closed<closing_review_fixture>(2, true) ; }

	// Normal use: an unknown memory (ID 0) still goes ahead
	BOOST_AUTO_TEST_CASE( delete_unknown_memory )
	{
		closing_match_fixture fix(2) ;
		fix.look_up(2, 1) ;
		fix.found[1]->set_memory_id(0) ;
		fix.show() ;
		fix.listener.m_should_delete = false ;
		fix.state.delete_match(1) ;
		BOOST_CHECK(called(fix.listener, "check_delete")) ;
		BOOST_CHECK(! said(fix.listener, IDS_NO_MATCHES)) ;
	}
	// A memory that's open, with another one closed, still goes ahead
	BOOST_AUTO_TEST_CASE( other_memory_closed )
	{
		closing_match_fixture fix(1) ;
		fix.look_up(2, 0) ;
		fix.show() ;
		fix.close(1) ;
		fix.listener.m_should_delete = false ;
		fix.state.delete_match(0) ;
		BOOST_CHECK(called(fix.listener, "check_delete")) ;
		fix.state.on_user_edit() ;
		BOOST_CHECK(called(fix.listener, "show_edit_dialog")) ;
		BOOST_CHECK(! said(fix.listener, IDS_NO_MATCHES)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// If a search fails, the old results must still match the page.
BOOST_AUTO_TEST_SUITE( TestFailedSearch )

	struct failing_memory : public memory_local
	{
		bool m_is_failing ;
		bool m_is_add_failing ;
		bool m_is_erase_failing ;
		failing_memory() : memory_local(app_props::get_props()), m_is_failing(false), m_is_add_failing(false),
			m_is_erase_failing(false) {}
		bool erase(const record_pointer record)
		{
			if (m_is_erase_failing)
			{
				throw std::runtime_error("the record can't be erased") ;
			}
			return memory_local::erase(record) ;
		}
		bool add_record(record_pointer record)
		{
			if (m_is_add_failing)
			{
				throw std::runtime_error("the record can't be added") ;
			}
			return memory_local::add_record(record) ;
		}
		bool perform_search(search_match_container &matches, const search_query_params &params)
		{
			if (m_is_failing)
			{
				throw std::runtime_error("the search failed") ;
			}
			return memory_local::perform_search(matches, params) ;
		}
	} ;
	std::shared_ptr<failing_memory> add_failing_memory(model_iface_ptr model)
	{
		std::shared_ptr<failing_memory> mem(new failing_memory) ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		model->insert_memory(mem) ;
		return mem ;
	}

	// Records the message about a bad search instead of showing it
	struct search_frame : public MemoryWindowFrame
	{
		std::vector<string> m_errors ;
		search_frame() : MemoryWindowFrame(FelixFactory::make_model_interface(app_props::get_props()), app_props::get_props()) {}
		void show_search_error(const CString &message) { m_errors.push_back(string2string(wstring(message))) ; }
	} ;
	struct search_glossary : public GlossaryWindowFrame
	{
		std::vector<string> m_errors ;
		search_glossary(app_props::props_ptr props) : GlossaryWindowFrame(props) {}
		void show_search_error(const CString &message) { m_errors.push_back(string2string(wstring(message))) ; }
	} ;
	// #209: one message that names the expression
	void check_bad_regex_message(const std::vector<string> &errors)
	{
		BOOST_REQUIRE_EQUAL(1u, errors.size()) ;
		BOOST_CHECK_MESSAGE(errors[0].find("\"(\": not a valid regular expression.") != string::npos, errors[0]) ;
	}

	struct window_fixture
	{
		std::shared_ptr<search_frame> frame ;
		std::shared_ptr<failing_memory> mem ;
		window_fixture() : frame(new search_frame)
		{
			mem = add_failing_memory(frame->get_model()) ;
			frame->get_concordances(L"source") ;
			BOOST_REQUIRE_EQUAL(1u, frame->m_search_matches.size()) ;
			frame->set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;
		}
		void check_kept()
		{
			BOOST_CHECK_EQUAL(1u, frame->m_search_matches.size()) ;
			BOOST_CHECK_EQUAL("source", string2string(frame->m_search_matches.get_source_plain())) ;
			BOOST_CHECK(frame->m_view_state == &frame->m_view_state_match) ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( bad_regex )
	{
		window_fixture fix ;
		fix.frame->m_find.get_search_params().m_source = L"(" ;
		fix.frame->m_find.get_search_params().m_use_regex = true ;
		WindowsMessage message ;
		BOOST_CHECK_NO_THROW(fix.frame->on_user_search(message)) ;
		check_bad_regex_message(fix.frame->m_errors) ;
		fix.check_kept() ;
		BOOST_CHECK(! fix.frame->m_search_matches.m_params.m_use_regex) ;
		// the search fields are kept, and a corrected search works
		BOOST_CHECK(fix.frame->m_find.get_search_params().m_source == L"(") ;
		fix.frame->m_find.get_search_params().m_source = L"sour.e" ;
		BOOST_CHECK_NO_THROW(fix.frame->on_user_search(message)) ;
		BOOST_CHECK_EQUAL(1u, fix.frame->m_errors.size()) ;
		BOOST_CHECK(fix.frame->m_search_matches.m_params.m_use_regex) ;
	}
	// without regular expressions, it's only text
	BOOST_AUTO_TEST_CASE( bracket_in_plain_search )
	{
		window_fixture fix ;
		fix.frame->m_find.get_search_params().m_source = L"[" ;
		WindowsMessage message ;
		BOOST_CHECK_NO_THROW(fix.frame->on_user_search(message)) ;
		BOOST_CHECK(fix.frame->m_errors.empty()) ;
		BOOST_CHECK(fix.frame->m_search_matches.empty()) ;
	}
	BOOST_AUTO_TEST_CASE( concordance )
	{
		window_fixture fix ;
		fix.mem->m_is_failing = true ;
		BOOST_CHECK_THROW(fix.frame->get_concordances(L"other"), std::exception) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( translation_concordance )
	{
		window_fixture fix ;
		fix.mem->m_is_failing = true ;
		BOOST_CHECK_THROW(fix.frame->get_translation_concordances(L"other"), std::exception) ;
		fix.check_kept() ;
	}
	// The same searches when they work
	BOOST_AUTO_TEST_CASE( search_replaces_results )
	{
		window_fixture fix ;
		fix.frame->m_search_matches.set_marking_off() ;
		fix.frame->get_concordances(L"missing") ;
		BOOST_CHECK(fix.frame->m_search_matches.empty()) ;
		BOOST_CHECK(! fix.frame->m_search_matches.show_marking()) ;
		BOOST_CHECK(fix.frame->m_search_matches.m_params.m_ignore_case) ;
		BOOST_CHECK(fix.frame->m_view_state == &fix.frame->m_view_state_concordance) ;
		fix.frame->get_translation_concordances(L"trans") ;
		BOOST_CHECK_EQUAL(1u, fix.frame->m_search_matches.size()) ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.frame->m_search_matches.get_trans_plain())) ;
		BOOST_CHECK(fix.frame->m_search_matches.get_source_plain().empty()) ;
		BOOST_CHECK(! fix.frame->m_search_matches.show_marking()) ;
		fix.frame->m_find.get_search_params().m_source = L"sour.e" ;
		fix.frame->m_find.get_search_params().m_use_regex = true ;
		WindowsMessage message ;
		fix.frame->on_user_search(message) ;
		BOOST_CHECK_EQUAL(1u, fix.frame->m_search_matches.size()) ;
		BOOST_CHECK(fix.frame->m_search_matches.m_params.m_use_regex) ;
		BOOST_CHECK(fix.frame->m_search_matches.get_trans_plain().empty()) ;
	}

	struct gloss_window_fixture
	{
		app_props::props_ptr props ;
		search_glossary window ;
		std::shared_ptr<failing_memory> mem ;
		gloss_window_fixture() : props(new app_props::properties), window(props)
		{
			mem = add_failing_memory(window.m_model) ;
			window.get_concordances(L"source") ;
			BOOST_REQUIRE_EQUAL(1u, window.m_concordance_matches.size()) ;
			window.set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;
		}
		void check_kept()
		{
			BOOST_CHECK_EQUAL(1u, window.m_concordance_matches.size()) ;
			BOOST_CHECK_EQUAL("source", string2string(window.m_concordance_matches.get_source_plain())) ;
			BOOST_CHECK(window.m_view_state == &window.m_view_state_match) ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( glossary_bad_regex )
	{
		gloss_window_fixture fix ;
		fix.window.m_find.get_search_params().m_source = L"(" ;
		fix.window.m_find.get_search_params().m_use_regex = true ;
		BOOST_CHECK_NO_THROW(fix.window.handle_user_search()) ;
		check_bad_regex_message(fix.window.m_errors) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( glossary_concordance )
	{
		gloss_window_fixture fix ;
		fix.mem->m_is_failing = true ;
		BOOST_CHECK_THROW(fix.window.get_concordances(L"other"), std::exception) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( glossary_search_replaces_results )
	{
		gloss_window_fixture fix ;
		fix.window.m_concordance_matches.set_marking_off() ;
		fix.window.get_translation_concordances(L"trans") ;
		BOOST_CHECK(! fix.window.m_concordance_matches.show_marking()) ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.window.m_concordance_matches.get_trans_plain())) ;
		fix.window.get_concordances(L"missing") ;
		BOOST_CHECK(! fix.window.m_concordance_matches.show_marking()) ;
		BOOST_CHECK(fix.window.m_concordance_matches.empty()) ;
		BOOST_CHECK(fix.window.m_concordance_matches.m_params.m_ignore_case) ;
		BOOST_CHECK(fix.window.m_view_state == &fix.window.m_view_state_concordance) ;
		fix.window.m_find.get_search_params().m_source = L"sour.e" ;
		fix.window.m_find.get_search_params().m_use_regex = true ;
		fix.window.handle_user_search() ;
		BOOST_CHECK_EQUAL(1u, fix.window.m_concordance_matches.size()) ;
		BOOST_CHECK(fix.window.m_concordance_matches.m_params.m_use_regex) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Edits on match pages and in review change the records directly. Their memories
// then need saving, or Felix won't ask.
BOOST_AUTO_TEST_SUITE( TestEditsNeedSaving )

	template<class STATE>
	struct saving_fixture : public page_fixture<STATE>
	{
		void set_saved()
		{
			for (size_t i = 0 ; i < 3 ; ++i)
			{
				this->mems[i]->set_saved_flag(true) ;
			}
		}
		void check_saved(bool first, bool second, bool third)
		{
			BOOST_CHECK_EQUAL(first, this->mems[0]->is_saved()) ;
			BOOST_CHECK_EQUAL(second, this->mems[1]->is_saved()) ;
			BOOST_CHECK_EQUAL(third, this->mems[2]->is_saved()) ;
		}
	} ;
	typedef saving_fixture<ViewStateMatchMain> match_saving_fixture ;
	typedef saving_fixture<ViewStateReview> review_saving_fixture ;

	void check_field(const wstring &id, const wstring &text, bool is_saved)
	{
		match_saving_fixture fix ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(id, text) ;
		fix.leave() ;
		fix.check_saved(is_saved, true, true) ;
	}
	BOOST_AUTO_TEST_CASE( source ) { check_field(L"source", L"typed", false) ; }
	BOOST_AUTO_TEST_CASE( trans ) { check_field(L"trans", L"typed", false) ; }
	BOOST_AUTO_TEST_CASE( context ) { check_field(L"context", L"typed", false) ; }
	BOOST_AUTO_TEST_CASE( reliability ) { check_field(L"reliability", L"5", false) ; }
	BOOST_AUTO_TEST_CASE( validated ) { check_field(L"validated", L"true", false) ; }
	// #131: full pages always save these two, so only a real change counts
	BOOST_AUTO_TEST_CASE( creator ) { check_field(L"creator", L"typed", false) ; }
	BOOST_AUTO_TEST_CASE( modified_by ) { check_field(L"modified_by", L"typed", false) ; }
	// The next page shows the new name. Leaving it saved the old one again.
	BOOST_AUTO_TEST_CASE( creator_is_kept )
	{
		match_saving_fixture fix ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"creator", L"Smith &amp; Co") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("Smith & Co", string2string(fix.recs[0]->get_creator())) ;
		fix.enter() ;
		fix.set_saved() ;
		fix.leave() ;
		fix.check_saved(true, true, true) ;
		BOOST_CHECK_EQUAL("Smith & Co", string2string(fix.recs[0]->get_creator())) ;
	}
	// Saving a page makes the current user "Modified By". Typing the old name again is an edit.
	BOOST_AUTO_TEST_CASE( modified_by_typed_again )
	{
		match_saving_fixture fix ;
		fix.recs[0]->set_modified_by(L"Ann") ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.leave() ;
		fix.recs[0]->set_modified_by(L"current user") ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"modified_by", L"Ann") ;
		fix.leave() ;
		fix.check_saved(false, true, true) ;
		BOOST_CHECK_EQUAL("Ann", string2string(fix.recs[0]->get_modified_by())) ;
	}
	// The memory's name, the creation date and the reference count aren't extra fields
	BOOST_AUTO_TEST_CASE( no_extra_fields )
	{
		match_saving_fixture fix ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"modified_by", L"Ann") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("Ann", string2string(fix.recs[0]->get_modified_by())) ;
		BOOST_CHECK(! fix.recs[0]->item_exists(L"mem")) ;
		BOOST_CHECK(! fix.recs[0]->item_exists(L"created")) ;
		BOOST_CHECK(! fix.recs[0]->item_exists(L"refcount")) ;
		BOOST_CHECK(fix.recs[0]->get_data_map().empty()) ;
	}
	// The file has the extra fields after the names
	BOOST_AUTO_TEST_CASE( names_are_kept_in_the_file )
	{
		match_saving_fixture fix ;
		fix.recs[0]->set_item(L"Client", L"Acme") ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"creator", L"Bob") ;
		fix.view.type(L"modified_by", L"Ann") ;
		fix.leave() ;

		OutputDeviceFake file ;
		CRecord2XmlConverter writer(&file) ;
		writer.convert_from_record(fix.recs[0]) ;
		const wstring text = boost::trim_copy(file.m_value) ;
		CXml2RecordConverter reader ;
		record_pointer loaded = reader.convert_from_xml_node(text.substr(text.find(L'>')).c_str()) ;
		BOOST_CHECK_EQUAL("Bob", string2string(loaded->get_creator())) ;
		BOOST_CHECK_EQUAL("Ann", string2string(loaded->get_modified_by())) ;
		BOOST_CHECK_EQUAL("Acme", string2string(loaded->get_item(L"Client"))) ;
	}
	// The page shows names as HTML, which isn't the same text
	void check_untouched_name(const wstring &name)
	{
		match_saving_fixture fix ;
		fix.recs[0]->set_creator(name) ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.leave() ;
		fix.check_saved(true, true, true) ;
		BOOST_CHECK_EQUAL(string2string(name), string2string(fix.recs[0]->get_creator())) ;
		// a saved extra field would replace the name when the file is loaded
		BOOST_CHECK(! fix.recs[0]->item_exists(L"creator")) ;
	}
	BOOST_AUTO_TEST_CASE( untouched_name ) { check_untouched_name(L"Ann") ; }
	BOOST_AUTO_TEST_CASE( untouched_name_with_entity ) { check_untouched_name(L"Smith &amp; Co") ; }
	BOOST_AUTO_TEST_CASE( untouched_name_with_tag ) { check_untouched_name(L"Ann <ann@example.com>") ; }
	// Every record has these names, so an emptied field isn't saved
	BOOST_AUTO_TEST_CASE( cleared_name )
	{
		match_saving_fixture fix ;
		fix.recs[0]->set_creator(L"Ann") ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"creator", L"&nbsp;") ;
		fix.leave() ;
		fix.check_saved(true, true, true) ;
		BOOST_CHECK_EQUAL("Ann", string2string(fix.recs[0]->get_creator())) ;
	}
	// Reading App.Trans from a script changes the record but not the page
	BOOST_AUTO_TEST_CASE( name_changed_while_editing )
	{
		match_saving_fixture fix ;
		fix.recs[0]->set_modified_by(L"Ann") ;
		fix.look_up(2) ;
		fix.show() ;
		fix.enter() ;
		fix.recs[0]->set_modified_by(L"current user") ;
		fix.set_saved() ;
		fix.leave() ;
		fix.check_saved(true, true, true) ;
	}
	// "Modified By" becomes the current user when a page is saved. That isn't an edit.
	BOOST_AUTO_TEST_CASE( other_users_record )
	{
		match_saving_fixture fix ;
		fix.recs[0]->set_creator(L"someone else") ;
		fix.recs[0]->set_modified_by(L"someone else") ;
		fix.look_up(2) ;
		fix.show() ;
		for (int i = 0 ; i < 2 ; ++i)	// also after the first visit has saved the fields
		{
			fix.enter() ;
			fix.set_saved() ;
			fix.leave() ;
			fix.check_saved(true, true, true) ;
		}
	}
	// Full pages also save these as extra fields, but the user didn't change them.
	BOOST_AUTO_TEST_CASE( same_text ) { check_field(L"trans", L"first trans", true) ; }
	BOOST_AUTO_TEST_CASE( field_in_users_own_template )
	{
		match_saving_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.m_elements.push_back(page_element(L"td", L"client", L"typed")) ;
		fix.leave() ;
		fix.check_saved(false, true, true) ;
	}
	BOOST_AUTO_TEST_CASE( only_the_edited_match )
	{
		match_saving_fixture fix ;
		fix.set_all_on_page(true) ;
		fix.look_up(3) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"trans", L"typed", 1) ;
		fix.leave() ;
		fix.check_saved(true, false, true) ;
	}
	BOOST_AUTO_TEST_CASE( review )
	{
		review_saving_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_saved(true, true, false) ;
	}
	BOOST_AUTO_TEST_CASE( review_nothing_typed )
	{
		review_saving_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.leave() ;
		fix.check_saved(true, true, true) ;
	}
	BOOST_AUTO_TEST_CASE( edits_dropped )
	{
		match_saving_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"trans", L"typed") ;
		fix.mems[0]->set_locked_on() ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check_saved(true, true, true) ;
	}
	// Placement matches are copies of records.
	BOOST_AUTO_TEST_CASE( record_not_in_the_memory )
	{
		match_saving_fixture fix ;
		fix.found[0]->set_record(fix.recs[0]->clone()) ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_unchanged(0) ;
		fix.check_saved(true, true, true) ;
	}
	// Remote memories save each change themselves.
	struct remote_memory : public memory_local
	{
		size_t m_num_edited ;
		remote_memory() : memory_local(app_props::get_props()), m_num_edited(0) {}
		bool is_local() { return false ; }
		void record_was_edited(record_pointer) { ++m_num_edited ; }
	} ;
	BOOST_AUTO_TEST_CASE( not_local )
	{
		match_saving_fixture fix ;
		std::shared_ptr<remote_memory> mem(new remote_memory) ;
		mem->add_record(fix.recs[0]) ;
		fix.vso.model->insert_memory(mem) ;
		fix.found[0]->set_memory_id(mem->get_id()) ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check(0, "first source", "typed") ;
		BOOST_CHECK_EQUAL(0u, mem->m_num_edited) ;
	}
	// If saving fails part way, the records that were changed still need saving.
	BOOST_AUTO_TEST_CASE( error_part_way )
	{
		match_saving_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		fix.enter() ;
		fix.set_saved() ;
		fix.view.type(L"source", L"typed") ;
		TestRowsPage::bad_element *bad = new TestRowsPage::bad_element ;
		// in capitals, so that only saving reads it, and not update_nested()
		bad->m_tag = L"TD" ;
		bad->m_id = L"client" ;
		fix.view.m_elements.push_back(element_wrapper_ptr(bad)) ;
		BOOST_CHECK_THROW(fix.state.handle_toggle_edit_mode(), std::runtime_error) ;
		fix.check(0, "typed", "first trans") ;
		fix.check_saved(false, true, true) ;
	}

	// The memory's own method
	BOOST_AUTO_TEST_CASE( local_memory )
	{
		memory_local mem(app_props::get_props()) ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem.add_record(rec) ;
		mem.set_saved_flag(true) ;
		mem.record_was_edited(rec->clone()) ;
		BOOST_CHECK(mem.is_saved()) ;
		mem.record_was_edited(rec) ;
		BOOST_CHECK(! mem.is_saved()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// The page for a record that was just added, in the memory window. Leaving Edit
// Mode there changes the stored record directly, so the memory must be told.
BOOST_AUTO_TEST_SUITE( TestNewRecordPageNeedsSaving )

	struct new_page_view_fake : public page_view_fake
	{
		bool m_throw ;
		new_page_view_fake() : m_throw(false) {}
		void handle_enter_edit_mode_new_record()
		{
			page_view_fake::handle_enter_edit_mode_new_record() ;
			remember_names(m_elements) ;
			m_is_edit_mode = true ;
		}
		// what frame_view::handle_enter_edit_mode_new_record_glossary does
		void handle_enter_edit_mode_new_record_glossary()
		{
			page_view_fake::handle_enter_edit_mode_new_record_glossary() ;
			fill_new_glossary_page(m_elements) ;
			m_is_edit_mode = true ;
		}
		// what frame_view::handle_leave_edit_mode_new does
		void handle_leave_edit_mode_new(record_pointer &record)
		{
			page_view_fake::handle_leave_edit_mode_new(record) ;
			m_is_edit_mode = false ;
			update_nested() ;
			save_record_page(m_elements, record) ;
			if (m_throw)
			{
				throw std::runtime_error("failed part way") ;
			}
		}
		// what frame_view::handle_leave_edit_mode_new_record_glossary does
		bool handle_leave_edit_mode_new_record_glossary(memory_pointer mem, record_pointer &record)
		{
			page_view_fake::handle_leave_edit_mode_new_record_glossary(mem, record) ;
			m_is_edit_mode = false ;
			update_nested() ;
			return save_new_glossary_page(m_elements, mem, record) ;
		}
	} ;
	struct new_record_fixture
	{
		ViewStateNewMain state ;
		view_state_obj vso ;
		new_page_view_fake view ;
		record_pointer rec ;
		new_record_fixture() : vso(&state), rec(new record_local)
		{
			state.set_view(&view) ;
			rec->set_source(L"source") ;
			rec->set_trans(L"trans") ;
			vso.mem->add_record(rec) ;
			vso.listener.set_new_record(rec) ;
			vso.listener.set_new_record_memory_id(vso.mem->get_id()) ;
			state.show_content() ;
		}
		void enter()
		{
			vso.mem->set_saved_flag(true) ;
			state.handle_toggle_edit_mode() ;
			BOOST_REQUIRE(view.m_is_edit_mode) ;
		}
		void leave()
		{
			state.handle_toggle_edit_mode() ;
			BOOST_CHECK(! view.m_is_edit_mode) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( typed_translation )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK(! fix.vso.mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( typed_source )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.view.type(L"source", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_source_rich())) ;
		BOOST_CHECK(! fix.vso.mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( nothing_typed )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK(fix.vso.mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( error_part_way )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.view.m_throw = true ;
		BOOST_CHECK_THROW(fix.state.handle_toggle_edit_mode(), std::runtime_error) ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK(! fix.vso.mem->is_saved()) ;
	}
	// The memory was closed while the page was showing: there's nothing to mark
	BOOST_AUTO_TEST_CASE( memory_not_open )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.vso.listener.set_new_record_memory_id(fix.vso.mem->get_id() + 100) ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		BOOST_CHECK(fix.vso.mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( locked_memory )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.vso.mem->set_locked_on() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK(fix.vso.mem->is_saved()) ;
	}
	// Remote memories save each change themselves
	BOOST_AUTO_TEST_CASE( not_local )
	{
		new_record_fixture fix ;
		std::shared_ptr<TestEditsNeedSaving::remote_memory> mem(new TestEditsNeedSaving::remote_memory) ;
		mem->add_record(fix.rec) ;
		fix.vso.model->insert_memory(mem) ;
		fix.vso.listener.set_new_record_memory_id(mem->get_id()) ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL(0u, mem->m_num_edited) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #163: the "Added New Entry" page after its memory was closed. Like the match, search
// and review pages, it refuses Edit Mode, and drops edits made before the memory closed.
BOOST_AUTO_TEST_SUITE( TestNewRecordPageClosedMemory )

	using TestNewRecordPageNeedsSaving::new_record_fixture ;

	// The new record is in the first memory. `other` is a second, open one.
	struct closing_new_fixture : public new_record_fixture
	{
		memory_pointer other ;
		record_pointer other_rec ;
		closing_new_fixture() : other_rec(new record_local)
		{
			other = vso.model->add_memory() ;
			other_rec->set_source(L"other source") ;
			other_rec->set_trans(L"other trans") ;
			other->add_record(other_rec) ;
			other->set_saved_flag(true) ;
		}
		void close()
		{
			const size_t id = vso.mem->get_id() ;
			vso.mem.reset() ;
			BOOST_REQUIRE(vso.model->remove_memory_by_id(id)) ;
		}
		void check_other_untouched()
		{
			BOOST_CHECK_EQUAL(1u, other->size()) ;
			BOOST_CHECK(other->is_saved()) ;
			BOOST_CHECK_EQUAL("other trans", string2string(other_rec->get_trans_rich())) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( refuses_edit_mode )
	{
		closing_new_fixture fix ;
		fix.close() ;
		fix.vso.listener.m_feedback_int.clear() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(! fix.view.m_is_edit_mode) ;
		BOOST_REQUIRE_EQUAL(1u, fix.vso.listener.m_feedback_int.size()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.vso.listener.m_feedback_int[0]) ;
		fix.check_other_untouched() ;
	}
	BOOST_AUTO_TEST_CASE( drops_edits_when_closed_during_edit_mode )
	{
		closing_new_fixture fix ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.close() ;
		fix.leave() ;
		BOOST_REQUIRE(! fix.vso.listener.m_feedback_int.empty()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.vso.listener.m_feedback_int.back()) ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.rec->get_trans_rich())) ;
		fix.check_other_untouched() ;
	}
	// Another memory being closed isn't a reason to refuse
	BOOST_AUTO_TEST_CASE( other_memory_closed )
	{
		closing_new_fixture fix ;
		fix.vso.model->remove_memory_by_id(fix.other->get_id()) ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL(IDS_LEFT_EDIT_MODE, fix.vso.listener.m_feedback_int.back()) ;
	}
	// The glossary window's page has the same fix
	struct closing_new_gloss_fixture
	{
		ViewStateNewGloss state ;
		view_state_obj vso ;
		TestNewRecordPageNeedsSaving::new_page_view_fake view ;
		record_pointer rec ;
		closing_new_gloss_fixture() : vso(&state), rec(new record_local)
		{
			state.set_view(&view) ;
			rec->set_source(L"source") ;
			rec->set_trans(L"trans") ;
			vso.mem->add_record(rec) ;
			vso.listener.set_new_record(rec) ;
			vso.listener.set_new_record_memory_id(vso.mem->get_id()) ;
			state.show_content() ;
		}
		void close()
		{
			const size_t id = vso.mem->get_id() ;
			vso.mem.reset() ;
			BOOST_REQUIRE(vso.model->remove_memory_by_id(id)) ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( gloss_refuses_edit_mode )
	{
		closing_new_gloss_fixture fix ;
		fix.vso.model->add_memory() ;	// another glossary stays open
		fix.close() ;
		fix.vso.listener.m_feedback_int.clear() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(! fix.view.m_is_edit_mode) ;
		BOOST_REQUIRE_EQUAL(1u, fix.vso.listener.m_feedback_int.size()) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.vso.listener.m_feedback_int[0]) ;
	}
	BOOST_AUTO_TEST_CASE( gloss_drops_edits_when_closed_during_edit_mode )
	{
		closing_new_gloss_fixture fix ;
		memory_pointer other = fix.vso.model->add_memory() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_REQUIRE(fix.view.m_is_edit_mode) ;
		fix.view.type(L"trans", L"typed") ;
		fix.close() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_CHECK(! fix.view.m_is_edit_mode) ;
		BOOST_CHECK_EQUAL(IDS_NO_MATCHES, fix.vso.listener.m_feedback_int.back()) ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL(0u, other->size()) ;
	}
	// An open memory still works: edit the record on the page and it is saved there
	BOOST_AUTO_TEST_CASE( open_memory_saves_edit )
	{
		closing_new_fixture fix ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL(IDS_LEFT_EDIT_MODE, fix.vso.listener.m_feedback_int.back()) ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_trans_rich())) ;
		BOOST_REQUIRE_EQUAL(1u, fix.vso.mem->size()) ;
		BOOST_CHECK(fix.vso.mem->get_record_at(0) == fix.rec) ;
		BOOST_CHECK(! fix.vso.mem->is_saved()) ;
		fix.check_other_untouched() ;
	}

BOOST_AUTO_TEST_SUITE_END()

// The "Added New Entry" pages, in the memory and glossary windows (I1). A record's own
// text can have elements with field IDs in it. It's shown in the source and translation
// fields, and again in the hidden details, so those elements mustn't count as fields.
BOOST_AUTO_TEST_SUITE( TestNewRecordPageIds )

	using TestNewRecordPageNeedsSaving::new_record_fixture ;

	const wchar_t * const ids_text =L"first <SPAN id=\"validated\">no</SPAN> <SPAN id=\"reliability\">0</SPAN> "
		L"<SPAN id=\"source\">wrong</SPAN> <SPAN id=\"trans\">wrong</SPAN> <SPAN id=\"context\">wrong</SPAN> text" ;

	// Validated, reliability 5 and a context, none of which the page shows as a field
	void set_up(record_pointer rec, const wstring &source, const wstring &trans)
	{
		rec->set_source(source) ;
		rec->set_trans(trans) ;
		rec->set_context(L"context") ;
		rec->set_validated_on() ;
		rec->set_reliability(5) ;
	}
	void check(record_pointer rec, const wstring &source, const wstring &trans)
	{
		BOOST_CHECK_EQUAL(string2string(source), string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL(string2string(trans), string2string(rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL("context", string2string(rec->get_context_rich())) ;
		BOOST_CHECK(rec->is_validated()) ;
		BOOST_CHECK_EQUAL(5u, rec->get_reliability()) ;
	}

	// The memory window
	void check_main(const wstring &source, const wstring &trans)
	{
		new_record_fixture fix ;
		set_up(fix.rec, source, trans) ;
		fix.state.show_content() ;
		fix.enter() ;
		fix.leave() ;
		check(fix.rec, source, trans) ;
		BOOST_CHECK(fix.vso.mem->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( ids_in_source )
	{
		check_main(ids_text, L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( ids_in_trans )
	{
		check_main(L"source", ids_text) ;
	}
	BOOST_AUTO_TEST_CASE( ids_in_text_and_typed )
	{
		new_record_fixture fix ;
		set_up(fix.rec, ids_text, L"trans") ;
		fix.state.show_content() ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		check(fix.rec, ids_text, L"typed") ;
		BOOST_CHECK(! fix.vso.mem->is_saved()) ;
	}
	// A pasted element with a field's ID is part of the field's text
	BOOST_AUTO_TEST_CASE( id_pasted_in_field )
	{
		new_record_fixture fix ;
		set_up(fix.rec, L"source", L"trans") ;
		fix.state.show_content() ;
		fix.enter() ;
		const wstring pasted = L"pasted <SPAN id=\"reliability\">0</SPAN> <SPAN id=\"source\">wrong</SPAN>" ;
		fix.view.type(L"trans", pasted) ;
		fix.leave() ;
		check(fix.rec, L"source", pasted) ;
	}
	// A field of the user's own, outside the details, is still saved
	BOOST_AUTO_TEST_CASE( own_field_outside_details )
	{
		new_record_fixture fix ;
		fix.enter() ;
		fix.view.m_elements.push_back(page_element(L"td", L"note", L"my note")) ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("my note", string2string(fix.rec->get_item(L"note"))) ;
	}

	// The glossary window. Leaving Edit Mode removes the record and adds it again.
	struct new_gloss_fixture
	{
		ViewStateNewGloss state ;
		view_state_obj vso ;
		TestNewRecordPageNeedsSaving::new_page_view_fake view ;
		record_pointer rec ;
		new_gloss_fixture(const wstring &source, const wstring &trans) : vso(&state), rec(new record_local)
		{
			state.set_view(&view) ;
			set_up(rec, source, trans) ;
			vso.mem->add_record(rec) ;
			vso.listener.set_new_record(rec) ;
			vso.listener.set_new_record_memory_id(vso.mem->get_id()) ;
			state.show_content() ;
		}
		void enter()
		{
			state.handle_toggle_edit_mode() ;
			BOOST_REQUIRE(view.m_is_edit_mode) ;
		}
		void leave()
		{
			state.handle_toggle_edit_mode() ;
			BOOST_CHECK(! view.m_is_edit_mode) ;
		}
		// The page then shows "No context"
		void remove_context()
		{
			rec->set_context(wstring()) ;
			state.show_content() ;
			BOOST_REQUIRE_EQUAL(1u, view.count(L"context_tmp")) ;
		}
		void check_stored(const wstring &source, const wstring &trans)
		{
			BOOST_REQUIRE_EQUAL(1u, vso.mem->size()) ;
			BOOST_CHECK(vso.mem->get_record_at(0) == rec) ;
			BOOST_CHECK(vso.listener.get_new_record() == rec) ;
			check(rec, source, trans) ;
		}
	} ;
	// #126: the "No context" text on the page isn't part of the record
	BOOST_AUTO_TEST_CASE( gloss_no_context_is_not_saved )
	{
		new_gloss_fixture fix(L"source", L"trans") ;
		fix.remove_context() ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK(fix.rec->get_context_rich().empty()) ;
		BOOST_CHECK(fix.rec->get_data_map().empty()) ;
	}
	BOOST_AUTO_TEST_CASE( gloss_typed_context_is_saved )
	{
		new_gloss_fixture fix(L"source", L"trans") ;
		fix.remove_context() ;
		fix.enter() ;
		fix.view.type(L"context", L"typed") ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("typed", string2string(fix.rec->get_context_rich())) ;
		BOOST_CHECK(fix.rec->get_data_map().empty()) ;
	}
	BOOST_AUTO_TEST_CASE( gloss_own_context_is_kept )
	{
		new_gloss_fixture fix(L"source", L"trans") ;
		fix.rec->set_context(L"my context") ;
		fix.state.show_content() ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("my context", string2string(fix.rec->get_context_rich())) ;
	}
	// #135: if the page can't be read, the record stays in the glossary as it was
	BOOST_AUTO_TEST_CASE( gloss_error_part_way_keeps_record )
	{
		new_gloss_fixture fix(L"source", L"trans") ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		TestRowsPage::bad_element *bad = new TestRowsPage::bad_element ;
		bad->m_tag = L"TD" ;	// in capitals, so that only saving reads it
		bad->m_id = L"client" ;
		fix.view.m_elements.push_back(element_wrapper_ptr(bad)) ;
		BOOST_CHECK_THROW(fix.state.handle_toggle_edit_mode(), std::runtime_error) ;
		fix.check_stored(L"source", L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( gloss_ids_in_source )
	{
		new_gloss_fixture fix(ids_text, L"trans") ;
		fix.enter() ;
		fix.leave() ;
		fix.check_stored(ids_text, L"trans") ;
	}
	BOOST_AUTO_TEST_CASE( gloss_ids_in_trans )
	{
		new_gloss_fixture fix(L"source", ids_text) ;
		fix.enter() ;
		fix.leave() ;
		fix.check_stored(L"source", ids_text) ;
	}
	BOOST_AUTO_TEST_CASE( gloss_ids_in_text_and_typed )
	{
		new_gloss_fixture fix(ids_text, L"trans") ;
		fix.enter() ;
		fix.view.type(L"trans", L"typed") ;
		fix.leave() ;
		fix.check_stored(ids_text, L"typed") ;
	}
	BOOST_AUTO_TEST_CASE( gloss_id_pasted_in_field )
	{
		new_gloss_fixture fix(L"source", L"trans") ;
		fix.enter() ;
		const wstring pasted = L"pasted <SPAN id=\"validated\">no</SPAN> <SPAN id=\"trans\">wrong</SPAN>" ;
		fix.view.type(L"source", pasted) ;
		fix.leave() ;
		fix.check_stored(pasted, L"trans") ;
	}

BOOST_AUTO_TEST_SUITE_END()

// A real page, in memory. It must list the elements inside a cell, and say where they are.
BOOST_AUTO_TEST_SUITE( TestRealPageElements )
	BOOST_AUTO_TEST_CASE( contains )
	{
		::CoInitialize(NULL) ;
		{
			CComPtr<IUnknown> unknown ;
			BOOST_REQUIRE(SUCCEEDED(unknown.CoCreateInstance(L"htmlfile"))) ;
			CComQIPtr<MSHTML::IHTMLDocument2> doc(unknown) ;
			BOOST_REQUIRE(doc) ;
			CComSafeArray<VARIANT> strings ;
			strings.Add(CComVariant(L"<html><body><table><tr id=\"0\"><td id=\"source\">x <span id=\"7\">y</span></td><td id=\"trans\">z</td></tr></table></body></html>")) ;
			doc->raw_write(*strings.GetSafeArrayPtr()) ;
			doc->raw_close() ;
			html::collection_ptr all ;
			BOOST_REQUIRE(SUCCEEDED(doc->get_all(&all))) ;
			std::map<wstring, element_wrapper_ptr> elements ;
			for (int i = 0 ; i < all->length ; ++i)
			{
				MSHTML::IHTMLElementPtr element = all->item(_variant_t(i), _variant_t(0)) ;
				elements[BSTR2wstring(element->id)] = make_element_wrapper(element) ;
			}
			BOOST_REQUIRE(elements[L"0"] && elements[L"source"] && elements[L"7"] && elements[L"trans"]) ;
			BOOST_CHECK(elements[L"source"]->contains(elements[L"7"])) ;
			BOOST_CHECK(elements[L"0"]->contains(elements[L"7"])) ;
			BOOST_CHECK(elements[L"0"]->contains(elements[L"trans"])) ;
			BOOST_CHECK(! elements[L"trans"]->contains(elements[L"7"])) ;
			BOOST_CHECK(! elements[L"source"]->contains(elements[L"trans"])) ;
			BOOST_CHECK(! elements[L"7"]->contains(elements[L"source"])) ;
		}
		::CoUninitialize() ;
	}
BOOST_AUTO_TEST_SUITE_END()


// Compact view hides the main window, and its page isn't drawn.
BOOST_AUTO_TEST_SUITE( TestCompactView )

	struct counting_state : public ViewStateInitialMain
	{
		int m_drawn ;
		counting_state() : m_drawn(0) {}
		void show_content() { ++m_drawn ; }
	} ;

	// The real restore code, with plain windows instead of the real ones. They have no
	// size, and the visible one is off the screen.
	struct compact_fixture
	{
		frame_ptr frame ;
		counting_state state ;
		HWND main_window ;
		HWND compact_window ;

		compact_fixture() : frame(make_frame()),
			main_window(::CreateWindow(_T("STATIC"), _T(""), WS_POPUP, -500, -500, 0, 0, NULL, NULL, NULL, NULL)),
			compact_window(::CreateWindow(_T("STATIC"), _T(""), WS_POPUP, -500, -500, 0, 0, NULL, NULL, NULL, NULL))
		{
			BOOST_REQUIRE(main_window != NULL && compact_window != NULL) ;
			::ShowWindow(compact_window, SW_SHOWNOACTIVATE) ;
			frame->m_hWnd = main_window ;
			frame->m_min_view.m_hWnd = compact_window ;
			// compact view draws nothing for a concordance, so it doesn't need a browser
			frame->set_display_state(WindowListener::CONCORDANCE_DISPLAY_STATE) ;
			frame->m_view_state = &state ;
		}
		~compact_fixture()
		{
			frame->m_hWnd = NULL ;
			frame->m_min_view.m_hWnd = NULL ;
			::DestroyWindow(compact_window) ;
			::DestroyWindow(main_window) ;
		}
		void restore()
		{
			WindowsMessage message ;
			frame->on_user_view_min_end(message) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( restore_draws_changes )
	{
		compact_fixture fix ;
		fix.frame->show_view_content() ;
		BOOST_REQUIRE_EQUAL(0, fix.state.m_drawn) ;
		fix.restore() ;
		BOOST_CHECK(! ::IsWindowVisible(fix.compact_window)) ;
		BOOST_CHECK(::IsWindowVisible(fix.main_window)) ;
		BOOST_CHECK_EQUAL(1, fix.state.m_drawn) ;
	}
	// The scroll position, for example, should stay the same.
	BOOST_AUTO_TEST_CASE( restore_draws_nothing_if_nothing_changed )
	{
		compact_fixture fix ;
		fix.restore() ;
		BOOST_CHECK(! ::IsWindowVisible(fix.compact_window)) ;
		BOOST_CHECK_EQUAL(0, fix.state.m_drawn) ;
	}
	// Scripts can hide compact view, then show the main window instead.
	BOOST_AUTO_TEST_CASE( visible_draws_changes )
	{
		compact_fixture fix ;
		fix.frame->show_view_content() ;
		fix.frame->put_visible(SW_HIDE) ;
		BOOST_CHECK(! ::IsWindowVisible(fix.compact_window)) ;
		BOOST_CHECK_EQUAL(0, fix.state.m_drawn) ;
		fix.frame->put_visible(SW_SHOWNOACTIVATE) ;
		BOOST_CHECK(::IsWindowVisible(fix.main_window)) ;
		BOOST_CHECK_EQUAL(1, fix.state.m_drawn) ;
	}
	BOOST_AUTO_TEST_CASE( hiding_the_main_window_draws_nothing )
	{
		compact_fixture fix ;
		fix.frame->show_view_content() ;
		::ShowWindow(fix.compact_window, SW_HIDE) ;
		fix.frame->put_visible(SW_HIDE) ;
		BOOST_CHECK_EQUAL(0, fix.state.m_drawn) ;
	}
	BOOST_AUTO_TEST_CASE( drawn_only_once )
	{
		compact_fixture fix ;
		fix.frame->show_view_content() ;
		fix.restore() ;
		fix.frame->m_glossary_windows.m_glossary_windows.clear() ;	// it has no window
		fix.frame->put_visible(SW_SHOWNOACTIVATE) ;
		BOOST_CHECK_EQUAL(1, fix.state.m_drawn) ;
	}

	// Compact view can change the record being edited (with Correct Translation, for
	// example). Leaving Edit Mode later would put the old text back.
	bool leaves_edit_mode(bool is_edit_mode)
	{
		frame_ptr frame = make_frame() ;
		view_interface_fake view ;
		view.m_is_edit_mode = is_edit_mode ;
		frame->m_view_state->set_view(&view) ;
		frame->m_sensing_variable.clear() ;
		WindowsMessage message ;
		frame->on_view_min_begin(message) ;
		const std::vector<string> &calls = frame->m_sensing_variable ;
		return std::find(calls.begin(), calls.end(), string("on_view_edit_mode")) != calls.end() ;
	}
	BOOST_AUTO_TEST_CASE( leaves_edit_mode_first )
	{
		BOOST_CHECK(leaves_edit_mode(true)) ;
		BOOST_CHECK(! leaves_edit_mode(false)) ;
	}

	bool has_call(const std::vector<string> &calls, const string &name)
	{
		return std::find(calls.begin(), calls.end(), name) != calls.end() ;
	}

	// G7: saving the memory window's edits looks up the glossary again, and that turns
	// the glossary window's Edit Mode off without saving. In the test, the memory
	// window doesn't save, so this view does what that lookup would do.
	struct gloss_view_after_lookup : public view_interface_fake
	{
		MemoryWindowFrame *m_frame ;
		gloss_view_after_lookup() : m_frame(NULL) {}
		bool is_edit_mode()
		{
			if (has_call(m_frame->m_sensing_variable, "on_view_edit_mode"))
			{
				return false ;
			}
			return view_interface_fake::is_edit_mode() ;
		}
	} ;

	// The memory window and two glossary windows, each in Edit Mode or not.
	struct glossary_edit_fixture
	{
		frame_ptr frame ;
		view_interface_fake view ;
		gloss_view_after_lookup gloss_views[2] ;
		gloss_window_pointer glossaries[2] ;

		glossary_edit_fixture(bool memory_edit_mode, bool first_edit_mode, bool second_edit_mode)
			: frame(make_frame())
		{
			view.m_is_edit_mode = memory_edit_mode ;
			frame->m_view_state->set_view(&view) ;
			frame->m_glossary_windows.m_glossary_windows.clear() ;
			const bool gloss_edit_mode[2] = { first_edit_mode, second_edit_mode } ;
			for (int i = 0 ; i < 2 ; ++i)
			{
				glossaries[i] = frame->m_glossary_windows.add(app_props::get_props()) ;
				gloss_views[i].m_frame = frame.get() ;
				gloss_views[i].m_is_edit_mode = gloss_edit_mode[i] ;
				glossaries[i]->m_view_state->set_view(&gloss_views[i]) ;
			}
		}
		~glossary_edit_fixture()
		{
			frame->m_glossary_windows.m_glossary_windows.clear() ;
		}
		void compact_view()
		{
			frame->m_sensing_variable.clear() ;
			WindowsMessage message ;
			frame->on_view_min_begin(message) ;
		}
		// View > Edit Mode in that glossary window, which saves the edits when leaving it
		bool glossary_left_edit_mode(int i)
		{
			return has_call(glossaries[i]->m_sensing_variable, "on_view_edit_mode") ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( glossary_edits_saved_first )
	{
		glossary_edit_fixture fix(true, true, true) ;
		fix.compact_view() ;
		BOOST_CHECK(fix.glossary_left_edit_mode(0)) ;
		BOOST_CHECK(fix.glossary_left_edit_mode(1)) ;
		BOOST_CHECK(has_call(fix.frame->m_sensing_variable, "on_view_edit_mode")) ;
	}
	BOOST_AUTO_TEST_CASE( only_glossaries_in_edit_mode )
	{
		glossary_edit_fixture fix(true, false, true) ;
		fix.compact_view() ;
		// or Edit Mode would be turned on
		BOOST_CHECK(! fix.glossary_left_edit_mode(0)) ;
		BOOST_CHECK(fix.glossary_left_edit_mode(1)) ;
	}
	// The glossary's edits are only lost because the memory window saves. Without
	// that, its Edit Mode stays on, as in 3.0.2.
	BOOST_AUTO_TEST_CASE( glossary_kept_if_memory_not_in_edit_mode )
	{
		glossary_edit_fixture fix(false, true, true) ;
		fix.compact_view() ;
		BOOST_CHECK(! fix.glossary_left_edit_mode(0)) ;
		BOOST_CHECK(! fix.glossary_left_edit_mode(1)) ;
		BOOST_CHECK(! has_call(fix.frame->m_sensing_variable, "on_view_edit_mode")) ;
	}

	// L1: if a glossary window's edits can't be saved, they're dropped with a message in
	// its status bar. The memory window's glossary lookup then shows "Found N matches"
	// there, and compact view hides the window, so the message must be shown again.

	// What the memory window's glossary lookup does to the glossary windows' status
	// bars. In the test, the memory window's View > Edit Mode only runs its checks.
	struct lookup_state : public ViewStateInitialMain
	{
		GlossWinCollection *m_glossaries ;
		lookup_state() : m_glossaries(NULL) {}
		bool has_removed_record()
		{
			FOREACH(gloss_window_pointer gloss, m_glossaries->m_glossary_windows)
			{
				gloss->user_feedback(CString(L"Found 2 matches")) ;
			}
			return false ;
		}
	} ;

	// Two glossary windows in Edit Mode, each with a new record in its own glossary
	struct dropped_glossary_fixture
	{
		frame_ptr frame ;
		lookup_state state ;
		view_interface_fake view ;
		view_interface_fake gloss_views[2] ;
		gloss_window_pointer glossaries[2] ;
		memory_pointer gloss_mems[2] ;

		dropped_glossary_fixture(bool memory_edit_mode) : frame(make_frame())
		{
			frame->init_state(&state) ;
			state.m_glossaries = &frame->m_glossary_windows ;
			view.m_is_edit_mode = memory_edit_mode ;
			state.set_view(&view) ;
			frame->m_view_state = &state ;
			frame->m_glossary_windows.m_glossary_windows.clear() ;
			for (int i = 0 ; i < 2 ; ++i)
			{
				glossaries[i] = frame->m_glossary_windows.add(app_props::get_props()) ;
				gloss_mems[i] = glossaries[i]->get_model()->add_memory() ;
				gloss_mems[i]->set_is_memory(false) ;
				record_pointer rec(new record_local) ;
				rec->set_source(L"flange") ;
				rec->set_trans(L"bride") ;
				BOOST_REQUIRE(glossaries[i]->add_record(gloss_mems[i], rec)) ;
				gloss_views[i].m_is_edit_mode = true ;
				glossaries[i]->m_view_state->set_view(&gloss_views[i]) ;
			}
		}
		~dropped_glossary_fixture()
		{
			frame->m_glossary_windows.m_glossary_windows.clear() ;
		}
		void compact_view()
		{
			frame->m_sensing_variable.clear() ;
			for (int i = 0 ; i < 2 ; ++i)
			{
				glossaries[i]->m_sensing_variable.clear() ;
			}
			WindowsMessage message ;
			frame->on_view_min_begin(message) ;
		}
		// True if `text` is the last of these messages that the glossary window showed
		bool last_message_is(int i, const string &text)
		{
			const std::vector<string> &calls = glossaries[i]->m_sensing_variable ;
			const string messages[] = { "Found 2 matches", string(resource_string_a(IDS_GLOSSARY_LOCKED)),
				string(resource_string_a(IDS_NO_MATCHES)), string(resource_string_a(IDS_MEMORY_LOCKED)), string(resource_string_a(IDS_LEFT_EDIT_MODE)) } ;
			for (std::vector<string>::const_reverse_iterator it = calls.rbegin() ; it != calls.rend() ; ++it)
			{
				if (std::find(messages, messages + 5, *it) != messages + 5)
				{
					return *it == text ;
				}
			}
			return false ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( locked_glossary_message_shown_after_lookup )
	{
		dropped_glossary_fixture fix(true) ;
		fix.gloss_mems[0]->set_locked_on() ;
		fix.compact_view() ;
		BOOST_CHECK(fix.last_message_is(0, string(resource_string_a(IDS_GLOSSARY_LOCKED)))) ;
		// its edits could be saved
		BOOST_CHECK(fix.last_message_is(1, "Found 2 matches")) ;
	}
	// A glossary window can show a memory file
	BOOST_AUTO_TEST_CASE( locked_memory_message_shown_after_lookup )
	{
		dropped_glossary_fixture fix(true) ;
		fix.gloss_mems[1]->set_is_memory(true) ;
		fix.gloss_mems[1]->set_locked_on() ;
		fix.compact_view() ;
		BOOST_CHECK(fix.last_message_is(0, "Found 2 matches")) ;
		BOOST_CHECK(fix.last_message_is(1, string(resource_string_a(IDS_MEMORY_LOCKED)))) ;
	}
	// A glossary page whose memory has been closed
	struct closed_gloss_state : public ViewStateNewGloss
	{
		bool has_closed_memory() { return true ; }
	} ;
	BOOST_AUTO_TEST_CASE( closed_glossary_message_shown_after_lookup )
	{
		dropped_glossary_fixture fix(true) ;
		closed_gloss_state closed ;
		fix.glossaries[1]->init_state(&closed) ;
		closed.set_view(&fix.gloss_views[1]) ;
		fix.glossaries[1]->m_view_state = &closed ;
		fix.compact_view() ;
		BOOST_CHECK(fix.last_message_is(0, "Found 2 matches")) ;
		BOOST_CHECK(fix.last_message_is(1, string(resource_string_a(IDS_NO_MATCHES)))) ;
		fix.glossaries[1]->m_view_state = &fix.glossaries[1]->m_view_state_new ;
	}
	// A glossary page whose edits are saved
	struct saved_gloss_state : public ViewStateNewGloss
	{
		bool has_removed_record()
		{
			m_window_listener->user_feedback(IDS_LEFT_EDIT_MODE) ;
			return false ;
		}
	} ;
	// Only a reason for dropped edits is shown again
	BOOST_AUTO_TEST_CASE( saved_glossary_message_not_shown_again )
	{
		dropped_glossary_fixture fix(true) ;
		saved_gloss_state saved ;
		fix.glossaries[1]->init_state(&saved) ;
		saved.set_view(&fix.gloss_views[1]) ;
		fix.glossaries[1]->m_view_state = &saved ;
		fix.compact_view() ;
		BOOST_CHECK(has_call(fix.glossaries[1]->m_sensing_variable, string(resource_string_a(IDS_LEFT_EDIT_MODE)))) ;
		BOOST_CHECK(fix.last_message_is(1, "Found 2 matches")) ;
		fix.glossaries[1]->m_view_state = &fix.glossaries[1]->m_view_state_new ;
	}
	// What the window remembers, to show again: only the main status text
	BOOST_AUTO_TEST_CASE( status_text_is_first_pane )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss(props) ;
		gloss.user_feedback(CString(L"one")) ;
		BOOST_CHECK(gloss.m_status_text == CString(L"one")) ;
		gloss.user_feedback(IDS_NO_MATCHES) ;
		BOOST_CHECK(gloss.m_status_text == resource_string(IDS_NO_MATCHES)) ;
		gloss.user_feedback(tstring(_T("three"))) ;
		BOOST_CHECK(gloss.m_status_text == CString(L"three")) ;
		gloss.user_feedback(CString(L"50%"), 2) ;
		gloss.user_feedback(IDS_GLOSSARY_LOCKED, 1) ;
		gloss.user_feedback(tstring(_T("other pane")), 2) ;
		BOOST_CHECK(gloss.m_status_text == CString(L"three")) ;
	}
	// Shown once, not again on the next compact view
	BOOST_AUTO_TEST_CASE( dropped_message_shown_once )
	{
		dropped_glossary_fixture fix(true) ;
		fix.gloss_mems[0]->set_locked_on() ;
		fix.compact_view() ;
		fix.gloss_mems[0]->set_locked_off() ;
		fix.compact_view() ;
		BOOST_CHECK(fix.last_message_is(0, "Found 2 matches")) ;
	}
	// The memory window isn't saved, so there's no lookup, and the glossary windows
	// stay in Edit Mode
	BOOST_AUTO_TEST_CASE( no_message_if_memory_not_in_edit_mode )
	{
		dropped_glossary_fixture fix(false) ;
		fix.gloss_mems[0]->set_locked_on() ;
		fix.compact_view() ;
		BOOST_CHECK(! fix.last_message_is(0, string(resource_string_a(IDS_GLOSSARY_LOCKED)))) ;
		BOOST_CHECK(! fix.last_message_is(0, "Found 2 matches")) ;
	}

	// The memory window draws these review pages itself.
	BOOST_AUTO_TEST_CASE( reviewed_records_are_up_to_date )
	{
		frame_ptr frame = make_frame() ;
		memory_pointer mem = frame->get_model()->add_memory() ;
		frame->add_by_id(7, L"source", L"trans") ;
		BOOST_CHECK(! frame->m_view_state_review.is_page_out_of_date()) ;
		frame->view_by_id(8, L"other source", L"other trans") ;
		BOOST_CHECK(! frame->m_view_state_review.is_page_out_of_date()) ;
		frame->m_view_interface.set_text(L"") ;
		BOOST_CHECK(frame->m_view_state_review.is_page_out_of_date()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #129: adding a memory or glossary clears the page. If the user is editing it, those
// edits must be saved first.
BOOST_AUTO_TEST_SUITE( TestNewFileSavesPageEdits )

	// What happened, in order
	typedef std::vector<string> event_list ;

	// Leaving Edit Mode saves the page. In the tests, the windows' View > Edit Mode only
	// runs its checks, so this notes when that is, and how many memories are open then.
	template<class STATE>
	struct saving_state : public STATE
	{
		event_list *m_events ;
		view_interface_fake *m_fake_view ;
		string m_name ;
		int m_error ;	// why the edits can't be saved, or 0
		saving_state() : m_events(NULL), m_fake_view(NULL), m_error(0) {}
		bool has_removed_record()
		{
			m_events->push_back(m_name + " saved with " + int2string(static_cast<int>(m_model->size()))) ;
			m_fake_view->m_is_edit_mode = false ;
			if (m_error)
			{
				m_window_listener->user_feedback(m_error) ;
			}
			return false ;
		}
	} ;

	struct edit_fixture
	{
		event_list events ;
		frame_ptr frame ;
		gloss_window_pointer gloss ;
		view_interface_fake view ;
		view_interface_fake gloss_view ;
		saving_state<ViewStateInitialMain> state ;
		saving_state<ViewStateInitialGloss> gloss_state ;

		edit_fixture(bool is_editing, bool is_editing_gloss) : frame(make_frame())
		{
			frame->m_glossary_windows.m_glossary_windows.clear() ;
			gloss = frame->m_glossary_windows.add(app_props::get_props()) ;

			frame->init_state(&state) ;
			state.m_events = &events ;
			state.m_fake_view = &view ;
			state.m_name = "memory" ;
			state.set_view(&view) ;
			view.m_is_edit_mode = is_editing ;
			frame->m_view_state = &state ;

			gloss->init_state(&gloss_state) ;
			gloss_state.m_events = &events ;
			gloss_state.m_fake_view = &gloss_view ;
			gloss_state.m_name = "glossary" ;
			gloss_state.set_view(&gloss_view) ;
			gloss_view.m_is_edit_mode = is_editing_gloss ;
			gloss->m_view_state = &gloss_state ;

			frame->get_model()->add_memory() ;
			gloss->get_model()->add_memory() ;
		}
		~edit_fixture()
		{
			gloss->m_view_state = &gloss->m_view_state_initial ;
			frame->m_view_state = &frame->m_view_state_initial ;
			frame->m_glossary_windows.m_glossary_windows.clear() ;
		}
		void new_memory()
		{
			WindowsMessage message ;
			frame->on_file_new(message) ;
		}
		string all_events() const
		{
			return boost::join(events, ", ") ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( new_memory_saves_first )
	{
		edit_fixture fix(true, false) ;
		fix.new_memory() ;
		BOOST_CHECK_EQUAL("memory saved with 1", fix.all_events()) ;
		BOOST_CHECK_EQUAL(2u, fix.frame->get_model()->size()) ;
	}
	// Saving the memory page looks up the glossary, which drops its edits
	BOOST_AUTO_TEST_CASE( new_memory_saves_glossary_page_before_that )
	{
		edit_fixture fix(true, true) ;
		fix.new_memory() ;
		BOOST_CHECK_EQUAL("glossary saved with 1, memory saved with 1", fix.all_events()) ;
	}
	BOOST_AUTO_TEST_CASE( new_memory_without_edits )
	{
		edit_fixture fix(false, true) ;
		fix.new_memory() ;
		BOOST_CHECK_EQUAL("", fix.all_events()) ;
		BOOST_CHECK(fix.gloss_view.m_is_edit_mode) ;
		BOOST_CHECK_EQUAL(2u, fix.frame->get_model()->size()) ;
	}
	// Opening a remote memory at startup, for example
	BOOST_AUTO_TEST_CASE( added_memory_saves_first )
	{
		edit_fixture fix(true, false) ;
		fix.frame->add_memory(fix.frame->get_model()->create_memory()) ;
		BOOST_CHECK_EQUAL("memory saved with 1", fix.all_events()) ;
	}
	BOOST_AUTO_TEST_CASE( new_memory_says_why_edits_were_not_saved )
	{
		edit_fixture fix(true, false) ;
		fix.state.m_error = IDS_MEMORY_LOCKED ;
		fix.new_memory() ;
		BOOST_CHECK(fix.frame->m_status_text == resource_string(IDS_MEMORY_LOCKED)) ;
	}
	BOOST_AUTO_TEST_CASE( new_memory_message_if_saved )
	{
		edit_fixture fix(true, false) ;
		fix.new_memory() ;
		BOOST_CHECK(fix.frame->m_status_text == resource_string(IDS_NEW)) ;
	}

	BOOST_AUTO_TEST_CASE( new_glossary_saves_first )
	{
		edit_fixture fix(true, true) ;
		fix.gloss->on_file_new() ;
		BOOST_CHECK_EQUAL("glossary saved with 1", fix.all_events()) ;
		BOOST_CHECK_EQUAL(2u, fix.gloss->get_model()->size()) ;
		BOOST_CHECK(fix.view.m_is_edit_mode) ;
	}
	BOOST_AUTO_TEST_CASE( new_glossary_says_why_edits_were_not_saved )
	{
		edit_fixture fix(false, true) ;
		fix.gloss_state.m_error = IDS_GLOSSARY_LOCKED ;
		fix.gloss->on_file_new() ;
		BOOST_CHECK(fix.gloss->m_status_text == resource_string(IDS_GLOSSARY_LOCKED)) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #127: rule matches aren't from a glossary, so saving the page leaves them out
namespace
{
	search_match_ptr make_rule_match()
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"rule source") ;
		rec->set_trans(L"rule trans") ;
		search_match_ptr rule(new search_match) ;
		rule->set_memory_id(RULE_MEMORY_ID) ;
		rule->set_record(rec) ;
		rule->set_values_to_record() ;
		return rule ;
	}
}

BOOST_AUTO_TEST_SUITE( TestRuleMatchPage )

	BOOST_AUTO_TEST_CASE( rule_match_is_not_saved )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		search_match_ptr rule = make_rule_match() ;
		edit_page::match_list found(1, rule) ;
		found.push_back(fix.found[1]) ;
		fix.results.set_matches(found) ;
		fix.show() ;
		fix.enter() ;
		fix.gloss_view.type(L"trans", L"typed rule", 0) ;
		fix.gloss_view.type(L"trans", L"typed", 1) ;
		fix.leave() ;

		BOOST_CHECK_EQUAL(1u, fix.mems[0]->size()) ;
		BOOST_CHECK_EQUAL(1u, fix.mems[1]->size()) ;
		// the first glossary, which is the last one added
		BOOST_CHECK(fix.vso.model->get_first_memory() == fix.mems[2]) ;
		BOOST_CHECK_EQUAL(1u, fix.mems[2]->size()) ;
		fix.check_unchanged(0) ;
		fix.check(1, "second source", "typed") ;
		BOOST_REQUIRE_EQUAL(2u, fix.results.size()) ;
		BOOST_CHECK(fix.results.at(0) == rule) ;
		BOOST_CHECK_EQUAL("rule trans", string2string(rule->get_record()->get_trans_rich())) ;
	}

	// The page must not say that all records were deleted
	BOOST_AUTO_TEST_CASE( only_rule_matches )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		search_match_ptr rule = make_rule_match() ;
		fix.results.set_matches(edit_page::match_list(1, rule)) ;
		fix.show() ;
		fix.enter() ;
		fix.leave() ;

		BOOST_REQUIRE_EQUAL(1u, fix.results.size()) ;
		BOOST_CHECK(fix.results.at(0) == rule) ;
		fix.check_text(L"trans", 0, "rule trans") ;
		for (size_t i = 0 ; i < 3 ; ++i)
		{
			BOOST_CHECK_EQUAL(1u, fix.mems[i]->size()) ;
			fix.check_unchanged(i) ;
		}
	}

	// The first glossary's lock has nothing to do with a rule match
	BOOST_AUTO_TEST_CASE( first_glossary_locked )
	{
		TestGlossaryEditMode::gloss_match_fixture fix ;
		edit_page::match_list found(1, make_rule_match()) ;
		found.push_back(fix.found[1]) ;
		fix.results.set_matches(found) ;
		fix.vso.model->get_first_memory()->set_locked_on() ;
		fix.show() ;
		fix.enter() ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #132: if saving a search results page fails part way, emptied records leave the
// list, and the first error is reported. A record that couldn't be added back stays
// in the list, because its last copy is there.
namespace
{
	struct failing_rows_fixture : public rows_fixture
	{
		std::shared_ptr<TestFailedSearch::failing_memory> failing ;

		// The second record is in a memory that can fail to add it back
		failing_rows_fixture() : failing(new TestFailedSearch::failing_memory)
		{
			vso.model->insert_memory(failing) ;
			failing->add_record(recs[1]) ;
			found[1]->set_memory_id(failing->get_id()) ;
			failing->m_is_add_failing = true ;
		}
		void add_bad_row()
		{
			add(L"tr", L"1") ;
			TestRowsPage::bad_element *bad = new TestRowsPage::bad_element ;
			bad->m_tag = L"td" ;
			bad->m_id = L"source" ;
			page.push_back(element_wrapper_ptr(bad)) ;
		}
		string save_error()
		{
			try
			{
				save() ;
			}
			catch (std::runtime_error &e)
			{
				return e.what() ;
			}
			return "no error" ;
		}
		// The second record isn't in its memory, but turning Edit Mode on and off
		// again adds it back
		void check_second_can_be_added(const wstring &name)
		{
			BOOST_CHECK_EQUAL(0u, failing->size()) ;
			BOOST_REQUIRE_EQUAL(2u, results.size()) ;
			BOOST_CHECK(results.at(0) == found[0]) ;
			BOOST_CHECK(results.at(1) == found[1]) ;

			failing->m_is_add_failing = false ;
			page.clear() ;
			add_row(L"0", L"new first") ;
			add_row(L"1", name) ;
			save() ;
			BOOST_CHECK(failing->holds_record(recs[1])) ;
			check(1, string2string(name) + " source", string2string(name) + " trans") ;
			BOOST_CHECK_EQUAL(2u, results.size()) ;
		}
	} ;
}

BOOST_AUTO_TEST_SUITE( TestRowsPageAddFails )

	BOOST_AUTO_TEST_CASE( record_not_added_stays_in_list )
	{
		failing_rows_fixture fix ;
		fix.add_row(L"0", L"new first") ;
		fix.add_row(L"1", L"new second") ;
		BOOST_CHECK_EQUAL("the record can't be added", fix.save_error()) ;
		fix.check(0, "new first source", "new first trans") ;
		fix.check(1, "new second source", "new second trans") ;
		fix.check_second_can_be_added(L"new second") ;
	}

	BOOST_AUTO_TEST_CASE( first_error_is_reported )
	{
		failing_rows_fixture fix ;
		fix.add_row(L"0", L"new first") ;
		fix.add_bad_row() ;
		BOOST_CHECK_EQUAL("the page can't be read", fix.save_error()) ;
		fix.check_unchanged(1) ;
		fix.check_second_can_be_added(L"second") ;
	}

	// A record emptied before the failure is gone from the list too
	BOOST_AUTO_TEST_CASE( emptied_record_leaves_list )
	{
		rows_fixture fix ;
		fix.add(L"tr", L"0") ;
		fix.add(L"td", L"source") ;
		fix.add(L"td", L"trans") ;
		fix.add(L"tr", L"1") ;
		TestRowsPage::bad_element *bad = new TestRowsPage::bad_element ;
		bad->m_tag = L"td" ;
		bad->m_id = L"source" ;
		fix.page.push_back(element_wrapper_ptr(bad)) ;
		BOOST_CHECK_THROW(fix.save(), std::runtime_error) ;
		BOOST_CHECK_EQUAL(0u, fix.mems[0]->size()) ;
		BOOST_CHECK(fix.mems[1]->holds_record(fix.recs[1])) ;
		BOOST_REQUIRE_EQUAL(1u, fix.results.size()) ;
		BOOST_CHECK(fix.results.at(0) == fix.found[1]) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// The same with Memory Serves, which gets a DELETE and then a POST for each record
BOOST_AUTO_TEST_SUITE( TestRowsPageRemoteAddFails )

	http_response response(int status, const string &body)
	{
		http_response r ;
		r.status = status ;
		r.body = body ;
		return r ;
	}

	BOOST_AUTO_TEST_CASE( edits_can_be_saved_again )
	{
		rows_fixture fix ;
		std::shared_ptr<FakeTransport> server = FakeTransport::from_fixtures() ;
		std::shared_ptr<memory_remote> mem(new memory_remote(app_props::get_props(), .5, server)) ;
		mem->connect(L"http://localhost:8765/api/v1/memories/1", L"translator", L"translator-pass") ;
		fix.vso.model->insert_memory(mem) ;
		fix.recs[1]->set_id(7) ;
		fix.found[1]->set_memory_id(mem->get_id()) ;
		fix.add_row(L"1", L"new second") ;

		server->requests.clear() ;
		server->script(response(204, "")) ;
		server->fail_next(L"WinHTTP: timed out") ;
		BOOST_CHECK_THROW(fix.save(), except::CException) ;
		BOOST_REQUIRE_EQUAL(2u, server->requests.size()) ;
		BOOST_CHECK(server->requests[0].method == L"DELETE") ;
		BOOST_CHECK(server->requests[1].method == L"POST") ;
		BOOST_REQUIRE_EQUAL(2u, fix.results.size()) ;
		fix.check(1, "new second source", "new second trans") ;

		// the record is no longer on the server
		server->requests.clear() ;
		server->script(response(404, "{\"error\":{\"code\":\"not_found\",\"message\":\"gone\"}}")) ;
		server->script(response(201, "{\"id\":31,\"memory_id\":1,\"source\":\"new second source\",\"trans\":\"new second trans\","
			"\"context\":\"\",\"created_by\":\"translator\",\"modified_by\":\"translator\","
			"\"date_created\":\"2026-11-02T09:00:00Z\",\"last_modified\":\"2026-11-03T09:00:00Z\","
			"\"reliability\":0,\"validated\":false,\"ref_count\":0}")) ;
		fix.save() ;
		BOOST_REQUIRE_EQUAL(2u, server->requests.size()) ;
		BOOST_CHECK(server->requests[1].method == L"POST") ;
		BOOST_CHECK(server->requests[1].body.find("new second trans") != string::npos) ;
		BOOST_CHECK_EQUAL(31u, fix.recs[1]->get_id()) ;
		BOOST_CHECK_EQUAL(1u, fix.results.size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #132: the links on the page use positions in the list, so a page that has lost a
// record must be drawn again, even if saving fails
BOOST_AUTO_TEST_SUITE( TestRedrawAfterFailedSave )

	// The first record is emptied, and the second can't be added
	template<class FIXTURE>
	void check_redrawn()
	{
		FIXTURE fix ;
		std::shared_ptr<TestFailedSearch::failing_memory> failing(new TestFailedSearch::failing_memory) ;
		fix.vso.model->insert_memory(failing) ;
		failing->add_record(fix.recs[1]) ;
		fix.found[1]->set_memory_id(failing->get_id()) ;
		fix.show() ;
		fix.enter() ;
		page_view_fake &view = fix.shown() ;
		view.type(L"source", L"", 0) ;
		view.type(L"trans", L"", 0) ;
		view.type(L"trans", L"typed", 1) ;
		failing->m_is_add_failing = true ;

		string error ;
		try
		{
			fix.state.handle_toggle_edit_mode() ;
		}
		catch (std::runtime_error &e)
		{
			error = e.what() ;
		}
		BOOST_CHECK_EQUAL("the record can't be added", error) ;

		BOOST_CHECK(! view.m_is_edit_mode) ;
		BOOST_REQUIRE_EQUAL(1u, fix.results.size()) ;
		BOOST_CHECK(fix.results.at(0) == fix.found[1]) ;
		BOOST_CHECK_EQUAL(1u, view.count(L"trans")) ;
		BOOST_CHECK_EQUAL("typed", string2string(view.get(L"trans")->get_inner_text())) ;
		// Delete and Edit
		BOOST_CHECK(view.m_text.find(L"\"593:0\"") != wstring::npos) ;
		BOOST_CHECK(view.m_text.find(L"\"142:0\"") != wstring::npos) ;
		BOOST_CHECK(view.m_text.find(L"\"593:1\"") == wstring::npos) ;
		BOOST_CHECK(view.m_text.find(L"\"142:1\"") == wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( search_results ) { check_redrawn<rows_fixture>() ; }
	BOOST_AUTO_TEST_CASE( gloss_search ) { check_redrawn<TestGlossaryEditMode::gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( gloss_matches ) { check_redrawn<TestGlossaryEditMode::gloss_match_fixture>() ; }

	// Nothing has left the list, so the links are still right. The page must stay as it
	// is, because it has the only copy of the text that wasn't saved.
	template<class FIXTURE>
	void check_not_redrawn()
	{
		FIXTURE fix ;
		std::shared_ptr<TestFailedSearch::failing_memory> failing(new TestFailedSearch::failing_memory) ;
		fix.vso.model->insert_memory(failing) ;
		failing->add_record(fix.recs[0]) ;
		fix.found[0]->set_memory_id(failing->get_id()) ;
		fix.show() ;
		fix.enter() ;
		page_view_fake &view = fix.shown() ;
		view.type(L"trans", L"typed first", 0) ;
		view.type(L"trans", L"typed second", 1) ;
		failing->m_is_erase_failing = true ;
		const size_t page_id = view.get_page_id() ;

		BOOST_CHECK_THROW(fix.state.handle_toggle_edit_mode(), std::runtime_error) ;

		BOOST_CHECK(! view.m_is_edit_mode) ;
		BOOST_CHECK_EQUAL(2u, fix.results.size()) ;
		BOOST_CHECK_EQUAL(page_id, view.get_page_id()) ;
		BOOST_CHECK_EQUAL("typed first", string2string(view.get(L"trans", 0)->get_inner_text())) ;
		BOOST_CHECK_EQUAL("typed second", string2string(view.get(L"trans", 1)->get_inner_text())) ;
		fix.check_unchanged(0) ;
		fix.check_unchanged(1) ;
	}
	BOOST_AUTO_TEST_CASE( search_results_kept ) { check_not_redrawn<rows_fixture>() ; }
	BOOST_AUTO_TEST_CASE( gloss_search_kept ) { check_not_redrawn<TestGlossaryEditMode::gloss_search_fixture>() ; }
	BOOST_AUTO_TEST_CASE( gloss_matches_kept ) { check_not_redrawn<TestGlossaryEditMode::gloss_match_fixture>() ; }

	// If the page can't be drawn either, the first error is still the one reported
	struct failing_view : public page_view_fake
	{
		bool m_fails ;
		failing_view() : m_fails(false) {}
		void set_text(const wstring text)
		{
			if (m_fails)
			{
				throw std::logic_error("the page can't be drawn") ;
			}
			page_view_fake::set_text(text) ;
		}
		bool handle_leave_edit_mode_concordance(MemoryControllerType, felix_query *matches)
		{
			matches->erase_at(0) ;	// so that the page is drawn again
			m_fails = true ;
			throw std::runtime_error("the first error") ;
		}
	} ;
	BOOST_AUTO_TEST_CASE( drawing_fails_too )
	{
		rows_fixture fix ;
		failing_view view ;
		fix.state.set_view(&view) ;
		fix.show() ;
		fix.state.handle_toggle_edit_mode() ;
		BOOST_REQUIRE(view.m_is_edit_mode) ;
		BOOST_CHECK_THROW(fix.state.handle_toggle_edit_mode(), std::runtime_error) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #130: a whole row pasted into a cell of another row isn't one of Felix's rows
namespace
{
	struct pasted_row_fixture : public rows_fixture
	{
		element_wrapper_ptr m_table ;	// Felix's own

		pasted_row_fixture() : m_table(add(L"TABLE", L"")) {}
		element_wrapper_ptr add_own_row(const wstring &row)
		{
			return add(L"TR", row, L"", m_table) ;
		}
		// A row, as pasted into `cell`: a table, a row and two fields
		void add_pasted_row(const wstring &row, element_wrapper_ptr cell)
		{
			element_wrapper_ptr table = add(L"TABLE", L"", L"", cell) ;
			element_wrapper_ptr tr = add(L"TR", row, L"", table) ;
			add(L"TD", L"source", L"pasted source", tr) ;
			add(L"TD", L"trans", L"pasted trans", tr) ;
		}
		void add_fields(const wstring &name, element_wrapper_ptr tr)
		{
			add(L"TD", L"source", name + L" source", tr) ;
			add(L"TD", L"trans", name + L" trans", tr) ;
		}
		void check_second_saved()
		{
			save() ;
			check_stored() ;
			check(0, "new first source", "new first trans") ;
			check(1, "new second source", "new second trans") ;
			BOOST_CHECK_EQUAL(2u, results.size()) ;
		}
	} ;
}

BOOST_AUTO_TEST_SUITE( TestPastedRow )

	// In test builds, the real wrapper only reads where elements are, so this reads
	// the rest from the real page
	struct real_element : public element_wrapper_html
	{
		MSHTML::IHTMLElementPtr m_real ;
		explicit real_element(MSHTML::IHTMLElementPtr element) : m_real(element)
		{
			set_element(element) ;
		}
		wstring get_id() { return BSTR2wstring(m_real->id) ; }
		wstring get_tag() { return BSTR2wstring(m_real->tagName) ; }
		wstring get_inner_text() { return BSTR2wstring(m_real->innerHTML) ; }
		// The names of the creator and modifier aren't changed in these tests
		wstring get_attribute(const wstring) { return wstring() ; }
	} ;

	BOOST_AUTO_TEST_CASE( in_the_links_cell )
	{
		pasted_row_fixture fix ;
		element_wrapper_ptr row = fix.add_own_row(L"0") ;
		fix.add_pasted_row(L"1", fix.add(L"TD", L"", L"", row)) ;
		fix.add_fields(L"new first", row) ;
		fix.add_fields(L"new second", fix.add_own_row(L"1")) ;
		fix.check_second_saved() ;
	}

	// A record has more than one row, and only the first one is numbered
	BOOST_AUTO_TEST_CASE( in_a_later_row )
	{
		pasted_row_fixture fix ;
		element_wrapper_ptr row = fix.add_own_row(L"0") ;
		fix.add(L"TD", L"source", L"new first source", row) ;
		element_wrapper_ptr second = fix.add_own_row(L"") ;
		fix.add_pasted_row(L"1", fix.add(L"TD", L"", L"", second)) ;
		fix.add(L"TD", L"trans", L"new first trans", second) ;
		fix.add_fields(L"new second", fix.add_own_row(L"1")) ;
		fix.check_second_saved() ;
	}

	// An ordinary table in a record's text is part of the text
	BOOST_AUTO_TEST_CASE( table_in_record_text )
	{
		pasted_row_fixture fix ;
		element_wrapper_ptr row = fix.add_own_row(L"0") ;
		const wstring text = L"<TABLE><TBODY><TR><TD>cell</TD></TR></TBODY></TABLE>" ;
		element_wrapper_ptr source = fix.add(L"TD", L"source", text, row) ;
		fix.add(L"TR", L"", L"", source) ;
		fix.add(L"TD", L"trans", L"new first trans", row) ;
		fix.save() ;
		fix.check(0, string2string(text), "new first trans") ;
		fix.check_unchanged(1) ;
	}

	// The all-matches page in the memory window saves with the other function
	BOOST_AUTO_TEST_CASE( on_match_page )
	{
		pasted_row_fixture fix ;
		element_wrapper_ptr row = fix.add_own_row(L"0") ;
		fix.add_pasted_row(L"1", fix.add(L"TD", L"", L"", row)) ;
		fix.add_fields(L"new first", row) ;
		save_edit_page(fix.page, make_rows_page(&fix.results)) ;
		fix.check(0, "new first source", "new first trans") ;
		fix.check_unchanged(1) ;
	}

	// A real page, in memory
	BOOST_AUTO_TEST_CASE( real_page )
	{
		::CoInitialize(NULL) ;
		{
			pasted_row_fixture fix ;
			CComPtr<IUnknown> unknown ;
			BOOST_REQUIRE(SUCCEEDED(unknown.CoCreateInstance(L"htmlfile"))) ;
			CComQIPtr<MSHTML::IHTMLDocument2> doc(unknown) ;
			BOOST_REQUIRE(doc) ;
			CComSafeArray<VARIANT> strings ;
			strings.Add(CComVariant(L"<html><body><table>"
				L"<tr id=\"0\"><td><table><tr id=\"1\"><td id=\"source\">pasted source</td></tr></table></td>"
				L"<td id=\"source\">new first source</td></tr>"
				L"<tr><td id=\"trans\">new first trans</td></tr>"
				L"<tr id=\"1\"><td id=\"source\">new second source</td></tr>"
				L"<tr><td id=\"trans\">new second trans</td></tr>"
				L"</table></body></html>")) ;
			doc->raw_write(*strings.GetSafeArrayPtr()) ;
			doc->raw_close() ;
			html::collection_ptr all ;
			BOOST_REQUIRE(SUCCEEDED(doc->get_all(&all))) ;
			for (int i = 0 ; i < all->length ; ++i)
			{
				MSHTML::IHTMLElementPtr element = all->item(_variant_t(i), _variant_t(0)) ;
				fix.page.push_back(element_wrapper_ptr(new real_element(element))) ;
			}
			fix.check_second_saved() ;
		}
		::CoUninitialize() ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #130 on the real pages, in a real document
BOOST_AUTO_TEST_SUITE( TestPastedRecord )

	struct com_library
	{
		com_library() { ::CoInitialize(NULL) ; }
		~com_library() { ::CoUninitialize() ; }
	} ;

	struct real_page
	{
		com_library m_com ;	// first, so that it's the last to go
		CComQIPtr<MSHTML::IHTMLDocument2> m_doc ;

		explicit real_page(const wstring &html)
		{
			CComPtr<IUnknown> unknown ;
			BOOST_REQUIRE(SUCCEEDED(unknown.CoCreateInstance(L"htmlfile"))) ;
			m_doc = unknown ;
			BOOST_REQUIRE(m_doc) ;
			CComSafeArray<VARIANT> strings ;
			strings.Add(CComVariant(L"<html><body></body></html>")) ;
			m_doc->raw_write(*strings.GetSafeArrayPtr()) ;
			m_doc->raw_close() ;
			// like the browser view
			get_body()->innerHTML = _bstr_t(html.c_str()) ;
		}
		MSHTML::IHTMLElementPtr get_body()
		{
			html::element_ptr body ;
			m_doc->get_body(&body) ;
			return MSHTML::IHTMLElementPtr(body) ;
		}
		std::vector<MSHTML::IHTMLElementPtr> get_all()
		{
			html::collection_ptr all ;
			BOOST_REQUIRE(SUCCEEDED(m_doc->get_all(&all))) ;
			std::vector<MSHTML::IHTMLElementPtr> found ;
			for (int i = 0 ; i < all->length ; ++i)
			{
				found.push_back(MSHTML::IHTMLElementPtr(all->item(_variant_t(i), _variant_t(0)))) ;
			}
			return found ;
		}
		element_list get_elements()
		{
			element_list elements ;
			FOREACH(MSHTML::IHTMLElementPtr element, get_all())
			{
				elements.push_back(element_wrapper_ptr(new TestPastedRow::real_element(element))) ;
			}
			return elements ;
		}
		MSHTML::IHTMLElementPtr get(const wstring &id, size_t n = 0)
		{
			FOREACH(MSHTML::IHTMLElementPtr element, get_all())
			{
				if (BSTR2wstring(element->id) == id && n-- == 0)
				{
					return element ;
				}
			}
			BOOST_FAIL("not on the page: " + string2string(id)) ;
			return NULL ;
		}
		void type(const wstring &id, size_t n, const wstring &text)
		{
			get(id, n)->innerHTML = _bstr_t(text.c_str()) ;
		}
		// The rows of a record, from its numbered row to the next one
		std::vector<MSHTML::IHTMLElementPtr> get_rows(const wstring &row)
		{
			std::vector<MSHTML::IHTMLElementPtr> rows ;
			MSHTML::IHTMLDOMNodePtr node = get(row) ;
			while (node)
			{
				MSHTML::IHTMLElementPtr element = node ;
				if (element)
				{
					const wstring id = BSTR2wstring(element->id) ;
					if (! rows.empty() && ! id.empty() && str::is_int_rep(id))
					{
						break ;
					}
					rows.push_back(element) ;
				}
				node = node->nextSibling ;
			}
			return rows ;
		}
		// The cells of a record that aren't fields
		std::vector<MSHTML::IHTMLElementPtr> get_other_cells(const wstring &row)
		{
			std::vector<MSHTML::IHTMLElementPtr> cells ;
			for (MSHTML::IHTMLElementPtr tr : get_rows(row))
			{
				for (MSHTML::IHTMLElementPtr element : get_all())
				{
					const wstring tag = BSTR2wstring(element->tagName) ;
					if ((tag == L"TD" || tag == L"TH") && element->id.length() == 0
						&& tr->contains(element) != VARIANT_FALSE)
					{
						cells.push_back(element) ;
					}
				}
			}
			return cells ;
		}
		// The browser puts copied rows in a table of their own
		wstring copy_record(const wstring &row)
		{
			wstring rows ;
			FOREACH(MSHTML::IHTMLElementPtr tr, get_rows(row))
			{
				rows += BSTR2wstring(tr->outerHTML) ;
			}
			return L"<TABLE><TBODY>" + rows + L"</TBODY></TABLE>" ;
		}
		static void paste(MSHTML::IHTMLElementPtr element, const wstring &html, const wchar_t *where = L"beforeEnd")
		{
			BOOST_REQUIRE(SUCCEEDED(element->insertAdjacentHTML(_bstr_t(where), _bstr_t(html.c_str())))) ;
		}
	} ;

	template<class FIXTURE>
	void save_results(FIXTURE &fix, real_page &page)
	{
		save_rows_page(page.get_elements(), fix.vso.model->get_memories(), &fix.results) ;
	}
	// The memory window's page with all the matches
	struct all_matches_fixture : public match_fixture
	{
		all_matches_fixture()
		{
			set_all_on_page(true) ;
			look_up(2) ;
		}
	} ;
	void save_results(all_matches_fixture &fix, real_page &page)
	{
		edit_page matches_page = make_rows_page(&fix.matches) ;
		matches_page.m_lookup = &fix.matches ;
		save_edit_page(page.get_elements(), matches_page) ;
		BOOST_CHECK_EQUAL("typed query", string2string(fix.matches.get_query_rich())) ;
		fix.matches.set_query(L"lookup") ;
	}

	void type_records(real_page &page)
	{
		page.type(L"source", 0, L"new first source") ;
		page.type(L"trans", 0, L"new first trans") ;
		page.type(L"source", 1, L"new second source") ;
		page.type(L"trans", 1, L"new second trans") ;
	}
	template<class FIXTURE>
	void type_all(FIXTURE &, real_page &page)
	{
		type_records(page) ;
	}
	void type_all(all_matches_fixture &, real_page &page)
	{
		page.type(L"query", 0, L"typed query") ;
		page.type(L"query", 1, L"typed query") ;
		type_records(page) ;
	}
	template<class FIXTURE>
	void check_all_saved(FIXTURE &fix)
	{
		fix.check(0, "new first source", "new first trans") ;
		fix.check(1, "new second source", "new second trans") ;
		fix.check_unchanged(2) ;
		BOOST_CHECK_EQUAL(1u, fix.mems[0]->size()) ;
		BOOST_CHECK_EQUAL(1u, fix.mems[1]->size()) ;
	}

	wstring as_shipped(const wstring &html) { return html ; }
	wstring in_layout_table(const wstring &html)
	{
		return L"<table><tr><td>" + html + L"</td><td>notes</td></tr></table>" ;
	}

	// Edits both records, pastes a copy of record `copied` into every cell of record
	// `into` that isn't a field, one at a time, and saves the page.
	template<class FIXTURE>
	void check_paste(wstring (*customize)(const wstring &), const wstring &copied, const wstring &into)
	{
		size_t num_cells = 1 ;
		for (size_t i = 0 ; i < num_cells ; ++i)
		{
			FIXTURE fix ;
			fix.show() ;
			real_page page(customize(fix.shown().m_text)) ;
			const wstring copy = page.copy_record(copied) ;
			BOOST_REQUIRE(copy.find(L"trans") != wstring::npos) ;
			type_all(fix, page) ;
			const std::vector<MSHTML::IHTMLElementPtr> cells = page.get_other_cells(into) ;
			num_cells = cells.size() ;
			BOOST_REQUIRE(num_cells > 1u) ;
			page.paste(cells[i], copy) ;
			save_results(fix, page) ;
			check_all_saved(fix) ;
		}
	}
	template<class FIXTURE>
	void check_pastes(wstring (*customize)(const wstring &))
	{
		check_paste<FIXTURE>(customize, L"0", L"0") ;
		check_paste<FIXTURE>(customize, L"1", L"0") ;
		check_paste<FIXTURE>(customize, L"0", L"1") ;
	}
	// Nothing is pasted
	template<class FIXTURE>
	void check_saved(wstring (*customize)(const wstring &))
	{
		FIXTURE fix ;
		fix.show() ;
		real_page page(customize(fix.shown().m_text)) ;
		type_all(fix, page) ;
		save_results(fix, page) ;
		check_all_saved(fix) ;
	}

	BOOST_AUTO_TEST_CASE( search_results ) { check_pastes<rows_fixture>(as_shipped) ; }
	BOOST_AUTO_TEST_CASE( gloss_matches ) { check_pastes<TestGlossaryEditMode::gloss_match_fixture>(as_shipped) ; }
	BOOST_AUTO_TEST_CASE( gloss_search ) { check_pastes<TestGlossaryEditMode::gloss_search_fixture>(as_shipped) ; }
	BOOST_AUTO_TEST_CASE( all_matches ) { check_pastes<all_matches_fixture>(as_shipped) ; }

	// Customized templates can have Felix's rows inside a layout table
	BOOST_AUTO_TEST_CASE( search_results_in_layout ) { check_saved<rows_fixture>(in_layout_table) ; }
	BOOST_AUTO_TEST_CASE( gloss_matches_in_layout ) { check_saved<TestGlossaryEditMode::gloss_match_fixture>(in_layout_table) ; }
	BOOST_AUTO_TEST_CASE( all_matches_in_layout ) { check_saved<all_matches_fixture>(in_layout_table) ; }
	BOOST_AUTO_TEST_CASE( search_results_in_layout_paste ) { check_pastes<rows_fixture>(in_layout_table) ; }
	BOOST_AUTO_TEST_CASE( gloss_matches_in_layout_paste ) { check_pastes<TestGlossaryEditMode::gloss_match_fixture>(in_layout_table) ; }

	// Other customized templates that worked in 3.1.2
	void check_template(const wstring &row)
	{
		wstring html ;
		for (int i = 0 ; i < 2 ; ++i)
		{
			html += boost::replace_all_copy(row, L"#", boost::lexical_cast<wstring>(i)) ;
		}
		rows_fixture fix ;
		real_page page(L"<table>" + html + L"</table>") ;
		type_all(fix, page) ;
		save_results(fix, page) ;
		check_all_saved(fix) ;
	}
	BOOST_AUTO_TEST_CASE( table_for_each_record )
	{
		check_template(L"<tr><td><table><tr id=\"#\"><td id=\"source\"></td></tr><tr><td id=\"trans\"></td></tr></table></td></tr>") ;
	}
	BOOST_AUTO_TEST_CASE( fields_in_inner_table )
	{
		check_template(L"<tr id=\"#\"><td>links</td><td><table><tr><td id=\"source\"></td></tr><tr><td id=\"trans\"></td></tr></table></td></tr>") ;
	}
	BOOST_AUTO_TEST_CASE( one_field_in_inner_table )
	{
		check_template(L"<tr id=\"#\"><td id=\"source\"></td><td><table><tr><td id=\"trans\"></td></tr></table></td></tr>") ;
	}
	BOOST_AUTO_TEST_CASE( numbered_cell )
	{
		check_template(L"<tr><td id=\"#\">links</td><td id=\"source\"></td></tr><tr><td></td><td id=\"trans\"></td></tr>") ;
	}
	BOOST_AUTO_TEST_CASE( numbered_table_in_layout )
	{
		check_template(L"<tr><td><table id=\"#\"><tr><td id=\"source\"></td><td id=\"trans\"></td></tr></table></td></tr>") ;
	}

	// A copy pasted below the results isn't in a record
	BOOST_AUTO_TEST_CASE( below_the_results )
	{
		rows_fixture fix ;
		fix.show() ;
		real_page page(fix.view.m_text) ;
		const wstring copy = page.copy_record(L"0") ;
		type_all(fix, page) ;
		page.paste(page.get_body(), copy) ;
		save_results(fix, page) ;
		check_all_saved(fix) ;
	}

	// Record text that is itself a copy of Felix's rows
	BOOST_AUTO_TEST_CASE( in_record_text )
	{
		rows_fixture fix ;
		fix.show() ;
		real_page page(fix.view.m_text) ;
		const wstring copy = page.copy_record(L"1") ;
		type_all(fix, page) ;
		page.type(L"source", 0, copy) ;
		save_results(fix, page) ;
		BOOST_CHECK(fix.recs[0]->get_source_rich().find(L"second trans") != wstring::npos) ;
		BOOST_CHECK_EQUAL("new first trans", string2string(fix.recs[0]->get_trans_rich())) ;
		fix.check(1, "new second source", "new second trans") ;
	}

	// The pages with one record: a copy of its own table, in any other cell
	void check_one_record(const wstring &html, record_pointer rec, void (*save)(const element_list &, record_pointer))
	{
		size_t num_cells = 1 ;
		for (size_t i = 0 ; i < num_cells ; ++i)
		{
			rec->set_source(L"source") ;
			rec->set_trans(L"trans") ;
			real_page page(html) ;
			MSHTML::IHTMLElementPtr table = page.get(L"trans") ;
			while (BSTR2wstring(table->tagName) != L"TABLE")
			{
				table = table->parentElement ;
			}
			const wstring copy = BSTR2wstring(table->outerHTML) ;
			page.type(L"source", 0, L"typed source") ;
			page.type(L"trans", 0, L"typed trans") ;
			std::vector<MSHTML::IHTMLElementPtr> cells ;
			FOREACH(MSHTML::IHTMLElementPtr element, page.get_all())
			{
				const wstring tag = BSTR2wstring(element->tagName) ;
				if ((tag == L"TD" || tag == L"TH") && element->id.length() == 0
					&& table->contains(element) != VARIANT_FALSE)
				{
					cells.push_back(element) ;
				}
			}
			num_cells = cells.size() ;
			BOOST_REQUIRE(num_cells > 1u) ;
			page.paste(cells[i], copy) ;
			save(page.get_elements(), rec) ;
			BOOST_CHECK_EQUAL("typed source", string2string(rec->get_source_rich())) ;
			BOOST_CHECK_EQUAL("typed trans", string2string(rec->get_trans_rich())) ;
		}
	}
	void save_one_match(const element_list &elements, record_pointer rec)
	{
		edit_page page ;
		page.m_matches.push_back(search_match_ptr(new search_match(rec))) ;
		save_edit_page(elements, page) ;
	}
	BOOST_AUTO_TEST_CASE( review )
	{
		review_fixture fix ;
		fix.show() ;
		check_one_record(fix.view.m_text, fix.recs[2], save_one_match) ;
	}
	BOOST_AUTO_TEST_CASE( one_match )
	{
		match_fixture fix ;
		fix.look_up(1) ;
		fix.show() ;
		check_one_record(fix.view.m_text, fix.recs[0], save_one_match) ;
	}
	BOOST_AUTO_TEST_CASE( new_record )
	{
		TestNewRecordPageNeedsSaving::new_record_fixture fix ;
		check_one_record(fix.view.m_text, fix.rec, save_record_page) ;
	}
	// The number is on the table, not on a row
	BOOST_AUTO_TEST_CASE( new_glossary_entry )
	{
		TestNewRecordPageIds::new_gloss_fixture fix(L"source", L"trans") ;
		check_one_record(fix.view.m_text, fix.rec, save_record_page) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #134: QC messages have text from glossaries in them, so they're shown as text,
// and nothing in the warning box is a field of the record
BOOST_AUTO_TEST_SUITE( TestQcWarning )

	const wchar_t *MARKUP_MESSAGE = L"Gloss Check: Word '<span id=\"trans\">x</span>' & more" ;

	struct qc_listener : public WindowListenerFake
	{
		void get_qc_messages(record_pointer, std::vector<wstring> &messages)
		{
			messages.push_back(MARKUP_MESSAGE) ;
		}
	} ;

	struct qc_fixture : public TestNewRecordPageNeedsSaving::new_record_fixture
	{
		qc_listener qc ;
		app_props::properties_qc qc_props ;
		qc_fixture()
		{
			qc_props.m_data.m_live_checking = TRUE ;
			state.set_qc_props(&qc_props) ;
			qc.set_new_record(rec) ;
			qc.set_new_record_memory_id(vso.mem->get_id()) ;
			state.set_window_listener(&qc) ;
			state.show_content() ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( message_is_shown_as_text )
	{
		qc_fixture fix ;
		const wstring page = fix.view.m_text ;
		BOOST_REQUIRE(page.find(L"id=\"qc_warning\"") != wstring::npos) ;
		BOOST_CHECK(page.find(L"Word '&lt;span id=\"trans\">x&lt;/span>' &amp; more") != wstring::npos) ;
		BOOST_CHECK(page.find(L"<span id=\"trans\">x") == wstring::npos) ;
	}

	BOOST_AUTO_TEST_CASE( edit_mode_keeps_record )
	{
		qc_fixture fix ;
		fix.enter() ;
		fix.leave() ;
		BOOST_CHECK_EQUAL("trans", string2string(fix.rec->get_trans_rich())) ;
		BOOST_CHECK_EQUAL("source", string2string(fix.rec->get_source_rich())) ;
	}

	BOOST_AUTO_TEST_CASE( warning_box_has_no_fields )
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		element_list page ;
		page.push_back(page_element(L"TD", L"source", L"typed source")) ;
		element_wrapper_ptr box = page_element(L"DIV", L"qc_warning", L"") ;
		page.push_back(box) ;
		element_wrapper_ptr span = page_element(L"SPAN", L"trans", L"x") ;
		static_cast<element_wrapper_fake *>(span.get())->m_parent = box ;
		page.push_back(span) ;
		save_record_page(page, rec) ;
		BOOST_CHECK_EQUAL("typed source", string2string(rec->get_source_rich())) ;
		BOOST_CHECK_EQUAL("trans", string2string(rec->get_trans_rich())) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
