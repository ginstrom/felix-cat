/*!
	@brief Regression tests for Edit Mode on match pages and the review page:
	it must save to the records on the page, and check only their locks.
	(#83, #123)

	Some of these bugs read past the end of a list, which can crash, so those
	tests are in their own suites.
 */
#include "stdafx.h"

#ifdef UNIT_TEST

#include "edit_page.h"
#include "element_wrapper_fake.h"
#include "Felix_properties.h"
#include "record_local.h"
#include "view_state_match.h"
#include "view_state_review.h"
#include "view_state_test_utils.h"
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
			const boost::wregex with_id(L"<(\\w+)[^>]*\\sid=\"([^\"]*)\"[^>]*>([^<]*)") ;
			boost::wsregex_iterator it(text.begin(), text.end(), with_id), end ;
			for ( ; it != end ; ++it)
			{
				m_elements.push_back(page_element((*it)[1], (*it)[2], (*it)[3])) ;
			}
		}
		void handle_enter_edit_mode_match(const edit_page &page)
		{
			view_interface_fake::handle_enter_edit_mode_match(page) ;
			fill_edit_page(m_elements, page) ;
			m_is_edit_mode = true ;
		}
		void handle_leave_edit_mode_match(const edit_page &page)
		{
			view_interface_fake::handle_leave_edit_mode_match(page) ;
			m_is_edit_mode = false ;
			save_edit_page(m_elements, page) ;
		}

		// The nth element with this ID
		element_wrapper_ptr get(const wstring &id, size_t n = 0)
		{
			FOREACH(element_wrapper_ptr element, m_elements)
			{
				if (element->get_id() == id && n-- == 0)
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
				n += element->get_id() == id ? 1 : 0 ;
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

#endif
