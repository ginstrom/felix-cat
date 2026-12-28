#include "stdafx.h"
#include "RegSettings.h"

#ifdef UNIT_TEST

#include "felix_factory.h"
#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE( TestRegSettings )

	BOOST_AUTO_TEST_CASE(TestCWindowPlacement)
	{
		CWindowPlacement placement ;
		BOOST_CHECK_EQUAL(placement.ptMinPosition.y, 0) ;
		BOOST_CHECK_EQUAL(placement.ptMaxPosition.x, 0) ;
		BOOST_CHECK(placement.showCmd == SW_SHOWNORMAL) ;
	}
	BOOST_AUTO_TEST_CASE(TestCWindowSettings)
	{
		CWindowSettings settings ;
		BOOST_CHECK_EQUAL(settings.m_WindowPlacement.ptMinPosition.x, 0) ;
		BOOST_CHECK_EQUAL(settings.m_WindowPlacement.ptMaxPosition.y, 0) ;
		BOOST_CHECK(settings.m_WindowPlacement.showCmd == SW_SHOWNORMAL) ;
	}
	BOOST_AUTO_TEST_CASE(TestCReBarSettings)
	{
		CReBarSettings settings ;
		BOOST_CHECK(settings.m_cbBandCount == 0) ;
		BOOST_CHECK(settings.m_pBands == NULL) ;
	}
BOOST_AUTO_TEST_SUITE_END()

