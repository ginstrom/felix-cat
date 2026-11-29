#include "StdAfx.h"
#include "CommonWindowFunctionality.h"
#include "file_dialog.h"
#include "test_temp_dir.h"

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST
BOOST_AUTO_TEST_SUITE( CCommonWindowFunctionalityTest )

BOOST_AUTO_TEST_CASE( get_mousewheel_command_increase )
{
	CString command = get_mousewheel_command(4) ;
	wstring actual = static_cast<LPCWSTR>(command) ;
	wstring expected = L"increaseFont" ;
	BOOST_CHECK_EQUAL(actual, expected) ;
}

BOOST_AUTO_TEST_CASE( get_mousewheel_command_decrease)
{
	CString command = get_mousewheel_command(-4) ;
	wstring actual = static_cast<LPCWSTR>(command) ;
	wstring expected = L"decreaseFont" ;
	BOOST_CHECK_EQUAL(actual, expected) ;
}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #43 (common/Path.h:463): the Save dialog's start folder never calls
// RemoveFileSpec on a path with no directory part.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestFileSaveDialogLastSave )

	string last_save_text(const wstring &last_save)
	{
		file_save_dialog dialog ;
		dialog.set_last_save(last_save) ;
		return string2string(dialog.get_last_save()) ;
	}

	string path_text(const CString &path)
	{
		return string2string(wstring(static_cast<LPCWSTR>(path))) ;
	}

	BOOST_AUTO_TEST_CASE( empty_gives_empty )
	{
		BOOST_CHECK_EQUAL("", last_save_text(L"")) ;
	}

	BOOST_AUTO_TEST_CASE( bare_file_name_gives_empty )
	{
		BOOST_CHECK_EQUAL("", last_save_text(L"New")) ;
	}

	BOOST_AUTO_TEST_CASE( file_path_gives_its_folder )
	{
		TestTempDir temp ;
		const CString file_path = temp.path(_T("sub\\file.ftm")) ;
		BOOST_CHECK_EQUAL(path_text(temp.path(_T("sub"))),
			last_save_text(static_cast<LPCWSTR>(file_path))) ;
	}

	BOOST_AUTO_TEST_CASE( existing_folder_gives_that_folder )
	{
		TestTempDir temp ;
		BOOST_CHECK_EQUAL(path_text(temp.dir()),
			last_save_text(static_cast<LPCWSTR>(temp.dir()))) ;
	}

BOOST_AUTO_TEST_SUITE_END()

//////////////////////////////////////////////////////////////////////////
// #43 (common/Path.h:463): the same for the Open dialog's start folder.
//////////////////////////////////////////////////////////////////////////
BOOST_AUTO_TEST_SUITE( TestFileOpenDialogLastSave )

	string open_last_save_text(const wstring &last_save)
	{
		file_open_dialog dialog ;
		dialog.set_last_save(last_save) ;
		return string2string(dialog.get_last_save()) ;
	}

	string open_path_text(const CString &path)
	{
		return string2string(wstring(static_cast<LPCWSTR>(path))) ;
	}

	BOOST_AUTO_TEST_CASE( empty_gives_empty )
	{
		BOOST_CHECK_EQUAL("", open_last_save_text(L"")) ;
	}

	BOOST_AUTO_TEST_CASE( bare_file_name_gives_empty )
	{
		BOOST_CHECK_EQUAL("", open_last_save_text(L"New")) ;
	}

	BOOST_AUTO_TEST_CASE( file_path_gives_its_folder )
	{
		TestTempDir temp ;
		const CString file_path = temp.path(_T("sub\\file.ftm")) ;
		BOOST_CHECK_EQUAL(open_path_text(temp.path(_T("sub"))),
			open_last_save_text(static_cast<LPCWSTR>(file_path))) ;
	}

	BOOST_AUTO_TEST_CASE( existing_folder_gives_that_folder )
	{
		TestTempDir temp ;
		BOOST_CHECK_EQUAL(open_path_text(temp.dir()),
			open_last_save_text(static_cast<LPCWSTR>(temp.dir()))) ;
	}

BOOST_AUTO_TEST_SUITE_END()
#endif
