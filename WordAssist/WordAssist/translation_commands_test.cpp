#include "stdafx.h"
#include "translation_commands.h"

#include <comdef.h>
#include <stdexcept>
#include <string>
#include <vector>

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

namespace
{
	// Positions Word 16.0 reported for real selections (#73)
	selection_extent make_extent( long start, long end, long tables, long cells, long cell_start, long cell_end )
	{
		selection_extent extent ;
		extent.start = start ;
		extent.end = end ;
		extent.num_tables = tables ;
		extent.num_cells = cells ;
		extent.cell_start = cell_start ;
		extent.cell_end = cell_end ;
		return extent ;
	}
	selection_extent two_cells() { return make_extent( 7, 17, 1, 2, 7, 12 ) ; }
	selection_extent one_cell() { return make_extent( 7, 12, 1, 1, 7, 12 ) ; }
	selection_extent text_into_table() { return make_extent( 2, 18, 1, 1, 7, 12 ) ; }
	selection_extent normal_text() { return make_extent( 0, 23, 0, 0, 0, 0 ) ; }

	std::string narrow( const std::wstring &text )
	{
		return std::string( text.begin(), text.end() ) ;
	}

	// Records every call that changes something. get() and restore() run the
	// real insert(), as WordController's do.
	class fake_host : public translation_host
	{
	public:
		std::string			calls ;
		selection_extent	extent ;
		felix_match			match ;
		bool				set_result ;
		bool				empty ;
		bool				throw_on_write ;
		int					lookups_left ;
		int					escape_after ;	// number of checks before Escape is pressed
		bool				reflect_result ;
		bool				throw_on_reflect ;
		std::wstring		reported_action ;
		HRESULT				reported_hr ;
		std::string			reported_what ;
		translation_commands commands ;

		explicit fake_host( const selection_extent &selection, double score = 1.0 ) :
			extent( selection ), set_result( true ), empty( false ), throw_on_write( false ),
			lookups_left( 1 ), escape_after( 100 ), reflect_result( true ), throw_on_reflect( false ), reported_hr( S_OK ),
			commands( *this )
		{
			match.trans = L"TRANS" ;
			match.score = score ;
		}

		selection_extent get_selection_extent() { return extent ; }
		void show_cell_boundary_message() { calls += "message " ; }
		long get_selection_start() { return extent.start ; }
		bool selection_is_empty() { return empty ; }
		void move_to( long ) { calls += "move " ; }
		void write_over_selection( const std::wstring &text, bool as_plaintext )
		{
			if ( throw_on_write )
			{
				throw std::runtime_error( "write failed" ) ;
			}
			calls += ( as_plaintext ? "write-plain:" : "write:" ) + narrow( text ) + " " ;
		}
		bool escape_is_pressed() { return escape_after-- <= 0 ; }
		void set_auto_off() { calls += "auto-off " ; }

		felix_match get_match() { return match ; }
		double get_score() { return match.score ; }
		void record_history( bool ) { calls += "history " ; }

		bool get( bool as_plaintext ) { return commands.insert( as_plaintext ) ; }
		bool restore( bool as_plaintext ) { return commands.insert( as_plaintext ) ; }
		bool set( bool ) { calls += "set " ; return set_result ; }
		bool look_up_next( bool )
		{
			calls += "next " ;
			return lookups_left-- > 0 ;
		}
		bool look_up_next_trans( bool ) { calls += "next-trans " ; return true ; }

		bool reflect_trans_edits( bool as_plaintext )
		{
			calls += ( as_plaintext ? "reflect-plain " : "reflect " ) ;
			if ( throw_on_reflect )
			{
				throw _com_error( 0x800401F3 ) ;	// Invalid class string, as in #94
			}
			return reflect_result ;
		}
		// Records the action and the exception being handled.
		bool report_error( const std::wstring &action )
		{
			calls += "error " ;
			reported_action = action ;
			try
			{
				throw ;
			}
			catch ( _com_error &e )
			{
				reported_hr = e.Error() ;
			}
			catch ( std::exception &e )
			{
				reported_what = e.what() ;
			}
			return false ;
		}
	} ;

	class fake_auto_segments : public auto_segments
	{
	public:
		fake_host	&host ;
		int			left ;
		bool		past_end ;
		bool		can_select ;

		fake_auto_segments( fake_host &h, int segments ) :
			host( h ), left( segments ), past_end( false ), can_select( true ) {}

