#pragma once

#include <algorithm>
#include <functional>
#include "excel_worksheet.h"

namespace excel
{
	// Felix scans at least this many rows past the active cell, and at least
	// this many columns, even when the used range is smaller.
	static const int MAX_CELL_EXTEND = 30 ;

	// Last row to scan (Look Up Next, Auto Translate Sheet) from active_row:
	// the used range's last row, not its row count, since the used range
	// need not start at row 1.
	inline int last_row_to_scan( sheet_ptr sheet, int active_row )
	{
		return (std::max)( sheet->LastUsedRow(), active_row + MAX_CELL_EXTEND ) ;
	}

	// Last column to scan (Look Up Next, Auto Translate Sheet): the used
	// range's last column, not its column count.
	inline int last_column_to_scan( sheet_ptr sheet )
	{
		return (std::max)( sheet->LastUsedColumn(), MAX_CELL_EXTEND ) ;
	}

	// The first cell that is_wanted, row by row from (first_row, first_col) to
	// the end of the scan. Later rows start at column 1. NULL if there is none.
	inline range_ptr find_cell( sheet_ptr sheet, int first_row, int first_col,
		const std::function< bool(range_ptr) > &is_wanted )
	{
		const int last_row = last_row_to_scan( sheet, first_row ) ;
		const int last_col = last_column_to_scan( sheet ) ;

		int col = first_col ;
		for ( int row = first_row ; row <= last_row ; ++row )
		{
			for ( ; col <= last_col ; ++col )
			{
				range_ptr cell = sheet->Cell( row, col ) ;
				if ( is_wanted( cell ) )
				{
					return cell ;
				}
			}
			col = 1 ;
		}
		return range_ptr() ;
	}

	// The worksheet after active_sheet, or NULL if it's the last one. Chart
	// sheets and hidden sheets are passed over: no cell in them can be selected.
	inline sheet_ptr find_next_sheet( sheets_ptr sheets, sheet_ptr active_sheet )
	{
		// Sheets are compared by name: every call to Excel gives a new object
		const _bstr_t active_name = active_sheet->GetName() ;
		bool is_after_active = false ;
		const int num_sheets = sheets->Count() ;
		for ( int i = 1 ; i <= num_sheets ; ++i )
		{
			sheet_ptr sheet = sheets->Item( i ) ;
			if ( ! sheet->IsWorksheet() )
			{
				continue ;
			}
			if ( is_after_active )
			{
				if ( sheet->IsVisible() )
				{
					return sheet ;
				}
			}
			else
			{
				is_after_active = sheet->GetName() == active_name ;
			}
		}
		return sheet_ptr() ;
	}
}
