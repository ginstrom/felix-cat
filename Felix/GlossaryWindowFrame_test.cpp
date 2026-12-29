#include "StdAfx.h"
#include "GlossaryWindowFrame.h"
#include "record_local.h"
#include "memory_local.h"
#include "felix_factory.h"
#include "input_device_fake.h"
#include "GlossaryDlgListenerFake.h"
#include "test_temp_dir.h"
#include "action_strip_tags.h"
#include <fstream>
#include <functional>

#ifdef UNIT_TEST
#include <boost/test/unit_test.hpp>

using namespace mem_engine;

BOOST_AUTO_TEST_SUITE( TestGlossaryWindowFrameWrapper )

	using namespace mem_engine;
	// window wrapper stuff

	BOOST_AUTO_TEST_CASE(test_is_window_true)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		WindowWrapperFake *fake_window = new WindowWrapperFake ;
		window_wrapper_ptr window(fake_window) ;
		fake_window->m_is_window = TRUE ;
		gloss_dlg.m_get_window = boost::bind(&get_window_fake, window, _1) ;
		BOOST_CHECK(gloss_dlg.is_window()) ;
	}
	BOOST_AUTO_TEST_CASE(test_is_window_false)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		WindowWrapperFake *fake_window = new WindowWrapperFake ;
		window_wrapper_ptr window(fake_window) ;
		fake_window->m_is_window = FALSE ;
		gloss_dlg.m_get_window = boost::bind(&get_window_fake, window, _1) ;
		BOOST_CHECK(! gloss_dlg.is_window()) ;
	}
	BOOST_AUTO_TEST_CASE(test_on_user_status_feedback)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.on_user_status_feedback(IDS_NO_MORE_MATCHES) ;
		BOOST_CHECK_EQUAL(2u, gloss_dlg.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(gloss_dlg.m_sensing_variable[1], (LPCSTR)CStringA(resource_string_a(IDS_NO_MORE_MATCHES))) ;
	}
	BOOST_AUTO_TEST_CASE(test_save_as_empty_glossary_gives_feedback)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.on_file_save_as() ;
		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(gloss_dlg.m_sensing_variable[0], (LPCSTR)CStringA(resource_string_a(IDS_GLOSSARY_EMPTY_NO_SAVE))) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// #74: the message is shown when no glossary is open, and says so.