		bool has_more() { return left > 0 ; }
		bool select_next() { --left ; host.calls += "select " ; return can_select ; }
		bool look_up( bool ) { host.calls += "lookup " ; return ! past_end ; }
		double get_score() { return host.match.score ; }
		void collapse_to_end() { host.calls += "collapse " ; }
	} ;

	// Segments are 10 positions long. scores[i] is the score of the i'th lookup.
	class fake_trans_segments : public trans_segments
	{
	public:
		fake_host			&host ;
		std::vector<double>	scores ;
		size_t				lookup ;
		long				num_segments ;
		long				start ;
		long				end ;
		bool				has_text ;

		fake_trans_segments( fake_host &h, long segments ) :
			host( h ), lookup( 0 ), num_segments( segments ), start( 0 ), end( 0 ), has_text( true ) {}

		bool select_next()
		{
			if ( end >= num_segments * 10 )
			{
				return false ;
			}
			start = end ;
			end += 10 ;
			return true ;
		}
		bool look_up( bool )
		{
			if ( has_text )
			{
				++lookup ;
			}
			return has_text ;
		}
		felix_match get_match()
		{
			felix_match match ;
			match.trans = L"M2D" ;
			match.score = lookup <= scores.size() ? scores[lookup - 1] : 0.0 ;
			return match ;
		}
		long get_start() { return start ; }
		long get_end() { return end ; }
		void select( long s, long e )
		{
			start = s ;
			end = e ;
			host.calls += "select:" + std::to_string( s ) + "-" + std::to_string( e ) + " " ;
		}
		void write_over_selection( const std::wstring &text, bool as_plaintext )
		{
			host.calls += ( as_plaintext ? "write-plain:" : "write:" ) + narrow( text ) + " " ;
			start = end ;
		}
	} ;
}

