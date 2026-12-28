#include "stdafx.h"
#include "ConnectionDlg.h"

#include "dialog_test_utils.h"
#include <boost/test/unit_test.hpp>

#ifdef UNIT_TEST

BOOST_AUTO_TEST_SUITE( TestCConnectionDlg )

	using namespace app_props ;

	props_ptr make_props()
	{
		static app_props::props_ptr props ;
		if (! props)
		{
			props = app_props::props_ptr(new app_props::properties) ;
		}
		return props ;
	}
	BOOST_AUTO_TEST_CASE( IDOK_Message)
	{
		app_props::props_ptr props = make_props(); 
		CConnectionDlg dialog(props) ;
		LRESULT lResult = 1 ;
		dialog.ProcessWindowMessage(NULL, WM_COMMAND, IDOK, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL( 0, (int)lResult) ;
	}
	// message processing
	BOOST_AUTO_TEST_CASE( test_message_ZERO)
	{
		app_props::props_ptr props = make_props(); 
		CConnectionDlg dialog(props) ;
		LRESULT lResult = 1 ;
		BOOL result = dialog.ProcessWindowMessage(NULL, WM_COMMAND, 0, 0, lResult, 0)  ;
		BOOST_CHECK_EQUAL(0u, dialog.m_sensing_variable.size()) ;
		BOOST_CHECK(! result) ;
		BOOST_CHECK_EQUAL(1, lResult) ;
	}

	// #170: shown for errors that aren't about the login, such as an HTTPS
	// address or a server that can't be reached
	BOOST_AUTO_TEST_CASE( connection_hint_does_not_mention_the_login )
	{
		const string hint = string2string(static_cast<LPCWSTR>(resource_string(IDS_CHECK_LOGIN))) ;
		BOOST_CHECK_EQUAL("Check the connection string.", hint) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// #93: the Glossary window's dialog said "Connect to Memory Server", and ticking
// "Login required" was saved at once, so Cancel didn't undo it.
BOOST_AUTO_TEST_SUITE( TestCConnectionDlgLoginAndCaption )

	// Counts the saves instead of writing the preferences file
	struct counting_properties : public app_props::properties
	{
		int saves ;
		counting_properties() : saves(0) {}
		void save_prefs() override { ++saves ; }
	} ;

	// The real dialog, hidden, with "Login required" clicked to `tick`
	struct open_dialog
	{
		std::shared_ptr<counting_properties> props ;
		CConnectionDlg dialog ;
		open_dialog(bool was_ticked, bool tick) : props(new counting_properties), dialog(props)
		{
			props->m_gen_props.set_must_log_in(was_ticked) ;
			BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
			::CheckDlgButton(dialog, IDC_CONN_LOGIN, tick ? BST_CHECKED : BST_UNCHECKED) ;
			::SendMessage(dialog, WM_COMMAND, MAKEWPARAM(IDC_CONN_LOGIN, BN_CLICKED), 0) ;
		}
		~open_dialog()
		{
			if (dialog.IsWindow()) dialog.DestroyWindow() ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( ticking_login_required_then_cancel_saves_nothing )
	{
		open_dialog connect(false, true) ;
		::SendMessage(connect.dialog, WM_COMMAND, IDCANCEL, 0) ;
		BOOST_CHECK(! connect.props->m_gen_props.must_log_in()) ;
		BOOST_CHECK_EQUAL(0, connect.props->saves) ;
	}
	BOOST_AUTO_TEST_CASE( unticking_login_required_then_cancel_saves_nothing )
	{
		open_dialog connect(true, false) ;
		::SendMessage(connect.dialog, WM_COMMAND, IDCANCEL, 0) ;
		BOOST_CHECK(connect.props->m_gen_props.must_log_in()) ;
		BOOST_CHECK_EQUAL(0, connect.props->saves) ;
	}
	BOOST_AUTO_TEST_CASE( ticking_login_required_then_close_box_saves_nothing )
	{
		open_dialog connect(false, true) ;
		::SendMessage(connect.dialog, WM_SYSCOMMAND, SC_CLOSE, 0) ;
		MSG msg ;
		while (::PeekMessage(&msg, connect.dialog, WM_COMMAND, WM_COMMAND, PM_REMOVE))
		{
			::DispatchMessage(&msg) ;
		}
		BOOST_CHECK(! connect.props->m_gen_props.must_log_in()) ;
		BOOST_CHECK_EQUAL(0, connect.props->saves) ;
	}
	BOOST_AUTO_TEST_CASE( login_required_is_saved_on_ok )
	{
		open_dialog connect(false, true) ;
		::SendMessage(connect.dialog, WM_COMMAND, IDOK, 0) ;
		BOOST_CHECK(connect.props->m_gen_props.must_log_in()) ;
		BOOST_CHECK(connect.props->saves > 0) ;
	}
	BOOST_AUTO_TEST_CASE( unticked_login_required_is_saved_on_ok )
	{
		open_dialog connect(true, false) ;
		::SendMessage(connect.dialog, WM_COMMAND, IDOK, 0) ;
		BOOST_CHECK(! connect.props->m_gen_props.must_log_in()) ;
		BOOST_CHECK(connect.props->saves > 0) ;
	}

	// The server turns the connection down, so the dialog stays open
	struct refused_dialog : public CConnectionDlg
	{
		int attempts ;
		refused_dialog(app_props::props_ptr props) : CConnectionDlg(props), attempts(0) {}
		bool connect_to_server() override
		{
			++attempts ;
			return false ;
		}
	} ;

	void check_cancel_after_a_refused_connection(bool was_ticked)
	{
		std::shared_ptr<counting_properties> props(new counting_properties) ;
		props->m_gen_props.set_must_log_in(was_ticked) ;
		refused_dialog dialog(props) ;
		BOOST_REQUIRE(dialog.Create(NULL) != NULL) ;
		::CheckDlgButton(dialog, IDC_CONN_LOGIN, was_ticked ? BST_UNCHECKED : BST_CHECKED) ;

		::SendMessage(dialog, WM_COMMAND, IDOK, 0) ;
		::SendMessage(dialog, WM_COMMAND, IDCANCEL, 0) ;

		BOOST_CHECK_EQUAL(1, dialog.attempts) ;
		BOOST_CHECK_EQUAL(was_ticked, !! props->m_gen_props.must_log_in()) ;
		BOOST_CHECK_EQUAL(0, props->saves) ;
		dialog.DestroyWindow() ;
	}
	BOOST_AUTO_TEST_CASE( ticking_login_required_then_cancel_after_a_refused_connection_saves_nothing )
	{
		check_cancel_after_a_refused_connection(false) ;
	}
	BOOST_AUTO_TEST_CASE( unticking_login_required_then_cancel_after_a_refused_connection_saves_nothing )
	{
		check_cancel_after_a_refused_connection(true) ;
	}

	wstring connect_caption(LPCWSTR dll_name)
	{
		language_dll dll(dll_name) ;
		dialog_from_template dialog(dll.module, IDD_CONNECTION_DLG) ;
		wchar_t text[100] = {0} ;
		::GetWindowTextW(dialog.page, text, 100) ;
		return text ;
	}
	// The same dialog serves the memory and the glossary windows
	BOOST_AUTO_TEST_CASE( english_caption_names_neither )
	{
		BOOST_CHECK(connect_caption(L"EngResource.dll") == L"Connect to Server") ;
	}
	BOOST_AUTO_TEST_CASE( japanese_caption_names_neither )
	{
		// サーバに接続
		BOOST_CHECK(connect_caption(L"JpnResource.dll") == L"\x30B5\x30FC\x30D0\x306B\x63A5\x7D9A") ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
