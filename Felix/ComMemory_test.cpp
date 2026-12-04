#include "StdAfx.h"
#include "App2.h"
#include "ComMemory.h"
#include "query.h"
#include "memory_local.h"
#include "miscwrappers.h"
#include "felix_factory.h"
#include "FelixApp.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>

// test_properties_loaded_history
BOOST_AUTO_TEST_SUITE( TestComMemory)

	using namespace mem_engine;

	typedef CComPtr< IRecords > records_ptr ;

	typedef CComObject< CComMemory > mem_obj ;
	typedef CComPtr< mem_obj > mem_ptr ;

	typedef CComObject<CRecord> rec_obj ;

	struct ComRec
	{
		rec_obj *rec ;
		CComPtr<IRecord> comrec ;
		ComRec()
		{
			rec_obj::CreateInstance(&rec) ;
			rec->AddRef() ;
			rec->QueryInterface(&comrec) ;
		}
		~ComRec()
		{
			rec->Release() ;
		}
	};

	record_pointer make_record(string source, string trans)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(string2wstring(source)) ;
		rec->set_trans(string2wstring(trans)) ;
		return rec ;
	}

	BOOST_AUTO_TEST_CASE( test_instantiate )
	{
		mem_ptr mem ;
		HRESULT hr = mem_obj::CreateInstance( &mem ) ;

		BOOST_CHECK( SUCCEEDED( hr ) ) ;
		BOOST_CHECK( mem ) ;
	}

	//////////////////////////////////////////////////////////////////////////
	// Records
	//////////////////////////////////////////////////////////////////////////

	BOOST_AUTO_TEST_CASE(test_records_init_empty)
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;

		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		records_ptr records ;
		HRESULT hr = mem->get_Records(&records) ;
		BOOST_CHECK( SUCCEEDED( hr ) ) ;

		long count = 10 ;
		records->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 0) ;
	}	
	BOOST_AUTO_TEST_CASE(test_records_count_2)
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;

		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->add_record(make_record("source a", "source a")) ;
		memory->add_record(make_record("source b", "source b")) ;

		mem->set_memory(memory) ;

		records_ptr records ;
		mem->get_Records(&records) ;

		long count = 10 ;
		records->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 2) ;
	}	

	// add record
	BOOST_AUTO_TEST_CASE(test_add_com_record)
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;

		ComRec rec ;
		rec.rec->put_Source(CComBSTR(L"source")) ;
		rec.rec->put_Trans(CComBSTR(L"trans")) ;

		BOOST_CHECK(SUCCEEDED(mem->AddRecord(rec.rec))) ;

		records_ptr records ;
		mem->get_Records(&records) ;

		long count = 0 ;
		records->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 1) ;
	}	

	// size
	BOOST_AUTO_TEST_CASE(test_size)
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;

		ULONG memsize(10) ;
		mem->GetSize(&memsize) ;
		BOOST_CHECK_EQUAL(memsize, 0u) ;

		ComRec rec ;
		rec.rec->put_Source(CComBSTR(L"source")) ;
		rec.rec->put_Trans(CComBSTR(L"trans")) ;

		BOOST_CHECK(SUCCEEDED(mem->AddRecord(rec.rec))) ;

		ULONG count = 0 ;
		mem->GetSize(&count) ;
		BOOST_CHECK_EQUAL(count, 1u) ;
	}	

	// remove record
	BOOST_AUTO_TEST_CASE(test_remove_com_record)
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;

		ComRec rec ;
		rec.rec->put_Source(CComBSTR(L"source")) ;
		rec.rec->put_Trans(CComBSTR(L"trans")) ;

		BOOST_CHECK(SUCCEEDED(mem->AddRecord(rec.rec))) ;
		BOOST_CHECK(SUCCEEDED(mem->RemoveRecord(rec.rec))) ;

		records_ptr records ;
		mem->get_Records(&records) ;

		long count = 0 ;
		records->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 0) ;
	}	
	//////////////////////////////////////////////////////////////////////////
	// MemoryInfo
	//////////////////////////////////////////////////////////////////////////

	// creator
	BOOST_AUTO_TEST_CASE( get_creator )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->get_memory_info()->set_creator(L"Charlie Chaplin") ;
		mem->set_memory(memory) ;

		CComBSTR creator ;
		mem->get_Creator(&creator) ;
		BOOST_CHECK_EQUAL("Charlie Chaplin", string(CW2A(creator))) ;
	}
	BOOST_AUTO_TEST_CASE( set_creator )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR creator = L"Mr. Splashypants";
		mem->put_Creator(creator) ;
		CComBSTR result ;
		mem->get_Creator(&result) ;
		BOOST_CHECK_EQUAL("Mr. Splashypants", string(CW2A(result))) ;
	}

	// modified_by
	BOOST_AUTO_TEST_CASE( get_modified_by )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->get_memory_info()->set_modified_by(L"Charlie Chaplin") ;
		mem->set_memory(memory) ;

		CComBSTR result ;
		mem->get_ModifiedBy(&result) ;
		BOOST_CHECK_EQUAL("Charlie Chaplin", string(CW2A(result))) ;
	}
	BOOST_AUTO_TEST_CASE( set_modified_by )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR creator = L"Mr. Splashypants";
		mem->put_ModifiedBy(creator) ;
		CComBSTR result ;
		mem->get_ModifiedBy(&result) ;
		BOOST_CHECK_EQUAL("Mr. Splashypants", string(CW2A(result))) ;
	}

	// field
	BOOST_AUTO_TEST_CASE( get_field_empty )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR result ;
		mem->get_Field(&result) ;
		BOOST_CHECK_EQUAL("", string(CW2A(result))) ;
	}
	BOOST_AUTO_TEST_CASE( get_field )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->get_memory_info()->set_field(L"Electronics") ;
		mem->set_memory(memory) ;

		CComBSTR result ;
		mem->get_Field(&result) ;
		BOOST_CHECK_EQUAL("Electronics", string(CW2A(result))) ;
	}
	BOOST_AUTO_TEST_CASE( set_field )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR creator = L"IT";
		mem->put_Field(creator) ;
		CComBSTR result ;
		mem->get_Field(&result) ;
		BOOST_CHECK_EQUAL("IT", string(CW2A(result))) ;
	}

	// client
	BOOST_AUTO_TEST_CASE( get_client )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->get_memory_info()->set_client(L"Charlie Chaplin") ;
		mem->set_memory(memory) ;

		CComBSTR result ;
		mem->get_Client(&result) ;
		BOOST_CHECK_EQUAL("Charlie Chaplin", string(CW2A(result))) ;
	}
	BOOST_AUTO_TEST_CASE( set_client )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR creator = L"Bob";
		mem->put_Client(creator) ;
		CComBSTR result ;
		mem->get_Client(&result) ;
		BOOST_CHECK_EQUAL("Bob", string(CW2A(result))) ;
	}

	// IsMemory
	BOOST_AUTO_TEST_CASE( get_IsMemory )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->set_is_memory(false) ;
		mem->set_memory(memory) ;

		VARIANT_BOOL result ;
		mem->get_IsMemory(&result) ;
		BOOST_CHECK_EQUAL(VARIANT_FALSE, result) ;
	}
	BOOST_AUTO_TEST_CASE( set_IsMemory )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		// default...
		VARIANT_BOOL result ;
		mem->get_IsMemory(&result) ;
		BOOST_CHECK_EQUAL(VARIANT_TRUE, result) ;

		// change it...
		mem->put_IsMemory(VARIANT_FALSE) ;
		BOOST_CHECK_EQUAL(false, memory->get_is_memory()) ;
	}


	// IsLocked
	BOOST_AUTO_TEST_CASE( get_IsLocked )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->set_locked_on() ;
		mem->set_memory(memory) ;

		VARIANT_BOOL result ;
		mem->get_IsLocked(&result) ;
		BOOST_CHECK_EQUAL(VARIANT_TRUE, result) ;
	}
	BOOST_AUTO_TEST_CASE( set_IsLocked )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		// default...
		VARIANT_BOOL result ;
		mem->get_IsLocked(&result) ;
		BOOST_CHECK_EQUAL(VARIANT_FALSE, result) ;

		// change it...
		mem->put_IsLocked(VARIANT_TRUE) ;
		BOOST_CHECK_EQUAL(true, memory->is_locked()) ;
	}


	// source_lang
	BOOST_AUTO_TEST_CASE( get_source_language )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->get_memory_info()->set_source_language(L"German") ;
		mem->set_memory(memory) ;

		CComBSTR result ;
		mem->get_SourceLanguage(&result) ;
		BOOST_CHECK_EQUAL("German", string(CW2A(result))) ;
	}
	BOOST_AUTO_TEST_CASE( set_source_language )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR creator = L"French";
		mem->put_SourceLanguage(creator) ;
		CComBSTR result ;
		mem->get_SourceLanguage(&result) ;
		BOOST_CHECK_EQUAL("French", string(CW2A(result))) ;
	}

	// target_lang
	BOOST_AUTO_TEST_CASE( get_target_language )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		memory->get_memory_info()->set_target_language(L"Spanish") ;
		mem->set_memory(memory) ;

		CComBSTR result ;
		mem->get_TargetLanguage(&result) ;
		BOOST_CHECK_EQUAL("Spanish", string(CW2A(result))) ;
	}
	BOOST_AUTO_TEST_CASE( set_target_language )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		CComBSTR creator = L"Chinese";
		mem->put_TargetLanguage(creator) ;
		CComBSTR result ;
		mem->get_TargetLanguage(&result) ;
		BOOST_CHECK_EQUAL("Chinese", string(CW2A(result))) ;
	}

	// created_on
	BOOST_AUTO_TEST_CASE( get_created_on )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		misc_wrappers::date created ;
		created.set_to_local_time() ;
		created.wYear = 1988 ;
		created.wMonth = 11 ;
		created.wDay = 12 ;
		memory->get_memory_info()->set_created_on(created.get_date_time_string()) ;
		mem->set_memory(memory) ;

		DATE result(0);
		mem->get_CreatedOn(&result) ;

		SYSTEMTIME memtime ;
		::VariantTimeToSystemTime(result, &memtime) ;
		BOOST_CHECK_EQUAL(1988, memtime.wYear) ;
		BOOST_CHECK_EQUAL(11, memtime.wMonth) ;
		BOOST_CHECK_EQUAL(12, memtime.wDay) ;
	}
	BOOST_AUTO_TEST_CASE( set_created_on )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		misc_wrappers::date created ;
		created.set_to_local_time() ;
		created.wYear = 2003 ;
		created.wMonth = 6 ;
		created.wDay = 10 ;

		DATE setting(0);
		::SystemTimeToVariantTime(&created, &setting) ;

		mem->put_CreatedOn(setting) ;

		misc_wrappers::date result(memory->get_memory_info()->get_created_on()) ;

		BOOST_CHECK_EQUAL(2003, result.wYear) ;
		BOOST_CHECK_EQUAL(6, result.wMonth) ;
		BOOST_CHECK_EQUAL(10, result.wDay) ;
	}

	// ModifiedOn
	BOOST_AUTO_TEST_CASE( get_ModifiedOn )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		misc_wrappers::date modified ;
		modified.set_to_local_time() ;
		modified.wYear = 1988 ;
		modified.wMonth = 11 ;
		modified.wDay = 12 ;
		memory->get_memory_info()->set_modified_on(modified.get_date_time_string()) ;
		mem->set_memory(memory) ;

		DATE result(0);
		mem->get_ModifiedOn(&result) ;

		SYSTEMTIME memtime ;
		::VariantTimeToSystemTime(result, &memtime) ;
		BOOST_CHECK_EQUAL(1988, memtime.wYear) ;
		BOOST_CHECK_EQUAL(11, memtime.wMonth) ;
		BOOST_CHECK_EQUAL(12, memtime.wDay) ;
	}
	BOOST_AUTO_TEST_CASE( set_ModifiedOn )
	{
		mem_ptr mem ;
		mem_obj::CreateInstance( &mem ) ;
		mem_engine::memory_pointer memory = FelixFactory().make_memory() ;
		mem->set_memory(memory) ;

		misc_wrappers::date modified ;
		modified.set_to_local_time() ;
		modified.wYear = 2015 ;
		modified.wMonth = 6 ;
		modified.wDay = 10 ;

		DATE setting(0);
		::SystemTimeToVariantTime(&modified, &setting) ;

		mem->put_ModifiedOn(setting) ;

		misc_wrappers::date result(memory->get_memory_info()->get_modified_on()) ;

		BOOST_CHECK_EQUAL(2015, result.wYear) ;
		BOOST_CHECK_EQUAL(6, result.wMonth) ;
		BOOST_CHECK_EQUAL(10, result.wDay) ;
	}
BOOST_AUTO_TEST_SUITE_END()


// #114: reading Records again during a For Each loop must not affect the loop.
// A script's For Each gets an enumerator from _NewEnum, which works on its
// collection's vector. Each read of Records must give a separate collection.
BOOST_AUTO_TEST_SUITE( TestComRecordsReread )

	using namespace mem_engine;

	typedef CComObject< CComMemory > mem_obj ;
	typedef CComPtr< mem_obj > mem_ptr ;
	typedef CComObject< CApp2 > app2_obj ;
	typedef CComPtr< app2_obj > app2_ptr ;

	// CreateInstance gives an object with no references; the pointer takes the first one,
	// so the object is freed when the test lets go of it.
	mem_ptr make_mem()
	{
		mem_obj *raw = NULL ;
		BOOST_REQUIRE(SUCCEEDED(mem_obj::CreateInstance( &raw ))) ;
		return mem_ptr(raw) ;
	}
	app2_ptr make_app2()
	{
		app2_obj *raw = NULL ;
		BOOST_REQUIRE(SUCCEEDED(app2_obj::CreateInstance( &raw ))) ;
		return app2_ptr(raw) ;
	}

	record_pointer make_reread_record(const wstring source)
	{
		record_pointer rec(new record_local) ;
		rec->set_source(source) ;
		rec->set_trans(source + L" trans") ;
		return rec ;
	}

	void add_three_records(memory_pointer memory)
	{
		memory->add_record(make_reread_record(L"a")) ;
		memory->add_record(make_reread_record(L"b")) ;
		memory->add_record(make_reread_record(L"c")) ;
	}

	long count_of(IRecords *records)
	{
		long count = -1 ;
		BOOST_REQUIRE(SUCCEEDED(records->get_Count(&count))) ;
		return count ;
	}

	CComPtr<IRecord> item_at(IRecords *records, long index)
	{
		CComPtr<IRecord> rec ;
		BOOST_REQUIRE(SUCCEEDED(records->get_Item(index, &rec))) ;
		BOOST_REQUIRE(rec) ;
		return rec ;
	}

	// What a script's For Each does first
	CComPtr<IEnumVARIANT> start_loop(IRecords *records)
	{
		CComPtr<IUnknown> unk ;
		BOOST_REQUIRE(SUCCEEDED(records->get__NewEnum(&unk))) ;
		CComQIPtr<IEnumVARIANT> loop(unk) ;
		BOOST_REQUIRE(loop) ;
		return CComPtr<IEnumVARIANT>(loop) ;
	}

	// The next record's source; false when the loop is done
	bool next_source(IEnumVARIANT *loop, wstring &source)
	{
		CComVariant item ;
		ULONG fetched = 0 ;
		if (loop->Next(1, &item, &fetched) != S_OK || fetched != 1)
		{
			return false ;
		}
		BOOST_REQUIRE_EQUAL(item.vt, VT_DISPATCH) ;
		CComQIPtr<IRecord> rec(item.pdispVal) ;
		BOOST_REQUIRE(rec) ;
		CComBSTR text ;
		BOOST_REQUIRE(SUCCEEDED(rec->get_Source(&text))) ;
		source = text.m_str ? wstring(text.m_str) : wstring() ;
		return true ;
	}

	// The loop in #114: read Records again at the first record, then finish the loop.
	void check_reread_during_loop(IMemory *mem)
	{
		CComPtr<IRecords> records ;
		BOOST_REQUIRE(SUCCEEDED(mem->get_Records(&records))) ;
		BOOST_REQUIRE_EQUAL(count_of(records), 3) ;
		CComPtr<IRecord> first_item = item_at(records, 1) ;

		CComPtr<IEnumVARIANT> loop = start_loop(records) ;
		std::vector<wstring> seen ;
		wstring source ;
		BOOST_REQUIRE(next_source(loop, source)) ;
		seen.push_back(source) ;

		CComPtr<IRecords> again ;
		BOOST_REQUIRE(SUCCEEDED(mem->get_Records(&again))) ;
		BOOST_CHECK_EQUAL(count_of(again), 3) ;

		// The loop's collection must be untouched. Checked before the loop
		// goes on, so a failure here never uses an invalidated enumerator.
		BOOST_REQUIRE_EQUAL(count_of(records), 3) ;
		BOOST_REQUIRE(item_at(records, 1).IsEqualObject(first_item)) ;

		while (next_source(loop, source))
		{
			seen.push_back(source) ;
		}
		BOOST_REQUIRE_EQUAL(seen.size(), 3u) ;
		std::sort(seen.begin(), seen.end()) ;
		BOOST_CHECK(seen[0] == L"a") ;
		BOOST_CHECK(seen[1] == L"b") ;
		BOOST_CHECK(seen[2] == L"c") ;
	}

	BOOST_AUTO_TEST_CASE( memory_reread_during_loop )
	{
		mem_ptr mem = make_mem() ;
		memory_pointer memory = FelixFactory().make_memory() ;
		add_three_records(memory) ;
		mem->set_memory(memory) ;

		check_reread_during_loop(mem) ;
	}

	// The issue's script: App2.Glossaries.Item(1), loop over its Records
	BOOST_AUTO_TEST_CASE( glossary_reread_during_loop )
	{
		model_iface_ptr model = app::get_app().get_glossary_window()->get_model() ;
		model->clear() ;
		add_three_records(model->add_memory()) ;

		app2_ptr application = make_app2() ;
		CComPtr<IMemories> glossaries ;
		BOOST_REQUIRE(SUCCEEDED(application->get_Glossaries(&glossaries))) ;
		CComPtr<IMemory> gloss ;
		BOOST_REQUIRE(SUCCEEDED(glossaries->get_Item(1, &gloss))) ;
		BOOST_REQUIRE(gloss) ;

		check_reread_during_loop(gloss) ;
		model->clear() ;
	}

	BOOST_AUTO_TEST_CASE( earlier_list_unchanged_when_memory_grows )
	{
		mem_ptr mem = make_mem() ;
		memory_pointer memory = FelixFactory().make_memory() ;
		add_three_records(memory) ;
		mem->set_memory(memory) ;

		CComPtr<IRecords> before ;
		BOOST_REQUIRE(SUCCEEDED(mem->get_Records(&before))) ;
		memory->add_record(make_reread_record(L"d")) ;
		CComPtr<IRecords> after ;
		BOOST_REQUIRE(SUCCEEDED(mem->get_Records(&after))) ;

		BOOST_CHECK_EQUAL(count_of(after), 4) ;
		BOOST_CHECK_EQUAL(count_of(before), 3) ;
	}

	// The loop keeps its collection alive after the script lets go of Records
	BOOST_AUTO_TEST_CASE( loop_outlives_records_reference )
	{
		mem_ptr mem = make_mem() ;
		memory_pointer memory = FelixFactory().make_memory() ;
		add_three_records(memory) ;
		mem->set_memory(memory) ;

		CComPtr<IEnumVARIANT> loop ;
		{
			CComPtr<IRecords> records ;
			BOOST_REQUIRE(SUCCEEDED(mem->get_Records(&records))) ;
			loop = start_loop(records) ;
		}
		mem.Release() ;

		size_t seen = 0 ;
		wstring source ;
		while (next_source(loop, source))
		{
			++seen ;
		}
		BOOST_CHECK_EQUAL(seen, 3u) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif