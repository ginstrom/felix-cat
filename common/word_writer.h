// word_writer.h: interface for the word_writer class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_WORD_WRITER_H__62356A3F_9D69_4401_9932_CF5B30465A3D__INCLUDED_)
#define AFX_WORD_WRITER_H__62356A3F_9D69_4401_9932_CF5B30465A3D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "html_parser.h"
#include "WordAutomationObject.h"
#include <memory>

//! The names Word keeps for one font setting. Each may be a theme name such as "+Body".
struct font_face_names
{
	wstring ascii ;
	wstring far_east ;
	wstring other ;
} ;

//! The font of a piece of a Word document, as far as word_writer uses it.
class writer_font
{
public:
	virtual ~writer_font() {}

	virtual bool is_bold_on() = 0 ;
	virtual bool is_italic_on() = 0 ;
	virtual bool is_underline_on() = 0 ;
	virtual COLORREF get_rgb_color() = 0 ;
	virtual wstring get_face() = 0 ;
	virtual font_face_names get_face_names() = 0 ;

	virtual void put_bold( bool setting ) = 0 ;
	virtual void put_italic( bool setting ) = 0 ;
	virtual void put_underline( bool setting ) = 0 ;
	virtual void set_rgb_color( COLORREF color ) = 0 ;
	virtual void set_v_align( html_processing::VERT_ALIGNMENT alignment ) = 0 ;
	virtual void set_face( const wstring &face ) = 0 ;
	//! Sets the names that aren't empty
	virtual void set_face_names( const font_face_names &names ) = 0 ;
} ;

typedef std::shared_ptr< writer_font > writer_font_ptr ;

//! Where word_writer writes: the Word selection, or a fake in the tests.
class writer_document
{
public:
	virtual ~writer_document() {}

	virtual writer_font_ptr selection_font() = 0 ;
	//! Deletes the selected text
	virtual void clear_selection() = 0 ;
	//! Puts the text at the end of the selection
	virtual void insert_text( const wstring &text ) = 0 ;
	virtual writer_font_ptr inserted_font() = 0 ;
	//! Moves the cursor past the inserted text
	virtual void select_after_inserted() = 0 ;
	//! Selects where the last insert_text started, to try again
	virtual void select_insert_start() = 0 ;
	virtual void type_paragraph() = 0 ;
	virtual void type_linebreak() = 0 ;
} ;

typedef std::shared_ptr< writer_document > writer_document_ptr ;

class word_writer : public writer_interface  
{
public:
	writer_document_ptr	m_document ;
	html_parser m_parser ;

private:
	// The font that text without a font tag gets, saved before the first tagged face (#101)
	font_face_names	m_untagged_face ;
	bool			m_untagged_face_saved ;

public:
	BOOL	m_write_font_face ;
	BOOL	m_write_font_color ;
	BOOL	m_write_font_bold ;
	BOOL	m_write_font_italic ;
	BOOL	m_write_font_underline ;
	BOOL	m_write_font_super_sub ;
	
public:

	word_writer( const WordSelection &selection );
	explicit word_writer( writer_document_ptr document );
	virtual ~word_writer();

	bool formatting_enabled();
	void set_write_font_face( BOOL setting ) ;
	void set_write_font_color( BOOL setting ) ;
	void set_write_font_bold( BOOL setting ) ;
	void set_write_font_italic( BOOL setting ) ;
	void set_write_font_underline( BOOL setting ) ;
	void set_write_font_super_sub( BOOL setting ) ;

	void write_html( wstring html_text ) ;

public:
	void default_formatting_for_selection();
	// plain text
	void write_plaintext( const wstring &text );
	void apply_formatting( writer_font &font );
	void restore_formatting_values();
	void apply_linebreak();
	void apply_paragraph();
	void write_text( const wstring &text );
	void init_state()
	{
		m_parser.init_state() ;
	}


};

#endif // !defined(AFX_WORD_WRITER_H__62356A3F_9D69_4401_9932_CF5B30465A3D__INCLUDED_)
