#include "StdAfx.h"
#include "App2.h"
#include "FelixApp.h"
#include "query.h"
#include "felix_factory.h"
#include "string_logger.h"
#include "memory_local.h"
#include "record_local.h"

// Defined in gloss_win_collection_test.cpp (uses the shared WindowWrapperFake)
gloss_window_pointer make_gloss_window(app_props::props_ptr props, BOOL is_window) ;

#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( TestApp2 )

	using namespace mem_engine;

	typedef CComPtr< ISearchResult > result_ptr ;
	typedef CComPtr< IMemory > com_mem_ptr ;

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	record_pointer make_record(string source, string trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(string2wstring(source)) ;
		rec->set_trans(string2wstring(trans)) ;
		return rec ;
	}

	search_match_ptr make_match(string source, string trans, int id=0, string name="new")
	{
		search_match_ptr match(new search_match) ;
		record_pointer rec(new record_local) ;
		rec->set_source(string2wstring(source)) ;
		rec->set_trans(string2wstring(trans)) ;
		match->set_record(rec) ;
		match->set_values_to_record() ;
		match->set_memory_id(id) ;
		match->set_memory_location(string2wstring(name)) ;

		return match ;
	}
	BOOST_AUTO_TEST_CASE( get_active_memory )
	{
		app2_ptr app ;
		HRESULT create_success = app2_obj::CreateInstance( &app ) ;
		BOOST_CHECK( SUCCEEDED( create_success ) ) ;
		BOOST_CHECK( app ) ;

		if (app)
		{
			com_mem_ptr mem ;
			HRESULT hr = app->get_ActiveMemory(&mem) ;
			BOOST_CHECK( SUCCEEDED( hr ) ) ;
			BOOST_CHECK( mem ) ;
		}
	}
	BOOST_AUTO_TEST_CASE( get_active_glossary )
	{
		app2_ptr app ;
		app2_obj::CreateInstance( &app ) ;
		BOOST_CHECK( app ) ;

		if (app)
		{
			com_mem_ptr mem ;
			HRESULT hr = app->get_ActiveGlossary(&mem) ;
			BOOST_CHECK( SUCCEEDED( hr ) ) ;
			BOOST_CHECK( mem ) ;
		}
	}

	BOOST_AUTO_TEST_CASE( Instantiate )
	{
		app2_ptr app ;
		HRESULT hr = app2_obj::CreateInstance( &app ) ;
		BOOST_CHECK( SUCCEEDED( hr ) ) ;
		BOOST_CHECK( app ) ;
	}
	BOOST_AUTO_TEST_CASE( get_CurrentMatch )
	{
		app2_ptr app ;
		app2_obj::CreateInstance( &app ) ;
		BOOST_CHECK( app ) ;
		if (app)
		{
			app::get_app().add_record(make_record("spam", "egg")) ;
			app::get_app().lookup(L"spam") ;
			result_ptr result ;
			HRESULT hr = app->get_CurrentMatch(&result) ;
			BOOST_CHECK( SUCCEEDED( hr ) ) ;
			BOOST_CHECK( result ) ;
			double score(5.0) ;
			result->get_Score(&score) ;
			BOOST_CHECK_CLOSE(1.0, score, 0.00001) ;
		}
	}
	BOOST_AUTO_TEST_CASE( get_record )
	{
		app::get_app().lookup(L"foo") ;
		app::get_app().set_translation(L"bar") ;

		app2_ptr app2 ;
		app2_obj::CreateInstance( &app2 ) ;
		BOOST_CHECK( app2 ) ;

		if (app2)
		{
			result_ptr result ;
			app2->get_CurrentMatch(&result) ;

			CComPtr<IRecord> record ;
			HRESULT hr = result->get_Record(&record) ;
			BOOST_CHECK( SUCCEEDED( hr ) ) ;
			BOOST_CHECK( record ) ;
			CComBSTR source ;
			record->get_Source(&source) ;
			string actual = CStringA(source) ;
			string expected = "foo" ;
			BOOST_CHECK_EQUAL(expected, actual) ;
		}
	}
	BOOST_AUTO_TEST_CASE( ReflectChanges )
	{
		app::get_app().clear_memory() ;
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;
		BOOST_CHECK(application) ;

		if (application)
		{
			record_pointer rec = make_record("spam", "egg") ;
			app::get_app().add_record(rec) ;

			application->ReflectChanges(rec->get_id(),
				CComBSTR(L"changed"),
				CComBSTR(L"different")) ;

			memory_pointer mem = app::get_app().get_memory_model()->get_first_memory() ;
			record_pointer firstrec = mem->get_records().begin()->second ;

			string expected = "changed" ;
			string actual = CStringA(firstrec->get_source_plain().c_str()) ;
			BOOST_CHECK_EQUAL(expected, actual) ;
		}
	}
	BOOST_AUTO_TEST_CASE( ReviewTranslation )
	{
		app::get_app().clear_memory() ;
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		BOOST_CHECK(application) ;

		if (application)
		{
			record_pointer rec = make_record("spam", "egg") ;
			app::get_app().add_record(rec) ;
			result_ptr result ;
			application->ReviewTranslation(rec->get_id(),
				CComBSTR(L"changed"),
				CComBSTR(L"different")) ;

			memory_pointer mem = app::get_app().get_memory_model()->get_first_memory() ;
			record_pointer firstrec = mem->get_records().begin()->second ;

			string expected = "changed" ;
			string actual = CStringA(firstrec->get_source_plain().c_str()) ;
			BOOST_CHECK_EQUAL(expected, actual) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

// CurrentMatches
BOOST_AUTO_TEST_SUITE(TestApp2CurrentMatches)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;


	BOOST_AUTO_TEST_CASE(current_matches_init_empty)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;
		BOOST_CHECK(application) ;

		if (application)
		{
			CComPtr<ISearchResults> matches ;
			HRESULT hr = application->get_CurrentMatches(&matches) ;
			BOOST_CHECK(SUCCEEDED(hr)) ;

			long count(0) ;
			matches->get_Count(&count) ;
			BOOST_CHECK_EQUAL(0, count) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

// get_CurrentGlossMatches
BOOST_AUTO_TEST_SUITE(TestApp2CurrentGlossMatches)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	BOOST_AUTO_TEST_CASE(current_gloss_matches_init_empty)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;
		BOOST_CHECK(application) ;

		if (application)
		{
			CComPtr<ISearchResults> matches ;
			app::get_app().clear_memory() ;
			HRESULT hr = application->get_CurrentGlossMatches(&matches) ;
			BOOST_CHECK(SUCCEEDED(hr)) ;

			long count(0) ;
			matches->get_Count(&count) ;
			BOOST_CHECK_EQUAL(0, count) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

// get_MemoryWindow
BOOST_AUTO_TEST_SUITE(TestApp2MemoryWindow)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	// CurrentGlossMatches
	BOOST_AUTO_TEST_CASE(init)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		CComPtr<IMemoryWindow> mem_window ;
		HRESULT hr = application->get_MemoryWindow(&mem_window) ;
		BOOST_CHECK(SUCCEEDED(hr)) ;
		BOOST_CHECK(mem_window) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// get_GlossaryWindow
BOOST_AUTO_TEST_SUITE(TestApp2GlossaryWindow)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	BOOST_AUTO_TEST_CASE(init)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		CComPtr<IMemoryWindow> gloss_window ;
		HRESULT hr = application->get_GlossaryWindow(&gloss_window) ;
		BOOST_CHECK(SUCCEEDED(hr)) ;
		BOOST_CHECK(gloss_window) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// get_Memories
BOOST_AUTO_TEST_SUITE(TestApp2Memories)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	BOOST_AUTO_TEST_CASE(init)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		CComPtr<IMemories> mems ;
		HRESULT hr = application->get_Memories(&mems) ;
		BOOST_CHECK(SUCCEEDED(hr)) ;
		BOOST_CHECK(mems) ;
	}
	BOOST_AUTO_TEST_CASE(one_memory)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;
		app::get_app().get_model()->clear() ;
		app::get_app().get_model()->add_memory() ;

		CComPtr<IMemories> mems ;
		application->get_Memories(&mems) ;
		long count(0) ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(1, count) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// get_Glossaries
BOOST_AUTO_TEST_SUITE(TestApp2Glossaries)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	BOOST_AUTO_TEST_CASE(init)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		CComPtr<IMemories> mems ;
		HRESULT hr = application->get_Glossaries(&mems) ;
		BOOST_CHECK(SUCCEEDED(hr)) ;
		BOOST_CHECK(mems) ;
	}
	BOOST_AUTO_TEST_CASE(one_glossary)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;
		app::get_app().get_glossary_window()->get_model()->clear() ;
		app::get_app().get_glossary_window()->get_model()->add_memory() ;

		CComPtr<IMemories> mems ;
		application->get_Glossaries(&mems) ;
		long count(0) ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(1, count) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// get_ActiveMemory
BOOST_AUTO_TEST_SUITE(TestApp2ActiveMemory)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	BOOST_AUTO_TEST_CASE(init)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		CComPtr<IMemory> mem ;
		HRESULT hr = application->get_ActiveMemory(&mem) ;
		BOOST_CHECK(SUCCEEDED(hr)) ;
		BOOST_CHECK(mem) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// get_ActiveGlossary
BOOST_AUTO_TEST_SUITE(TestApp2ActiveGlossary)

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	BOOST_AUTO_TEST_CASE(init)
	{
		app2_ptr application ;
		app2_obj::CreateInstance( &application ) ;

		CComPtr<IMemory> gloss;
		HRESULT hr = application->get_ActiveGlossary(&gloss) ;
		BOOST_CHECK(SUCCEEDED(hr)) ;
		BOOST_CHECK(gloss) ;
	}

BOOST_AUTO_TEST_SUITE_END()


// #76: ActiveMemory and ActiveGlossary return the first loaded memory or glossary.
BOOST_AUTO_TEST_SUITE( TestApp2ActiveLoaded )

	using namespace mem_engine;

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	record_pointer make_active_record(const wstring source)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(source) ;
		rec->set_trans(source + L" trans") ;
		return rec ;
	}

	memory_pointer add_memory_with(model_iface_ptr model, size_t num_records)
	{
		memory_pointer mem = model->add_memory() ;
		for (size_t i = 0 ; i < num_records ; ++i)
		{
			mem->add_record(make_active_record(L"source " + int2wstring(static_cast<int>(i)))) ;
		}
		return mem ;
	}

	model_iface_ptr memory_model()
	{
		return app::get_app().get_model() ;
	}
	// The first glossary window, made a live (fake) window if it isn't one: windows
	// in unit tests have no HWND, and closed windows don't count.
	model_iface_ptr glossary_model()
	{
		GlossWinCollection &windows = app::get_app().m_glossary_windows ;
		if ( windows.empty() || ! windows.first()->is_window() )
		{
			windows.m_glossary_windows.clear() ;
			windows.m_glossary_windows.push_back(make_gloss_window(FelixFactory().make_props(), TRUE)) ;
		}
		return windows.first()->get_model() ;
	}

	CComPtr<IMemory> active_memory(app2_ptr application)
	{
		CComPtr<IMemory> mem ;
		BOOST_REQUIRE(SUCCEEDED(application->get_ActiveMemory(&mem))) ;
		BOOST_REQUIRE(mem) ;
		return mem ;
	}
	CComPtr<IMemory> active_glossary(app2_ptr application)
	{
		CComPtr<IMemory> mem ;
		BOOST_REQUIRE(SUCCEEDED(application->get_ActiveGlossary(&mem))) ;
		BOOST_REQUIRE(mem) ;
		return mem ;
	}

	ULONG size_of(IMemory *mem)
	{
		ULONG size = 999 ;
		BOOST_REQUIRE(SUCCEEDED(mem->GetSize(&size))) ;
		return size ;
	}
	long records_count(IMemory *mem)
	{
		CComPtr<IRecords> records ;
		BOOST_REQUIRE(SUCCEEDED(mem->get_Records(&records))) ;
		long count = -1 ;
		BOOST_REQUIRE(SUCCEEDED(records->get_Count(&count))) ;
		return count ;
	}
	bool is_memory(IMemory *mem)
	{
		VARIANT_BOOL val = VARIANT_FALSE ;
		BOOST_REQUIRE(SUCCEEDED(mem->get_IsMemory(&val))) ;
		return val == VARIANT_TRUE ;
	}

	// CreateInstance gives an object with no references; the pointer takes the first one,
	// so the object is freed when the test lets go of it.
	app2_ptr make_app2()
	{
		app2_obj *raw = NULL ;
		BOOST_REQUIRE(SUCCEEDED(app2_obj::CreateInstance( &raw ))) ;
		return app2_ptr(raw) ;
	}

	BOOST_AUTO_TEST_CASE( active_memory_is_first_loaded )
	{
		memory_model()->clear() ;
		add_memory_with(memory_model(), 2) ;
		app2_ptr application = make_app2() ;

		CComPtr<IMemory> mem = active_memory(application) ;
		BOOST_CHECK_EQUAL(size_of(mem), 2u) ;
		BOOST_CHECK_EQUAL(records_count(mem), 2) ;
		BOOST_CHECK(is_memory(mem)) ;
		memory_model()->clear() ;
	}

	BOOST_AUTO_TEST_CASE( active_glossary_is_first_loaded )
	{
		glossary_model()->clear() ;
		add_memory_with(glossary_model(), 3) ;
		app2_ptr application = make_app2() ;

		CComPtr<IMemory> gloss = active_glossary(application) ;
		BOOST_CHECK_EQUAL(size_of(gloss), 3u) ;
		BOOST_CHECK_EQUAL(records_count(gloss), 3) ;
		BOOST_CHECK(! is_memory(gloss)) ;
		glossary_model()->clear() ;
	}

	// Decision 4: a blank object, as before; reading it must not add a memory
	BOOST_AUTO_TEST_CASE( nothing_loaded_adds_no_memory )
	{
		memory_model()->clear() ;
		app2_ptr application = make_app2() ;

		CComPtr<IMemory> mem = active_memory(application) ;
		BOOST_CHECK_EQUAL(size_of(mem), 0u) ;
		BOOST_CHECK(memory_model()->empty()) ;
	}
	BOOST_AUTO_TEST_CASE( nothing_loaded_adds_no_glossary )
	{
		glossary_model()->clear() ;
		app2_ptr application = make_app2() ;

		CComPtr<IMemory> gloss = active_glossary(application) ;
		BOOST_CHECK_EQUAL(size_of(gloss), 0u) ;
		BOOST_CHECK(glossary_model()->empty()) ;
	}

	// A reference read earlier keeps pointing to the memory that was first then
	BOOST_AUTO_TEST_CASE( earlier_memory_reference_keeps_its_memory )
	{
		memory_model()->clear() ;
		add_memory_with(memory_model(), 2) ;
		app2_ptr application = make_app2() ;
		CComPtr<IMemory> earlier = active_memory(application) ;

		add_memory_with(memory_model(), 1) ; // now first
		CComPtr<IMemory> later = active_memory(application) ;

		BOOST_CHECK_EQUAL(size_of(earlier), 2u) ;
		BOOST_CHECK_EQUAL(size_of(later), 1u) ;
		memory_model()->clear() ;
	}
	BOOST_AUTO_TEST_CASE( earlier_glossary_reference_keeps_its_glossary )
	{
		glossary_model()->clear() ;
		add_memory_with(glossary_model(), 2) ;
		app2_ptr application = make_app2() ;
		CComPtr<IMemory> earlier = active_glossary(application) ;

		add_memory_with(glossary_model(), 1) ; // now first
		CComPtr<IMemory> later = active_glossary(application) ;

		BOOST_CHECK_EQUAL(size_of(earlier), 2u) ;
		BOOST_CHECK_EQUAL(size_of(later), 1u) ;
		glossary_model()->clear() ;
	}

	// Release note: scripts that write through ActiveMemory change the loaded memory
	BOOST_AUTO_TEST_CASE( add_record_reaches_loaded_memory )
	{
		memory_model()->clear() ;
		memory_pointer loaded = add_memory_with(memory_model(), 1) ;
		app2_ptr application = make_app2() ;
		CComPtr<IMemory> mem = active_memory(application) ;

		CComObject<CRecord> *rec_obj = NULL ;
		BOOST_REQUIRE(SUCCEEDED(CComObject<CRecord>::CreateInstance(&rec_obj))) ;
		CComPtr<IRecord> rec ;
		BOOST_REQUIRE(SUCCEEDED(rec_obj->QueryInterface(&rec))) ;
		rec->put_Source(CComBSTR(L"added source")) ;
		rec->put_Trans(CComBSTR(L"added trans")) ;
		BOOST_REQUIRE(SUCCEEDED(mem->AddRecord(rec))) ;

		BOOST_CHECK_EQUAL(loaded->size(), 2u) ;
		memory_model()->clear() ;
	}
	BOOST_AUTO_TEST_CASE( add_record_reaches_loaded_glossary )
	{
		glossary_model()->clear() ;
		memory_pointer loaded = add_memory_with(glossary_model(), 1) ;
		app2_ptr application = make_app2() ;
		CComPtr<IMemory> gloss = active_glossary(application) ;

		CComObject<CRecord> *rec_obj = NULL ;
		BOOST_REQUIRE(SUCCEEDED(CComObject<CRecord>::CreateInstance(&rec_obj))) ;
		CComPtr<IRecord> rec ;
		BOOST_REQUIRE(SUCCEEDED(rec_obj->QueryInterface(&rec))) ;
		rec->put_Source(CComBSTR(L"added source")) ;
		rec->put_Trans(CComBSTR(L"added trans")) ;
		BOOST_REQUIRE(SUCCEEDED(gloss->AddRecord(rec))) ;

		BOOST_CHECK_EQUAL(loaded->size(), 2u) ;
		glossary_model()->clear() ;
	}

	// Decision 4 (review): with no glossary window open, reading ActiveGlossary must not
	// open one: a new window can load glossaries from the history.
	BOOST_AUTO_TEST_CASE( no_glossary_window_gives_blank_and_opens_none )
	{
		app::get_app().m_glossary_windows.m_glossary_windows.clear() ;
		app2_ptr application = make_app2() ;

		CComPtr<IMemory> gloss = active_glossary(application) ;
		BOOST_CHECK_EQUAL(size_of(gloss), 0u) ;
		BOOST_CHECK(app::get_app().m_glossary_windows.empty()) ;
	}
	// A closed (destroyed) glossary window doesn't count as open
	BOOST_AUTO_TEST_CASE( destroyed_glossary_window_gives_blank )
	{
		GlossWinCollection &windows = app::get_app().m_glossary_windows ;
		windows.m_glossary_windows.clear() ;
		gloss_window_pointer closed = make_gloss_window(FelixFactory().make_props(), FALSE) ;
		windows.m_glossary_windows.push_back(closed) ;
		add_memory_with(closed->get_model(), 2) ;
		app2_ptr application = make_app2() ;

		CComPtr<IMemory> gloss = active_glossary(application) ;
		BOOST_CHECK_EQUAL(size_of(gloss), 0u) ;
		BOOST_CHECK(windows.empty()) ;
	}

	// A1: with nothing loaded, every read returns the same blank object, as before
	BOOST_AUTO_TEST_CASE( nothing_loaded_same_blank_memory )
	{
		memory_model()->clear() ;
		app2_ptr application = make_app2() ;
		CComPtr<IMemory> first = active_memory(application) ;
		CComPtr<IMemory> second = active_memory(application) ;
		BOOST_CHECK(first.IsEqualObject(second)) ;
	}
	BOOST_AUTO_TEST_CASE( nothing_loaded_same_blank_glossary )
	{
		glossary_model()->clear() ;
		app2_ptr application = make_app2() ;
		CComPtr<IMemory> first = active_glossary(application) ;
		CComPtr<IMemory> second = active_glossary(application) ;
		BOOST_CHECK(first.IsEqualObject(second)) ;
	}

BOOST_AUTO_TEST_SUITE_END()


// #139: App2.Memories and App2.Glossaries returned one shared CMemories, which
// was cleared and refilled on every read, so reading the list again during a
// For Each loop broke the loop. Each case stops if the list was refilled, so it
// never uses an invalidated enumerator.
BOOST_AUTO_TEST_SUITE( TestApp2MemoriesReread )

	using namespace mem_engine;

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;
	typedef HRESULT (STDMETHODCALLTYPE CApp2::*list_getter)(IMemories **) ;

	// CreateInstance gives an object with no references; the pointer takes the first one.
	app2_ptr make_list_app2()
	{
		app2_obj *raw = NULL ;
		BOOST_REQUIRE(SUCCEEDED(app2_obj::CreateInstance( &raw ))) ;
		return app2_ptr(raw) ;
	}

	CComPtr<IMemories> read_list(app2_ptr application, list_getter getter)
	{
		CComPtr<IMemories> list ;
		BOOST_REQUIRE(SUCCEEDED((application.p->*getter)(&list))) ;
		BOOST_REQUIRE(list) ;
		return list ;
	}

	long list_count(IMemories *list)
	{
		long count = -1 ;
		BOOST_REQUIRE(SUCCEEDED(list->get_Count(&count))) ;
		return count ;
	}

	CComPtr<IMemory> list_item(IMemories *list, long index)
	{
		CComPtr<IMemory> mem ;
		BOOST_REQUIRE(SUCCEEDED(list->get_Item(index, &mem))) ;
		BOOST_REQUIRE(mem) ;
		return mem ;
	}

	bool next_memory(IEnumVARIANT *loop)
	{
		CComVariant item ;
		ULONG fetched = 0 ;
		if (loop->Next(1, &item, &fetched) != S_OK || fetched != 1)
		{
			return false ;
		}
		BOOST_REQUIRE_EQUAL(item.vt, VT_DISPATCH) ;
		CComQIPtr<IMemory> mem(item.pdispVal) ;
		BOOST_REQUIRE(mem) ;
		return true ;
	}

	void check_reread_during_loop(app2_ptr application, list_getter getter)
	{
		CComPtr<IMemories> list = read_list(application, getter) ;
		BOOST_REQUIRE_EQUAL(list_count(list), 2) ;
		CComPtr<IMemory> first_item = list_item(list, 1) ;

		CComPtr<IUnknown> unk ;
		BOOST_REQUIRE(SUCCEEDED(list->get__NewEnum(&unk))) ;
		CComQIPtr<IEnumVARIANT> loop(unk) ;
		BOOST_REQUIRE(loop) ;
		BOOST_REQUIRE(next_memory(loop)) ;

		CComPtr<IMemories> again = read_list(application, getter) ;
		BOOST_REQUIRE_EQUAL(list_count(again), 2) ;

		// The loop's list must be untouched
		const bool unchanged = list_count(list) == 2
			&& list_item(list, 1).IsEqualObject(first_item) ;
		BOOST_CHECK_MESSAGE(unchanged, "the list a loop is using was refilled") ;
		if (! unchanged)
		{
			return ;
		}

		size_t seen = 1 ;
		while (next_memory(loop))
		{
			++seen ;
		}
		BOOST_REQUIRE_EQUAL(seen, 2u) ;
	}

	BOOST_AUTO_TEST_CASE( memories_reread_during_loop )
	{
		model_iface_ptr model = app::get_app().get_model() ;
		model->clear() ;
		model->add_memory() ;
		model->add_memory() ;
		app2_ptr application = make_list_app2() ;

		check_reread_during_loop(application, &CApp2::get_Memories) ;
		model->clear() ;
	}

	BOOST_AUTO_TEST_CASE( glossaries_reread_during_loop )
	{
		model_iface_ptr model = app::get_app().get_glossary_window()->get_model() ;
		model->clear() ;
		model->add_memory() ;
		model->add_memory() ;
		app2_ptr application = make_list_app2() ;

		check_reread_during_loop(application, &CApp2::get_Glossaries) ;
		model->clear() ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #139: the other lists and objects App2 returns were shared in the same way
BOOST_AUTO_TEST_SUITE( TestApp2FreshObjects )

	using namespace mem_engine;

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;
	typedef HRESULT (STDMETHODCALLTYPE CApp2::*results_getter)(ISearchResults **) ;

	app2_ptr make_fresh_app2()
	{
		app2_obj *raw = NULL ;
		BOOST_REQUIRE(SUCCEEDED(app2_obj::CreateInstance( &raw ))) ;
		return app2_ptr(raw) ;
	}

	record_pointer make_fresh_record(const wstring source, const wstring trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(source) ;
		rec->set_trans(trans) ;
		return rec ;
	}

	// One live (fake) glossary window, which can look words up
	model_iface_ptr live_glossary_model()
	{
		GlossWinCollection &windows = app::get_app().m_glossary_windows ;
		windows.m_glossary_windows.clear() ;
		windows.m_glossary_windows.push_back(make_gloss_window(FelixFactory().make_props(), TRUE)) ;
		windows.first()->set_listener(&app::get_app()) ;
		return windows.first()->get_model() ;
	}

	// A memory and a glossary with two entries for "spam" and one for "egg", looked up "spam"
	void look_up_spam()
	{
		model_iface_ptr models[] = { app::get_app().get_model(), live_glossary_model() } ;
		for (size_t i = 0 ; i < 2 ; ++i)
		{
			models[i]->clear() ;
			memory_pointer mem = models[i]->add_memory() ;
			mem->add_record(make_fresh_record(L"spam", L"one")) ;
			mem->add_record(make_fresh_record(L"spam", L"two")) ;
			mem->add_record(make_fresh_record(L"egg", L"three")) ;
		}
		app::get_app().lookup(L"spam") ;
	}

	CComPtr<ISearchResults> read_results(app2_ptr application, results_getter getter)
	{
		CComPtr<ISearchResults> results ;
		BOOST_REQUIRE(SUCCEEDED((application.p->*getter)(&results))) ;
		BOOST_REQUIRE(results) ;
		return results ;
	}
	long results_count(ISearchResults *results)
	{
		long count = -1 ;
		BOOST_REQUIRE(SUCCEEDED(results->get_Count(&count))) ;
		return count ;
	}
	CComPtr<ISearchResult> results_item(ISearchResults *results, long index)
	{
		CComPtr<ISearchResult> item ;
		BOOST_REQUIRE(SUCCEEDED(results->get_Item(index, &item))) ;
		BOOST_REQUIRE(item) ;
		return item ;
	}
	bool next_result(IEnumVARIANT *loop)
	{
		CComVariant item ;
		ULONG fetched = 0 ;
		return loop->Next(1, &item, &fetched) == S_OK && fetched == 1 ;
	}
	wstring source_of(IRecord *record)
	{
		CComBSTR source ;
		BOOST_REQUIRE(SUCCEEDED(record->get_Source(&source))) ;
		return BSTR2wstring(source) ;
	}
	CComPtr<IRecord> record_of(ISearchResult *result)
	{
		CComPtr<IRecord> record ;
		BOOST_REQUIRE(SUCCEEDED(result->get_Record(&record))) ;
		BOOST_REQUIRE(record) ;
		return record ;
	}
	CComPtr<ISearchResult> current_match(app2_ptr application)
	{
		CComPtr<ISearchResult> match ;
		BOOST_REQUIRE(SUCCEEDED(application->get_CurrentMatch(&match))) ;
		BOOST_REQUIRE(match) ;
		return match ;
	}

	void check_results_reread_during_loop(results_getter getter)
	{
		look_up_spam() ;
		app2_ptr application = make_fresh_app2() ;
		CComPtr<ISearchResults> results = read_results(application, getter) ;
		BOOST_REQUIRE_EQUAL(results_count(results), 2) ;
		CComPtr<ISearchResult> first_item = results_item(results, 1) ;

		CComPtr<IUnknown> unk ;
		BOOST_REQUIRE(SUCCEEDED(results->get__NewEnum(&unk))) ;
		CComQIPtr<IEnumVARIANT> loop(unk) ;
		BOOST_REQUIRE(loop) ;
		BOOST_REQUIRE(next_result(loop)) ;

		CComPtr<ISearchResults> again = read_results(application, getter) ;
		BOOST_REQUIRE_EQUAL(results_count(again), 2) ;

		const bool unchanged = results_count(results) == 2
			&& results_item(results, 1).IsEqualObject(first_item) ;
		BOOST_CHECK_MESSAGE(unchanged, "the list a loop is using was refilled") ;
		if (! unchanged)
		{
			return ;
		}
		BOOST_CHECK(next_result(loop)) ;
		BOOST_CHECK(! next_result(loop)) ;
	}

	BOOST_AUTO_TEST_CASE( current_matches_reread_during_loop )
	{
		check_results_reread_during_loop(&CApp2::get_CurrentMatches) ;
	}
	BOOST_AUTO_TEST_CASE( current_gloss_matches_reread_during_loop )
	{
		check_results_reread_during_loop(&CApp2::get_CurrentGlossMatches) ;
	}

	BOOST_AUTO_TEST_CASE( current_match_reference_keeps_its_match )
	{
		look_up_spam() ;
		app2_ptr application = make_fresh_app2() ;
		CComPtr<ISearchResult> earlier = current_match(application) ;
		CComPtr<IRecord> earlier_record = record_of(earlier) ;
		BOOST_REQUIRE(source_of(earlier_record) == L"spam") ;

		app::get_app().lookup(L"egg") ;
		CComPtr<ISearchResult> later = current_match(application) ;

		BOOST_CHECK(source_of(record_of(later)) == L"egg") ;
		BOOST_CHECK(source_of(record_of(earlier)) == L"spam") ;
		BOOST_CHECK(source_of(earlier_record) == L"spam") ;
	}

	// A setter on a returned record still changes the record in the memory
	BOOST_AUTO_TEST_CASE( setter_on_current_match_reaches_the_memory )
	{
		look_up_spam() ;
		app2_ptr application = make_fresh_app2() ;
		CComPtr<IRecord> record = record_of(current_match(application)) ;

		BOOST_REQUIRE(SUCCEEDED(record->put_Context(CComBSTR(L"set by script")))) ;

		BOOST_CHECK(app::get_app().get_current_match()->get_record()->get_context_rich() == L"set by script") ;
	}

	BOOST_AUTO_TEST_CASE( no_glossary_window_gives_no_gloss_matches )
	{
		look_up_spam() ;
		app2_ptr application = make_fresh_app2() ;
		BOOST_REQUIRE_EQUAL(results_count(read_results(application, &CApp2::get_CurrentGlossMatches)), 2) ;

		app::get_app().m_glossary_windows.m_glossary_windows.clear() ;

		BOOST_CHECK_EQUAL(results_count(read_results(application, &CApp2::get_CurrentGlossMatches)), 0) ;
	}

	// The count after adding a reference and releasing it again
	ULONG references_to(IUnknown *object)
	{
		object->AddRef() ;
		return object->Release() ;
	}

	// Nothing else keeps a returned object, so it is freed when the script lets go
	BOOST_AUTO_TEST_CASE( caller_holds_the_only_reference )
	{
		look_up_spam() ;
		app2_ptr application = make_fresh_app2() ;

		CComPtr<IMemories> memories ;
		BOOST_REQUIRE(SUCCEEDED(application->get_Memories(&memories))) ;
		CComPtr<IMemories> glossaries ;
		BOOST_REQUIRE(SUCCEEDED(application->get_Glossaries(&glossaries))) ;
		CComPtr<ISearchResults> matches = read_results(application, &CApp2::get_CurrentMatches) ;
		CComPtr<ISearchResults> gloss = read_results(application, &CApp2::get_CurrentGlossMatches) ;
		CComPtr<ISearchResult> match = current_match(application) ;

		BOOST_CHECK_EQUAL(references_to(memories), 1u) ;
		BOOST_CHECK_EQUAL(references_to(glossaries), 1u) ;
		BOOST_CHECK_EQUAL(references_to(matches), 1u) ;
		BOOST_CHECK_EQUAL(references_to(gloss), 1u) ;
		BOOST_CHECK_EQUAL(references_to(match), 1u) ;
	}

	// A list a script has kept can still be used after another read
	BOOST_AUTO_TEST_CASE( kept_memories_list_can_still_add )
	{
		model_iface_ptr model = app::get_app().get_model() ;
		model->clear() ;
		model->add_memory() ;
		app2_ptr application = make_fresh_app2() ;
		CComPtr<IMemories> kept ;
		BOOST_REQUIRE(SUCCEEDED(application->get_Memories(&kept))) ;
		CComPtr<IMemories> other ;
		BOOST_REQUIRE(SUCCEEDED(application->get_Memories(&other))) ;

		CComPtr<IMemory> added ;
		BOOST_REQUIRE(SUCCEEDED(kept->Add(&added))) ;
		BOOST_REQUIRE(added) ;

		BOOST_CHECK_EQUAL(model->size(), 2u) ;
		long count = -1 ;
		BOOST_REQUIRE(SUCCEEDED(kept->get_Count(&count))) ;
		BOOST_CHECK_EQUAL(count, 2) ;
		BOOST_REQUIRE(SUCCEEDED(added->put_Client(CComBSTR(L"client")))) ;
		BOOST_CHECK(model->get_first_memory()->get_memory_info()->get_client() == L"client") ;
		model->clear() ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #137: ReviewTranslation failed with "Memory not found with id 0" until
// ReflectChanges had been called. It still fails, and changes nothing, after the
// reviewed memory has been closed: record IDs belong to one memory.
BOOST_AUTO_TEST_SUITE( TestApp2ReviewTranslation )

	using namespace mem_engine;

	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	model_iface_ptr empty_model()
	{
		model_iface_ptr model = app::get_app().get_model() ;
		model->clear() ;
		// no review yet
		app::get_app().m_review_match->set_memory_id(0) ;
		app::get_app().m_sensing_variable.clear() ;
		return model ;
	}

	record_pointer add_spam(memory_pointer mem)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(L"spam") ;
		rec->set_trans(L"egg") ;
		mem->add_record(rec) ;
		return rec ;
	}

	HRESULT review(size_t id, const wchar_t *source=L"changed", const wchar_t *trans=L"different")
	{
		app2_obj *raw = NULL ;
		BOOST_REQUIRE(SUCCEEDED(app2_obj::CreateInstance( &raw ))) ;
		app2_ptr application(raw) ;
		return application->ReviewTranslation(static_cast<ULONG>(id), CComBSTR(source), CComBSTR(trans)) ;
	}

	void check_unchanged(memory_pointer mem, record_pointer rec)
	{
		BOOST_CHECK(rec->get_source_rich() == L"spam") ;
		BOOST_CHECK(rec->get_trans_rich() == L"egg") ;
		BOOST_CHECK_EQUAL(mem->size(), 1u) ;
	}

	void check_reviewed(memory_pointer mem, record_pointer rec)
	{
		BOOST_CHECK(rec->get_source_rich() == L"changed") ;
		BOOST_CHECK(rec->get_trans_rich() == L"different") ;
		BOOST_CHECK_EQUAL(mem->size(), 1u) ;
		BOOST_CHECK(app::get_app().m_review_match->get_record() == rec) ;
		BOOST_CHECK_EQUAL(app::get_app().m_review_match->get_memory_id(), mem->get_id()) ;
		BOOST_CHECK_EQUAL((int)app::get_app().get_display_state(), (int)WindowListener::TRANS_REVIEW_STATE) ;
	}

	BOOST_AUTO_TEST_CASE( review_without_an_earlier_reflect )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer mem = model->add_memory() ;
		record_pointer rec = add_spam(mem) ;

		BOOST_CHECK_EQUAL(review(rec->get_id()), S_OK) ;

		check_reviewed(mem, rec) ;
		model->clear() ;
	}

	// The other memory has a record with the same ID, which mustn't be overwritten
	BOOST_AUTO_TEST_CASE( review_after_the_reviewed_memory_is_closed )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer other = model->add_memory() ;
		record_pointer other_rec = add_spam(other) ;
		memory_pointer closed = model->add_memory() ;
		record_pointer rec = add_spam(closed) ;
		BOOST_REQUIRE_EQUAL(rec->get_id(), other_rec->get_id()) ;
		app::get_app().m_review_match->set_memory_id(closed->get_id()) ;
		model->remove_memory_by_id(closed->get_id()) ;

		BOOST_CHECK_EQUAL(review(rec->get_id()), E_FAIL) ;

		check_unchanged(other, other_rec) ;
		BOOST_CHECK_EQUAL(model->size(), 1u) ;
		BOOST_CHECK_EQUAL(app::get_app().m_review_match->get_memory_id(), closed->get_id()) ;
		model->clear() ;
	}

	BOOST_AUTO_TEST_CASE( review_with_no_memory_open )
	{
		model_iface_ptr model = empty_model() ;

		BOOST_CHECK_EQUAL(review(7), E_FAIL) ;

		BOOST_CHECK(model->empty()) ;
		model->clear() ;
	}

	BOOST_AUTO_TEST_CASE( review_after_every_memory_is_closed )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer closed = model->add_memory() ;
		app::get_app().m_review_match->set_memory_id(closed->get_id()) ;
		model->remove_memory_by_id(closed->get_id()) ;

		BOOST_CHECK_EQUAL(review(7), E_FAIL) ;

		BOOST_CHECK(model->empty()) ;
		model->clear() ;
	}

	BOOST_AUTO_TEST_CASE( review_without_an_earlier_reflect_refuses_empty_text )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer mem = model->add_memory() ;
		record_pointer rec = add_spam(mem) ;

		BOOST_CHECK_EQUAL(review(rec->get_id(), L"", L"different"), E_FAIL) ;
		BOOST_CHECK_EQUAL(review(rec->get_id() + 1, L"changed", L""), E_FAIL) ;

		check_unchanged(mem, rec) ;
		model->clear() ;
	}

	// Inactive memories aren't searched, but ReflectChanges writes to the first
	// memory whether it is active or not, and so does this
	BOOST_AUTO_TEST_CASE( review_without_an_earlier_reflect_uses_an_inactive_first_memory )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer mem = model->add_memory() ;
		record_pointer rec = add_spam(mem) ;
		mem->set_active_off() ;

		BOOST_CHECK_EQUAL(review(rec->get_id()), S_OK) ;

		check_reviewed(mem, rec) ;
		model->clear() ;
	}

	// The last review's memory is still used while it is open, though it isn't the first
	BOOST_AUTO_TEST_CASE( review_stays_with_the_open_review_memory )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer reviewed = model->add_memory() ;
		record_pointer rec = add_spam(reviewed) ;
		memory_pointer newer = model->add_memory() ;
		record_pointer other = add_spam(newer) ;
		app::get_app().m_review_match->set_memory_id(reviewed->get_id()) ;

		BOOST_CHECK_EQUAL(review(rec->get_id()), S_OK) ;

		check_reviewed(reviewed, rec) ;
		BOOST_CHECK(other->get_source_rich() == L"spam") ;
		model->clear() ;
	}

	BOOST_AUTO_TEST_CASE( review_without_an_earlier_reflect_leaves_a_locked_memory_alone )
	{
		model_iface_ptr model = empty_model() ;
		memory_pointer mem = model->add_memory() ;
		record_pointer rec = add_spam(mem) ;
		mem->set_locked_on() ;

		BOOST_CHECK_EQUAL(review(rec->get_id()), S_OK) ;

		BOOST_CHECK(rec->get_source_rich() == L"spam") ;
		BOOST_CHECK(app::get_app().m_review_match->get_record() == rec) ;
		const string locked(resource_string_a(IDS_MEMORY_LOCKED)) ;
		BOOST_CHECK(std::find(app::get_app().m_sensing_variable.begin(), app::get_app().m_sensing_variable.end(), locked)
			!= app::get_app().m_sensing_variable.end()) ;
		model->clear() ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #175: a record or memory that a script made before Felix had a window got the
// Windows user name, not the one in the preferences. Felix now loads the name
// before it serves COM clients. These cases cover the loading; that start-up
// does it before RegisterClassObjects is checked by running Felix.
BOOST_AUTO_TEST_SUITE( TestLoadUserName )

	using namespace mem_engine;

	typedef boost::function< void( app_props::properties& ) > load_function ;

	// The global preferences and record user name, put back afterwards
	struct StartupState
	{
		app_props::props_ptr props ;
		const wstring saved_preference ;
		const wstring saved_record_name ;

		StartupState() :
			props(app::get_props()),
			saved_preference(props->m_gen_props.get_user_name()),
			saved_record_name(get_record_username())
		{
			// as at start-up in 3.1.2: nothing loaded yet
			set_name(L"Windows user") ;
			set_record_username(L"Windows user") ;
		}
		~StartupState()
		{
			set_name(saved_preference) ;
			set_record_username(saved_record_name) ;
		}
		void set_name(const wstring name)
		{
			_tcscpy_s(props->m_gen_props.m_data.m_user_name, MAX_PATH, name.c_str()) ;
		}
	};

	void saved_name_is_preference_user(app_props::properties &props)
	{
		_tcscpy_s(props.m_gen_props.m_data.m_user_name, MAX_PATH, L"Preference User") ;
	}
	void saved_name_is_empty(app_props::properties &props)
	{
		props.m_gen_props.m_data.m_user_name[0] = 0 ;
	}
	void load_fails(app_props::properties &)
	{
		throw except::CException( _T("the preferences folder is missing") ) ;
	}
	void load_fails_in_library(app_props::properties &)
	{
		throw std::runtime_error("disk not ready") ;
	}

	wstring new_record_creator()
	{
		record_pointer rec(new record_local) ;
		return rec->get_creator() ;
	}
	wstring new_memory_creator(app_props::props_ptr props)
	{
		memory_local mem(props) ;
		return mem.get_memory_info()->get_creator() ;
	}

	BOOST_AUTO_TEST_CASE( new_records_get_the_preferences_name )
	{
		StartupState state ;

		app::load_user_name(state.props, &saved_name_is_preference_user) ;

		BOOST_CHECK(new_record_creator() == L"Preference User") ;
	}
	BOOST_AUTO_TEST_CASE( new_memories_get_the_preferences_name )
	{
		StartupState state ;

		app::load_user_name(state.props, &saved_name_is_preference_user) ;

		BOOST_CHECK(new_memory_creator(state.props) == L"Preference User") ;
	}
	// An empty name in the preferences is used as it is, as once a window was open
	BOOST_AUTO_TEST_CASE( an_empty_preferences_name_is_used )
	{
		StartupState state ;

		app::load_user_name(state.props, &saved_name_is_empty) ;

		BOOST_CHECK(new_record_creator() == L"") ;
		BOOST_CHECK(new_memory_creator(state.props) == L"") ;
	}
	BOOST_AUTO_TEST_CASE( a_failed_load_is_logged_and_keeps_the_name )
	{
		StartupState state ;
		StringLoggerTester log ;

		BOOST_CHECK_NO_THROW(app::load_user_name(state.props, &load_fails)) ;

		BOOST_CHECK(log.has_text("Failed to load the preferences at start-up")) ;
		BOOST_CHECK(log.has_text("the preferences folder is missing")) ;
		BOOST_CHECK(new_record_creator() == L"Windows user") ;
	}
	BOOST_AUTO_TEST_CASE( a_failed_library_call_is_logged_too )
	{
		StartupState state ;
		StringLoggerTester log ;

		BOOST_CHECK_NO_THROW(app::load_user_name(state.props, &load_fails_in_library)) ;

		BOOST_CHECK(log.has_text("Failed to load the preferences at start-up")) ;
		BOOST_CHECK(log.has_text("disk not ready")) ;
		BOOST_CHECK(new_record_creator() == L"Windows user") ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif