#include "stdafx.h"
#include "../PowerPointAssist/PowerPointAssist/command_checks.h"

#ifdef UNIT_TEST
#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE( PowerPointCommandChecksTest )

	// #96: with two matches, entry 20 inserted the first one
	BOOST_AUTO_TEST_CASE( gloss_entry_number )
	{
		BOOST_CHECK( ! is_gloss_entry_number( 20, 2 ) ) ;
		BOOST_CHECK( ! is_gloss_entry_number( 3, 2 ) ) ;
		BOOST_CHECK( ! is_gloss_entry_number( -1, 2 ) ) ;
		BOOST_CHECK( is_gloss_entry_number( 1, 2 ) ) ;
		// the first and last, depending on the numbering
		BOOST_CHECK( is_gloss_entry_number( 0, 2 ) ) ;
		BOOST_CHECK( is_gloss_entry_number( 2, 2 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( gloss_entry_number_without_matches )
	{
		BOOST_CHECK( ! is_gloss_entry_number( 0, 0 ) ) ;
		BOOST_CHECK( ! is_gloss_entry_number( 1, 0 ) ) ;
	}

	// #216
	struct recording_logger : public logger
	{
		std::vector< string > m_entries ;
		void write_entry( const string level, const string msg ) { m_entries.push_back( level + ": " + msg ) ; }
		void send_report( const CString, const CString ) {}
	} ;
	BOOST_AUTO_TEST_CASE( logs_command_when_inactive )
	{
		logger_ptr old = logging::get_logger() ;
		std::shared_ptr< recording_logger > log( new recording_logger ) ;
		logging::set_logger( log ) ;
		const bool active = check_active( true, "OnGetAction" ) ;
		const size_t num_when_active = log->m_entries.size() ;
		const bool inactive = check_active( false, "OnLookupAction" ) ;
		logging::set_logger( old ) ;

		BOOST_CHECK( active ) ;
		BOOST_CHECK_EQUAL( 0u, num_when_active ) ;
		BOOST_CHECK( ! inactive ) ;
		BOOST_REQUIRE_EQUAL( 1u, log->m_entries.size() ) ;
		BOOST_CHECK_EQUAL( "WARN: OnLookupAction did nothing: PowerPoint isn't the active application", log->m_entries[0] ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