// An open glossary with no entries can still be saved.
BOOST_AUTO_TEST_SUITE( TestNoGlossaryOpenMessage )

	BOOST_AUTO_TEST_CASE( english_text )
	{
		BOOST_CHECK_EQUAL(wstring(R2WSTR(IDS_GLOSSARY_EMPTY_NO_SAVE)), wstring(L"No glossary is open")) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_text )
	{
		wchar_t path[MAX_PATH] = {0} ;
		::GetModuleFileNameW(NULL, path, MAX_PATH) ;
		::PathRemoveFileSpecW(path) ;
		::PathAppendW(path, L"lang\\JpnResource.dll") ;
		HMODULE jpn = ::LoadLibraryExW(path, NULL, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE) ;
		BOOST_REQUIRE(jpn != NULL) ;
		wchar_t text[256] = {0} ;
		::LoadStringW(jpn, IDS_GLOSSARY_EMPTY_NO_SAVE, text, 256) ;
		::FreeLibrary(jpn) ;
		// 開いている用語集がありません
		BOOST_CHECK(wstring(text) == wstring(L"\x958b\x3044\x3066\x3044\x308b\x7528\x8a9e\x96c6\x304c\x3042\x308a\x307e\x305b\x3093")) ;
	}
	BOOST_AUTO_TEST_CASE( empty_open_glossary_is_not_refused )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem = gloss_dlg.m_model->add_memory() ;
		BOOST_CHECK_EQUAL(0u, mem->size()) ;
		// on_file_save_as refuses only when this is true; otherwise it shows the Save dialog
		BOOST_CHECK(! gloss_dlg.m_model->empty()) ;
	}
	BOOST_AUTO_TEST_CASE( empty_open_glossary_saves )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem = gloss_dlg.m_model->add_memory() ;
		mem->set_is_memory(false) ;

		const CString path = temp.path(_T("empty.fgloss")) ;
		BOOST_CHECK(gloss_dlg.save_memory_as_file(mem, path)) ;
		BOOST_CHECK(::PathFileExists(path)) ;

		memory_pointer reloaded = FelixFactory().make_memory() ;
		reloaded->set_is_memory(false) ;
		reloaded->load(path) ;
		BOOST_CHECK_EQUAL(0u, reloaded->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestGlossaryWindow )


	//////////////////////////////////////////////////////////////////////////
	// initial setup
	//////////////////////////////////////////////////////////////////////////
	BOOST_AUTO_TEST_CASE(init_view_state_search_matches)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		BOOST_CHECK(gloss_dlg.m_view_state_concordance.m_search_matches) ;
		BOOST_CHECK(gloss_dlg.m_view_state_match.m_search_matches) ;
	}
	BOOST_AUTO_TEST_CASE(init_view_state_gloss_properties)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		BOOST_CHECK(gloss_dlg.m_view_state_concordance.m_properties_gloss) ;
		BOOST_CHECK(gloss_dlg.m_view_state_match.m_properties_gloss) ;
	}
	
	//////////////////////////////////////////////////////////////////////////
	// config_matches_for_gloss_lookup
	//////////////////////////////////////////////////////////////////////////
	BOOST_AUTO_TEST_CASE(config_matches_for_gloss_lookup)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_search_matches.m_params.m_ignore_case = false ;
		gloss_dlg.m_search_matches.m_params.m_ignore_width = false ;
		gloss_dlg.m_search_matches.m_params.m_ignore_hira_kata = false ;

		gloss_dlg.m_properties_gloss->m_data.m_ignore_case = TRUE ;
		gloss_dlg.m_properties_gloss->m_data.m_ignore_width = TRUE ;
		gloss_dlg.m_properties_gloss->m_data.m_ignore_hir_kat = TRUE ;

		wstring query = L"gloss query" ;

		gloss_dlg.config_matches_for_gloss_lookup(query) ;

		BOOST_CHECK(gloss_dlg.m_search_matches.m_params.m_ignore_case) ;
		BOOST_CHECK(gloss_dlg.m_search_matches.m_params.m_ignore_width) ;
		BOOST_CHECK(gloss_dlg.m_search_matches.m_params.m_ignore_hira_kata) ;

		BOOST_CHECK_EQUAL(L"gloss query", gloss_dlg.m_search_matches.get_query_rich()) ;
	}


	// on_toggle_views
	BOOST_AUTO_TEST_CASE(toggle_views_from_match)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.set_display_state(WindowListener::MATCH_DISPLAY_STATE) ;
		BOOST_CHECK_NO_THROW(gloss_dlg.on_toggle_views()) ;
		BOOST_CHECK_EQUAL(WindowListener::CONCORDANCE_DISPLAY_STATE, gloss_dlg.get_display_state()) ;
	}
	BOOST_AUTO_TEST_CASE(toggle_views_from_concordance_nothrow)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.set_display_state(WindowListener::CONCORDANCE_DISPLAY_STATE) ;
		BOOST_CHECK_NO_THROW(gloss_dlg.on_toggle_views()) ;
		BOOST_CHECK_EQUAL(WindowListener::MATCH_DISPLAY_STATE, gloss_dlg.get_display_state()) ;
	}
	BOOST_AUTO_TEST_CASE(toggle_views_from_init_nothrow)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.set_display_state(WindowListener::INIT_DISPLAY_STATE) ;
		BOOST_CHECK_NO_THROW(gloss_dlg.on_toggle_views()) ;
		BOOST_CHECK_EQUAL(WindowListener::MATCH_DISPLAY_STATE, gloss_dlg.get_display_state()) ;
	}
	BOOST_AUTO_TEST_CASE(toggle_views_from_new_nothrow)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.set_display_state(WindowListener::NEW_RECORD_DISPLAY_STATE) ;
		BOOST_CHECK_NO_THROW(gloss_dlg.on_toggle_views()) ;
		BOOST_CHECK_EQUAL(WindowListener::MATCH_DISPLAY_STATE, gloss_dlg.get_display_state()) ;
	}

	// needs_native_format_prompt (Save All on a new glossary must not ask)
	BOOST_AUTO_TEST_CASE( needs_native_format_prompt_new_glossary_false )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem(new memory_local(props)) ;
		BOOST_CHECK(mem->is_new()) ;
		BOOST_CHECK(! gloss_dlg.needs_native_format_prompt(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( needs_native_format_prompt_fgloss_false )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem(new memory_local(props)) ;
		mem->set_location(L"c:/temp/spam.fgloss") ;
		BOOST_CHECK(! gloss_dlg.needs_native_format_prompt(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( needs_native_format_prompt_xml_false )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem(new memory_local(props)) ;
		mem->set_location(L"c:/temp/spam.xml") ;
		BOOST_CHECK(! gloss_dlg.needs_native_format_prompt(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( needs_native_format_prompt_txt_true )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem(new memory_local(props)) ;
		mem->set_location(L"c:/temp/spam.txt") ;
		BOOST_CHECK(gloss_dlg.needs_native_format_prompt(mem)) ;
	}
	BOOST_AUTO_TEST_CASE( needs_native_format_prompt_xls_true )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem(new memory_local(props)) ;
		mem->set_location(L"c:/temp/spam.xls") ;
		BOOST_CHECK(gloss_dlg.needs_native_format_prompt(mem)) ;
	}

	// get_record_translation
	BOOST_AUTO_TEST_CASE( get_record_translation_standard)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->m_data.m_to_lower = FALSE ;
		gloss_dlg.m_properties_gloss->m_data.m_plaintext = FALSE ;

		record_pointer record(new record_local) ;
		record->set_trans(L"spam") ;

		wstring normalized = gloss_dlg.get_record_translation(record) ;

		string expected = "spam" ;
		string actual = (LPCSTR)CStringA(normalized.c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK_EQUAL(1u, record->get_refcount()) ;
	}
	BOOST_AUTO_TEST_CASE( get_record_translation_lower)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->m_data.m_to_lower = TRUE ;
		gloss_dlg.m_properties_gloss->m_data.m_plaintext = FALSE ;

		record_pointer record(new record_local) ;
		record->set_trans(L"SpaM") ;

		wstring normalized = gloss_dlg.get_record_translation(record) ;

		string expected = "spam" ;
		string actual = (LPCSTR)CStringA(normalized.c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( get_record_translation_plain)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->m_data.m_to_lower = FALSE ;
		gloss_dlg.m_properties_gloss->m_data.m_plaintext = TRUE ;

		record_pointer record(new record_local) ;
		record->set_trans(L"<bold>spam &lt; &amp; &gt; eggs</bold>") ;

		BOOST_CHECK_EQUAL(record->get_trans_plain(), L"spam < & > eggs") ;

		wstring normalized = gloss_dlg.get_record_translation(record) ;

		string expected = "spam &lt; &amp; &gt; eggs" ;
		string actual = (LPCSTR)CStringA(normalized.c_str()) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	/*********************************************************************/
	/* tabbed text stuff                                                 */
	/*********************************************************************/
	BOOST_AUTO_TEST_CASE( load_tabbed_text )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		InputDeviceFake *device = new InputDeviceFake ;
		device->set_view(string2string(wstring(L"日本語\tJapanese\n英語\tEnglish\n"))) ;
		gloss_dlg.m_input_device = input_device_ptr(device) ;
		CString filename = _T("c:\\test\\tabbed-text.txt") ;
		gloss_dlg.import_tabbed_text(filename) ;
		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_model->size()) ;
		mem_engine::memory_pointer mem = gloss_dlg.m_model->get_first_memory() ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
	}

	/*********************************************************************/
	/* multiterm stuff                                                   */
	/*********************************************************************/
	BOOST_AUTO_TEST_CASE( load_multiterm6 )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		// A small MultiTerm 6 export: UTF-16LE with a BOM, a header row
		// naming the languages, then one tab-separated row per term.
		wstring text = L"English\tGerman\tNotes\r\n" ;
		text += L"apple\tApfel\t-\r\n" ;
		text += L"bread\tBrot\t-\r\n" ;
		text += L"cheese\tK\x00E4se\t-\r\n" ;
		text += L"house\tHaus\t-\r\n" ;
		text += L"street\tStra\x00DFe\t-\r\n" ;
		TestTempDir temp ;
		CString filename = temp.write_utf16_file(_T("Multiterm.6.0.sample_small.txt"), text) ;

		gloss_dlg.import_multiterm(filename) ;
		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_model->size()) ;
		mem_engine::memory_pointer mem = gloss_dlg.m_model->get_first_memory() ;
		BOOST_CHECK_EQUAL(5u, mem->size()) ;
		BOOST_CHECK(L"English" == mem->get_memory_info()->get_source_language()) ;
		BOOST_CHECK(L"German" == mem->get_memory_info()->get_target_language()) ;
	}
	BOOST_AUTO_TEST_CASE( export_gloss_mt55 )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		TestTempDir temp ;
		CString filename = temp.path(_T("mt.55.output.txt")) ;
		string source("Japanese") ;
		string target("English") ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec1(new record_local) ;
		record_pointer rec2(new record_local) ;
		rec1->set_source(L"りんご") ;
		rec1->set_trans(L"apple") ;

		rec2->set_source(L"日本語") ;
		rec2->set_trans(L"Japanese") ;

		mem->add_record(rec1) ;
		mem->add_record(rec2) ;

		gloss_dlg.export_multiterm_55_sub(source, target, filename, mem) ;

		string fmt = "<%1%>%3%\r\n" ;
		fmt += "<%2%>%4%\r\n" ;
		fmt += "<Notes>-\r\n" ;
		fmt += "***\r\n" ;
		fmt += "<%1%>%5%\r\n" ;
		fmt += "<%2%>%6%\r\n" ;
		fmt += "<Notes>-\r\n" ;
		fmt += "***\r\n" ;
		string expected = (format(fmt)
			% "Japanese" % "English"
			% string2string(rec1->get_source_plain())
			% string2string(rec1->get_trans_plain())
			% string2string(rec2->get_source_plain())
			% string2string(rec2->get_trans_plain())
			).str() ;

		file::view fview ;
		string actual = (LPSTR)fview.create_view(filename) ;
		BOOST_CHECK_EQUAL(expected, actual) ;
	}
	BOOST_AUTO_TEST_CASE( export_gloss_mt6)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		TestTempDir temp ;
		CString filename = temp.path(_T("mt.6.output.txt")) ;

		wstring source(L"Japanese") ;
		wstring target(L"English") ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		record_pointer rec1(new record_local) ;
		record_pointer rec2(new record_local) ;
		rec1->set_source(L"りんご") ;
		rec1->set_trans(L"apple") ;

		rec2->set_source(L"日本語") ;
		rec2->set_trans(L"Japanese") ;

		mem->add_record(rec1) ;
		mem->add_record(rec2) ;

		gloss_dlg.export_multiterm_6_sub(source, target, filename, mem) ;

		wstring fmt = L"Japanese\tEnglish\tNotes\n" ;
		fmt += L"りんご\tapple\t-\n" ;
		fmt += L"日本語\tJapanese\t-\n" ;
		string expected = string2string(fmt) ;

		file::view fview ;
		LPWSTR raw_text = (LPWSTR)fview.create_view(filename) ;
		string actual = string2string(wstring(raw_text+1)) ;

		BOOST_CHECK_EQUAL(expected, actual) ;
	}

	// Exporting somewhere that can't be written used to crash (the exporter's
	// destructor closed a file that was never opened); now it just throws.
	BOOST_AUTO_TEST_CASE( export_gloss_mt55_bad_folder_throws )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		TestTempDir temp ;
		CString filename = temp.path(_T("no-such-folder\\mt.55.output.txt")) ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_THROW(gloss_dlg.export_multiterm_55_sub("Japanese", "English", filename, mem),
						  except::CException) ;
	}
	BOOST_AUTO_TEST_CASE( export_gloss_mt6_bad_folder_throws )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		TestTempDir temp ;
		CString filename = temp.path(_T("no-such-folder\\mt.6.output.txt")) ;

		mem_engine::memory_pointer mem = FelixFactory().make_memory() ;
		BOOST_CHECK_THROW(gloss_dlg.export_multiterm_6_sub(L"Japanese", L"English", filename, mem),
						  except::CException) ;
	}

	//////////////////////////////////////////////////////////////////////////
	// translation concordance
	//////////////////////////////////////////////////////////////////////////
	BOOST_AUTO_TEST_CASE( test_is_trans_concordance_initially_false )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		BOOST_CHECK( !gloss_dlg.m_is_trans_concordance ) ;
	}
	BOOST_AUTO_TEST_CASE( test_is_trans_concordance_set_to_true )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.get_translation_concordances(L"foo") ;
		BOOST_CHECK(gloss_dlg.m_is_trans_concordance ) ;
	}
	BOOST_AUTO_TEST_CASE( test_is_trans_concordance_set_to_false )
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_is_trans_concordance = true ;
		gloss_dlg.get_concordances(L"foo") ;
		BOOST_CHECK( ! gloss_dlg.m_is_trans_concordance ) ;
	}


	//////////////////////////////////////////////////////////////////////////
	// message processing
	//////////////////////////////////////////////////////////////////////////


	BOOST_AUTO_TEST_CASE( test_message_IDOK)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		LRESULT lResult = 1 ;
		gloss_dlg.ProcessWindowMessage(NULL, WM_COMMAND, IDOK, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(gloss_dlg.m_sensing_variable[0], "OnClose"); 
		BOOST_CHECK_EQUAL( 0, (int)lResult) ;
	}
	BOOST_AUTO_TEST_CASE( test_message_IDCANCEL)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		LRESULT lResult = 1 ;
		gloss_dlg.ProcessWindowMessage(NULL, WM_COMMAND, IDCANCEL, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(gloss_dlg.m_sensing_variable[0], "OnClose"); 
		BOOST_CHECK_EQUAL( 0, (int)lResult) ;
	}
	BOOST_AUTO_TEST_CASE( test_message_IDCLOSE)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		LRESULT lResult = 1 ;
		gloss_dlg.ProcessWindowMessage(NULL, WM_COMMAND, IDCLOSE, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(1u,gloss_dlg.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(gloss_dlg.m_sensing_variable[0], "OnClose"); 
		BOOST_CHECK_EQUAL( 0, (int)lResult) ;
	}
	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		LRESULT lResult = 1 ;
		BOOL result = gloss_dlg.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u,gloss_dlg.m_sensing_variable.size()) ;
		BOOST_CHECK(! result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}
BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #19: File > Open with Merge merges into the glossary that was open (A).
// A keeps its name, path and header; B's file is never written.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestGlossaryFrameOpenWithMerge )

	app_props::props_ptr merge_props()
	{
		app_props::props_ptr props(new app_props::properties) ;
		props->m_gen_props.m_data.m_query_merge = TRUE ;
		props->m_gen_props.m_data.m_merge_choice = IDC_MERGE ;
		return props ;
	}

	record_pointer gloss_record(const wstring &source, const wstring &trans)
	{
		record_pointer rec(new record_local()) ;
		rec->set_source(source) ;
		rec->set_trans(trans) ;
		return rec ;
	}

	// Saves a glossary with two records ("<prefix> one", "<prefix> two").
	CString write_test_glossary(const TestTempDir &temp, LPCTSTR name,
		const wstring &creator, const wstring &source_lang, const wstring &prefix)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_is_memory(false) ;
		mem->get_memory_info()->set_creator(creator) ;
		mem->get_memory_info()->set_source_language(source_lang) ;
		mem->get_memory_info()->set_target_language(L"English") ;
		mem->add_record(gloss_record(prefix + L" one", L"one")) ;
		mem->add_record(gloss_record(prefix + L" two", L"two")) ;
		const CString path = temp.path(name) ;
		mem->set_location(path) ;
		mem->save_memory() ;
		return path ;
	}

	std::string gloss_file_bytes(const CString &path)
	{
		std::ifstream in(static_cast<LPCWSTR>(path), std::ios::binary) ;
		return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()) ;
	}

	size_t gloss_records_on_disk(const CString &path)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_is_memory(false) ;
		mem->load(path) ;
		return mem->size() ;
	}

	string location_of(memory_pointer mem)
	{
		return string2string(wstring(static_cast<LPCWSTR>(mem->get_location()))) ;
	}

	string as_string(const CString &path)
	{
		return string2string(wstring(static_cast<LPCWSTR>(path))) ;
	}

	BOOST_AUTO_TEST_CASE( merged_glossary_keeps_A_location_and_header )
	{
		TestTempDir temp ;
		const CString a = write_test_glossary(temp, _T("gloss-a.fgloss"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_glossary(temp, _T("gloss-b.fgloss"), L"bob", L"German", L"b") ;

		GlossaryWindowFrame gloss_dlg(merge_props()) ;
		BOOST_CHECK(gloss_dlg.load(a, false)) ;
		memory_pointer mem_a = gloss_dlg.m_model->get_first_memory() ;
		const wstring created_on = mem_a->get_memory_info()->get_created_on() ;
		BOOST_CHECK(mem_a->is_saved()) ;

		BOOST_CHECK(gloss_dlg.load(b, true)) ;

		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_model->size()) ;
		memory_pointer mem = gloss_dlg.m_model->get_first_memory() ;
		BOOST_CHECK(mem == mem_a) ;
		BOOST_CHECK_EQUAL(as_string(a), location_of(mem)) ;
		BOOST_CHECK_EQUAL(4u, mem->size()) ;
		BOOST_CHECK_EQUAL("alice", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK_EQUAL("Japanese", string2string(mem->get_memory_info()->get_source_language())) ;
		BOOST_CHECK_EQUAL(string2string(created_on), string2string(mem->get_memory_info()->get_created_on())) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( save_after_merge_writes_A_and_leaves_B_unchanged )
	{
		TestTempDir temp ;
		const CString a = write_test_glossary(temp, _T("gloss-a.fgloss"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_glossary(temp, _T("gloss-b.fgloss"), L"bob", L"German", L"b") ;
		const std::string b_before = gloss_file_bytes(b) ;

		GlossaryWindowFrame gloss_dlg(merge_props()) ;
		gloss_dlg.load(a, false) ;
		gloss_dlg.load(b, true) ;
		gloss_dlg.save_memory(gloss_dlg.m_model->get_first_memory()) ;

		BOOST_CHECK_EQUAL(4u, gloss_records_on_disk(a)) ;
		BOOST_CHECK(b_before == gloss_file_bytes(b)) ;
	}

	BOOST_AUTO_TEST_CASE( failed_merge_keeps_A )
	{
		TestTempDir temp ;
		const CString a = write_test_glossary(temp, _T("gloss-a.fgloss"), L"alice", L"Japanese", L"a") ;
		const CString empty = temp.write_file(_T("empty.fgloss"), "", 0) ;

		GlossaryWindowFrame gloss_dlg(merge_props()) ;
		gloss_dlg.load(a, false) ;
		memory_pointer mem_a = gloss_dlg.m_model->get_first_memory() ;
		const wstring created_on = mem_a->get_memory_info()->get_created_on() ;

		BOOST_CHECK_THROW(gloss_dlg.load(empty, true), except::CException) ;

		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_model->size()) ;
		memory_pointer mem = gloss_dlg.m_model->get_first_memory() ;
		BOOST_CHECK(mem == mem_a) ;
		BOOST_CHECK_EQUAL(2u, mem->size()) ;
		BOOST_CHECK_EQUAL(as_string(a), location_of(mem)) ;
		BOOST_CHECK_EQUAL(string2string(created_on), string2string(mem->get_memory_info()->get_created_on())) ;
		BOOST_CHECK(mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_into_locked_A_fails_and_keeps_A_in_the_model )
	{
		TestTempDir temp ;
		const CString a = write_test_glossary(temp, _T("gloss-a.fgloss"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_glossary(temp, _T("gloss-b.fgloss"), L"bob", L"German", L"b") ;

		GlossaryWindowFrame gloss_dlg(merge_props()) ;
		gloss_dlg.load(a, false) ;
		memory_pointer mem_a = gloss_dlg.m_model->get_first_memory() ;
		mem_a->set_locked_on() ;
		mem_a->set_saved_flag(true) ;

		BOOST_CHECK(! gloss_dlg.load(b, true)) ;

		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_model->size()) ;
		BOOST_CHECK(! gloss_dlg.m_model->empty() && gloss_dlg.m_model->get_first_memory() == mem_a) ;
		BOOST_CHECK_EQUAL(2u, mem_a->size()) ;
		BOOST_CHECK_EQUAL(as_string(a), location_of(mem_a)) ;
		BOOST_CHECK(mem_a->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_into_never_saved_A_stays_new )
	{
		TestTempDir temp ;
		const CString b = write_test_glossary(temp, _T("gloss-b.fgloss"), L"bob", L"German", L"b") ;

		GlossaryWindowFrame gloss_dlg(merge_props()) ;
		memory_pointer mem_a = gloss_dlg.m_model->add_memory() ;
		mem_a->add_record(gloss_record(L"a one", L"one")) ;
		mem_a->add_record(gloss_record(L"a two", L"two")) ;

		BOOST_CHECK(gloss_dlg.load(b, true)) ;

		BOOST_CHECK_EQUAL(1u, gloss_dlg.m_model->size()) ;
		memory_pointer mem = gloss_dlg.m_model->get_first_memory() ;
		BOOST_CHECK(mem == mem_a) ;
		BOOST_CHECK(mem->is_new()) ;
		BOOST_CHECK_EQUAL(4u, mem->size()) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( merge_reports_merged_records_in_status_bar )
	{
		TestTempDir temp ;
		const CString a = write_test_glossary(temp, _T("gloss-a.fgloss"), L"alice", L"Japanese", L"a") ;
		const CString b = write_test_glossary(temp, _T("gloss-b.fgloss"), L"bob", L"German", L"b") ;

		GlossaryWindowFrame gloss_dlg(merge_props()) ;
		gloss_dlg.load(a, false) ;
		gloss_dlg.load(b, true) ;

		const string expected = "Merged 2 records from [gloss-b.fgloss] into [gloss-a.fgloss]." ;
		BOOST_CHECK(std::find(gloss_dlg.m_sensing_variable.begin(), gloss_dlg.m_sensing_variable.end(), expected)
			!= gloss_dlg.m_sensing_variable.end()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( TestGlossaryWindowGetLocalIndex )

	BOOST_AUTO_TEST_CASE(test_0_0)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->set_numbering(0) ;
		BOOST_CHECK_EQUAL(0, gloss_dlg.get_local_index(0)) ;
	}
	BOOST_AUTO_TEST_CASE(test_0_1)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->set_numbering(1) ;
		BOOST_CHECK_EQUAL(9, gloss_dlg.get_local_index(0)) ;
	}
	BOOST_AUTO_TEST_CASE(test_9_1)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->set_numbering(1) ;
		BOOST_CHECK_EQUAL(8, gloss_dlg.get_local_index(9)) ;
	}
	BOOST_AUTO_TEST_CASE(test_9_0)
	{
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		gloss_dlg.m_properties_gloss->set_numbering(0) ;
		BOOST_CHECK_EQUAL(9, gloss_dlg.get_local_index(9)) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// #31: a failed save leaves the glossary's name, path and creator unchanged.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestGlossaryFrameSaveFailure )

	struct held_gloss_file
	{
		HANDLE m_handle ;
		held_gloss_file(const CString &path)
			: m_handle(::CreateFile(path, GENERIC_READ | GENERIC_WRITE, 0, NULL,
				CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL))
		{
		}
		~held_gloss_file()
		{
			if (m_handle != INVALID_HANDLE_VALUE)
			{
				::CloseHandle(m_handle) ;
			}
		}
	} ;

	memory_pointer make_test_glossary(const wstring &creator)
	{
		memory_pointer mem = FelixFactory().make_memory() ;
		mem->set_is_memory(false) ;
		mem->get_memory_info()->set_creator(creator) ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		return mem ;
	}

	string path_text(const CString &text)
	{
		return string2string(wstring(static_cast<LPCWSTR>(text))) ;
	}

	BOOST_AUTO_TEST_CASE( save_as_file_to_held_file_keeps_name_and_creator )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem = make_test_glossary(L"alice-test-creator") ;
		const CString old_path = temp.path(_T("old.fgloss")) ;
		mem->set_location(old_path) ;
		mem->save_memory() ;

		const CString held_path = temp.path(_T("held.fgloss")) ;
		held_gloss_file held(held_path) ;
		BOOST_REQUIRE(held.m_handle != INVALID_HANDLE_VALUE) ;

		BOOST_CHECK(! gloss_dlg.save_memory_as_file(mem, held_path)) ;

		BOOST_CHECK_EQUAL(path_text(old_path), path_text(mem->get_location())) ;
		BOOST_CHECK_EQUAL("alice-test-creator", string2string(mem->get_memory_info()->get_creator())) ;
		BOOST_CHECK(mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( save_as_file_to_free_path_renames_and_sets_creator )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem = make_test_glossary(L"alice-test-creator") ;
		mem->set_location(temp.path(_T("old.fgloss"))) ;
		mem->save_memory() ;

		const CString new_path = temp.path(_T("new.fgloss")) ;
		BOOST_CHECK(gloss_dlg.save_memory_as_file(mem, new_path)) ;

		BOOST_CHECK_EQUAL(path_text(new_path), path_text(mem->get_location())) ;
		BOOST_CHECK_EQUAL(string2string(mem->get_memory_info()->get_current_user()),
			string2string(mem->get_memory_info()->get_creator())) ;

		memory_pointer reloaded = FelixFactory().make_memory() ;
		reloaded->set_is_memory(false) ;
		reloaded->load(new_path) ;
		BOOST_CHECK_EQUAL(1u, reloaded->size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// #32: the glossary Save dialog opens in the last glossary folder and
// pre-fills nothing for a never-saved glossary.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestGlossaryFrameSaveDialogDefaults )

	// The Save dialog reads the global history: set it, put it back after.
	struct gloss_history_setting
	{
		app_props::props_ptr m_props ;
		wstring m_memory_location ;
		wstring m_glossary_location ;
		gloss_history_setting(const wstring &memory_location, const wstring &glossary_location)
			: m_props(app_props::get_props())
		{
			m_memory_location = m_props->m_history_props.m_memory_location ;
			m_glossary_location = m_props->m_history_props.m_glossary_location ;
			m_props->m_history_props.m_memory_location = memory_location ;
			m_props->m_history_props.m_glossary_location = glossary_location ;
		}
		~gloss_history_setting()
		{
			m_props->m_history_props.m_memory_location = m_memory_location ;
			m_props->m_history_props.m_glossary_location = m_glossary_location ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( glossary_window_starts_in_last_glossary_folder )
	{
		gloss_history_setting history(L"C:\\memory-folder\\last.ftm", L"C:\\glossary-folder\\last.fgloss") ;
		app_props::props_ptr props(new app_props::properties) ;
		GlossaryWindowFrame gloss_dlg(props) ;
		memory_pointer mem = gloss_dlg.m_model->add_memory() ;

		const CCommonWindowFunctionality::save_dialog_defaults defaults = gloss_dlg.get_save_dialog_defaults(mem) ;

		BOOST_CHECK_EQUAL("C:\\glossary-folder\\last.fgloss", string2string(defaults.m_folder)) ;
		BOOST_CHECK_EQUAL("", string2string(wstring(static_cast<LPCWSTR>(defaults.m_file_name)))) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// Close-time "Save changes? Yes" on a glossary loaded from another format:
// cancelling the native-format prompt, the Multiterm version dialog or the
// export dialog must stop the close.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestGlossaryFrameForeignSaveCancel )

	// A glossary window whose save prompts are answered by the test.
	struct ForeignSaveGlossary : public GlossaryWindowFrame
	{
		INT_PTR m_native_answer ;
		INT_PTR m_multiterm_answer ;
		INT_PTR m_export_answer ;
		// What the "user" does in the export dialog before pressing OK (typing a language, say)
		std::function<void(CExportDialog &)> m_dialog_action ;
		int m_num_export_dialogs ;
		ForeignSaveGlossary(app_props::props_ptr props) :
			GlossaryWindowFrame(props),
			m_native_answer(IDCANCEL),
			m_multiterm_answer(IDCANCEL),
			m_export_answer(IDCANCEL),
			m_num_export_dialogs(0)
		{
		}
		INT_PTR wants_to_save_in_native_format()
		{
			return m_native_answer ;
		}
		INT_PTR show_multiterm_conversion_dialog(CMultitermConversionDlg &)
		{
			return m_multiterm_answer ;
		}
		INT_PTR show_export_dialog(CExportDialog & dialog)
		{
			++m_num_export_dialogs ;
			if (m_dialog_action)
			{
				m_dialog_action(dialog) ;
			}
			return m_export_answer ;
		}
	} ;

	string gloss_location_text(const CString &text)
	{
		return string2string(wstring(static_cast<LPCWSTR>(text))) ;
	}

	// An unsaved glossary in the window's model, loaded from `path`.
	memory_pointer add_foreign_glossary(ForeignSaveGlossary &gloss, const CString &path)
	{
		memory_pointer mem = gloss.m_model->add_memory() ;
		record_pointer rec(new record_local()) ;
		rec->set_source(L"source") ;
		rec->set_trans(L"trans") ;
		mem->add_record(rec) ;
		mem->set_location(path) ;
		return mem ;
	}

	BOOST_AUTO_TEST_CASE( txt_cancel_native_prompt_cancels_close )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		CGlossaryWinListenerFake listener ;
		listener.check_save_retval = IDOK ;
		gloss.m_listener = &listener ;
		const CString path = temp.path(_T("imported.txt")) ;
		memory_pointer mem = add_foreign_glossary(gloss, path) ;

		BOOST_CHECK_EQUAL(IDCANCEL, gloss.LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(gloss_location_text(path), gloss_location_text(mem->get_location())) ;
		BOOST_CHECK(! mem->is_saved()) ;
	}

	BOOST_AUTO_TEST_CASE( txt_cancel_multiterm_dialog_cancels_close )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		CGlossaryWinListenerFake listener ;
		listener.check_save_retval = IDOK ;
		gloss.m_listener = &listener ;
		gloss.m_native_answer = IDYES ;
		gloss.m_multiterm_answer = IDCANCEL ;
		const CString path = temp.path(_T("imported.txt")) ;
		memory_pointer mem = add_foreign_glossary(gloss, path) ;

		BOOST_CHECK_EQUAL(IDCANCEL, gloss.LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(0, gloss.m_num_export_dialogs) ;
		BOOST_CHECK_EQUAL(gloss_location_text(path), gloss_location_text(mem->get_location())) ;
	}

	BOOST_AUTO_TEST_CASE( txt_cancel_export_dialog_cancels_close )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		CGlossaryWinListenerFake listener ;
		listener.check_save_retval = IDOK ;
		gloss.m_listener = &listener ;
		gloss.m_native_answer = IDYES ;
		gloss.m_multiterm_answer = IDOK ;
		gloss.m_export_answer = IDCANCEL ;
		const CString path = temp.path(_T("imported.txt")) ;
		memory_pointer mem = add_foreign_glossary(gloss, path) ;

		BOOST_CHECK_EQUAL(IDCANCEL, gloss.LetUserSaveMemory(mem)) ;

		BOOST_CHECK_EQUAL(1, gloss.m_num_export_dialogs) ;
		BOOST_CHECK_EQUAL(gloss_location_text(path), gloss_location_text(mem->get_location())) ;
	}

	// issues #70, #77: a language typed into the export dialog still gives the file its language tags
	namespace
	{
		string read_text_file(const CString &path)
		{
			file::view fview ;
			return string((LPSTR)fview.create_view(path)) ;
		}
	}
	BOOST_AUTO_TEST_CASE( typed_languages_multiterm_55_export_has_language_tags )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		gloss.m_export_answer = IDOK ;
		gloss.m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("japanese"), _T("ENGLISH")) ; } ;
		memory_pointer mem = add_foreign_glossary(gloss, temp.path(_T("imported.txt"))) ;
		const CString out = temp.path(_T("typed55.txt")) ;

		BOOST_CHECK(gloss.export_multiterm_55(mem, out)) ;

		const string text = read_text_file(out) ;
		BOOST_CHECK(text.find("<Japanese>source") != string::npos) ;
		BOOST_CHECK(text.find("<English>trans") != string::npos) ;
		BOOST_CHECK(text.find("<>") == string::npos) ;
	}
	BOOST_AUTO_TEST_CASE( typed_languages_multiterm_6_export_has_language_headings )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		gloss.m_export_answer = IDOK ;
		gloss.m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("japanese"), _T("ENGLISH")) ; } ;
		memory_pointer mem = add_foreign_glossary(gloss, temp.path(_T("imported.txt"))) ;
		const CString out = temp.path(_T("typed6.txt")) ;

		BOOST_CHECK(gloss.export_multiterm_6(mem, out)) ;

		file::view fview ;
		const wstring text((LPWSTR)fview.create_view(out) + 1) ;
		BOOST_CHECK(text.find(L"Japanese\tEnglish\tNotes") == 0u) ;
	}

	// issue #98: exporting a copy doesn't rename the open glossary
	void check_export_keeps_name(std::function<bool(ForeignSaveGlossary &, memory_pointer, const CString &)> export_glossary)
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		gloss.m_export_answer = IDOK ;
		gloss.m_dialog_action = [](CExportDialog &dialog) { dialog.set_languages_from_text(_T("English"), _T("French")) ; } ;
		const CString path = temp.path(_T("g15.fgloss")) ;
		const CString out = temp.path(_T("g15-export.txt")) ;
		memory_pointer mem = add_foreign_glossary(gloss, path) ;

		BOOST_CHECK(export_glossary(gloss, mem, out)) ;

		BOOST_CHECK(file::CPath(out).FileExists()) ;
		BOOST_CHECK_EQUAL(gloss_location_text(path), gloss_location_text(mem->get_location())) ;
		BOOST_CHECK(! mem->is_saved()) ; // the changes are still not in g15.fgloss

		// "Load previous glossaries on startup" lists the glossary, not the export
		std::vector<wstring> local, remote ;
		gloss.m_model->record_loaded_memories(local, remote) ;
		BOOST_REQUIRE_EQUAL(1u, local.size()) ;
		BOOST_CHECK_EQUAL(gloss_location_text(path), string2string(local[0])) ;

		// a glossary that was never saved stays new
		mem->set_location(CString()) ;
		BOOST_REQUIRE(mem->is_new()) ;
		BOOST_CHECK(export_glossary(gloss, mem, out)) ;
		BOOST_CHECK(mem->is_new()) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_55_export_keeps_glossary_name )
	{
		check_export_keeps_name([](ForeignSaveGlossary &gloss, memory_pointer mem, const CString &out) { return gloss.export_multiterm_55(mem, out) ; }) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_6_export_keeps_glossary_name )
	{
		check_export_keeps_name([](ForeignSaveGlossary &gloss, memory_pointer mem, const CString &out) { return gloss.export_multiterm_6(mem, out) ; }) ;
	}

// #218: a glossary imported from Multiterm can't be loaded as a native glossary
	using namespace mem_engine ;

	namespace
	{
		CString write_multiterm6(TestTempDir &temp, LPCTSTR name)
		{
			const wstring text = L"\xFEFF" L"English\tJapanese\tNotes\r\nhinge\tchouban\tdoor\r\n" ;
			return temp.write_file(name, reinterpret_cast<const char*>(text.data()), text.size() * sizeof(wchar_t)) ;
		}
		std::vector<wstring> history_of(GlossaryWindowFrame &gloss)
		{
			std::vector<wstring> local, remote ;
			gloss.m_model->record_loaded_memories(local, remote) ;
			return local ;
		}
		CString save_glossary(TestTempDir &temp, LPCTSTR name)
		{
			memory_local mem(app_props::get_props()) ;
			mem.set_is_memory(false) ;
			record_pointer rec(new record_local()) ;
			rec->set_source(L"source") ;
			rec->set_trans(L"trans") ;
			mem.add_record(rec) ;
			const CString path = temp.path(name) ;
			mem.set_location(path) ;
			mem.save_memory() ;
			return path ;
		}
	}

	BOOST_AUTO_TEST_CASE( multiterm_import_is_left_out_of_history )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		gloss.import_multiterm(write_multiterm6(temp, _T("terms.txt"))) ;
		BOOST_REQUIRE_EQUAL(1u, gloss.m_model->size()) ;

		BOOST_CHECK_EQUAL(0u, history_of(gloss).size()) ;
		// File > Save still offers to write the Multiterm file
		BOOST_CHECK(gloss.needs_native_format_prompt(gloss.m_model->get_first_memory())) ;
	}
	BOOST_AUTO_TEST_CASE( multiterm_import_saved_as_felix_glossary_is_recorded )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		const CString path = write_multiterm6(temp, _T("terms.txt")) ;
		gloss.import_multiterm(path) ;
		gloss.m_native_answer = IDNO ;

		gloss.do_save(gloss.m_model->get_first_memory()) ;

		const std::vector<wstring> history = history_of(gloss) ;
		BOOST_REQUIRE_EQUAL(1u, history.size()) ;
		BOOST_CHECK_EQUAL(gloss_location_text(path + _T(".fgloss")), string2string(history[0])) ;
	}
	// The text actions rebuild the glossary; it's still an imported one
	BOOST_AUTO_TEST_CASE( multiterm_import_stays_left_out_after_strip_tags )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		ForeignSaveGlossary gloss(props) ;
		gloss.import_multiterm(write_multiterm6(temp, _T("terms.txt"))) ;
		action::ActionStripTags stripper(gloss.m_model->get_first_memory()) ;

		stripper.redo() ;

		BOOST_CHECK_EQUAL(0u, history_of(gloss).size()) ;
	}

	BOOST_AUTO_TEST_CASE( bad_history_entry_does_not_stop_the_others )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		const CString first = save_glossary(temp, _T("first.fgloss")) ;
		const CString bad = temp.write_file(_T("bad.fgloss"), "", 0) ;
		const CString last = save_glossary(temp, _T("last.fgloss")) ;
		ForeignSaveGlossary gloss(props) ;
		std::vector<wstring> &history = props->m_history_props.m_loaded_gloss ;
		history.clear() ;
		history.push_back(static_cast<LPCWSTR>(first)) ;
		history.push_back(static_cast<LPCWSTR>(bad)) ;
		history.push_back(static_cast<LPCWSTR>(last)) ;
		props->m_history_props.m_loaded_remote_gloss.clear() ;

		BOOST_CHECK_NO_THROW(gloss.load_history()) ;

		BOOST_CHECK_EQUAL(2u, gloss.m_model->size()) ;
		const wstring status = static_cast<LPCWSTR>(gloss.m_status_text) ;
		BOOST_CHECK(status.find(L"bad.fgloss") != wstring::npos) ;
		// MAIN loaded, so there is nothing to say about it
		BOOST_CHECK(status.find(L"first.fgloss") == wstring::npos) ;
	}
	// The next glossary becomes MAIN: the message must say which
	BOOST_AUTO_TEST_CASE( bad_main_glossary_is_named_with_the_new_main )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		const CString bad = temp.write_file(_T("bad.fgloss"), "", 0) ;
		const CString second = save_glossary(temp, _T("second.fgloss")) ;
		const CString third = save_glossary(temp, _T("third.fgloss")) ;
		ForeignSaveGlossary gloss(props) ;
		std::vector<wstring> &history = props->m_history_props.m_loaded_gloss ;
		history.clear() ;
		history.push_back(static_cast<LPCWSTR>(bad)) ;
		history.push_back(static_cast<LPCWSTR>(second)) ;
		history.push_back(static_cast<LPCWSTR>(third)) ;
		props->m_history_props.m_loaded_remote_gloss.clear() ;

		gloss.load_history() ;

		BOOST_REQUIRE_EQUAL(2u, gloss.m_model->size()) ;
		const wstring status = static_cast<LPCWSTR>(gloss.m_status_text) ;
		BOOST_CHECK(status.find(L"bad.fgloss") != wstring::npos) ;
		BOOST_CHECK(status.find(L"second.fgloss") != wstring::npos) ;
		BOOST_CHECK(status.find(L"third.fgloss") == wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( missing_glossary_file_in_history_is_named )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		const CString first = save_glossary(temp, _T("first.fgloss")) ;
		ForeignSaveGlossary gloss(props) ;
		std::vector<wstring> &history = props->m_history_props.m_loaded_gloss ;
		history.clear() ;
		history.push_back(static_cast<LPCWSTR>(first)) ;
		history.push_back(static_cast<LPCWSTR>(temp.path(_T("missing.fgloss")))) ;
		props->m_history_props.m_loaded_remote_gloss.clear() ;

		gloss.load_history() ;

		BOOST_CHECK_EQUAL(1u, gloss.m_model->size()) ;
		const wstring status = static_cast<LPCWSTR>(gloss.m_status_text) ;
		BOOST_CHECK(status.find(L"missing.fgloss") != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( all_bad_history_entries_are_named_once )
	{
		TestTempDir temp ;
		app_props::props_ptr props(new app_props::properties) ;
		const CString first = save_glossary(temp, _T("first.fgloss")) ;
		const CString bad1 = temp.write_file(_T("bad1.fgloss"), "", 0) ;
		const CString bad2 = temp.write_file(_T("bad2.fgloss"), "", 0) ;
		ForeignSaveGlossary gloss(props) ;
		std::vector<wstring> &history = props->m_history_props.m_loaded_gloss ;
		history.clear() ;
		history.push_back(static_cast<LPCWSTR>(first)) ;
		history.push_back(static_cast<LPCWSTR>(bad1)) ;
		history.push_back(static_cast<LPCWSTR>(bad2)) ;
		props->m_history_props.m_loaded_remote_gloss.clear() ;

		gloss.load_history() ;

		const wstring status = static_cast<LPCWSTR>(gloss.m_status_text) ;
		BOOST_CHECK(status.find(L"bad1.fgloss") != wstring::npos) ;
		BOOST_CHECK(status.find(L"bad2.fgloss") != wstring::npos) ;
		BOOST_CHECK(status.find(L"first.fgloss") == wstring::npos) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// concordance includes inactive glossaries (#65)
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestGlossaryWindowFrameConcordanceInactive )

	using namespace mem_engine;

	struct inactive_glossary
	{
		GlossaryWindowFrame gloss ;
		inactive_glossary() : gloss(app_props::props_ptr(new app_props::properties))
		{
			memory_pointer mem = gloss.get_model()->add_memory() ;
			mem->set_is_memory(false) ;
			record_pointer rec(new record_local()) ;
			rec->set_source(L"flange") ;
			rec->set_trans(L"bride") ;
			mem->add_record(rec) ;
			mem->set_active_off() ;
			mem->set_saved_flag(true) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( source_concordance )
	{
		inactive_glossary fix ;
		fix.gloss.get_concordances(L"flange") ;
		BOOST_CHECK_EQUAL(1u, fix.gloss.m_concordance_matches.size()) ;
	}
	// No translation concordance case: the glossary window only searches when there is
	// source text, so it finds nothing for active glossaries either.

BOOST_AUTO_TEST_SUITE_END()

#endif 
