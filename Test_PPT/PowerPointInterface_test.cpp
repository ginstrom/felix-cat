#include "stdafx.h"
#include "../PowerPointAssist/PowerPointAssist/PowerPointInterface.h"
#include "logging.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE( PowerPointInterfaceConstructionTest )

	class counting_logger : public logger
	{
	public:
		int entries ;
		counting_logger() : entries(0) {}
		void write_entry(const string, const string) { ++entries ; }
		void send_report(const CString, const CString) {}
	} ;

	// CConnect holds a CPowerPointInterface, so it is constructed when COM
	// creates the add-in, before OnConnection installs the logger. Logging
	// from the constructor (e.g. "File does not exist." for a missing
	// abbreviations.txt) then asserts "Logger not initialized!" in Debug.
	BOOST_AUTO_TEST_CASE( constructor_does_not_log )
	{
		logger_ptr previous = logging::get_logger() ;
		std::shared_ptr< counting_logger > counter(new counting_logger) ;
		logging::set_logger(counter) ;

		{
			CPowerPointInterface ppt_interface ;
		}

		logging::set_logger(previous) ;
		BOOST_CHECK_EQUAL( counter->entries, 0 ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #81: Review Mode Restore and Restore And Next did nothing in PowerPoint.
BOOST_AUTO_TEST_SUITE( PowerPointInterfaceRestoreTest )

	// Records the steps that would touch PowerPoint or Felix.
	class restore_recorder : public CPowerPointInterface
	{
	public:
		string m_calls ;
		HRESULT m_write_result ;
		restore_recorder() : m_write_result(S_OK) {}

		bool app_is_active() { return true ; }
		HRESULT write_translation( bool )
		{
			m_calls += "write " ;
			return m_write_result ;
		}
		HRESULT OnLookupNextTransAction( bool )
		{
			m_calls += "next_trans " ;
			return S_OK ;
		}
		HRESULT OnSetAndNextAction( bool )
		{
			m_calls += "set_next " ;
			return S_OK ;
		}
		HRESULT OnCorrectTransAction( bool )
		{
			m_calls += "correct " ;
			return S_OK ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( restore_writes_the_translation )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = false ;
		ppt.OnRestoreTransAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write " ) ;
	}
	BOOST_AUTO_TEST_CASE( get_in_review_mode_restores )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = false ;
		ppt.OnGetAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write " ) ;
	}
	BOOST_AUTO_TEST_CASE( get_in_translation_mode_writes_the_translation )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = true ;
		ppt.OnGetAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write " ) ;
	}
	BOOST_AUTO_TEST_CASE( restore_and_next_restores_then_looks_up_the_next_translation )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = false ;
		ppt.OnRestoreAndNextTransAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write next_trans " ) ;
	}
	BOOST_AUTO_TEST_CASE( restore_and_next_stops_if_restore_fails )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = false ;
		ppt.m_write_result = E_FAIL ;
		ppt.OnRestoreAndNextTransAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write " ) ;
	}
	// The Restore And Next button and shortcut run Get And Next.
	BOOST_AUTO_TEST_CASE( get_and_next_in_review_mode_restores_and_moves_on )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = false ;
		ppt.OnGetAndNextAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write next_trans " ) ;
	}
	BOOST_AUTO_TEST_CASE( get_and_next_in_translation_mode_gets_then_sets_and_moves_on )
	{
		restore_recorder ppt ;
		ppt.m_is_trans_mode = true ;
		ppt.OnGetAndNextAction() ;
		BOOST_CHECK_EQUAL( ppt.m_calls, "write set_next " ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
