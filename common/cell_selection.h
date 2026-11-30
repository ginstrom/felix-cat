#pragma once

/*!
 * Whether writing over a Word selection would cross a table cell boundary (#73).
 *
 * The values describe Selection.Range: its Start and End, Tables.Count and
 * Cells.Count, and the Start and End of the first cell's Range (ignored when
 * there are no cells). A cell's End includes its end-of-cell mark.
 */
inline bool crosses_cell_boundary( long start, long end, long num_tables, long num_cells,
								   long cell_start, long cell_end )
{
	if ( start == end || num_tables == 0 )
	{
		return false ;
	}
	if ( num_cells != 1 )
	{
		// several cells, or part of a table that isn't in any cell
		return true ;
	}
	// Word can report one cell for a selection that runs into or out of a
	// table, so check its extent too. One position past the cell is the
	// end-of-row mark, which selecting a one-cell row includes.
	return start < cell_start || end > cell_end + 1 ;
}

//! Sets a flag, and clears it on every way out of the scope, including exceptions.
class scoped_flag
{
	bool &m_flag ;
	scoped_flag( const scoped_flag & ) ;
	scoped_flag &operator=( const scoped_flag & ) ;
public:
	explicit scoped_flag( bool &flag ) : m_flag( flag ) { m_flag = true ; }
	~scoped_flag() { m_flag = false ; }
} ;
