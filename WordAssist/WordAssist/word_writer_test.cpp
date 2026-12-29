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

	//! The call that fails next, once
	struct fake_failure
	{
		std::string call ;

		void check( const char *name )
		{
			if ( call == name )
			{
				call.clear() ;
				throw _com_error( E_FAIL ) ;
			}
		}
	} ;

	//! As Word 16 behaves: an empty name is ignored, and a name for an East Asian
	//! font also changes the East Asian font
	class fake_font : public writer_font
	{
		fake_format &m_format ;
		std::vector< wstring > &m_faces_set ;
		fake_failure &m_failure ;
		bool m_mixed ;
	public:
		fake_font( fake_format &format, std::vector< wstring > &faces_set, fake_failure &failure, bool mixed = false ) :
			m_format( format ), m_faces_set( faces_set ), m_failure( failure ), m_mixed( mixed ) {}

		bool is_bold_on() { return m_format.bold ; }
		bool is_italic_on() { return m_format.italic ; }
		bool is_underline_on() { return false ; }
		COLORREF get_rgb_color() { return 0 ; }
		wstring get_face() { return m_mixed ? wstring() : m_format.ascii ; }

		font_face_names get_face_names()
		{
			m_failure.check( "get_face_names" ) ;
			font_face_names names ;
			// the Word adapter returns empty names when it can't read them
			if ( m_failure.call == "empty_names" )
			{
				return names ;
			}
			names.ascii = m_format.ascii ;
			names.far_east = m_format.far_east ;
			names.other = m_format.ascii ;
			return names ;
		}
		void set_face_names( const font_face_names &names )
		{
			m_failure.check( "set_face_names" ) ;
			m_faces_set.push_back( names.ascii ) ;
			if ( ! names.ascii.empty() ) m_format.ascii = names.ascii ;
			if ( ! names.far_east.empty() ) m_format.far_east = names.far_east ;
		}

		void put_bold( bool setting ) { m_failure.check( "put_bold" ) ; m_format.bold = setting ; }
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
		//! What text in a new paragraph gets: its style's format
		fake_format after_enter ;
		fake_failure failure ;
		int selected_run ;

		fake_document() : mixed_selection( false ), selected_run( -1 ) {}

		writer_font_ptr selection_font()
		{
			return writer_font_ptr( new fake_font( cursor, faces_set, failure, mixed_selection ) ) ;
		}
		void clear_selection()
		{
			mixed_selection = false ;
			if ( selected_run >= 0 )
			{
				runs.erase( runs.begin() + selected_run ) ;
				selected_run = -1 ;
			}
		}
		void insert_text( const wstring &text )
		{
			fake_run run ;
			run.text = text ;
			run.format = cursor ;
			runs.push_back( run ) ;
		}
		writer_font_ptr inserted_font()
		{
			failure.check( "inserted_font" ) ;
			return writer_font_ptr( new fake_font( runs.back().format, faces_set, failure ) ) ;
		}
		// Not covered: in Word, if Select fails after Collapse has succeeded, the
		// retry selects the point after the text and writes the piece twice, as in
		// 3.1.2. This fake fails before anything is collapsed.
		void select_after_inserted()
		{
			failure.check( "select_after_inserted" ) ;
			cursor = runs.back().format ;
		}
		void select_insert_start() { selected_run = static_cast< int >( runs.size() ) - 1 ; }
		// As Word 16 behaves: a font set on the text doesn't follow into the new paragraph
		void type_paragraph() { cursor = after_enter ; }
		void type_linebreak() {}

		wstring text() const
		{
			wstring result ;
			for ( const fake_run &run : runs )
			{
				result += run.text ;
			}
			return result ;
		}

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

	//! The names of MSWord::_Font that word_writer handles
	struct fake_com_font
	{
		_bstr_t NameAscii ;
		_bstr_t NameFarEast ;
		_bstr_t NameOther ;
		_bstr_t NameBi ;

		//! What Word 16 does when Name is set to a Latin font such as Courier New
		void set_name( const _bstr_t &name ) { NameAscii = NameOther = NameBi = name ; }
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
	// A call that fails after a piece is inserted: the piece is written again as
	// plain text, in its place, and the rest of the translation follows
	BOOST_AUTO_TEST_CASE( text_is_written_once_when_a_call_after_the_insert_fails )
	{
		for ( const char *call : { "inserted_font", "put_bold", "select_after_inserted" } )
		{
			fake_document_ptr document( new fake_document ) ;
			word_writer writer( document ) ;
			document->failure.call = call ;

			writer.write_html( L"Voici <FONT FACE=\"Courier New\">police</FONT> fin." ) ;

			BOOST_CHECK_MESSAGE( document->failure.call.empty(), call << " was not called" ) ;
			BOOST_CHECK( document->text() == L"Voici police fin." ) ;
			BOOST_CHECK( document->faces() == L"Voici {Aptos}police{Courier New} fin.{Aptos}" ) ;
		}
	}
	BOOST_AUTO_TEST_CASE( text_is_written_once_when_reading_the_font_names_fails )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;
		document->failure.call = "get_face_names" ;

		// nothing after the tag: the plain text retry empties the parser's stacks
		writer.write_html( L"Voici <FONT FACE=\"Courier New\">police</FONT>" ) ;

		BOOST_CHECK( document->failure.call.empty() ) ;
		BOOST_CHECK( document->text() == L"Voici police" ) ;
	}
	BOOST_AUTO_TEST_CASE( text_is_written_once_when_restoring_the_font_names_fails )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;
		document->failure.call = "set_face_names" ;

		writer.write_html( L"Voici <FONT FACE=\"Courier New\">police</FONT> fin." ) ;

		BOOST_CHECK( document->failure.call.empty() ) ;
		BOOST_CHECK( document->text() == L"Voici police fin." ) ;
	}
	// The Word adapter reports a failed read as empty names: as in 3.1.2, the
	// following text then keeps the tagged font
	BOOST_AUTO_TEST_CASE( empty_font_names_are_not_set )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;
		document->failure.call = "empty_names" ;

		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT>b" ) ;

		BOOST_CHECK( document->faces() == L"a{Courier New}b{Courier New}" ) ;
		BOOST_CHECK( document->runs[1].format.far_east == L"+Body Asian" ) ;
	}

	// Setting Font.Name also changes the complex script font (Arabic, Hebrew, Thai)
	BOOST_AUTO_TEST_CASE( all_names_that_setting_a_face_changes_are_restored )
	{
		fake_com_font font ;
		font.NameAscii = L"+Body" ;
		font.NameFarEast = L"+Body Asian" ;
		font.NameOther = L"+Body" ;
		font.NameBi = L"+Body CS" ;
		const font_face_names saved = read_face_names( &font ) ;
		font.set_name( L"Courier New" ) ;

		write_face_names( &font, saved ) ;

		BOOST_CHECK( BSTR2wstring( font.NameAscii ) == L"+Body" ) ;
		BOOST_CHECK( BSTR2wstring( font.NameOther ) == L"+Body" ) ;
		BOOST_CHECK( BSTR2wstring( font.NameBi ) == L"+Body CS" ) ;
	}

	// The saved names belong to the style of the paragraph they were read in
	BOOST_AUTO_TEST_CASE( paragraph_after_a_heading_keeps_its_own_font )
	{
		fake_document_ptr document( new fake_document ) ;
		document->cursor.ascii = L"+Headings" ;
		document->after_enter.ascii = L"+Body" ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT>b<P>c" ) ;

		BOOST_CHECK( document->faces() == L"a{Courier New}b{+Headings}c{+Body}" ) ;
	}
	BOOST_AUTO_TEST_CASE( tag_in_the_paragraph_after_a_heading )
	{
		fake_document_ptr document( new fake_document ) ;
		document->cursor.ascii = L"+Headings" ;
		document->after_enter.ascii = L"+Body" ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT><P><FONT FACE=\"Arial\">c</FONT>d" ) ;

		BOOST_CHECK( document->faces() == L"a{Courier New}c{Arial}d{+Body}" ) ;
	}
	// Word starts the paragraph without the tagged font, so the writer has nothing
	// to set at the break
	BOOST_AUTO_TEST_CASE( a_paragraph_break_sets_no_font )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT><P>" ) ;

		BOOST_REQUIRE_EQUAL( 1u, document->faces_set.size() ) ;
		BOOST_CHECK( document->faces_set[0] == L"Courier New" ) ;
	}
	BOOST_AUTO_TEST_CASE( font_tag_right_before_a_paragraph_of_the_same_style )
	{
		fake_document_ptr document( new fake_document ) ;
		word_writer writer( document ) ;

		writer.write_html( L"<FONT FACE=\"Courier New\">a</FONT><P>c" ) ;

		BOOST_CHECK( document->faces() == L"a{Courier New}c{Aptos}" ) ;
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