// The unwanted results here are what 3.0.2 did (#73).
BOOST_AUTO_TEST_SUITE( test_translation_commands_refusal )

	BOOST_AUTO_TEST_CASE( write_refuses_cell_crossing_selections )
	{
		const selection_extent extents[] = { two_cells(), text_into_table() } ;
		for ( const selection_extent &extent : extents )
		{
			for ( int plain = 0 ; plain < 2 ; ++plain )
			{
				fake_host host( extent ) ;
				BOOST_CHECK( ! host.commands.write( L"GLOSS", plain == 1 ) ) ;
				BOOST_CHECK_EQUAL( host.calls, "message " ) ;
			}
		}
	}
	// Covers Get and Restore. No write, no cursor move, no history.
	BOOST_AUTO_TEST_CASE( insert_does_nothing_after_a_refusal )
	{
		fake_host fuzzy( two_cells(), 0.92 ) ;
		BOOST_CHECK( ! fuzzy.commands.insert( false ) ) ;
		BOOST_CHECK_EQUAL( fuzzy.calls, "message " ) ;

		fake_host perfect( two_cells(), 1.0 ) ;
		BOOST_CHECK( ! perfect.commands.insert( true ) ) ;
		BOOST_CHECK_EQUAL( perfect.calls, "message " ) ;
	}
	// Set would save the selected source text as the translation.
	BOOST_AUTO_TEST_CASE( get_and_next_below_100_does_not_set )
	{
		fake_host host( two_cells(), 0.96 ) ;
		BOOST_CHECK( ! host.commands.get_and_next( false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "message " ) ;
	}
	BOOST_AUTO_TEST_CASE( get_and_next_at_100_does_not_look_up )
	{
		fake_host host( two_cells(), 1.0 ) ;
		BOOST_CHECK( ! host.commands.get_and_next( true ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "message " ) ;
	}
	BOOST_AUTO_TEST_CASE( restore_and_next_stops )
	{
		fake_host host( two_cells(), 0.96 ) ;
		BOOST_CHECK( ! host.commands.restore_and_next( false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "message " ) ;
	}
	BOOST_AUTO_TEST_CASE( translate_to_fuzzy_stops )
	{
		fake_host host( two_cells() ) ;
		host.lookups_left = 3 ;
		BOOST_CHECK( ! host.commands.translate_to_fuzzy( false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "next message auto-off " ) ;
	}
	BOOST_AUTO_TEST_CASE( translate_selection_stops )
	{
		fake_host host( two_cells() ) ;
		fake_auto_segments segments( host, 3 ) ;
		BOOST_CHECK( ! host.commands.translate_selection( segments, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "select lookup message auto-off " ) ;
	}
	BOOST_AUTO_TEST_CASE( memory_to_document_first_write_stops )
	{
		fake_host host( two_cells() ) ;
		fake_trans_segments segments( host, 3 ) ;
		segments.scores.push_back( 0.9 ) ;
		segments.scores.push_back( 0.9 ) ;
		BOOST_CHECK( ! host.commands.memory_to_document( segments, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "message auto-off " ) ;
	}
	BOOST_AUTO_TEST_CASE( memory_to_document_two_joined_segments_stops )
	{
		fake_host host( two_cells() ) ;
		fake_trans_segments segments( host, 3 ) ;
		segments.scores.push_back( 0.5 ) ;
		segments.scores.push_back( 0.83 ) ;
		BOOST_CHECK( ! host.commands.memory_to_document( segments, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "select:0-20 message auto-off " ) ;
	}
	BOOST_AUTO_TEST_CASE( memory_to_document_three_joined_segments_stops )
	{
		fake_host host( two_cells() ) ;
		fake_trans_segments segments( host, 4 ) ;
		segments.scores.push_back( 0.3 ) ;
		segments.scores.push_back( 0.5 ) ;
		segments.scores.push_back( 0.9 ) ;
		BOOST_CHECK( ! host.commands.memory_to_document( segments, true ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "select:0-20 select:0-30 message auto-off " ) ;
	}
	// The flag is only visible through what the next plain Get does.
	BOOST_AUTO_TEST_CASE( and_next_flag_is_reset_after_an_error )
	{
		for ( int restore = 0 ; restore < 2 ; ++restore )
		{
			fake_host host( normal_text(), 0.92 ) ;
			host.throw_on_write = true ;
			if ( restore )
			{
				BOOST_CHECK_THROW( host.commands.restore_and_next( false ), std::runtime_error ) ;
			}
			else
			{
				BOOST_CHECK_THROW( host.commands.get_and_next( false ), std::runtime_error ) ;
			}
			host.throw_on_write = false ;
			host.calls.clear() ;
			BOOST_CHECK( host.commands.insert( false ) ) ;
			BOOST_CHECK_EQUAL( host.calls, "write:TRANS move " ) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

// Behavior that must stay the same as in 3.0.2.
BOOST_AUTO_TEST_SUITE( test_translation_commands_normal_use )

	BOOST_AUTO_TEST_CASE( write_in_one_cell_and_in_text )
	{
		fake_host cell( one_cell() ) ;
		BOOST_CHECK( cell.commands.write( L"GLOSS", true ) ) ;
		BOOST_CHECK_EQUAL( cell.calls, "write-plain:GLOSS " ) ;

		fake_host text( normal_text() ) ;
		BOOST_CHECK( text.commands.write( L"GLOSS", false ) ) ;
		BOOST_CHECK_EQUAL( text.calls, "write:GLOSS " ) ;
	}
	BOOST_AUTO_TEST_CASE( insert_moves_back_only_below_100 )
	{
		fake_host fuzzy( one_cell(), 0.92 ) ;
		BOOST_CHECK( fuzzy.commands.insert( false ) ) ;
		BOOST_CHECK_EQUAL( fuzzy.calls, "write:TRANS move " ) ;

		fake_host perfect( one_cell(), 1.0 ) ;
		BOOST_CHECK( perfect.commands.insert( false ) ) ;
		BOOST_CHECK_EQUAL( perfect.calls, "write:TRANS " ) ;
	}
	BOOST_AUTO_TEST_CASE( get_and_next )
	{
		fake_host fuzzy( normal_text(), 0.92 ) ;
		BOOST_CHECK( fuzzy.commands.get_and_next( false ) ) ;
		BOOST_CHECK_EQUAL( fuzzy.calls, "write:TRANS history set next " ) ;

		fake_host perfect( normal_text(), 1.0 ) ;
		perfect.lookups_left = 0 ; // a failed lookup doesn't fail the command
		BOOST_CHECK( perfect.commands.get_and_next( true ) ) ;
		BOOST_CHECK_EQUAL( perfect.calls, "write-plain:TRANS history next " ) ;

		fake_host failed_set( normal_text(), 0.92 ) ;
		failed_set.set_result = false ;
		BOOST_CHECK( ! failed_set.commands.get_and_next( false ) ) ;
		BOOST_CHECK_EQUAL( failed_set.calls, "write:TRANS history set " ) ;
	}
	BOOST_AUTO_TEST_CASE( restore_and_next )
	{
		fake_host host( normal_text(), 0.92 ) ;
		BOOST_CHECK( host.commands.restore_and_next( false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "write:TRANS history next-trans " ) ;
	}
	BOOST_AUTO_TEST_CASE( translate_to_fuzzy )
	{
		fake_host perfect( one_cell() ) ;
		perfect.lookups_left = 2 ;
		BOOST_CHECK( perfect.commands.translate_to_fuzzy( false ) ) ;
		BOOST_CHECK_EQUAL( perfect.calls, "next write:TRANS next write:TRANS next " ) ;

		fake_host fuzzy( one_cell(), 0.92 ) ;
		BOOST_CHECK( fuzzy.commands.translate_to_fuzzy( false ) ) ;
		BOOST_CHECK_EQUAL( fuzzy.calls, "next " ) ;

		fake_host empty( one_cell() ) ;
		empty.empty = true ;
		BOOST_CHECK( empty.commands.translate_to_fuzzy( false ) ) ;
		BOOST_CHECK_EQUAL( empty.calls, "next " ) ;

		fake_host escape( one_cell() ) ;
		escape.lookups_left = 5 ;
		escape.escape_after = 0 ;
		BOOST_CHECK( escape.commands.translate_to_fuzzy( false ) ) ;
		BOOST_CHECK_EQUAL( escape.calls, "next write:TRANS auto-off " ) ;
	}
	BOOST_AUTO_TEST_CASE( translate_selection )
	{
		fake_host host( one_cell() ) ;
		fake_auto_segments two( host, 2 ) ;
		BOOST_CHECK( host.commands.translate_selection( two, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls,
			"select lookup write:TRANS collapse select lookup write:TRANS collapse auto-off " ) ;

		fake_host fuzzy( one_cell(), 0.92 ) ;
		fake_auto_segments one( fuzzy, 1 ) ;
		BOOST_CHECK( fuzzy.commands.translate_selection( one, false ) ) ;
		BOOST_CHECK_EQUAL( fuzzy.calls, "select lookup collapse auto-off " ) ;

		fake_host last( one_cell() ) ;
		fake_auto_segments past_end( last, 2 ) ;
		past_end.past_end = true ;
		BOOST_CHECK( last.commands.translate_selection( past_end, false ) ) ;
		BOOST_CHECK_EQUAL( last.calls, "select lookup " ) ;

		fake_host none( one_cell() ) ;
		fake_auto_segments no_segment( none, 2 ) ;
		no_segment.can_select = false ;
		BOOST_CHECK( none.commands.translate_selection( no_segment, false ) ) ;
		BOOST_CHECK_EQUAL( none.calls, "select " ) ;

		fake_host escape( one_cell() ) ;
		escape.escape_after = 0 ;
		fake_auto_segments several( escape, 3 ) ;
		BOOST_CHECK( escape.commands.translate_selection( several, false ) ) ;
		BOOST_CHECK_EQUAL( escape.calls, "select lookup write:TRANS collapse auto-off " ) ;
	}
	BOOST_AUTO_TEST_CASE( memory_to_document )
	{
		fake_host each( one_cell() ) ;
		fake_trans_segments two( each, 2 ) ;
		two.scores.push_back( 0.8 ) ;
		two.scores.push_back( 1.0 ) ;
		BOOST_CHECK( each.commands.memory_to_document( two, true ) ) ;
		BOOST_CHECK_EQUAL( each.calls, "write-plain:M2D write-plain:M2D " ) ;

		fake_host joined( normal_text() ) ;
		fake_trans_segments joined_two( joined, 2 ) ;
		joined_two.scores.push_back( 0.5 ) ;
		joined_two.scores.push_back( 0.83 ) ;
		BOOST_CHECK( joined.commands.memory_to_document( joined_two, false ) ) ;
		BOOST_CHECK_EQUAL( joined.calls, "select:0-20 write:M2D " ) ;

		fake_host three( normal_text() ) ;
		fake_trans_segments joined_three( three, 3 ) ;
		joined_three.scores.push_back( 0.3 ) ;
		joined_three.scores.push_back( 0.5 ) ;
		joined_three.scores.push_back( 0.9 ) ;
		BOOST_CHECK( three.commands.memory_to_document( joined_three, false ) ) ;
		BOOST_CHECK_EQUAL( three.calls, "select:0-20 select:0-30 write:M2D " ) ;
	}
	BOOST_AUTO_TEST_CASE( memory_to_document_without_a_match )
	{
		// no better when joined: goes back to the end of the first segment
		fake_host host( normal_text() ) ;
		fake_trans_segments two( host, 2 ) ;
		two.scores.push_back( 0.5 ) ;
		two.scores.push_back( 0.4 ) ;
		two.scores.push_back( 0.9 ) ;
		BOOST_CHECK( host.commands.memory_to_document( two, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "select:0-20 select:10-10 write:M2D " ) ;

		// better with each join, but never good enough
		fake_host weak( normal_text() ) ;
		fake_trans_segments three( weak, 3 ) ;
		three.scores.push_back( 0.3 ) ;
		three.scores.push_back( 0.5 ) ;
		three.scores.push_back( 0.6 ) ;
		three.scores.push_back( 0.9 ) ;
		three.scores.push_back( 0.9 ) ;
		BOOST_CHECK( weak.commands.memory_to_document( three, false ) ) ;
		BOOST_CHECK_EQUAL( weak.calls, "select:0-20 select:0-30 select:10-10 write:M2D write:M2D " ) ;

		fake_host last( normal_text() ) ;
		fake_trans_segments one( last, 1 ) ;
		BOOST_CHECK( last.commands.memory_to_document( one, false ) ) ;
		BOOST_CHECK_EQUAL( last.calls, "select:10-10 " ) ;

		fake_host blank( normal_text() ) ;
		fake_trans_segments no_text( blank, 1 ) ;
		no_text.has_text = false ;
		BOOST_CHECK( ! blank.commands.memory_to_document( no_text, false ) ) ;
		BOOST_CHECK_EQUAL( blank.calls, "" ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #94: Translate to Fuzzy's menu item and shortcut run Reflect Trans Edits in
// Review Mode. An error must name the command that was running.
BOOST_AUTO_TEST_SUITE( test_translate_to_fuzzy_or_reflect )

	bool contains( const std::wstring &text, const std::wstring &part )
	{
		return text.find( part ) != std::wstring::npos ;
	}

	BOOST_AUTO_TEST_CASE( reflect_error_names_reflect_trans_edits )
	{
		fake_host host( normal_text() ) ;
		host.throw_on_reflect = true ;
		BOOST_CHECK( ! host.commands.translate_to_fuzzy_or_reflect( true, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "reflect error " ) ;
		BOOST_CHECK_EQUAL( host.reported_hr, (HRESULT)0x800401F3 ) ;
		BOOST_CHECK( contains( host.reported_action, L"Reflect Trans Edits" ) ) ;
		BOOST_CHECK( ! contains( host.reported_action, L"fuzzy" ) ) ;
	}
	BOOST_AUTO_TEST_CASE( translate_to_fuzzy_error_keeps_its_text )
	{
		fake_host host( normal_text() ) ;
		host.throw_on_write = true ;
		BOOST_CHECK( ! host.commands.translate_to_fuzzy_or_reflect( false, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "next error " ) ;
		BOOST_CHECK_EQUAL( host.reported_what, "write failed" ) ;
		BOOST_CHECK( host.reported_action == L"Action: Auto translating until next fuzzy segment" ) ;
	}
	BOOST_AUTO_TEST_CASE( review_mode_runs_only_reflect_trans_edits )
	{
		fake_host host( normal_text() ) ;
		BOOST_CHECK( host.commands.translate_to_fuzzy_or_reflect( true, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "reflect " ) ;

		fake_host plain( normal_text() ) ;
		plain.reflect_result = false ;
		BOOST_CHECK( ! plain.commands.translate_to_fuzzy_or_reflect( true, true ) ) ;
		BOOST_CHECK_EQUAL( plain.calls, "reflect-plain " ) ;
	}
	BOOST_AUTO_TEST_CASE( translation_mode_runs_only_translate_to_fuzzy )
	{
		fake_host host( normal_text(), 0.5 ) ;
		BOOST_CHECK( host.commands.translate_to_fuzzy_or_reflect( false, false ) ) ;
		BOOST_CHECK_EQUAL( host.calls, "next " ) ;
	}
	BOOST_AUTO_TEST_CASE( reflect_only_in_review_mode_without_classic_menu )
	{
		BOOST_CHECK( translation_commands::runs_reflect_trans_edits( false, false ) ) ;
		BOOST_CHECK( ! translation_commands::runs_reflect_trans_edits( false, true ) ) ;
		BOOST_CHECK( ! translation_commands::runs_reflect_trans_edits( true, false ) ) ;
		BOOST_CHECK( ! translation_commands::runs_reflect_trans_edits( true, true ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
