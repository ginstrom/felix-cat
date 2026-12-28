// word_writer.cpp: implementation of the word_writer class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "word_writer.h"
#include "tag_stripper.h"
#include "logging.h"
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
using namespace except ;

namespace
{
	class word_font_adapter : public writer_font
	{
		word_font_ptr m_member ;
		WordFont m_font ;
	public:
		explicit word_font_adapter( const word_font_ptr font ) : m_member( font ), m_font( font ) {}

		bool is_bold_on() { return m_font.is_bold_on() ; }
		bool is_italic_on() { return m_font.is_italic_on() ; }
		bool is_underline_on() { return m_font.is_underline_on() ; }
		COLORREF get_rgb_color() { return m_font.get_rgb_color() ; }
		wstring get_face() { return wstring( m_font.get_face() ) ; }

		void put_bold( bool setting ) { setting ? m_font.put_bold_on() : m_font.put_bold_off() ; }
		void put_italic( bool setting ) { setting ? m_font.put_italic_on() : m_font.put_italic_off() ; }
		void put_underline( bool setting ) { setting ? m_font.put_underline_on() : m_font.put_underline_off() ; }
		void set_rgb_color( COLORREF color ) { m_font.set_rgb_color( color ) ; }
		void set_v_align( html_processing::VERT_ALIGNMENT alignment ) { m_font.set_v_align( alignment ) ; }
		void set_face( const wstring &face ) { m_font.set_face( face ) ; }

		// Word's Name is empty for Japanese text, so the names are read one by one
		font_face_names get_face_names()
		{
			font_face_names names ;
			try
			{
				names.ascii = BSTR2wstring( m_member->NameAscii ) ;
				names.far_east = BSTR2wstring( m_member->NameFarEast ) ;
				names.other = BSTR2wstring( m_member->NameOther ) ;
			}
			catch (_com_error& ce)
			{
				logging::log_warn("Failed to read the font names") ;
				logging::log_exception(ce) ;
			}
			return names ;
		}
		void set_face_names( const font_face_names &names )
		{
			try
			{
				if ( ! names.ascii.empty() ) m_member->NameAscii = names.ascii.c_str() ;
				if ( ! names.far_east.empty() ) m_member->NameFarEast = names.far_east.c_str() ;
				if ( ! names.other.empty() ) m_member->NameOther = names.other.c_str() ;
			}
			catch (_com_error& ce)
			{
				logging::log_warn("Failed to restore the font names") ;
				logging::log_exception(ce) ;
			}
		}
	} ;

	class word_selection_document : public writer_document
	{
		WordSelection	m_selection ;
		WordRange		m_inserted ;
	public:
		explicit word_selection_document( const WordSelection &selection ) : m_selection( selection ) {}

		writer_font_ptr selection_font()
		{
			WordRange range = m_selection.get_range() ;
			return writer_font_ptr( new word_font_adapter( range.get_font() ) ) ;
		}
		void clear_selection() { m_selection.put_text( wstring() ) ; }
		void insert_text( const wstring &text )
		{
			WordRange range = m_selection.get_range() ;
			m_inserted = range ;

			range.collapse_end() ;
			range.put_text( text.c_str() ) ;
		}
		writer_font_ptr inserted_font()
		{
			return writer_font_ptr( new word_font_adapter( m_inserted.get_font() ) ) ;
		}
		void select_after_inserted()
		{
			m_inserted.collapse_end() ;
			m_inserted.select() ;
		}
		void select_insert_start() { m_inserted.select() ; }
		void type_paragraph() { m_selection.type_paragraph() ; }
		void type_linebreak() { m_selection.type_text( _bstr_t(L"\n" ) ) ; }
	} ;
}

word_writer::word_writer( const WordSelection &selection ) : 
	m_document( new word_selection_document( selection ) ),
	m_write_font_face( TRUE ),
	m_write_font_color( TRUE ),
	m_write_font_bold( TRUE ),
	m_write_font_italic( TRUE ),
	m_write_font_underline( TRUE ),
	m_write_font_super_sub( TRUE ),
	m_parser(this),
	m_untagged_face_saved( false )
{
	WordSelection selected( selection ) ;
	if ( selected.is_instantiated())
	{
		default_formatting_for_selection() ;
	}
	init_state();
}

word_writer::word_writer( writer_document_ptr document ) : 
	m_document( document ),
	m_write_font_face( TRUE ),
	m_write_font_color( TRUE ),
	m_write_font_bold( TRUE ),
	m_write_font_italic( TRUE ),
	m_write_font_underline( TRUE ),
	m_write_font_super_sub( TRUE ),
	m_parser(this),
	m_untagged_face_saved( false )
{
	default_formatting_for_selection() ;
	init_state();
}

word_writer::~word_writer()
{

}

void word_writer::write_html( const wstring html_text )
{
	m_untagged_face_saved = false ;
	m_parser.write_html(html_text) ;
}

void word_writer::set_write_font_face( BOOL setting )
{
	m_write_font_face = setting ; 
}
void word_writer::set_write_font_color( BOOL setting )
{
	m_write_font_color = setting ; 
}
void word_writer::set_write_font_bold( BOOL setting )
{
	m_write_font_bold = setting ; 
}
void word_writer::set_write_font_italic( BOOL setting )
{
	m_write_font_italic = setting ; 
}
void word_writer::set_write_font_underline( BOOL setting )
{
	m_write_font_underline = setting ; 
}
void word_writer::set_write_font_super_sub( BOOL setting )
{
	m_write_font_super_sub = setting ;
}
bool word_writer::formatting_enabled()
{
	if ( m_write_font_face ) return true ; 
	if ( m_write_font_color ) return true ; 
	if ( m_write_font_bold ) return true ; 
	if ( m_write_font_italic ) return true ; 
	if ( m_write_font_underline ) return true ; 
	if ( m_write_font_super_sub ) return true ;
	
	return false ;
}
void word_writer::write_text(const wstring &text)
{
	try
	{
		m_document->clear_selection() ;
		m_document->insert_text( text ) ;

		if ( formatting_enabled() ) 
		{
			apply_formatting( *m_document->inserted_font() ) ;
		}

		m_document->select_after_inserted() ;
	}
	catch (CException& e)
	{
		ATLTRACE(e.format_message_for_message_box()) ;
		ATLASSERT(FALSE && "Error writing HTML") ;	
		logging::log_warn("Error writing rich text; falling back to plain text") ;
		logging::log_exception(e) ;
		m_document->select_insert_start() ;
		this->write_plaintext(text) ;
	}
	catch (_com_error& ce)
	{
		logging::log_warn("COM Error writing rich text; falling back to plain text") ;
		logging::log_exception(ce) ;
		m_document->select_insert_start() ;
		this->write_plaintext(text) ;
	}

}

void word_writer::apply_paragraph()
{
	m_document->type_paragraph() ;
}

void word_writer::apply_linebreak()
{
	m_document->type_linebreak() ;
}

void word_writer::restore_formatting_values()
{
	if ( formatting_enabled() ) 
	{
		m_parser.restore_original_states() ;
		
		apply_formatting( *m_document->selection_font() ) ;
	}
}

void word_writer::apply_formatting(writer_font &font)
{
	// bold
	if ( m_write_font_bold ) 
	{
		font.put_bold( m_parser.get_bold() ) ;
	}
	
	// italic
	if ( m_write_font_italic )
	{
		font.put_italic( m_parser.get_italic() ) ;
	}
	
	// underline
	if ( m_write_font_underline )
	{
		font.put_underline( m_parser.get_underline() ) ;
	}
	
	// fore color
	if ( m_write_font_color )
	{
		COLORREF color = m_parser.get_fore_color() ;
		font.set_rgb_color( color ) ;
	}

	// subscript/superscript
	if ( m_write_font_super_sub )
	{
		html_processing::VERT_ALIGNMENT valign = m_parser.get_v_align() ;
		font.set_v_align( valign ) ;
	}

	// font face
	if ( m_write_font_face )
	{
		// An empty face means no font tag: Word ignores an empty name, so after a
		// tagged face the text would keep it unless the saved one is set (#101).
		const wstring font_face = m_parser.get_font_face() ;
		if ( ! font_face.empty() )
		{
			if ( ! m_untagged_face_saved )
			{
				m_untagged_face = font.get_face_names() ;
				m_untagged_face_saved = true ;
			}
			font.set_face( font_face ) ;
		}
		else if ( m_untagged_face_saved )
		{
			font.set_face_names( m_untagged_face ) ;
		}
	}
}

void word_writer::write_plaintext(const wstring &text)
{
	m_document->clear_selection() ;

	default_formatting_for_selection() ;

	wstring plain_text( strip_tags( text ) ) ;
	m_document->insert_text( plain_text ) ;
	m_document->select_after_inserted() ;

	apply_formatting( *m_document->inserted_font() ) ;
}

void word_writer::default_formatting_for_selection()
{
	writer_font_ptr font = m_document->selection_font() ;
	
	// set default values
	m_parser.init_bold( font->is_bold_on() ) ;
	m_parser.init_italic( font->is_italic_on() ) ;
	m_parser.init_underline( font->is_underline_on() ) ;
	m_parser.init_fore_color( CColorRef( font->get_rgb_color() ) ) ;
	m_parser.init_font_face( font->get_face() ) ;
}
