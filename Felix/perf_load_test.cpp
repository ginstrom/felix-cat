#include "stdafx.h"

#ifdef UNIT_TEST

/*!
	Timing harness for issue #28 (large memory load / glossary import).

	The suite is disabled by default, so the normal test run skips it.
	Run it explicitly:

		set BOOST_TEST_RUN_FILTERS=TestPerfLoad
		Felix\Testing\Felix.exe 2> report.txt

	Each case generates its own input (unique, near-identical records, as in
	the issue), runs the same engine code the GUI uses (memory_local::load,
	CTabbedTextImporter::load_file, memory_local::save_memory) and appends
	"case,records,milliseconds" to %FELIX_PERF_OUT% (default
	%TEMP%\felix-perf-timings.csv).
*/

#include "memory_local.h"
#include "TabbedTextImporter.h"
#include "MockListener.h"
#include "input_device_file.h"
#include "test_temp_dir.h"
#include <boost/test/unit_test.hpp>

namespace
{
	using namespace mem_engine ;

	std::string memory_xml(size_t n)
	{
		std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
			"<!DOCTYPE memory >\n<memory>\n<head>\n"
			"<creator>perf</creator>\n<num_records>" + boost::lexical_cast<std::string>(n) + "</num_records>\n"
			"<locked>false</locked>\n<is_memory>true</is_memory>\n</head>\n<records>\n" ;
		char buf[512] ;
		for (size_t i = 1 ; i <= n ; ++i)
		{
			sprintf_s(buf, "<record><source><![CDATA[item %05u sample text]]></source>\n"
				"<trans><![CDATA[translation %05u sample text]]></trans>\n"
				"<date_created>2026/11/01 12:00:00</date_created>\n"
				"<last_modified>2026/11/01 12:00:00</last_modified>\n"
				"<reliability>0</reliability>\n<validated>false</validated>\n<ref_count>0</ref_count>\n"
				"<creator>perf</creator>\n<modified_by>perf</modified_by>\n<id>%u</id>\n</record>\n",
				(unsigned)i, (unsigned)i, (unsigned)i) ;
			xml += buf ;
		}
		xml += "</records>\n</memory>\n" ;
		return xml ;
	}

	std::string tabbed_text(size_t n)
	{
		std::string text = "\xEF\xBB\xBF" ;
		char buf[128] ;
		for (size_t i = 1 ; i <= n ; ++i)
		{
			sprintf_s(buf, "term %05u sample\ttranslation %05u sample\r\n", (unsigned)i, (unsigned)i) ;
			text += buf ;
		}
		return text ;
	}

	class perf_timer
	{
		LARGE_INTEGER m_start ;
	public:
		perf_timer() { ::QueryPerformanceCounter(&m_start) ; }
		double elapsed_ms() const
		{
			LARGE_INTEGER now, freq ;
			::QueryPerformanceCounter(&now) ;
			::QueryPerformanceFrequency(&freq) ;
			return double(now.QuadPart - m_start.QuadPart) * 1000.0 / double(freq.QuadPart) ;
		}
	} ;

	void report(const char *name, size_t n, double ms)
	{
		char out_path[MAX_PATH] = {0} ;
		if (! ::GetEnvironmentVariableA("FELIX_PERF_OUT", out_path, MAX_PATH))
		{
			char temp[MAX_PATH] = {0} ;
			::GetTempPathA(MAX_PATH, temp) ;
			sprintf_s(out_path, "%sfelix-perf-timings.csv", temp) ;
		}
		FILE *f = NULL ;
		if (fopen_s(&f, out_path, "a") == 0 && f)
		{
			fprintf(f, "%s,%u,%.1f\n", name, (unsigned)n, ms) ;
			fclose(f) ;
		}
	}

	/*!
		While alive, turns on the debug-heap flags that the Unicode_Debug GUI
		build sets at startup (CLeakChecker in common/debugutilities.h):
		_CRTDBG_CHECK_ALWAYS_DF validates the whole heap on every allocation
		and free. The Testing build doesn't create CLeakChecker, so without
		this its timings leave that cost out. Does nothing without _DEBUG.
	*/
	class debug_gui_heap_flags
	{
		int m_old ;
		bool m_on ;
	public:
		explicit debug_gui_heap_flags(bool on) : m_old(0), m_on(on)
		{
#ifdef _DEBUG
			if (m_on)
			{
				m_old = _CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) ;
				_CrtSetDbgFlag(m_old | _CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF) ;
			}
#endif
		}
		~debug_gui_heap_flags()
		{
#ifdef _DEBUG
			if (m_on)
			{
				_CrtSetDbgFlag(m_old) ;
			}
#endif
		}
	} ;

	void time_memory_load(size_t n, bool debug_heap = false)
	{
		TestTempDir temp ;
		const std::string xml = memory_xml(n) ;
		const CString file = temp.write_file(_T("perf.ftm"), xml.c_str(), xml.size()) ;

		memory_local mem(app_props::get_props()) ;
		{
			debug_gui_heap_flags flags(debug_heap) ;
			perf_timer timer ;
			mem.load(file) ;
			report(debug_heap ? "memory_load+crtcheck" : "memory_load", n, timer.elapsed_ms()) ;
		}
		BOOST_CHECK_EQUAL(mem.size(), n) ;
	}

	void time_glossary_import_crtcheck(size_t n)
	{
		TestTempDir temp ;
		const std::string text = tabbed_text(n) ;
		const CString file = temp.write_file(_T("perf.txt"), text.c_str(), text.size()) ;

		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		{
			debug_gui_heap_flags flags(true) ;
			perf_timer timer ;
			importer.load_file(file, input_device_ptr(new InputDeviceFile)) ;
			report("glossary_import+crtcheck", n, timer.elapsed_ms()) ;
		}
		BOOST_CHECK_EQUAL(importer.m_memory->size(), n) ;
	}

	/*!
		memory_local::add_record calls make_dirty(), which (unless the memory
		is loading from a file) calls memory_header::modified_by_current_user():
		a read of all of properties_general from the registry, once per record.
		Times n of those reads on their own.
	*/
	void time_current_user_reads(size_t n)
	{
		memory_header header ;
		perf_timer timer ;
		for (size_t i = 0 ; i < n ; ++i)
		{
			header.modified_by_current_user() ;
		}
		report("make_dirty_user_read", n, timer.elapsed_ms()) ;
	}

	void time_glossary_import(size_t n)
	{
		TestTempDir temp ;
		const std::string text = tabbed_text(n) ;
		const CString file = temp.write_file(_T("perf.txt"), text.c_str(), text.size()) ;

		CMockListener listener ;
		CTabbedTextImporter importer(&listener, app_props::get_props()) ;
		perf_timer timer ;
		importer.load_file(file, input_device_ptr(new InputDeviceFile)) ;
		report("glossary_import", n, timer.elapsed_ms()) ;
		BOOST_CHECK_EQUAL(importer.m_memory->size(), n) ;

		importer.m_memory->set_is_memory(false) ;
		importer.m_memory->set_location(temp.path(_T("perf.fgloss"))) ;
		perf_timer save_timer ;
		importer.m_memory->save_memory() ;
		report("glossary_save", n, save_timer.elapsed_ms()) ;
	}
}

BOOST_AUTO_TEST_SUITE( TestPerfLoad, * boost::unit_test::disabled() )

	BOOST_AUTO_TEST_CASE( memory_load_100 ) { time_memory_load(100) ; }
	BOOST_AUTO_TEST_CASE( memory_load_1000 ) { time_memory_load(1000) ; }
	BOOST_AUTO_TEST_CASE( memory_load_10000 ) { time_memory_load(10000) ; }
	BOOST_AUTO_TEST_CASE( glossary_import_500 ) { time_glossary_import(500) ; }
	BOOST_AUTO_TEST_CASE( glossary_import_10000 ) { time_glossary_import(10000) ; }
	BOOST_AUTO_TEST_CASE( make_dirty_user_read_500 ) { time_current_user_reads(500) ; }
	BOOST_AUTO_TEST_CASE( make_dirty_user_read_10000 ) { time_current_user_reads(10000) ; }

#ifdef _DEBUG
	// The Unicode_Debug GUI build's heap checking (see debug_gui_heap_flags).
	// Selected separately (TestPerfLoadDebugHeap) because it is slow.
BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE( TestPerfLoadDebugHeap, * boost::unit_test::disabled() )
	BOOST_AUTO_TEST_CASE( memory_load_100 ) { time_memory_load(100, true) ; }
	BOOST_AUTO_TEST_CASE( memory_load_300 ) { time_memory_load(300, true) ; }
	BOOST_AUTO_TEST_CASE( memory_load_1000 ) { time_memory_load(1000, true) ; }
	BOOST_AUTO_TEST_CASE( glossary_import_500 ) { time_glossary_import_crtcheck(500) ; }
#endif

BOOST_AUTO_TEST_SUITE_END()

#endif
