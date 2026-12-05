#pragma once

#include <string>

#include "cell_selection.h"

/*!
 * What Word reports about the selection's range (see crosses_cell_boundary).
 */
struct selection_extent
{
	long start ;
	long end ;
	long num_tables ;
	long num_cells ;
	long cell_start ;
	long cell_end ;

	selection_extent() : start( 0 ), end( 0 ), num_tables( 0 ), num_cells( 0 ), cell_start( 0 ), cell_end( 0 ) {}
} ;

//! The translation Felix is showing, and its score.
struct felix_match
{
	std::wstring trans ;
	double score ;

	felix_match() : score( 0.0 ) {}
} ;

/*!
 * What translation_commands needs from Word and Felix. WordController
 * implements it with COM calls; the tests use a fake.
 */
class translation_host
{
public:
	virtual ~translation_host() {}

	// Word
	virtual selection_extent get_selection_extent() = 0 ;
	virtual void show_cell_boundary_message() = 0 ;
	virtual long get_selection_start() = 0 ;
	virtual bool selection_is_empty() = 0 ;
	virtual void move_to( long position ) = 0 ;
	//! Writes over the selection. Only translation_commands::write may call this.
	virtual void write_over_selection( const std::wstring &text, bool as_plaintext ) = 0 ;
	virtual bool escape_is_pressed() = 0 ;
	virtual void set_auto_off() = 0 ;

	// Felix
	virtual felix_match get_match() = 0 ;
	virtual double get_score() = 0 ;
	virtual void record_history( bool as_plaintext ) = 0 ;

	// Whole commands, with their own error handling. False: failed or refused.
	virtual bool get( bool as_plaintext ) = 0 ;
	virtual bool restore( bool as_plaintext ) = 0 ;
	virtual bool set( bool as_plaintext ) = 0 ;
	virtual bool look_up_next( bool as_plaintext ) = 0 ;
	virtual bool look_up_next_trans( bool as_plaintext ) = 0 ;

	// Reflect Trans Edits (#94)
	//! Runs Reflect Trans Edits. Errors are thrown, not reported.
	virtual bool reflect_trans_edits( bool as_plaintext ) = 0 ;
	//! Called inside a catch block: reports the exception being handled, naming
	//! `action` as the command that failed. Returns the command's result.
	virtual bool report_error( const std::wstring &action ) = 0 ;
} ;

//! The segments that Auto Translate Selection works through.
class auto_segments
{
public:
	virtual ~auto_segments() {}

	virtual bool has_more() = 0 ;
	virtual bool select_next() = 0 ;
	//! False if the segment reaches the end of the original selection.
	virtual bool look_up( bool as_plaintext ) = 0 ;
	virtual double get_score() = 0 ;
	virtual void collapse_to_end() = 0 ;
} ;

//! The document's translated segments, for memory-to-document translation.
class trans_segments
{
public:
	virtual ~trans_segments() {}

	virtual bool select_next() = 0 ;
	//! Looks up the selected translation. False if there is no text to look up.
	virtual bool look_up( bool as_plaintext ) = 0 ;
	virtual felix_match get_match() = 0 ;
	virtual long get_start() = 0 ;
	virtual long get_end() = 0 ;
	virtual void select( long start, long end ) = 0 ;
	//! Writes over the selection. Only translation_commands may call this.
	virtual void write_over_selection( const std::wstring &text, bool as_plaintext ) = 0 ;
} ;

/*!
 * The commands that write a translation into the document, kept apart from
 * COM so they can be tested.
 */
class translation_commands
{
	translation_host &m_host ;
	bool m_and_next ;

	translation_commands( const translation_commands & ) ;
	translation_commands &operator=( const translation_commands & ) ;

public:
	explicit translation_commands( translation_host &host ) : m_host( host ), m_and_next( false ) {}

	//! False if nothing was written because the selection crosses a cell boundary (#73).
	bool write( const std::wstring &text, bool as_plaintext )
	{
		if ( refuse_selection() )
		{
			return false ;
		}
		m_host.write_over_selection( text, as_plaintext ) ;
		return true ;
	}

	//! Get and Restore: write Felix's translation over the selection.
	bool insert( bool as_plaintext )
	{
		const felix_match match = m_host.get_match() ;
		const long start = m_host.get_selection_start() ;
		if ( ! write( match.trans, as_plaintext ) )
		{
			return false ;
		}
		if ( m_and_next )
		{
			m_host.record_history( as_plaintext ) ;
		}
		else if ( ! FLOAT_EQ( match.score, 1.0 ) )
		{
			m_host.move_to( start ) ;
		}
		return true ;
	}

	//! If nothing was written, Set must not run: it would save the selected
	//! source text as the translation (#73).
	bool get_and_next( bool as_plaintext )
	{
		{
			scoped_flag and_next( m_and_next ) ;
			if ( ! m_host.get( as_plaintext ) )
			{
				return false ;
			}
		}

		if ( ! FLOAT_EQ( m_host.get_score(), 1.0 ) && ! m_host.set( as_plaintext ) )
		{
			return false ;
		}
		m_host.look_up_next( as_plaintext ) ;
		return true ;
	}

	bool restore_and_next( bool as_plaintext )
	{
		{
			scoped_flag and_next( m_and_next ) ;
			if ( ! m_host.restore( as_plaintext ) )
			{
				return false ;
			}
		}
		return m_host.look_up_next_trans( as_plaintext ) ;
	}

	bool translate_to_fuzzy( bool as_plaintext )
	{
		while ( true )
		{
			if ( ! m_host.look_up_next( as_plaintext ) || m_host.selection_is_empty() )
			{
				return true ;
			}
			if ( ! FLOAT_EQ( m_host.get_score(), 1.0 ) )
			{
				return true ;
			}
			if ( ! m_host.get( as_plaintext ) )
			{
				return stop_auto() ;
			}
			if ( m_host.escape_is_pressed() )
			{
				m_host.set_auto_off() ;
				return true ;
			}
		}
	}

	//! The command named in the error message when Translate to Fuzzy fails.
	static const wchar_t *translate_to_fuzzy_action() { return L"Action: Auto translating until next fuzzy segment" ; }
	//! The command named in the error message when Reflect Trans Edits fails (#94).
	static const wchar_t *reflect_trans_edits_action() { return L"Action: Reflecting translation edits in the memory (Reflect Trans Edits)" ; }

	//! True if Translate to Fuzzy's menu item and shortcut run Reflect Trans Edits:
	//! in Review Mode, unless the classic menu is used.
	static bool runs_reflect_trans_edits( bool classic_if, bool trans_mode )
	{
		return ! ( classic_if || trans_mode ) ;
	}

	//! Translate to Fuzzy's menu item and shortcut. If the command throws, the
	//! host reports the error, naming the command that was running (#94).
	bool translate_to_fuzzy_or_reflect( bool reflect, bool as_plaintext )
	{
		const wchar_t *action = reflect ? reflect_trans_edits_action() : translate_to_fuzzy_action() ;
		try
		{
			if ( reflect )
			{
				return m_host.reflect_trans_edits( as_plaintext ) ;
			}
			return translate_to_fuzzy( as_plaintext ) ;
		}
		catch ( ... )
		{
			return m_host.report_error( action ) ;
		}
	}

	bool translate_selection( auto_segments &segments, bool as_plaintext )
	{
		while ( segments.has_more() )
		{
			if ( ! segments.select_next() || ! segments.look_up( as_plaintext ) )
			{
				return true ;
			}
			if ( FLOAT_EQ( segments.get_score(), 1.0 ) && ! m_host.get( as_plaintext ) )
			{
				return stop_auto() ;
			}
			segments.collapse_to_end() ;
			if ( m_host.escape_is_pressed() )
			{
				m_host.set_auto_off() ;
				return true ;
			}
		}
		m_host.set_auto_off() ;
		return true ;
	}

	//! Memory-to-document translation. If a segment has no good match, tries it
	//! joined to the next one, then to the next two.
	bool memory_to_document( trans_segments &segments, bool as_plaintext )
	{
		const double min_score = 0.80 ;
		while ( segments.select_next() )
		{
			if ( ! segments.look_up( as_plaintext ) )
			{
				return false ;
			}
			felix_match match = segments.get_match() ;
			if ( match.score >= min_score )
			{
				if ( ! write_segment( segments, match.trans, as_plaintext ) )
				{
					return stop_auto() ;
				}
				continue ;
			}

			const long old_start = segments.get_start() ;
			const long old_end = segments.get_end() ;
			segments.select_next() ;
			long end = segments.get_end() ;
			if ( end == old_end )
			{
				segments.select( end, end ) ;
				return true ;
			}
			const double first_score = match.score ;
			segments.select( old_start, end ) ;
			segments.look_up( as_plaintext ) ;
			match = segments.get_match() ;
			if ( match.score < min_score && first_score < match.score ) // try again
			{
				segments.select_next() ;
				end = segments.get_end() ;
				segments.select( old_start, end ) ;
				segments.look_up( as_plaintext ) ;
				match = segments.get_match() ;
			}

			if ( match.score < min_score )
			{
				segments.select( old_end, old_end ) ;
			}
			else if ( ! write_segment( segments, match.trans, as_plaintext ) )
			{
				return stop_auto() ;
			}
		}
		return true ;
	}

private:
	//! Checks the selection before anything changes it. If it crosses a cell
	//! boundary, shows the message and returns true.
	bool refuse_selection()
	{
		const selection_extent extent = m_host.get_selection_extent() ;
		if ( ! crosses_cell_boundary( extent.start, extent.end, extent.num_tables,
				extent.num_cells, extent.cell_start, extent.cell_end ) )
		{
			return false ;
		}
		m_host.show_cell_boundary_message() ;
		return true ;
	}

	bool stop_auto()
	{
		m_host.set_auto_off() ;
		return false ;
	}

	bool write_segment( trans_segments &segments, const std::wstring &text, bool as_plaintext )
	{
		if ( refuse_selection() )
		{
			return false ;
		}
		segments.write_over_selection( text, as_plaintext ) ;
		return true ;
	}
} ;
