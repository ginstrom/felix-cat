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

// The memory window's rebar for the menu band tests. Felix.exe's manifest asks for
// no common controls version (_EMBEDDED_MANIFEST is not defined), so Felix runs on
// 5.82, as this program does when nothing else is activated.
namespace menu_band_test
{
	// Common controls 6, only for the tests that save and restore a layout: on 5.82
	// CReBarSettings passes a struct size that the rebar refuses, so nothing is
	// saved or restored there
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

	const int TOOLBAR_BUTTONS = 10 ;

	// The memory window's rebar, menu and toolbar in a window off the screen, made
	// as MemoryWindowFrame::create_toolbar makes them
	struct menu_rig
	{
		std::shared_ptr<common_controls_6> controls ;
		frame_ptr frame ;
		HWND window ;
		CReBarCtrl rebar ;
		CToolBarCtrl toolbar ;

		menu_rig(WORD language, int width, bool toolbar_on_new_row = false, bool version_6 = false) :
			controls(version_6 ? new common_controls_6 : NULL),
			frame(make_frame()),
			window(::CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP | WS_VISIBLE, -4000, -4000, width, 300, NULL, NULL, NULL, NULL))
		{
			BOOST_REQUIRE(window != NULL) ;
			frame->set_module_library(language) ;
			frame->m_CmdBar.Create(window, CWindow::rcDefault, NULL, ATL_SIMPLE_CMDBAR_PANE_STYLE) ;
			BOOST_REQUIRE(frame->m_CmdBar.AttachMenu(load_menu())) ;

			frame->m_hWndToolBar = MemoryWindowFrame::CreateSimpleReBarCtrl(window, ATL_SIMPLE_REBAR_NOBORDER_STYLE) ;
			BOOST_REQUIRE(frame->m_hWndToolBar != NULL) ;
			rebar = frame->m_hWndToolBar ;
			frame->AddSimpleReBarBand(frame->m_CmdBar) ;

			toolbar.Create(window, CWindow::rcDefault, NULL, ATL_SIMPLE_TOOLBAR_PANE_STYLE) ;
			toolbar.SetButtonStructSize() ;
			for (int i = 0 ; i < TOOLBAR_BUTTONS ; ++i)
			{
				TBBUTTON button = { 0, ID_FILE_NEW + i, TBSTATE_ENABLED, BTNS_BUTTON } ;
				toolbar.AddButtons(1, &button) ;
			}
			frame->AddSimpleReBarBand(toolbar, NULL, toolbar_on_new_row) ;
			frame->SizeSimpleReBarBands() ;	// adds the borders, as Felix does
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
		void switch_language(WORD language)
		{
			frame->set_module_library(language) ;
			frame->replace_menu(load_menu()) ;
		}

		int menu_index() { return rebar.IdToIndex(ATL_IDW_BAND_FIRST) ; }
		int toolbar_index() { return rebar.IdToIndex(ATL_IDW_BAND_FIRST + 1) ; }
		int borders(int band)
		{
			RECT edges = {0} ;
			::SendMessage(rebar, RB_GETBANDBORDERS, band, reinterpret_cast<LPARAM>(&edges)) ;
			return edges.left + edges.right ;
		}
		// The width the rebar gives what is in a band
		int room(int band)
		{
			RECT rect = {0} ;
			BOOST_REQUIRE(rebar.GetRect(band, &rect)) ;
			return rect.right - rect.left - borders(band) ;
		}
		int menus_need()
		{
			RECT last = {0} ;
			frame->m_CmdBar.GetItemRect(frame->m_CmdBar.GetButtonCount() - 1, &last) ;
			return last.right ;
		}
		int toolbar_needs()
		{
			RECT last = {0} ;
			toolbar.GetItemRect(toolbar.GetButtonCount() - 1, &last) ;
			return last.right ;
		}
		void set_band_width(int band, int width)
		{
			REBARBANDINFO info = { RunTimeHelper::SizeOf_REBARBANDINFO() } ;
			info.fMask = RBBIM_SIZE ;
			info.cx = width ;
			::SendMessage(rebar, RB_SETBANDINFO, band, reinterpret_cast<LPARAM>(&info)) ;
		}
		REBARBANDINFO band_info(int band)
		{
			REBARBANDINFO info = { RunTimeHelper::SizeOf_REBARBANDINFO() } ;
			info.fMask = RBBIM_SIZE | RBBIM_STYLE | RBBIM_CHILDSIZE ;
			BOOST_REQUIRE(::SendMessage(rebar, RB_GETBANDINFO, band, reinterpret_cast<LPARAM>(&info))) ;
			return info ;
		}
		void start_new_row(int band)
		{
			REBARBANDINFO info = band_info(band) ;
			info.fMask = RBBIM_STYLE ;
			info.fStyle |= RBBS_BREAK ;
			BOOST_REQUIRE(::SendMessage(rebar, RB_SETBANDINFO, band, reinterpret_cast<LPARAM>(&info))) ;
		}
		void set_window_width(int width)
		{
			BOOST_REQUIRE(::SetWindowPos(window, NULL, 0, 0, width, 300, SWP_NOMOVE | SWP_NOZORDER)) ;
			rebar.SendMessage(WM_SIZE, 0, 0) ;	// the rebar follows its parent
			RECT client = {0} ;
			rebar.GetClientRect(&client) ;
			BOOST_REQUIRE(client.right <= width) ;
		}
		// Whether the rebar takes the struct size CReBarSettings passes
		bool layouts_can_be_saved()
		{
			REBARBANDINFO info = { sizeof(info) } ;
			info.fMask = RBBIM_SIZE ;
			return !! ::SendMessage(rebar, RB_GETBANDINFO, 0, reinterpret_cast<LPARAM>(&info)) ;
		}
		// Where the bands are, and what would be saved for them
		std::string layout()
		{
			std::stringstream out ;
			for (UINT i = 0 ; i < rebar.GetBandCount() ; ++i)
			{
				REBARBANDINFO info = { RunTimeHelper::SizeOf_REBARBANDINFO() } ;
				info.fMask = RBBIM_ID | RBBIM_SIZE | RBBIM_STYLE ;
				rebar.GetBandInfo(i, &info) ;
				RECT rect = {0} ;
				rebar.GetRect(i, &rect) ;
				out << "[" << info.wID - ATL_IDW_BAND_FIRST << " cx=" << info.cx
					<< ((info.fStyle & RBBS_BREAK) ? " break" : "")
					<< " at " << rect.left << "," << rect.top << " to " << rect.right << "]" ;
			}
			return out.str() ;
		}
		// The rebar shows the menus that fit in the menu band, and puts the rest
		// behind the overflow button
		void check_all_menus_show()
		{
			BOOST_REQUIRE_EQUAL(6, frame->m_CmdBar.GetButtonCount()) ;
			const int has = room(menu_index()) ;
			BOOST_CHECK_MESSAGE(menus_need() <= has, "menus need " << menus_need() << " pixels, the band has " << has) ;
		}
		// The toolbar has all it needs, or all that the menus leave on their row
		void check_toolbar_keeps_its_room()
		{
			RECT whole = {0} ;
			rebar.GetClientRect(&whole) ;
			// the rebar keeps some pixels before and between the bands
			int gaps = whole.right ;
			for (UINT i = 0 ; i < rebar.GetBandCount() ; ++i)
			{
				RECT rect = {0} ;
				rebar.GetRect(i, &rect) ;
				gaps -= rect.right - rect.left ;
			}
			const int left = whole.right - gaps - menus_need() - borders(menu_index()) - borders(toolbar_index()) ;
			const int expected = (std::min)(toolbar_needs(), left) ;
			const int has = room(toolbar_index()) ;
			BOOST_CHECK_MESSAGE(expected <= has, "the toolbar should have " << expected << " pixels, it has " << has) ;
		}
		void check_both()
		{
			check_all_menus_show() ;
			check_toolbar_keeps_its_room() ;
		}
	} ;

	typedef HANDLE (WINAPI *set_awareness_type)(HANDLE) ;

	// Runs `test` with a narrow and a wide window, at 96 DPI and at the system's
	template <class Test>
	void at_each_size(Test test)
	{
		set_awareness_type set_awareness = reinterpret_cast<set_awareness_type>(
			::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext")) ;
		BOOST_REQUIRE(set_awareness != NULL) ;
		const int widths[] = { 700, 1200 } ;
		for (int c = 0 ; c < 2 ; ++c)
		{
			const HANDLE before = set_awareness(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-1 - c))) ;
			for (int w = 0 ; w < 2 ; ++w)
			{
				BOOST_TEST_MESSAGE("context " << c << ", width " << widths[w]) ;
				test(widths[w]) ;
			}
			set_awareness(before) ;
		}
	}

}

// #164: in Japanese the memory window's menu band kept the width of the English
// menu, so Tools and Help were only in its overflow.
BOOST_AUTO_TEST_SUITE( TestMenuBand )

	using namespace menu_band_test ;

	BOOST_AUTO_TEST_CASE( english_menus_show )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.check_both() ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( all_menus_show_after_switching_to_japanese )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.switch_language(LANG_JAPANESE) ;
			rig.check_both() ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( a_layout_that_fits_is_left_as_it_is_however_often_fitted )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			const std::string before = rig.layout() ;
			rig.frame->fit_menu_band() ;
			BOOST_CHECK_EQUAL(before, rig.layout()) ;
			rig.frame->fit_menu_band() ;
			BOOST_CHECK_EQUAL(before, rig.layout()) ;
			rig.check_both() ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( switching_back_to_english_leaves_the_toolbar_its_room )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.switch_language(LANG_JAPANESE) ;
			const std::string japanese = rig.layout() ;
			rig.switch_language(LANG_ENGLISH) ;
			BOOST_CHECK_EQUAL(japanese, rig.layout()) ;
			rig.check_all_menus_show() ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( a_menu_band_the_user_widened_is_left_alone )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.set_band_width(rig.menu_index(), width - 100) ;
			const std::string widened = rig.layout() ;
			rig.frame->fit_menu_band() ;
			BOOST_CHECK_EQUAL(widened, rig.layout()) ;
		}) ;
	}
	// too narrow for the menus whatever is done, so the saved width is kept
	BOOST_AUTO_TEST_CASE( a_window_narrower_than_the_menus_does_not_narrow_the_menu_band )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.set_band_width(rig.menu_index(), 600) ;
			rig.set_window_width(200) ;
			const std::string narrow = rig.layout() ;
			rig.frame->fit_menu_band() ;
			BOOST_CHECK_EQUAL(narrow, rig.layout()) ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( all_menus_show_with_the_menus_after_the_toolbar )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.rebar.MoveBand(rig.menu_index(), 1) ;
			rig.switch_language(LANG_JAPANESE) ;
			rig.check_both() ;
		}) ;
	}
	// The menus are on the row below the toolbar: narrowing it gives them nothing
	BOOST_AUTO_TEST_CASE( a_toolbar_on_the_row_above_the_menus_is_not_narrowed )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_JAPANESE, width) ;
			rig.rebar.MoveBand(rig.menu_index(), 1) ;
			rig.start_new_row(rig.menu_index()) ;
			rig.set_window_width(200) ;
			rig.set_band_width(rig.menu_index(), 100) ;	// as for a narrower menu
			const UINT toolbar_width = rig.band_info(rig.toolbar_index()).cx ;
			rig.frame->fit_menu_band() ;
			BOOST_CHECK_EQUAL(toolbar_width, rig.band_info(rig.toolbar_index()).cx) ;
		}) ;
	}
	// The window is too narrow for both: the toolbar gives up no more than its
	// minimum, however much the menus still lack
	BOOST_AUTO_TEST_CASE( a_toolbar_before_the_menus_is_not_narrowed_past_its_minimum )
	{
		at_each_size([](int width)
		{
			const int toolbar_widths[] = { 60, 250 } ;
			for (int i = 0 ; i < 2 ; ++i)
			{
				menu_rig rig(LANG_JAPANESE, width) ;
				rig.rebar.MoveBand(rig.menu_index(), 1) ;
				rig.set_band_width(rig.toolbar_index(), toolbar_widths[i]) ;
				rig.set_window_width(200) ;
				rig.set_band_width(rig.menu_index(), 100) ;	// as for a narrower menu
				const REBARBANDINFO before = rig.band_info(rig.toolbar_index()) ;

				rig.frame->fit_menu_band() ;

				const UINT after = rig.band_info(rig.toolbar_index()).cx ;
				const UINT minimum = before.cxMinChild + rig.borders(rig.toolbar_index()) ;
				BOOST_CHECK_MESSAGE(after <= before.cx && after >= (std::min)(minimum, before.cx),
					"toolbar width " << before.cx << " became " << after << ", minimum " << minimum) ;
			}
		}) ;
	}
	BOOST_AUTO_TEST_CASE( a_toolbar_on_its_own_row_is_left_alone )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_JAPANESE, width, true) ;
			const std::string two_rows = rig.layout() ;
			rig.frame->fit_menu_band() ;
			BOOST_CHECK_EQUAL(two_rows, rig.layout()) ;
			BOOST_CHECK_EQUAL(2u, static_cast<UINT>(::SendMessage(rig.rebar, RB_GETROWCOUNT, 0, 0))) ;
			rig.check_both() ;
		}) ;
	}
	// View > Toolbar was off at start, then turned on
	BOOST_AUTO_TEST_CASE( all_menus_show_when_a_hidden_toolbar_is_shown_after_switching )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width) ;
			rig.frame->show_toolbar_band(false) ;
			rig.switch_language(LANG_JAPANESE) ;
			rig.check_all_menus_show() ;

			rig.frame->show_toolbar_band(true) ;
			rig.check_both() ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( the_rebar_is_the_one_felix_runs_on )
	{
		menu_rig rig(LANG_ENGLISH, 700) ;
		BOOST_CHECK(! rig.layouts_can_be_saved()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

// Fitting the menu band to a restored layout, which only common controls 6 gives
BOOST_AUTO_TEST_SUITE( TestMenuBandSavedLayout )

	using namespace menu_band_test ;

	// Starting in Japanese with the width saved by an English session
	BOOST_AUTO_TEST_CASE( all_menus_show_after_restoring_an_english_width )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_ENGLISH, width, false, true) ;
			CReBarSettings english ;
			english.GetFrom(rig.rebar) ;
			BOOST_REQUIRE(english.m_pBands[0].cx > 0) ;

			rig.switch_language(LANG_JAPANESE) ;
			rig.frame->apply_rebar_settings(english) ;
			rig.check_both() ;
		}) ;
	}
	BOOST_AUTO_TEST_CASE( all_menus_show_after_restoring_a_zero_width )
	{
		at_each_size([](int width)
		{
			menu_rig rig(LANG_JAPANESE, width, false, true) ;
			CReBarSettings saved ;
			saved.GetFrom(rig.rebar) ;
			saved.m_pBands[0].cx = 0 ;
			saved.m_pBands[1].cx = 0 ;

			rig.frame->apply_rebar_settings(saved) ;
			// the toolbar's width is as the rebar makes it from nothing
			rig.check_all_menus_show() ;
		}) ;
	}
	// Exit saves the layout and the next start restores it, twice over
	BOOST_AUTO_TEST_CASE( a_saved_layout_stays_over_two_starts )
	{
		at_each_size([](int width)
		{
			const WORD languages[] = { LANG_ENGLISH, LANG_JAPANESE } ;
			for (int l = 0 ; l < 2 ; ++l)
			{
				CReBarSettings saved ;
				std::string first ;
				{
					menu_rig rig(languages[l], width, false, true) ;
					saved.GetFrom(rig.rebar) ;
					first = rig.layout() ;
				}
				for (int start = 0 ; start < 2 ; ++start)
				{
					menu_rig rig(languages[l], width, false, true) ;
					rig.frame->apply_rebar_settings(saved) ;
					BOOST_CHECK_EQUAL(first, rig.layout()) ;
					rig.check_both() ;
					delete [] saved.m_pBands ;
					saved.m_pBands = NULL ;
					saved.GetFrom(rig.rebar) ;
				}
			}
		}) ;
	}
	BOOST_AUTO_TEST_CASE( the_rebar_here_saves_layouts )
	{
		menu_rig rig(LANG_ENGLISH, 700, false, true) ;
		BOOST_CHECK(rig.layouts_can_be_saved()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif