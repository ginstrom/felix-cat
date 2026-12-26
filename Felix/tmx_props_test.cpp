#include "StdAfx.h"
#include "tmx_props.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include "TMXReader.h"
#include "TMXWriter.h"
#include "MockListener.h"
#include "input_device_fake.h"
#include "output_device_fake.h"
#include "memory_local.h"
#include "record_local.h"
#include "test_temp_dir.h"
#include "ExtraStringsView.h"

using namespace mem_engine ;
using tmx_props::prop_map ;

// #21: TMX import and export drop props and notes
BOOST_AUTO_TEST_SUITE( TestTmxProps )

	string narrow(const wstring &text)
	{
		return string2string(text) ;
	}
	prop_map read(const wstring &xml)
	{
		prop_map props ;
		tmx_props::read_props(xml, props) ;
		return props ;
	}

	BOOST_AUTO_TEST_CASE( ordinary_type_is_its_own_key )
	{
		BOOST_CHECK_EQUAL("x-QA-custom", narrow(tmx_props::encode_key(L"x-QA-custom"))) ;
		BOOST_CHECK_EQUAL("Txt::Client", narrow(tmx_props::encode_key(L"Txt::Client"))) ;
		BOOST_CHECK(L"\x8A33\x8A9E" == tmx_props::encode_key(L"\x8A33\x8A9E")) ;
	}
	BOOST_AUTO_TEST_CASE( unsafe_characters_are_encoded )
	{
		BOOST_CHECK_EQUAL("x_x0020_y", narrow(tmx_props::encode_key(L"x y"))) ;
		BOOST_CHECK_EQUAL("_x0031_st", narrow(tmx_props::encode_key(L"1st"))) ;
		BOOST_CHECK_EQUAL("_x003C_b_x003E_", narrow(tmx_props::encode_key(L"<b>"))) ;
	}
	// Felix's own fields would be overwritten, or lost in the .ftm file
	BOOST_AUTO_TEST_CASE( reserved_names_are_encoded )
	{
		BOOST_CHECK_EQUAL("_x0069_d", narrow(tmx_props::encode_key(L"id"))) ;
		BOOST_CHECK_EQUAL("_x0043_reator", narrow(tmx_props::encode_key(L"Creator"))) ;
		BOOST_CHECK_EQUAL("_x006E_ote", narrow(tmx_props::encode_key(L"note"))) ;
	}
	BOOST_AUTO_TEST_CASE( keys_decode_to_the_type )
	{
		const wstring types[] = { L"x-QA-custom", L"a b", L"1st", L"id", L"note", L"note.2", L"x.1",
			L"_x0041_", L"a_x0020_b", L"<&\"'>", L"\xD83D\xDE00", L"\x8A33 \x8A9E", L".", L"x." } ;
		for (const wstring &type : types)
		{
			const wstring key = tmx_props::encode_key(type) ;
			BOOST_CHECK_EQUAL(narrow(type), narrow(tmx_props::decode_key(key))) ;
			BOOST_CHECK(key.find_first_of(L" <>&\"'") == wstring::npos) ;
		}
	}

	BOOST_AUTO_TEST_CASE( reads_props_and_notes )
	{
		const prop_map props = read(L"<note>first</note> <prop type=\"x-one\">1</prop><prop xml:lang='en' type = 'x-two'>2</prop>") ;
		BOOST_REQUIRE_EQUAL(3u, props.size()) ;
		BOOST_CHECK_EQUAL("first", narrow(props.at(L"note"))) ;
		BOOST_CHECK_EQUAL("1", narrow(props.at(L"x-one"))) ;
		BOOST_CHECK_EQUAL("2", narrow(props.at(L"x-two"))) ;
	}
	BOOST_AUTO_TEST_CASE( repeated_types_are_numbered )
	{
		const prop_map props = read(L"<note>a</note><note>b</note><note>a</note><note>c</note>") ;
		BOOST_REQUIRE_EQUAL(3u, props.size()) ;
		BOOST_CHECK_EQUAL("a", narrow(props.at(L"note"))) ;
		BOOST_CHECK_EQUAL("b", narrow(props.at(L"note.2"))) ;
		BOOST_CHECK_EQUAL("c", narrow(props.at(L"note.3"))) ;
	}
	BOOST_AUTO_TEST_CASE( values_are_kept_escaped )
	{
		const prop_map props = read(L"<prop type=\"a\">x &lt; y &amp; &#x7A;&apos;</prop>"
			L"<prop type=\"b\"><![CDATA[<b>&amp;]]></prop><prop type=\"c\">&#x1F600; &bogus; & </prop>") ;
		BOOST_CHECK_EQUAL("x &lt; y &amp; z'", narrow(props.at(L"a"))) ;
		BOOST_CHECK_EQUAL("&lt;b&gt;&amp;amp;", narrow(props.at(L"b"))) ;
		BOOST_CHECK(L"\xD83D\xDE00 &amp;bogus; &amp; " == props.at(L"c")) ;
	}
	BOOST_AUTO_TEST_CASE( skips_what_is_not_a_prop )
	{
		BOOST_CHECK(read(L"").empty()) ;
		BOOST_CHECK(read(L"<!-- <note>no</note> --><properties>no</properties><prop type=\"a\"/><prop type=\"a\"></prop><note/>").empty()) ;
	}
	BOOST_AUTO_TEST_CASE( broken_xml_keeps_what_came_first )
	{
		BOOST_CHECK_EQUAL(1u, read(L"<note>a</note><prop type=\"b\">c").size()) ;
		BOOST_CHECK_EQUAL(1u, read(L"<note>a</note><prop type=\"b").size()) ;
		BOOST_CHECK_EQUAL(1u, read(L"<note>a</note><!-- <note>b</note>").size()) ;
		BOOST_CHECK_EQUAL(1u, read(L"<note>a</note><").size()) ;
	}

	BOOST_AUTO_TEST_CASE( writes_props_and_notes )
	{
		prop_map props ;
		props[L"note"] = L"a" ;
		props[L"note.2"] = L"b" ;
		props[L"x_x0020_y"] = L"1 &lt; 2" ;
		BOOST_CHECK_EQUAL("\n <note>a</note>\n <note>b</note>\n <prop type=\"x y\">1 &lt; 2</prop>",
			narrow(tmx_props::write_props(props, L" "))) ;
	}
	// Values edited in Felix are HTML
	BOOST_AUTO_TEST_CASE( writes_html_values_as_valid_xml )
	{
		prop_map props ;
		props[L"a"] = L"x&nbsp;<b>y</b>\x01" ;
		BOOST_CHECK(L"\n<prop type=\"a\">x\x00A0&lt;b&gt;y&lt;/b&gt;</prop>" == tmx_props::write_props(props, L"")) ;
	}
	// Edit Mode adds the items on the page to the record. The memory's name is its path.
	BOOST_AUTO_TEST_CASE( does_not_write_page_items )
	{
		prop_map props ;
		props[L"mem"] = L"C:\\client\\secret.ftm" ;
		props[L"creator"] = L"me" ;
		props[L"refcount"] = L"3" ;
		props[L"modified_by"] = L"me" ;
		props[L"created"] = L"2008" ;
		BOOST_CHECK_EQUAL("", narrow(tmx_props::write_props(props, L""))) ;
	}
	// The dot is part of the name unless the name without the number is there too
	BOOST_AUTO_TEST_CASE( keeps_number_without_the_first_one )
	{
		prop_map props ;
		props[L"version.2"] = L"x" ;
		BOOST_CHECK_EQUAL("\n<prop type=\"version.2\">x</prop>", narrow(tmx_props::write_props(props, L""))) ;
	}

	// The Edit dialog cleans the names of extra strings, even those that weren't changed
	BOOST_AUTO_TEST_CASE( edit_dialog_keeps_keys )
	{
		const wstring keys[] = { L"x-QA-custom", L"Txt::Client", L"note.2", L"x_x0020_y", L"_x0069_d" } ;
		for (const wstring &expected : keys)
		{
			CExtraStringsView view ;
			wstring key ;
			view.eliminate_whitespace_and_punctuation(expected, key) ;
			BOOST_CHECK_EQUAL(narrow(expected), narrow(key)) ;
		}
	}
	BOOST_AUTO_TEST_CASE( edit_dialog_key_does_not_start_with_punctuation )
	{
		CExtraStringsView view ;
		wstring key ;
		view.eliminate_whitespace_and_punctuation(L"-a", key) ;
		BOOST_CHECK_EQUAL("_a", narrow(key)) ;
	}

	// The whole reader, writer and .ftm code

	const wchar_t *HEADER_PROPS = L"<note>About this file</note>"
		L"<prop type=\"RTFFontTable\">{\\fonttbl \r\n{\\f1 \\fmodern\\fprq1 \\fcharset0 Courier New;}\r\n}</prop><prop type=\"x-Project 1\">A &amp; B</prop>" ;

	wstring make_tmx(const wstring &units, const wstring &header_props)
	{
		return L"<?xml version=\"1.0\" ?><tmx version=\"1.4\">"
			L"<header creationtoolversion=\"1.0\" datatype=\"html\" segtype=\"sentence\" adminlang=\"EN-US\" srclang=\"EN-US\" o-tmf=\"abc\" creationtool=\"XYZTool\">"
			+ header_props + L"</header><body>" + units + L"</body></tmx>" ;
	}
	wstring full_tmx()
	{
		return make_tmx(
			L"<tu tuid=\"1\" changedate=\"20200102T030405Z\"><note>Check this</note><prop type=\"x-QA-custom\">one &lt; two</prop>"
			L"<prop type=\"id\">77</prop>"
			L"<tuv xml:lang=\"EN-US\"><prop type=\"x-source\">s</prop><seg>dog</seg></tuv>"
			L"<tuv xml:lang=\"FR-CA\"><note>From the client</note><seg>chien</seg></tuv></tu>"
			L"<tu tuid=\"2\"><tuv xml:lang=\"EN-US\"><seg>cat</seg></tuv><tuv xml:lang=\"FR-CA\"><seg>chat</seg></tuv></tu>",
			HEADER_PROPS) ;
	}
	memory_pointer import(const wstring &tmx)
	{
		CMockListener listener ;
		InputDeviceFake *fake = new InputDeviceFake ;
		fake->set_view(string2string(tmx)) ;
		input_device_ptr input(fake) ;
		memory_pointer mem(new memory_local(app_props::get_props())) ;
		CTMXReader reader(mem, &listener) ;
		reader.load_tmx_memory(_T("C:\\test\\props.tmx"), input) ;
		return mem ;
	}
	wstring export_memory(memory_pointer mem)
	{
		CMockListener listener ;
		CTMXWriter writer(&listener, app_props::get_props(), L"user") ;
		OutputDeviceFake *device = new OutputDeviceFake ;
		writer.m_file = std::shared_ptr<OutputDevice>(device) ;
		writer.set_src_lang(L"en-us") ;
		writer.set_target_lang(L"fr-ca") ;
		writer.write_memory(mem, _T("C:\\test\\props.tmx")) ;
		return device->m_value ;
	}
	record_pointer find_source(memory_pointer mem, const wstring &source)
	{
		for (size_t i = 0 ; i < mem->size() ; ++i)
		{
			if (mem->get_record_at(i)->get_source_plain() == source)
			{
				return mem->get_record_at(i) ;
			}
		}
		BOOST_REQUIRE_MESSAGE(false, "record not found") ;
		return record_pointer() ;
	}
	void check_full(memory_pointer mem)
	{
		BOOST_REQUIRE_EQUAL(2u, mem->size()) ;
		prop_map &props = find_source(mem, L"dog")->get_data_map() ;
		BOOST_CHECK_EQUAL(5u, props.size()) ;
		BOOST_CHECK_EQUAL("Check this", narrow(props[L"note"])) ;
		BOOST_CHECK_EQUAL("From the client", narrow(props[L"note.2"])) ;
		BOOST_CHECK_EQUAL("one &lt; two", narrow(props[L"x-QA-custom"])) ;
		BOOST_CHECK_EQUAL("s", narrow(props[L"x-source"])) ;
		BOOST_CHECK_EQUAL("77", narrow(props[L"_x0069_d"])) ;
		BOOST_CHECK(find_source(mem, L"cat")->get_data_map().empty()) ;

		prop_map header = mem->get_memory_info()->get_extra_strings() ;
		BOOST_CHECK_EQUAL(2u, header.size()) ;
		BOOST_CHECK_EQUAL("About this file", narrow(header[L"note"])) ;
		BOOST_CHECK_EQUAL("A &amp; B", narrow(header[L"x-Project_x0020_1"])) ;
	}
	memory_pointer save_and_load(memory_pointer mem)
	{
		TestTempDir temp ;
		mem->set_location(temp.path(_T("props.ftm"))) ;
		mem->save_memory() ;
		memory_pointer loaded(new memory_local(app_props::get_props())) ;
		loaded->load(temp.path(_T("props.ftm"))) ;
		return loaded ;
	}

	BOOST_AUTO_TEST_CASE( tmx_import )
	{
		check_full(import(full_tmx())) ;
	}
	BOOST_AUTO_TEST_CASE( tmx_import_and_export )
	{
		const wstring tmx = export_memory(import(full_tmx())) ;
		BOOST_CHECK(tmx.find(L"<note>Check this</note>") != wstring::npos) ;
		BOOST_CHECK(tmx.find(L"<prop type=\"x-QA-custom\">one &lt; two</prop>") != wstring::npos) ;
		BOOST_CHECK(tmx.find(L"<prop type=\"id\">77</prop>") != wstring::npos) ;
		BOOST_CHECK(tmx.find(L"<prop type=\"x-Project 1\">A &amp; B</prop>") < tmx.find(L"</header>")) ;
		check_full(import(tmx)) ;
	}
	BOOST_AUTO_TEST_CASE( props_survive_saving_as_ftm )
	{
		memory_pointer loaded = save_and_load(import(full_tmx())) ;
		check_full(loaded) ;
		check_full(import(export_memory(loaded))) ;
	}
	BOOST_AUTO_TEST_CASE( japanese_props_survive_saving_as_ftm )
	{
		const wstring text = L"\x8A33\x8A9E" ;
		memory_pointer loaded = save_and_load(import(make_tmx(
			L"<tu><prop type=\"" + text + L"\">" + text + L"</prop><tuv xml:lang=\"EN-US\"><seg>dog</seg></tuv><tuv xml:lang=\"FR-CA\"><seg>chien</seg></tuv></tu>",
			L"<prop type=\"" + text + L"\">" + text + L"</prop>"))) ;
		BOOST_REQUIRE_EQUAL(1u, loaded->size()) ;
		BOOST_CHECK(text == loaded->get_record_at(0)->get_data_map()[text]) ;
		BOOST_CHECK(text == loaded->get_memory_info()->get_extra_strings()[text]) ;
	}
	// A header with no end tag of its own: the first record's props aren't the file's
	BOOST_AUTO_TEST_CASE( empty_header_has_no_props )
	{
		memory_pointer mem = import(L"<tmx version=\"1.4\"><header creationtool=\"X\" datatype=\"html\" srclang=\"EN-US\"/><body>"
			L"<tu><note>n</note><tuv xml:lang=\"EN-US\"><seg>dog</seg></tuv><tuv xml:lang=\"FR-CA\"><seg>chien</seg></tuv></tu></body></tmx>") ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK_EQUAL("n", narrow(mem->get_record_at(0)->get_data_map()[L"note"])) ;
		BOOST_CHECK(mem->get_memory_info()->get_extra_strings().empty()) ;
	}
	BOOST_AUTO_TEST_CASE( segment_tags_and_other_languages_are_not_props )
	{
		memory_pointer mem = import(make_tmx(
			L"<tu><tuv xml:lang=\"EN-US\"><seg>dog</seg></tuv><tuv xml:lang=\"FR-CA\"><seg>chien &lt;note&gt;x&lt;/note&gt;</seg></tuv></tu>", L"")) ;
		BOOST_REQUIRE_EQUAL(1u, mem->size()) ;
		BOOST_CHECK(mem->get_record_at(0)->get_data_map().empty()) ;
	}
	// A locked memory's header can't be changed
	BOOST_AUTO_TEST_CASE( locked_header_keeps_its_strings )
	{
		memory_pointer mem(new memory_local(app_props::get_props())) ;
		prop_map props ;
		props[L"note"] = L"a" ;
		mem->get_memory_info()->set_extra_strings(props) ;
		mem->set_locked_on() ;
		mem->get_memory_info()->set_extra_strings(prop_map()) ;
		BOOST_CHECK_EQUAL(1u, mem->get_memory_info()->get_extra_strings().size()) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
