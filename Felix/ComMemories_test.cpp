#include "StdAfx.h"
#include "App2.h"
#include "Memories.h"
#include "query.h"

#ifdef UNIT_TEST

#include "felix_model_fake.h"
#include "test_data_files.h"
#include <boost/test/unit_test.hpp>

// test_properties_loaded_history
BOOST_AUTO_TEST_SUITE( TestComMemories )

	using namespace mem_engine;

	typedef CComObject< CMemories > memories_obj ;
	typedef CComPtr< memories_obj > memories_ptr ;

	BOOST_AUTO_TEST_CASE( test_instantiate )
	{
		memories_ptr mems ;
		HRESULT hr = memories_obj::CreateInstance( &mems ) ;

		BOOST_CHECK( SUCCEEDED( hr ) ) ;
		BOOST_CHECK( mems ) ;
	}

	BOOST_AUTO_TEST_CASE( test_instantiate_count_0 )
	{
		memories_ptr mems ;
		memories_obj::CreateInstance( &mems ) ;

		long count = 10 ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 0) ;
	}
	BOOST_AUTO_TEST_CASE( test_instantiate_count_2 )
	{
		memories_ptr mems ;
		memories_obj::CreateInstance( &mems ) ;
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		model->add_memory() ;
		model->add_memory() ;
		mems->set_model(model) ;

		long count = 10 ;
		BOOST_CHECK(SUCCEEDED(mems->get_Count(&count))) ;
		BOOST_CHECK_EQUAL(count, 2) ;
	}

	BOOST_AUTO_TEST_CASE( test_add )
	{
		memories_ptr mems ;
		memories_obj::CreateInstance( &mems ) ;
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		mems->set_model(model) ;

		CComPtr<IMemory> mem ;
		BOOST_CHECK(SUCCEEDED(mems->Add(&mem))) ;

		long count = 0 ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 1) ;
	}

	BOOST_AUTO_TEST_CASE( test_load )
	{
		memories_ptr mems ;
		memories_obj::CreateInstance( &mems ) ;
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		mems->set_model(model) ;

		CComPtr<IMemory> mem ;
		TestTempDir temp ;
		CComBSTR filename = test_data::write_one_record_memory(temp) ;
		BOOST_CHECK(SUCCEEDED(mems->Load(filename, &mem))) ;

		long count = 0 ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 1) ;

		// Calling through a null mem used to end the whole run in a stack overflow.
		BOOST_REQUIRE(mem) ;

		ULONG memsize = 10 ;
		mem->GetSize(&memsize) ;
		BOOST_CHECK_EQUAL(memsize, 1u) ;
	}

	// issue #180
	BOOST_AUTO_TEST_CASE( test_failed_load_adds_no_memory )
	{
		memories_ptr mems ;
		memories_obj::CreateInstance( &mems ) ;
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		mem_engine::memory_pointer first = model->add_memory() ;
		mems->set_model(model) ;

		TestTempDir temp ;
		const CString path = test_data::write_one_record_memory(temp) ;
		CComBSTR filename = path ;
		CComPtr<IMemory> mem ;

		// held open by another program
		HANDLE held = ::CreateFile(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL) ;
		BOOST_REQUIRE(held != INVALID_HANDLE_VALUE) ;
		BOOST_CHECK(FAILED(mems->Load(filename, &mem))) ;
		::CloseHandle(held) ;

		BOOST_CHECK(! mem) ;
		long count = 0 ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 1) ;
		BOOST_CHECK_EQUAL(1u, model->size()) ;
		BOOST_CHECK(first == model->get_first_memory()) ;

		// and it loads once the file is free
		BOOST_CHECK(SUCCEEDED(mems->Load(filename, &mem))) ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 2) ;
		BOOST_CHECK_EQUAL(2u, model->size()) ;
		BOOST_CHECK_EQUAL(1u, model->get_first_memory()->size()) ;
	}

	BOOST_AUTO_TEST_CASE( test_clear )
	{
		memories_ptr mems ;
		memories_obj::CreateInstance( &mems ) ;
		model_iface_ptr model(new FelixModelInterfaceFake) ;
		model->add_memory() ;
		mems->set_model(model) ;

		BOOST_CHECK(SUCCEEDED(mems->Clear())) ;

		long count = 0 ;
		mems->get_Count(&count) ;
		BOOST_CHECK_EQUAL(count, 0) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif