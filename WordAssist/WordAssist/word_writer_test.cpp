#include "stdafx.h"
#include "word_writer.h"

#ifdef UNIT_TEST
#include <boost/test/unit_test.hpp>
#include <vector>

namespace
{
	struct fake_format
	{
		wstring ascii ;
		wstring far_east ;
		bool bold ;
		bool italic ;

		fake_format() : ascii( L"Aptos" ), far_east( L"+Body Asian" ), bold( false ), italic( false ) {}
	} ;

	struct fake_run
	{
		wstring text ;
		fake_format format ;
	} ;

	//! As Word 16 behaves: an empty name is ignored, and a name for an East Asian
	//! font also changes the East Asian font
	class fake_font : public writer_font
	{
		fake_format &m_format ;
		std::vector< wstring > &m_faces_set ;
		bool m_mixed ;
	public:
		fake_font( fake_format &format, std::vector< wstring > &faces_set, bool mixed = false ) :
			m_format( format ), m_faces_set( faces_set ), m_mixed( mixed ) {}

		bool is_bold_on() { return m_format.bold ; }
		bool is_italic_on() { return m_format.italic ; }
		bool is_underline_on() { return false ; }
		COLORREF get_rgb_color() { return 0 ; }
		wstring get_face() { return m_mixed ? wstring() : m_format.ascii ; }

		font_face_names get_face_names()
		{
			font_face_names names ;
			names.ascii = m_format.ascii ;
			names.far_east = m_format.far_east ;
			names.other = m_format.ascii ;
			return names ;
		}
		void set_face_names( const font_face_names &names )
		{
			m_faces_set.push_back( names.ascii ) ;
			m_format.ascii = names.ascii ;
			m_format.far_east = names.far_east ;
		}

		void put_bold( bool setting ) { m_format.bold = setting ; }
		void put_italic( bool setting ) { m_format.italic = setting ; }
		void put_underline( bool ) {}
		void set_rgb_color( COLORREF ) {}
		void set_v_align( html_processing::VERT_ALIGNMENT ) {}
		void set_face( const wstring &face )
		{
			m_faces_set.push_back( face ) ;
			if ( face.empty() )
			{
				return ;
			}
			m_format.ascii = face ;
			if ( face == L"MS Mincho" )
			{
				m_format.far_east = face ;
			}
		}
	} ;

	//! The text written over a selection; each piece starts with the formatting before it
	class fake_document : public writer_document
	{
	public:
		fake_format cursor ;
		bool mixed_selection ;
		std::vector< fake_run > runs ;
		std::vector< wstring > faces_set ;

		fake_document() : mixed_selection( false ) {}

		writer_font_ptr selection_font()
		{
			return writer_font_ptr( new fake_font( cursor, faces_set, mixed_selection ) ) ;
		}
		void clear_selection() { mixed_selection = false ; }
		void insert_text( const wstring &text )
		{
			fake_run run ;
			run.text = text ;
			run.format = cursor ;
			runs.push_back( run ) ;
		}
		writer_font_ptr inserted_font()
		{
			return writer_font_ptr( new fake_font( runs.back().format, faces_set ) ) ;
		}
		void select_after_inserted() { cursor = runs.back().format ; }
		void select_insert_start() {}
		void type_paragraph() {}
		void type_linebreak() {}

		//! "text{font}" for each piece
		wstring faces() const
		{
			wstring result ;
			for ( const fake_run &run : runs )
			{
				result += run.text + L"{" + run.format.ascii + L"}" ;
			}
			return result ;
		}
	} ;

	typedef std::shared_ptr< fake_document > fake_document_ptr ;

	//! What a Word range points to
	struct fake_com_range
	{
		std::string fail ;	// the call that fails next
		int selected ;
		fake_com_range() : selected( 0 ) {}
	} ;

	struct fake_font_ref {} ;
	writer_font_ptr wrap_word_font( const fake_font_ref & ) { return writer_font_ptr() ; }

	//! Stands in for WordRange: copies share the COM object, and a failed call
	//! drops only the pointer of the wrapper it was made on (WORD_CATCH)
	struct fake_range
	{
		std::shared_ptr< fake_com_range > member ;

		void call( const char *name )
		{
			if ( ! member )
			{
				throw _com_error( E_POINTER ) ;
			}
			if ( member->fail == name )
			{
				member->fail.clear() ;
				member.reset() ;
				throw _com_error( E_FAIL ) ;
			}
		}
		fake_font_ref get_font() { call( "get_font" ) ; return fake_font_ref() ; }
		void collapse_end() { call( "collapse_end" ) ; }
		void put_text( const _bstr_t & ) { call( "put_text" ) ; }
		void select() { call( "select" ) ; ++member->selected ; }
	} ;

	struct fake_word_selection
	{
		std::shared_ptr< fake_com_range > range ;
		fake_word_selection() : range( new fake_com_range ) {}

		fake_range get_range() { fake_range result ; result.member = range ; return result ; }
		void put_text( const wstring & ) {}
		void type_paragraph() {}
		void type_text( const _bstr_t & ) {}
	} ;

	//! The adapter must still be able to select the inserted text, to write it again
	void check_retry_after( const char *failing_call )
	{
		fake_word_selection selection ;
		selection_writer_document< fake_word_selection, fake_range > document( selection ) ;
		document.insert_text( L"text" ) ;
		selection.range->fail = failing_call ;
		if ( std::string( failing_call ) == "get_font" )
		{
			BOOST_CHECK_THROW( document.inserted_font(), _com_error ) ;
		}
		else
		{
			BOOST_CHECK_THROW( document.select_after_inserted(), _com_error ) ;
		}
		const int selected = selection.range->selected ;

		BOOST_CHECK_NO_THROW( document.select_insert_start() ) ;

		BOOST_CHECK_EQUAL( selected + 1, selection.range->selected ) ;
	}
}

BOOST_AUTO_TEST_SUITE( word_writer_test )

	BOOST_AUTO_TEST_CASE( Instantiate )
	{
		WordSelection selection ;
		word_writer writer(selection) ;
		BOOST_CHECK(writer.m_write_font_face) ;
	}

	BOOST_AUTO_TEST_CASE( retry_after_the_font_of_the_inserted_text_fails )
	{
		check_retry_after( "get_font" ) ;
	}
	BOOST_AUTO_TEST_CASE( retry_after_collapsing_the_inserted_text_fails )
	{
		check_retry_after( "collapse_end" ) ;
	}
	BOOST_AUTO_TEST_CASE( retry_after_selecting_past_the_inserted_text_fails )
	{
		check_retry_after( "select" ) ;
	}

	// #101
	BOOST_AUTO_TEST_CASE( text_after_a_font_tag_gets_the_original_font )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"Voici <FONT FACE=\"Courier New\">police</FONT> fin." ) ;

		BOOST_CHECK( document->faces() == L"Voici {Aptos}police{Courier New} fin.{Aptos}" ) ;
	}
	BOOST_AUTO_TEST_CASE( nested_font_tags )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"a<FONT FACE=\"Arial\">b<FONT FACE=\"Courier New\">c</FONT>d<FONT COLOR=\"#ff0000\">e</FONT>f</FONT>g" ) ;

		BOOST_CHECK( document->faces() == L"a{Aptos}b{Arial}c{Courier New}d{Arial}e{Arial}f{Arial}g{Aptos}" ) ;
	}
	BOOST_AUTO_TEST_CASE( two_font_tags )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Arial\">a</FONT>b<FONT FACE=\"Courier New\">c</FONT>d" ) ;

		BOOST_CHECK( document->faces() == L"a{Arial}b{Aptos}c{Courier New}d{Aptos}" ) ;
	}
	BOOST_AUTO_TEST_CASE( translation_that_starts_and_ends_with_a_font_tag )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Arial\">a</FONT> b <FONT FACE=\"Courier New\">c</FONT>" ) ;

		BOOST_CHECK( document->faces() == L"a{Arial} b {Aptos}c{Courier New}" ) ;
	}
	BOOST_AUTO_TEST_CASE( each_translation_restores_its_own_font )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;
		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT>b" ) ;
		document->cursor.ascii = L"Georgia" ;

		writer.write_html( L"<FONT FACE=\"Courier New\">c</FONT>d" ) ;

		BOOST_CHECK( document->faces() == L"a{Courier New}b{Aptos}c{Courier New}d{Georgia}" ) ;
	}
	// Word returns an empty name for a selection in more than one font
	BOOST_AUTO_TEST_CASE( mixed_font_selection )
	{
		fake_document_ptr document( new fake_document ) ;
		document->mixed_selection = true ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Courier New\">police</FONT> fin." ) ;

		BOOST_CHECK( document->faces() == L"police{Courier New} fin.{Aptos}" ) ;
		for ( const wstring &face : document->faces_set )
		{
			BOOST_CHECK( ! face.empty() ) ;
		}
	}
	BOOST_AUTO_TEST_CASE( east_asian_font_is_restored )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"MS Mincho\">a</FONT>b" ) ;

		BOOST_REQUIRE_EQUAL( 2u, document->runs.size() ) ;
		BOOST_CHECK( document->runs[0].format.far_east == L"MS Mincho" ) ;
		BOOST_CHECK( document->runs[1].format.far_east == L"+Body Asian" ) ;
		BOOST_CHECK( document->runs[1].format.ascii == L"Aptos" ) ;
	}
	BOOST_AUTO_TEST_CASE( text_without_a_font_tag_is_left_in_its_font )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"a <B>b</B> <FONT COLOR=\"#ff0000\">c</FONT>" ) ;

		BOOST_CHECK( document->faces_set.empty() ) ;
		BOOST_CHECK( document->faces() == L"a {Aptos}b{Aptos} {Aptos}c{Aptos}" ) ;
		BOOST_CHECK( ! document->runs[0].format.bold ) ;
		BOOST_CHECK( document->runs[1].format.bold ) ;
		BOOST_CHECK( ! document->runs[2].format.bold ) ;
	}
	BOOST_AUTO_TEST_CASE( font_name_not_preserved )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;
		writer.set_write_font_face( FALSE ) ;

		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT>b" ) ;

		BOOST_CHECK( document->faces_set.empty() ) ;
		BOOST_CHECK( document->faces() == L"a{Aptos}b{Aptos}" ) ;
	}
BOOST_AUTO_TEST_SUITE_END()

#endif