// #164: in Japanese the memory window's menu band kept the width of the English
// menu, so Tools and Help were only in its overflow.
BOOST_AUTO_TEST_SUITE( TestMenuBand )

	// Common controls 6, which Felix loads through its manifest and this program doesn't
	struct common_controls_6
	{
		HANDLE context ;
		ULONG_PTR cookie ;
		common_controls_6() : context(INVALID_HANDLE_VALUE), cookie(0)
		{
			wchar_t shell[MAX_PATH] = {0} ;
			::GetSystemDirectoryW(shell, MAX_PATH) ;
			::PathAppendW(shell, L"shell32.dll") ;
			ACTCTXW act = { sizeof(act) } ;
			act.dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID ;
			act.lpSource = shell ;
			act.lpResourceName = MAKEINTRESOURCEW(124) ;
			context = ::CreateActCtxW(&act) ;
			BOOST_REQUIRE(context != INVALID_HANDLE_VALUE) ;
			BOOST_REQUIRE(::ActivateActCtx(context, &cookie)) ;
			typedef BOOL (WINAPI *init_type)(const INITCOMMONCONTROLSEX *) ;
			init_type init = reinterpret_cast<init_type>(
				::GetProcAddress(::LoadLibraryW(L"comctl32.dll"), "InitCommonControlsEx")) ;
			INITCOMMONCONTROLSEX classes = { sizeof(classes), ICC_COOL_CLASSES | ICC_BAR_CLASSES } ;
			BOOST_REQUIRE(init(&classes)) ;
		}
		~common_controls_6()
		{
			::DeactivateActCtx(0, cookie) ;
			::ReleaseActCtx(context) ;
		}
	} ;

	// The memory window's rebar, menu and toolbar in a window off the screen, made as
	// MemoryWindowFrame::create_toolbar makes them
	struct menu_rig
	{
		common_controls_6 controls ;
		frame_ptr frame ;
		HWND window ;
		CToolBarCtrl toolbar ;

		explicit menu_rig(WORD language) : frame(make_frame()),
			window(::CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP | WS_VISIBLE, -2000, -2000, 1200, 300, NULL, NULL, NULL, NULL))
		{
			BOOST_REQUIRE(window != NULL) ;
			frame->set_module_library(language) ;
			frame->m_CmdBar.Create(window, CWindow::rcDefault, NULL, ATL_SIMPLE_CMDBAR_PANE_STYLE) ;
			BOOST_REQUIRE(frame->m_CmdBar.AttachMenu(load_menu())) ;

			frame->m_hWndToolBar = MemoryWindowFrame::CreateSimpleReBarCtrl(window, ATL_SIMPLE_REBAR_NOBORDER_STYLE) ;
			BOOST_REQUIRE(frame->m_hWndToolBar != NULL) ;
			frame->AddSimpleReBarBand(frame->m_CmdBar) ;

			toolbar.Create(window, CWindow::rcDefault, NULL, ATL_SIMPLE_TOOLBAR_PANE_STYLE) ;
			toolbar.SetButtonStructSize() ;
			TBBUTTON button = { 0, ID_FILE_NEW, TBSTATE_ENABLED, BTNS_BUTTON } ;
			toolbar.AddButtons(1, &button) ;
			frame->AddSimpleReBarBand(toolbar, NULL, FALSE) ;
			// As in Felix, the menu band is as wide as the menu it was made with,
			// and the toolbar band after it has the rest of the row
			RECT last = {0} ;
			frame->m_CmdBar.GetItemRect(frame->m_CmdBar.GetButtonCount() - 1, &last) ;
			RECT borders = {0} ;
			::SendMessage(frame->m_hWndToolBar, RB_GETBANDBORDERS, 0, reinterpret_cast<LPARAM>(&borders)) ;
			REBARBANDINFO info = { RunTimeHelper::SizeOf_REBARBANDINFO() } ;
			info.fMask = RBBIM_IDEALSIZE ;
			info.cxIdeal = last.right + borders.left + borders.right ;
			::SendMessage(frame->m_hWndToolBar, RB_SETBANDINFO, 0, reinterpret_cast<LPARAM>(&info)) ;
			::SendMessage(frame->m_hWndToolBar, RB_MAXIMIZEBAND, 1, FALSE) ;	// the menu band at its smallest
			::SendMessage(frame->m_hWndToolBar, RB_MAXIMIZEBAND, 0, TRUE) ;	// then at its ideal
			BOOST_REQUIRE_EQUAL(1, static_cast<int>(::SendMessage(frame->m_hWndToolBar, RB_GETROWCOUNT, 0, 0))) ;
		}
		// The width the rebar gives the menus in the menu band
		int menu_room()
		{
			CReBarCtrl rebar = frame->m_hWndToolBar ;
			const int index = rebar.IdToIndex(ATL_IDW_BAND_FIRST) ;
			RECT band = {0} ;
			RECT borders = {0} ;
			BOOST_REQUIRE(rebar.GetRect(index, &band)) ;
			::SendMessage(rebar, RB_GETBANDBORDERS, index, reinterpret_cast<LPARAM>(&borders)) ;
			return band.right - band.left - borders.left - borders.right ;
		}
		~menu_rig()
		{
			::DestroyWindow(window) ;
			frame->m_hWndToolBar = NULL ;
			frame->set_module_library(LANG_ENGLISH) ;
		}
		HMENU load_menu()
		{
			return ::LoadMenu(_Module.GetResourceInstance(), MAKEINTRESOURCE(IDR_MAINFRAME)) ;
		}
		void switch_to_japanese()
		{
			frame->set_module_library(LANG_JAPANESE) ;
			frame->replace_menu(load_menu()) ;
		}
		// The rebar shows the menus that fit in the menu band, and puts the rest
		// behind the overflow button
		void check_all_menus_show()
		{
			BOOST_REQUIRE_EQUAL(6, frame->m_CmdBar.GetButtonCount()) ;
			RECT last = {0} ;
			frame->m_CmdBar.GetItemRect(5, &last) ;
			const int room = menu_room() ;
			BOOST_CHECK_MESSAGE(last.right <= room, "menus need " << last.right << " pixels, the band has " << room) ;
		}
	} ;

	BOOST_AUTO_TEST_CASE( english_menus_show )
	{
		menu_rig rig(LANG_ENGLISH) ;
		rig.check_all_menus_show() ;
	}
	BOOST_AUTO_TEST_CASE( all_menus_show_after_switching_to_japanese )
	{
		menu_rig rig(LANG_ENGLISH) ;
		rig.switch_to_japanese() ;
		rig.check_all_menus_show() ;
	}
	// Starting in Japanese with the width saved by an English session
	BOOST_AUTO_TEST_CASE( all_menus_show_after_restoring_an_english_width )
	{
		menu_rig rig(LANG_ENGLISH) ;
		CReBarCtrl rebar = rig.frame->m_hWndToolBar ;
		CReBarSettings english ;
		english.GetFrom(rebar) ;
		BOOST_REQUIRE(english.m_pBands[0].cx > 0) ;

		rig.switch_to_japanese() ;
		rig.frame->apply_rebar_settings(english) ;
		rig.check_all_menus_show() ;
	}
	BOOST_AUTO_TEST_CASE( all_menus_show_after_restoring_a_zero_width )
	{
		menu_rig rig(LANG_JAPANESE) ;
		CReBarCtrl rebar = rig.frame->m_hWndToolBar ;
		CReBarSettings saved ;
		saved.GetFrom(rebar) ;
		saved.m_pBands[0].cx = 0 ;
		saved.m_pBands[1].cx = 0 ;

		rig.frame->apply_rebar_settings(saved) ;
		rig.check_all_menus_show() ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif