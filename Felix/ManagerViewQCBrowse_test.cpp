#include "stdafx.h"
#include "ManagerViewQCBrowse.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include "felix_model_fake.h"
#include "manager_window_listener_fake.h"
#include "view_interface_fake.h"
#include "record_local.h"

BOOST_AUTO_TEST_SUITE( TestManagerViewQCBrowse )

using namespace mem_engine ;
using namespace mgrview ;
using namespace cpptempl ;

// This sets up and initializes the view class
struct browse_view_setup
{
	ManagerViewQCBrowse view; 
	model_iface_ptr model ;
	ManagerWindowListenerFake listener ;
	view_interface_fake interface_view ;

	browse_view_setup(size_t num=0u) : 
		view(num),
		model(new FelixModelInterfaceFake)
	{
		for (size_t i=0 ; i<=num ; ++i)
		{
			model->add_memory() ;
		}
		listener.m_message = L"foo" ;

		view.set_view(&interface_view) ;
		view.set_mem_model(model) ;
		view.set_gloss_model(model) ;
		view.set_listener(&listener) ;
	}
};

//////////////////////////////////////////////////////////////////////////
// ViewState functions
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_CASE(init)
{
	BOOST_CHECK_NO_THROW(ManagerViewQCBrowse(0u)) ;
}
BOOST_AUTO_TEST_CASE(sets_message_on_content)
{
	browse_view_setup setup(0u) ;

	cpptempl::data_map data ;
	setup.view.set_template_data(data) ;
	BOOST_CHECK(data.has(L"message")) ;
}

// #134: the messages have text from glossaries in them, so they're shown as text
BOOST_AUTO_TEST_CASE(qc_message_is_shown_as_text)
{
	browse_view_setup setup(0u) ;
	record_pointer rec(new record_local) ;
	search_match_ptr match(new search_match(rec)) ;
	match->set_qc_messages(std::vector<wstring>(1, L"Word '<b>bold</b>' & more")) ;
	setup.listener.m_qc_matches.push_back(match) ;

	setup.view.show_content() ;

	const wstring page = setup.interface_view.m_text ;
	BOOST_CHECK(page.find(L"Word '&lt;b>bold&lt;/b>' &amp; more") != wstring::npos) ;
	BOOST_CHECK(page.find(L"Word '<b>") == wstring::npos) ;
}

BOOST_AUTO_TEST_SUITE_END()

#endif // #ifdef UNIT_TEST
