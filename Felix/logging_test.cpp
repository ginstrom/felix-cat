#include "StdAfx.h"
#include "logging.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

#include "config_file.h"
#include "Felix_properties.h"
#include "rule_placement.h"
#include "input_device_fake.h"
#include "output_device_fake.h"
#include "string_logger.h"

BOOST_AUTO_TEST_SUITE( test_logging )

using namespace except;

class fake_logger : public logger
{
public:
	std::vector<string> m_debug_calls ;

	void init(std::ostream)
	{
		m_debug_calls.push_back("init") ;
	}
	void write_entry(const string level, const string msg)
	{
		m_debug_calls.push_back("write_entry") ;
		m_debug_calls.push_back(level) ;
		m_debug_calls.push_back(msg) ;
	}
	void send_report(const CString language, const CString filename)
	{
		m_debug_calls.push_back("send_report") ;
	}
};


	BOOST_AUTO_TEST_CASE( log_warn)
	{
		fake_logger *faker = new fake_logger ;
		logging::set_logger(logger_ptr(faker)) ;
		logging::log_warn("spam") ;

		BOOST_CHECK_EQUAL(3u, faker->m_debug_calls.size()) ;
		BOOST_CHECK_EQUAL("write_entry", faker->m_debug_calls[0]) ;
		BOOST_CHECK_EQUAL("WARN", faker->m_debug_calls[1]) ;
		BOOST_CHECK_EQUAL("spam", faker->m_debug_calls[2]) ;
	}
	BOOST_AUTO_TEST_CASE( log_error)
	{
		fake_logger *faker = new fake_logger ;
		logging::set_logger(logger_ptr(faker)) ;
		logging::log_error("spam") ;

		BOOST_CHECK_EQUAL(3u, faker->m_debug_calls.size()) ;
		BOOST_CHECK_EQUAL("write_entry", faker->m_debug_calls[0]) ;
		BOOST_CHECK_EQUAL("ERROR", faker->m_debug_calls[1]) ;
		BOOST_CHECK_EQUAL("spam", faker->m_debug_calls[2]) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// A file that a first start is expected not to have (the preferences, the load
// history, the rules) isn't an error; any other missing file is, by name (#181).
BOOST_AUTO_TEST_SUITE( test_missing_file_log )

	input_device_ptr missing_file()
	{
		InputDeviceFake *fake = new InputDeviceFake ;
		fake->m_exists = false ;
		return input_device_ptr(fake) ;
	}

	BOOST_AUTO_TEST_CASE( missing_file_is_an_error_naming_it )
	{
		StringLoggerTester log ;
		BOOST_CHECK_EQUAL("", get_file_text(_T("C:\\work\\mine.txt"), missing_file())) ;
		BOOST_CHECK(log.has_text("ERROR\tFile does not exist: C:\\work\\mine.txt")) ;
	}
	BOOST_AUTO_TEST_CASE( missing_preferences_file_the_user_chose_is_an_error_naming_it )
	{
		StringLoggerTester log ;
		app_props::properties props ;
		BOOST_CHECK(! props.load_file(L"C:\\work\\mine.fprefx", missing_file())) ;
		BOOST_CHECK(log.has_text("ERROR\tFile does not exist: C:\\work\\mine.fprefx")) ;
	}
	BOOST_AUTO_TEST_CASE( missing_config_file_is_not_an_error )
	{
		StringLoggerTester log ;
		output_device_ptr output(new OutputDeviceFake) ;
		BOOST_CHECK_EQUAL("", get_config_text(_T("felix_load_history.xml"), output, missing_file())) ;
		BOOST_CHECK_EQUAL("", log.get_log()) ;
	}
	BOOST_AUTO_TEST_CASE( missing_own_preferences_are_not_an_error )
	{
		StringLoggerTester log ;
		app_props::properties props ;
		props.read_from_registry(missing_file()) ;
		BOOST_CHECK(! log.has_text("ERROR")) ;
	}
	BOOST_AUTO_TEST_CASE( missing_rules_file_is_not_an_error )
	{
		StringLoggerTester log ;
		mem_engine::placement::regex_rules rules ;
		output_device_ptr output(new OutputDeviceFake) ;
		rules.load(missing_file(), output) ;
		BOOST_CHECK(! log.has_text("ERROR")) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif // #ifdef _DEBUG