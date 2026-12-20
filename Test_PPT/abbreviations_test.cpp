#include "stdafx.h"
#include "abbreviations.h"
#include "input_device_fake.h"
#include "output_device_fake.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
BOOST_AUTO_TEST_SUITE( AbbreviationsTest )


BOOST_AUTO_TEST_CASE(test_default)
{
	Abbreviations abbrev ;
	std::vector<wstring> tokens ;
	tokens += L"Mr.", L"Mrs.", L"Ms.", L"Dr.", L"e.g.", L"i.e." ;
	FOREACH(wstring token, tokens)
	{
		BOOST_CHECK( abbrev.m_abbreviations.find(token) !=  abbrev.m_abbreviations.end()) ;
	}
	BOOST_CHECK( abbrev.m_abbreviations.find(L"foo") ==  abbrev.m_abbreviations.end()) ;
	BOOST_CHECK( abbrev.m_abbreviations.size() ==  tokens.size()) ;

}
BOOST_AUTO_TEST_CASE(test_load)
{
	Abbreviations abbrev ;
	std::vector<wstring> tokens ;
	tokens += L"butter.", L"bitter." ;
	wstring text = L"butter.\nbitter.\n" ;
	abbrev.load(text) ;
	FOREACH(wstring token, tokens)
	{
		BOOST_CHECK( abbrev.m_abbreviations.find(token) !=  abbrev.m_abbreviations.end()) ;
	}
	BOOST_CHECK( abbrev.m_abbreviations.find(L"Mr.") ==  abbrev.m_abbreviations.end()) ;
	BOOST_CHECK( abbrev.m_abbreviations.size() ==  tokens.size()) ;

}
// #144: the Abbreviations... button opens prefs\abbreviations.txt in a text editor,
// creating it with the default abbreviations first if it doesn't exist.
BOOST_AUTO_TEST_CASE(prepare_creates_missing_file)
{
	OutputDeviceFake *output = new OutputDeviceFake ;
	output_device_ptr output_ptr(output) ;
	InputDeviceFake *input = new InputDeviceFake ;
	input->m_exists = false ;
	input_device_ptr input_ptr(input) ;

	const CString filename = prepare_abbreviations_file(output_ptr, input_ptr) ;

	BOOST_CHECK(filename.Right(30) == _T("\\Felix\\prefs\\abbreviations.txt")) ;
	BOOST_CHECK(std::find(output->m_sensing_variable.begin(), output->m_sensing_variable.end(), string("open")) != output->m_sensing_variable.end()) ;
	BOOST_CHECK(std::find(output->m_sensing_variable.begin(), output->m_sensing_variable.end(), string((LPCSTR)CStringA(filename))) != output->m_sensing_variable.end()) ;
	BOOST_CHECK(std::find(output->m_sensing_variable.begin(), output->m_sensing_variable.end(), string("close")) != output->m_sensing_variable.end()) ;
	BOOST_CHECK(output->m_value == string2wstring(DEFAULT_ABBREVIATIONS_TEXT)) ;
}
BOOST_AUTO_TEST_CASE(prepare_keeps_existing_file)
{
	OutputDeviceFake *output = new OutputDeviceFake ;
	output_device_ptr output_ptr(output) ;
	InputDeviceFake *input = new InputDeviceFake ;
	input->m_exists = true ;
	input_device_ptr input_ptr(input) ;

	const CString filename = prepare_abbreviations_file(output_ptr, input_ptr) ;

	BOOST_CHECK(filename.Right(30) == _T("\\Felix\\prefs\\abbreviations.txt")) ;
	BOOST_CHECK(std::find(output->m_sensing_variable.begin(), output->m_sensing_variable.end(), string("open")) == output->m_sensing_variable.end()) ;
	BOOST_CHECK(output->m_value.empty()) ;
}
BOOST_AUTO_TEST_CASE(default_file_text_matches_default_abbreviations)
{
	Abbreviations defaults ;
	Abbreviations loaded ;
	loaded.m_abbreviations.clear() ;
	loaded.load(string2wstring(DEFAULT_ABBREVIATIONS_TEXT)) ;
	BOOST_CHECK(loaded.m_abbreviations == defaults.m_abbreviations) ;
}
BOOST_AUTO_TEST_SUITE_END()

#endif // #ifdef _DEBUG
