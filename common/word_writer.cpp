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
				names = read_face_names( m_member ) ;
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
				write_face_names( m_member, names ) ;
			}
			catch (_com_error& ce)
			{
				logging::log_warn("Failed to restore the font names") ;
				logging::log_exception(ce) ;
			}
		}
	} ;

}

writer_font_ptr wrap_word_font( const word_font_ptr &font )
{
	return writer_font_ptr( new word_font_adapter( font ) ) ;
}

word_writer::word_writer( const WordSelection &selection ) : 
	m_document( new selection_writer_document< WordSelection, WordRange >( selection ) ),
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
	// The saved names go with this paragraph's style, and the next style may
	// differ (after a heading). Give the cursor its own font back, so that a
	// paragraph of the same style doesn't keep a tagged one, and forget them.
	if ( m_untagged_face_saved )
	{
		try
		{
			m_document->selection_font()->set_face_names( m_untagged_face ) ;
		}
		catch (CException& e)
		{
			logging::log_warn("Failed to restore the font before a new paragraph") ;
			logging::log_exception(e) ;
		}
		catch (_com_error& ce)
		{
			logging::log_warn("Failed to restore the font before a new paragraph") ;
			logging::log_exception(ce) ;
		}
		m_untagged_face_saved = false ;
	}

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
