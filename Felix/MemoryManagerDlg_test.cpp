#include "StdAfx.h"
#include "MemoryManagerDlg.h"
#include "record_local.h"
#include "memory_local.h"
#include "FelixModelInterface.h"
#include <boost/test/unit_test.hpp>
#include "felix_factory.h"
#include "test_paths.h"
#include "test_temp_dir.h"
#include "MemoryWindowFrame.h"
#include "GlossaryWindowFrame.h"
#include "GlossaryDlgListenerFake.h"
#include "memory_fake.h"
#include <functional>

#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( TestCMemoryManagerDlg )


	using namespace mem_engine ;
	using namespace app_props ;

	typedef std::shared_ptr<memory_model> model_ptr ;

	model_ptr get_model()
	{
		app_props::props_ptr props = FelixFactory().make_props() ;

		return model_ptr(new memory_model_mem(props)) ;

	}

	void add_mems(CMemoryManagerDlg &dialog, CString name1, CString name2)
	{
		model_ptr model = get_model() ;
		memory_pointer mem1 = model->create_memory() ;
		mem1->set_location(name1) ;
		memory_pointer mem2 = model->create_memory() ;
		mem2->set_location(name2) ;

		model->insert_memory(mem1) ;
		model->insert_memory(mem2) ;

		dialog.set_memories(model) ;
	}
	void add_mems(CMemoryManagerDlg &dialog, 
		CString name1, 
		CString name2,
		CString name3)
	{
		model_ptr model = get_model() ;
		memory_pointer mem1 = model->create_memory() ;
		mem1->set_location(name1) ;
		memory_pointer mem2 = model->create_memory() ;
		mem2->set_location(name2) ;
		memory_pointer mem3 = model->create_memory() ;
		mem3->set_location(name3) ;

		model->insert_memory(mem1) ;
		model->insert_memory(mem2) ;
		model->insert_memory(mem3) ;

		dialog.set_memories(model) ;
	}

	BOOST_AUTO_TEST_CASE( Create )
	{
		try
		{
			CMemoryManagerDlg dialog (get_props()) ;
			BOOST_CHECK_EQUAL(IDD_MEM_MGR_DLG, CMemoryManagerDlg::IDD) ;
		}
		catch (...)
		{
			BOOST_FAIL( "Instantiating CMemoryManagerDlg blew up" ) ;
		}
	}
	BOOST_AUTO_TEST_CASE( get_memories)
	{
		model_ptr model = get_model() ;
		CMemoryManagerDlg dialog (get_props()) ;
		dialog.get_memories(model) ;
		BOOST_CHECK_EQUAL(0u, model->get_memories().size()) ;
	}
	BOOST_AUTO_TEST_CASE( TestOperator )
	{
		const wstring login_name = test_paths::user_name() ;
		BOOST_CHECK( login_name == CUserName().as_wstring() ) ;

		CUserName user_name ;
		BOOST_CHECK( login_name == user_name.as_wstring() ) ;

		wstring wstr_un = user_name ;
		BOOST_CHECK( login_name == wstr_un ) ;
	}
	// message processing
	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		LRESULT lResult = 1 ;
		BOOL result = dialog.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK_EQUAL(FALSE, result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}

	// post-refactoring tests
	BOOST_AUTO_TEST_CASE( get_memory_at_0)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		add_mems(dialog, "c:\\location_0.xml", "c:\\location_1.xml", "c:\\location_2.xml") ;

		memory_pointer mem_at_0 = dialog.get_memory_at(0) ;
		CStringA actual = mem_at_0->get_location() ;
		string expected = "c:\\location_2.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_memory_at_1)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		add_mems(dialog, "c:\\location_0.xml", "c:\\location_1.xml", "c:\\location_2.xml") ;

		memory_pointer mem_at_1 = dialog.get_memory_at(1) ;
		CStringA actual = mem_at_1->get_location() ;
		string expected = "c:\\location_1.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_memory_at_2)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		add_mems(dialog, "c:\\location_0.xml", "c:\\location_1.xml", "c:\\location_2.xml") ;

		memory_pointer mem_at_1 = dialog.get_memory_at(2) ;
		CStringA actual = mem_at_1->get_location() ;
		string expected = "c:\\location_0.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_memory_oob_throws)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		try
		{
			dialog.get_memory_at(1) ;
			BOOST_FAIL("Failed to throw on out of bounds memory") ;
		}
		catch (std::exception&)
		{
			BOOST_CHECK(true) ;
		}
	}
	BOOST_AUTO_TEST_CASE( swap_memories_0)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		add_mems(dialog, "c:\\location_1.xml", "c:\\location_2.xml") ;

		memory_pointer mem = dialog.get_memory_at(0) ;
		CStringA actual = mem->get_location() ;
		string expected = "c:\\location_2.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;

		dialog.swap_memories(0) ;

		mem = dialog.get_memory_at(0) ;
		actual = mem->get_location() ;
		expected = "c:\\location_1.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( swap_memories_1)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		add_mems(dialog, "c:\\location_1.xml", "c:\\location_2.xml") ;

		memory_pointer mem = dialog.get_memory_at(1) ;
		CStringA actual = mem->get_location() ;
		string expected = "c:\\location_1.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;

		dialog.swap_memories(0) ;

		mem = dialog.get_memory_at(1) ;
		actual = mem->get_location() ;
		expected = "c:\\location_2.xml" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	// feedback strings
	
	BOOST_AUTO_TEST_CASE( get_info_for_item)
	{
		app_props::properties_general props; 
		props.read_from_registry() ;

		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->set_location("spam") ;
		mem->get_memory_info()->set_created_on(L"2008/11/04 14:49:56") ;
		wstring text = dialog.get_info_for_item(mem) ;


		string expected = string("<table width=\"100%\" class=\"info\">\r\n")
			+ "<tr><td bgcolor=\"#F2F2F2\"><b>File Name:</b></td><td id=\"file_name\" bgcolor=\"#F2F2F2\">spam</td></tr>\r\n"
			+ "<tr><td><b>Creator:</b></td><td id=\"creator\">" + string2string(test_paths::user_name()) + "</td></tr>\r\n"
			+ "<tr><td bgcolor=\"#F0F0F0\"><b>Field:</b></td><td id=\"field\" bgcolor=\"#F0F0F0\"><b>Default</b></td></tr>\r\n"
			+ "<tr><td><b>Created:</b></td><td id=\"created_on\">2008/11/04 14:49:56</td></tr>\r\n"
			+ "<tr><td bgcolor=\"#F0F0F0\"><b>Source Language:</b></td><td id=\"source_language\" bgcolor=\"#F0F0F0\"><b>Default</b></td></tr>\r\n"
			+ "<tr><td><b>Target Language:</b></td><td id=\"target_language\"><b>Default</b></td></tr>\r\n"
			+ "<tr><td bgcolor=\"#F0F0F0\"><b>Client:</b></td><td id=\"client\" bgcolor=\"#F0F0F0\"><b>Default</b></td></tr>\r\n"
			+ "<tr><td><b>Num. Entries:</b></td><td id=\"mem_size\">0</td></tr>\r\n"
			+ "<tr><td bgcolor=\"#F0F0F0\"><b>File Size:</b></td><td id=\"file_size\" bgcolor=\"#F0F0F0\">0</td></tr>\r\n"
			+ "<tr><td><b>Reliability:</b></td><td id=\"reliability\">0 &ndash; 0 (Ave: 0.0)</td></tr>\r\n"
			+ "<tr><td bgcolor=\"#F0F0F0\"><b>Validated %</b></td><td id=\"validated\" bgcolor=\"#F0F0F0\">0%</td></tr>\r\n"
			+ "<tr><td><b>Locked:</b></td><td id=\"locked\">false</td></tr>\r\n"
			+ "</table><p align=right><b><a href=\"100:100\">Advanced...</a></b></p>" ;

		BOOST_CHECK_EQUAL(expected, string2string(text)) ;
	}

	BOOST_AUTO_TEST_CASE( get_saving_feedback)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->set_location("spam") ;
		wstring text = dialog.get_saving_feedback(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "<b>Saving Memory to file [spam]...</b>" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_save_prompt)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->set_location("spam.xml") ;
		wstring text = dialog.get_save_prompt(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "The Memory file [spam.xml] has been modified since your last save.\r\n\r\nDo you wish to save it now?" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}


	BOOST_AUTO_TEST_CASE( get_loading_message)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		wstring text = dialog.get_loading_message("c:\\foo\\bill.xml") ;
		CStringA actual = text.c_str() ;
		string expected = "<b>Loading file [c:\\foo\\bill.xml]...</b>" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}


	BOOST_AUTO_TEST_CASE( get_memory_name_new)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_memory_name(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "New" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_memory_name_bill)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->set_location("c:\\foo\\bill.xml") ;
		wstring text = dialog.get_memory_name(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "bill" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_creator_name_new)
	{
		CMemoryManagerDlg dialog (get_props()) ;

		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_creator_name(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = string2string(test_paths::user_name()) ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_creator_name_empty)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_creator(L"") ;
		wstring text = dialog.get_creator_name(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Default" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_creator_name_bill)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_creator(L"Bill") ;
		wstring text = dialog.get_creator_name(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Bill" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	// get_field_name
	BOOST_AUTO_TEST_CASE( get_field_name_empty)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_field_name(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Default" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_field_name_bill)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_field(L"Bill") ;
		wstring text = dialog.get_field_name(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Bill" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}

	// get_created_on
	BOOST_AUTO_TEST_CASE( get_created_on_empty)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring actual = dialog.get_created_on(mem->get_memory_info()) ;
		misc_wrappers::date nowdate ;
		nowdate.set_to_local_time() ;
		wstring expected = string2wstring(nowdate.get_date_string()) ;
		BOOST_CHECK(actual.find(expected) != wstring::npos) ;
	}
	BOOST_AUTO_TEST_CASE( get_created_on_date)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_created_on(L"2008/11/04 14:49:56") ;
		wstring text = dialog.get_created_on(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "2008/11/04 14:49:56" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}

	// get_source_lang
	BOOST_AUTO_TEST_CASE( get_source_lang_empty)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_source_lang(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Default" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_source_lang_English)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_source_language(L"English") ;
		wstring text = dialog.get_source_lang(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "English" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}

	// get_target_lang
	BOOST_AUTO_TEST_CASE( get_target_lang_empty)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_target_lang(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Default" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_target_lang_nihongo)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_target_language(L"日本語") ;
		wstring actual = dialog.get_target_lang(mem->get_memory_info()) ;
		wstring expected = L"日本語" ;
		BOOST_CHECK(expected == actual) ;
	}

	// get_client_name
	BOOST_AUTO_TEST_CASE( get_client_name_empty)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_client_name(mem->get_memory_info()) ;
		CStringA actual = text.c_str() ;
		string expected = "Default" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_client_name_nihongo)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		mem->get_memory_info()->set_client(L"日本語") ;
		wstring actual = dialog.get_client_name(mem->get_memory_info()) ;
		wstring expected = L"日本語" ;
		BOOST_CHECK(expected == actual) ;
	}

	// get_mem_size
	BOOST_AUTO_TEST_CASE( get_mem_size_0)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_mem_size(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "0" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_mem_size_1)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"foo") ;
		rec->set_trans(L"bar") ;
		mem->add_record(rec) ;
		wstring text = dialog.get_mem_size(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "1" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	// get_file_size
	BOOST_AUTO_TEST_CASE( get_file_size_0)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_file_size(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "0" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_file_size_1)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		// 1.25 MiB, written to a scratch file (was a 12 MB c:\test\bigmem.xml).
		TestTempDir temp ;
		std::string contents(1310720, 'x') ;
		mem->set_location(temp.write_file(_T("bigmem.xml"), contents.data(), contents.size())) ;
		wstring text = dialog.get_file_size(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "1.25 MBytes" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}

	// get_reliability_range
	BOOST_AUTO_TEST_CASE( get_reliability_range_0)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;
		wstring text = dialog.get_reliability_range(mem) ;
		CStringA actual = text.c_str() ;
		string expected = "0 &ndash; 0 (Ave: 0.0)" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
	BOOST_AUTO_TEST_CASE( get_reliability_range_2_9)
	{
		CMemoryManagerDlg dialog (get_props()) ;
		model_ptr model = get_model() ;
		memory_pointer mem = model->create_memory() ;

		record_pointer rec1(new record_local) ;
		rec1->set_reliability(2) ;
		rec1->set_source(L"foo1") ;
		rec1->set_trans(L"bar1") ;
		mem->add_record(rec1) ;

		record_pointer rec2(new record_local) ;
		rec2->set_reliability(9) ;
		rec2->set_source(L"foo2") ;
		rec2->set_trans(L"bar2") ;
		mem->add_record(rec2) ;

		wstring text = dialog.get_reliability_range(mem) ;

		CStringA actual = text.c_str() ;
		string expected = "2 &ndash; 9 (Ave: 5.5)" ;
		BOOST_CHECK_EQUAL(expected, string(actual)) ;
	}
BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// the old manager's changes are applied on OK only (#38)
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestOldMemoryManagerApply )

	using namespace mem_engine ;

	//! What the user does in the dialog, in place of the modal loop
	typedef std::function<INT_PTR(CMemoryManagerDlg &)> user_actions ;

	void act_as_user( CMemoryManagerDlg &dialog, user_actions actions )
	{
		dialog.m_show_modal = [&dialog, actions]() { return actions(dialog) ; } ;
	}
	INT_PTR ok( CMemoryManagerDlg &dialog )
	{
		dialog.OnCmdOK() ;
		return IDOK ;
	}
	INT_PTR cancel( CMemoryManagerDlg &dialog )
	{
		dialog.OnCmdCancel() ;
		return IDCANCEL ;
	}

	//! Puts a saved memory at the top of the model
	memory_pointer add_memory( model_iface_ptr model, const CString &name )
	{
		memory_pointer mem = model->create_memory() ;
		mem->set_location(name) ;
		model->insert_memory(mem) ;
		return mem ;
	}

	std::vector<memory_pointer> memories_in( model_iface_ptr model )
	{
		memory_list &memories = model->get_memories()->get_memories() ;
		return std::vector<memory_pointer>(memories.begin(), memories.end()) ;
	}

	//! A memory window using the old manager, with memories a (top) and b
	struct memory_window_fixture
	{
		app_props::props_ptr props ;
		frame_ptr frame ;
		BOOL old_setting ;
		memory_pointer a, b ;

		memory_window_fixture() :
			props(app_props::get_props()),
			frame(make_frame()),
			old_setting(props->m_gen_props.m_data.m_old_mem_mgr)
		{
			props->m_gen_props.m_data.m_old_mem_mgr = TRUE ;
			frame->m_model->clear() ;
			b = add_memory(frame->m_model, _T("c:\\old_mgr\\b.ftm")) ;
			a = add_memory(frame->m_model, _T("c:\\old_mgr\\a.ftm")) ;
		}
		~memory_window_fixture()
		{
			props->m_gen_props.m_data.m_old_mem_mgr = old_setting ;
			a->set_saved_flag(true) ;
			b->set_saved_flag(true) ;
		}
		void manage( user_actions actions )
		{
			act_as_user(frame->m_old_manager_window, actions) ;
			WindowsMessage message ;
			frame->on_tools_memory_manager(message) ;
		}
	} ;

	//! A glossary window using the old manager, with glossaries a (MAIN) and b
	struct glossary_window_fixture
	{
		CGlossaryWinListenerFake listener ;
		GlossaryWindowFrame gloss ;
		memory_pointer a, b ;

		glossary_window_fixture() : gloss(app_props::props_ptr(new app_props::properties))
		{
			listener.m_props_general.m_data.m_old_mem_mgr = TRUE ;
			gloss.m_listener = &listener ;
			b = add_memory(gloss.get_model(), _T("c:\\old_mgr\\b.fgloss")) ;
			a = add_memory(gloss.get_model(), _T("c:\\old_mgr\\a.fgloss")) ;
			gloss.set_window_title() ;
		}
		~glossary_window_fixture()
		{
			a->set_saved_flag(true) ;
			b->set_saved_flag(true) ;
		}
		void manage( user_actions actions )
		{
			act_as_user(gloss.m_old_manager_window, actions) ;
			gloss.on_tools_memory_manager() ;
		}
	} ;

	INT_PTR move_top_down_and_ok( CMemoryManagerDlg &dialog )
	{
		dialog.swap_memories(0) ;
		return ok(dialog) ;
	}
	INT_PTR move_top_down_and_cancel( CMemoryManagerDlg &dialog )
	{
		dialog.swap_memories(0) ;
		return cancel(dialog) ;
	}
	INT_PTR remove_top_and_ok( CMemoryManagerDlg &dialog )
	{
		dialog.remove_memory_at(0) ;
		return ok(dialog) ;
	}

	BOOST_AUTO_TEST_CASE( memory_window_applies_move_on_ok )
	{
		memory_window_fixture fix ;
		fix.manage(&move_top_down_and_ok) ;
		std::vector<memory_pointer> mems = memories_in(fix.frame->m_model) ;
		BOOST_REQUIRE_EQUAL(2u, mems.size()) ;
		BOOST_CHECK(mems[0] == fix.b) ;
		BOOST_CHECK(mems[1] == fix.a) ;
	}
	BOOST_AUTO_TEST_CASE( memory_window_keeps_order_on_cancel )
	{
		memory_window_fixture fix ;
		fix.manage(&move_top_down_and_cancel) ;
		std::vector<memory_pointer> mems = memories_in(fix.frame->m_model) ;
		BOOST_REQUIRE_EQUAL(2u, mems.size()) ;
		BOOST_CHECK(mems[0] == fix.a) ;
	}
	BOOST_AUTO_TEST_CASE( memory_window_applies_remove_on_ok )
	{
		memory_window_fixture fix ;
		fix.manage(&remove_top_and_ok) ;
		std::vector<memory_pointer> mems = memories_in(fix.frame->m_model) ;
		BOOST_REQUIRE_EQUAL(1u, mems.size()) ;
		BOOST_CHECK(mems[0] == fix.b) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_window_applies_move_on_ok )
	{
		glossary_window_fixture fix ;
		fix.manage(&move_top_down_and_ok) ;
		std::vector<memory_pointer> mems = memories_in(fix.gloss.get_model()) ;
		BOOST_REQUIRE_EQUAL(2u, mems.size()) ;
		BOOST_CHECK(mems[0] == fix.b) ;
		// the title names the MAIN glossary
		BOOST_CHECK(fix.gloss.m_window_title.Find(_T("[b")) >= 0) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_window_applies_remove_on_ok )
	{
		glossary_window_fixture fix ;
		fix.manage(&remove_top_and_ok) ;
		std::vector<memory_pointer> mems = memories_in(fix.gloss.get_model()) ;
		BOOST_REQUIRE_EQUAL(1u, mems.size()) ;
		BOOST_CHECK(mems[0] == fix.b) ;
		BOOST_CHECK(fix.gloss.m_window_title.Find(_T("[b")) >= 0) ;
	}
	// e.g. Word adds one through COM while the dialog is open
	BOOST_AUTO_TEST_CASE( a_memory_loaded_while_the_dialog_is_open_is_kept )
	{
		memory_window_fixture fix ;
		memory_pointer late ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			late = add_memory(fix.frame->m_model, _T("c:\\old_mgr\\late.ftm")) ;
			return move_top_down_and_ok(dialog) ;
		}) ;
		std::vector<memory_pointer> mems = memories_in(fix.frame->m_model) ;
		BOOST_REQUIRE_EQUAL(3u, mems.size()) ;
		BOOST_CHECK(mems[0] == late) ;
		BOOST_CHECK(mems[1] == fix.b) ;
		BOOST_CHECK(mems[2] == fix.a) ;
	}

	CString save_memory_file( TestTempDir &temp, LPCTSTR name )
	{
		memory_local mem(app_props::get_props()) ;
		record_pointer rec(new record_local) ;
		rec->set_source(L"added source") ;
		rec->set_trans(L"added trans") ;
		mem.add_record(rec) ;
		const CString path = temp.path(name) ;
		mem.set_location(path) ;
		mem.save_memory() ;
		return path ;
	}

	BOOST_AUTO_TEST_CASE( memory_window_loads_an_added_memory_on_ok )
	{
		TestTempDir temp ;
		const CString path = save_memory_file(temp, _T("added.ftm")) ;
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			BOOST_CHECK(dialog.load_memory_file(path)) ;
			return ok(dialog) ;
		}) ;
		std::vector<memory_pointer> mems = memories_in(fix.frame->m_model) ;
		BOOST_REQUIRE_EQUAL(3u, mems.size()) ;
		BOOST_CHECK_EQUAL(1u, mems[2]->size()) ;
		BOOST_CHECK(mems[2]->get_is_memory()) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_window_loads_an_added_glossary_on_ok )
	{
		TestTempDir temp ;
		const CString path = save_memory_file(temp, _T("added.fgloss")) ;
		glossary_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			BOOST_CHECK(dialog.load_memory_file(path)) ;
			return ok(dialog) ;
		}) ;
		std::vector<memory_pointer> mems = memories_in(fix.gloss.get_model()) ;
		BOOST_REQUIRE_EQUAL(3u, mems.size()) ;
		BOOST_CHECK(! mems[2]->get_is_memory()) ;
		BOOST_CHECK(mems[2]->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( a_memory_added_then_cancelled_does_not_stay_loaded )
	{
		TestTempDir temp ;
		const CString path = save_memory_file(temp, _T("added.ftm")) ;
		memory_window_fixture fix ;
		std::weak_ptr<memory_pointer::element_type> added ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			BOOST_CHECK(dialog.load_memory_file(path)) ;
			added = dialog.get_memory_at(2) ;
			return cancel(dialog) ;
		}) ;
		BOOST_CHECK_EQUAL(2u, memories_in(fix.frame->m_model).size()) ;
		BOOST_CHECK(added.expired()) ;
	}
	BOOST_AUTO_TEST_CASE( a_removed_memory_is_released )
	{
		memory_window_fixture fix ;
		std::weak_ptr<memory_pointer::element_type> removed = fix.a ;
		fix.manage(&remove_top_and_ok) ;
		fix.a = fix.b ;
		BOOST_CHECK(removed.expired()) ;
	}

	BOOST_AUTO_TEST_CASE( cancel_keeps_the_active_setting )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			// what the check box does when the list is read
			fix.a->set_active_off() ;
			return cancel(dialog) ;
		}) ;
		BOOST_CHECK(fix.a->is_active()) ;
	}

	// removing a modified memory

	struct prompt_fixture : memory_window_fixture
	{
		int prompts ;
		INT_PTR answer ;
		prompt_fixture( INT_PTR answer_to_give ) : prompts(0), answer(answer_to_give)
		{
			a->set_saved_flag(false) ;
			frame->m_old_manager_window.m_prompt_save = [this](const CString &) -> INT_PTR
			{
				++prompts ;
				return answer ;
			} ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( remove_unsaved_no_then_ok_asks_once )
	{
		prompt_fixture fix(IDNO) ;
		fix.manage(&remove_top_and_ok) ;
		BOOST_CHECK_EQUAL(1, fix.prompts) ;
		BOOST_CHECK_EQUAL(1u, memories_in(fix.frame->m_model).size()) ;
	}
	BOOST_AUTO_TEST_CASE( remove_unsaved_no_then_cancel_stays_unsaved )
	{
		prompt_fixture fix(IDNO) ;
		fix.manage([](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			dialog.remove_memory_at(0) ;
			return cancel(dialog) ;
		}) ;
		BOOST_CHECK_EQUAL(2u, memories_in(fix.frame->m_model).size()) ;
		BOOST_CHECK(! fix.a->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( remove_unsaved_cancelled_at_the_prompt_keeps_it )
	{
		prompt_fixture fix(IDCANCEL) ;
		fix.manage(&remove_top_and_ok) ;
		BOOST_CHECK_EQUAL(2u, memories_in(fix.frame->m_model).size()) ;
		BOOST_CHECK(! fix.a->is_saved()) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_save_prompt_says_glossary )
	{
		glossary_window_fixture fix ;
		const CString prompt = fix.gloss.m_old_manager_window.get_save_prompt(fix.a) ;
		BOOST_CHECK(prompt.Find(resource_string(IDS_GLOSSARY)) >= 0) ;
	}
	BOOST_AUTO_TEST_CASE( glossary_manager_adds_fgloss_files )
	{
		glossary_window_fixture fix ;
		BOOST_CHECK_EQUAL(string("fgloss"), string(CStringA(fix.gloss.m_old_manager_window.get_default_ext()))) ;
	}
	BOOST_AUTO_TEST_CASE( memory_manager_adds_ftm_files )
	{
		memory_window_fixture fix ;
		BOOST_CHECK_EQUAL(string("ftm"), string(CStringA(fix.frame->m_old_manager_window.get_default_ext()))) ;
	}

	// Edit Info

	memory_info_fields empty_fields()
	{
		// as the page shows empty values
		memory_info_fields fields ;
		fields[L"field"] = L"Default" ;
		fields[L"source_language"] = L"Default" ;
		fields[L"target_language"] = L"Default" ;
		fields[L"client"] = L"Default" ;
		return fields ;
	}
	//! Edit Info, type `client`, End Edit
	void edit_client( CMemoryManagerDlg &dialog, memory_pointer mem, const wstring &client )
	{
		memory_info_fields edited = empty_fields() ;
		edited[L"client"] = client ;
		dialog.record_info_edit(mem, empty_fields(), edited) ;
	}
	wstring client_of( memory_pointer mem )
	{
		return mem->get_memory_info()->get_client() ;
	}

	BOOST_AUTO_TEST_CASE( edit_info_waits_for_ok )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"QA client") ;
			BOOST_CHECK(client_of(fix.a).empty()) ;
			// but the dialog shows it
			BOOST_CHECK(dialog.get_info_for_item(fix.a).find(L"QA client") != wstring::npos) ;
			return ok(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a) == L"QA client") ;
	}
	BOOST_AUTO_TEST_CASE( edit_info_is_dropped_on_cancel )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"QA client") ;
			return cancel(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a).empty()) ;
		// and reopening shows the real state
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			BOOST_CHECK(dialog.get_info_for_item(fix.a).find(L"QA client") == wstring::npos) ;
			return ok(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a).empty()) ;
	}
	BOOST_AUTO_TEST_CASE( edit_info_twice_keeps_the_last )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"first") ;
			edit_client(dialog, fix.a, L"second") ;
			return ok(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a) == L"second") ;
	}
	BOOST_AUTO_TEST_CASE( edit_info_leaves_unedited_fields_alone )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"QA client") ;
			return ok(dialog) ;
		}) ;
		// not the "Default" that the page shows for an empty value
		BOOST_CHECK(fix.a->get_memory_info()->get_field().empty()) ;
		BOOST_CHECK(fix.b->get_memory_info()->get_field().empty()) ;
		BOOST_CHECK(client_of(fix.b).empty()) ;
	}
	BOOST_AUTO_TEST_CASE( edit_info_of_a_locked_memory_is_refused )
	{
		memory_window_fixture fix ;
		fix.a->set_locked_on() ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"QA client") ;
			BOOST_CHECK(dialog.get_info_for_item(fix.a).find(L"QA client") == wstring::npos) ;
			return ok(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a).empty()) ;
	}
	// Advanced applies at once, so locking after Edit Info must not lose the edit
	BOOST_AUTO_TEST_CASE( edit_info_survives_a_later_lock )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"QA client") ;
			fix.a->set_locked_on() ;
			return ok(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a) == L"QA client") ;
		BOOST_CHECK(fix.a->is_locked()) ;
	}
	BOOST_AUTO_TEST_CASE( edit_info_then_remove_leaves_it_unchanged )
	{
		memory_window_fixture fix ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fix.a, L"QA client") ;
			return remove_top_and_ok(dialog) ;
		}) ;
		BOOST_CHECK(client_of(fix.a).empty()) ;
	}
	// "Yes, save it" saves what the dialog shows
	BOOST_AUTO_TEST_CASE( edit_info_is_saved_when_removing_with_yes )
	{
		TestTempDir temp ;
		prompt_fixture fix(IDYES) ;
		std::shared_ptr<memory_fake> fake(new memory_fake) ;
		fake->set_location(temp.path(_T("fake.ftm"))) ;
		fake->set_saved_flag(false) ;
		fix.frame->m_model->insert_memory(fake) ;
		fix.manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
		{
			edit_client(dialog, fake, L"QA client") ;
			return remove_top_and_ok(dialog) ;
		}) ;
		BOOST_CHECK_EQUAL(1, fix.prompts) ;
		BOOST_CHECK(client_of(fake) == L"QA client") ;
		BOOST_CHECK_EQUAL(2u, memories_in(fix.frame->m_model).size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()


//////////////////////////////////////////////////////////////////////////
// a removed memory stays in the model until OK, and can still be changed (#38)
//////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_SUITE( TestOldMemoryManagerRemoved )

	using namespace mem_engine ;
	using namespace TestOldMemoryManagerApply ;

	//! The top memory has a file; it's removed, then gets an entry before the dialog closes
	struct removed_then_changed : prompt_fixture
	{
		TestTempDir temp ;
		removed_then_changed( bool unsaved, INT_PTR answer_to_give ) : prompt_fixture(answer_to_give)
		{
			a->set_location(temp.path(_T("a.ftm"))) ;
			a->set_saved_flag(! unsaved) ;
		}
		void remove_add_entry_and( bool press_ok )
		{
			manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
			{
				dialog.remove_memory_at(0) ;
				// as Word or the other window does
				record_pointer rec(new record_local) ;
				rec->set_source(L"late source") ;
				rec->set_trans(L"late trans") ;
				frame->m_model->get_first_memory()->add_record(rec) ;
				return press_ok ? ok(dialog) : cancel(dialog) ;
			}) ;
		}
		//! Still loaded, with the entry, and still to be saved
		void check_kept()
		{
			std::vector<memory_pointer> mems = memories_in(frame->m_model) ;
			BOOST_CHECK_EQUAL(2u, mems.size()) ;
			BOOST_CHECK(std::find(mems.begin(), mems.end(), a) != mems.end()) ;
			BOOST_CHECK_EQUAL(1u, a->size()) ;
			BOOST_CHECK(! a->is_saved()) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( saved_when_removed_then_ok )
	{
		removed_then_changed fix(false, IDCANCEL) ;
		fix.remove_add_entry_and(true) ;
		BOOST_CHECK_EQUAL(0, fix.prompts) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( saved_when_removed_then_cancel )
	{
		removed_then_changed fix(false, IDCANCEL) ;
		fix.remove_add_entry_and(false) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( answered_yes_then_ok )
	{
		removed_then_changed fix(true, IDYES) ;
		fix.remove_add_entry_and(true) ;
		BOOST_CHECK_EQUAL(1, fix.prompts) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( answered_yes_then_cancel )
	{
		removed_then_changed fix(true, IDYES) ;
		fix.remove_add_entry_and(false) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( answered_no_then_ok )
	{
		removed_then_changed fix(true, IDNO) ;
		fix.remove_add_entry_and(true) ;
		BOOST_CHECK_EQUAL(1, fix.prompts) ;
		fix.check_kept() ;
	}
	BOOST_AUTO_TEST_CASE( answered_no_then_cancel )
	{
		removed_then_changed fix(true, IDNO) ;
		fix.remove_add_entry_and(false) ;
		fix.check_kept() ;
	}

	//! Edit Info, then Remove with "Yes" to a save that fails
	struct failed_save : prompt_fixture
	{
		TestTempDir temp ;
		CString path ;
		failed_save() : prompt_fixture(IDYES), path(temp.path(_T("a.ftm")))
		{
			// a folder where the file should go
			BOOST_REQUIRE(::CreateDirectory(path, NULL)) ;
			a->set_location(path) ;
			a->set_saved_flag(false) ;
		}
		~failed_save()
		{
			::RemoveDirectory(path) ;
		}
		void edit_fail_and( bool press_ok )
		{
			manage([&](CMemoryManagerDlg &dialog) -> INT_PTR
			{
				edit_client(dialog, a, L"QA client") ;
				BOOST_CHECK_THROW(dialog.remove_memory_at(0), except::CException) ;
				// the edit is still waiting for OK
				BOOST_CHECK(client_of(a).empty()) ;
				return press_ok ? ok(dialog) : cancel(dialog) ;
			}) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( failed_save_then_cancel_drops_edit_info )
	{
		failed_save fix ;
		fix.edit_fail_and(false) ;
		BOOST_CHECK(client_of(fix.a).empty()) ;
	}
	BOOST_AUTO_TEST_CASE( failed_save_then_ok_keeps_edit_info )
	{
		failed_save fix ;
		fix.edit_fail_and(true) ;
		BOOST_CHECK(client_of(fix.a) == L"QA client") ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
