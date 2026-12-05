#include "stdafx.h"
#include "cell_selection.h"

#include <stdexcept>
#include <string>

#include <boost/test/unit_test.hpp>
#ifdef UNIT_TEST

// Positions are the ones Word 16.0 reported for real selections (#73).
BOOST_AUTO_TEST_SUITE( test_crosses_cell_boundary )

	BOOST_AUTO_TEST_CASE( outside_any_table )
	{
		BOOST_CHECK( ! crosses_cell_boundary( 0, 0, 0, 0, 0, 0 ) ) ;
		BOOST_CHECK( ! crosses_cell_boundary( 0, 7, 0, 0, 0, 0 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( insertion_point )
	{
		BOOST_CHECK( ! crosses_cell_boundary( 7, 7, 1, 1, 7, 12 ) ) ;
		// at the end-of-row mark Word reports a table but no cells
		BOOST_CHECK( ! crosses_cell_boundary( 12, 12, 1, 0, 0, 0 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( inside_one_cell )
	{
		BOOST_CHECK( ! crosses_cell_boundary( 7, 9, 1, 1, 7, 12 ) ) ;
		BOOST_CHECK( ! crosses_cell_boundary( 7, 12, 1, 1, 7, 12 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( merged_cell )
	{
		BOOST_CHECK( ! crosses_cell_boundary( 7, 17, 1, 1, 7, 17 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( one_cell_row_with_end_of_row_mark )
	{
		BOOST_CHECK( ! crosses_cell_boundary( 7, 13, 1, 1, 7, 12 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( several_cells )
	{
		BOOST_CHECK( crosses_cell_boundary( 7, 17, 1, 2, 7, 12 ) ) ;
		BOOST_CHECK( crosses_cell_boundary( 7, 18, 1, 2, 7, 12 ) ) ;
		BOOST_CHECK( crosses_cell_boundary( 7, 23, 1, 3, 7, 12 ) ) ;
	}
	// Two empty cells end within the one position allowed for the end-of-row
	// mark, so only the cell count catches them. (Constructed positions.)
	BOOST_AUTO_TEST_CASE( two_empty_cells )
	{
		BOOST_CHECK( crosses_cell_boundary( 0, 2, 1, 2, 0, 1 ) ) ;
	}
	// Word reports only one cell for each of these
	BOOST_AUTO_TEST_CASE( text_before_into_table )
	{
		BOOST_CHECK( crosses_cell_boundary( 2, 18, 1, 1, 7, 12 ) ) ;
		BOOST_CHECK( crosses_cell_boundary( 2, 13, 1, 1, 7, 12 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( cell_into_text_after )
	{
		BOOST_CHECK( crosses_cell_boundary( 18, 31, 1, 1, 18, 23 ) ) ;
		BOOST_CHECK( crosses_cell_boundary( 7, 15, 1, 1, 7, 12 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( whole_document )
	{
		BOOST_CHECK( crosses_cell_boundary( 0, 35, 1, 1, 7, 12 ) ) ;
		BOOST_CHECK( crosses_cell_boundary( 0, 19, 1, 1, 7, 12 ) ) ;
	}
	BOOST_AUTO_TEST_CASE( touches_a_table_but_no_cell )
	{
		BOOST_CHECK( crosses_cell_boundary( 12, 13, 1, 0, 0, 0 ) ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( test_scoped_flag )

	BOOST_AUTO_TEST_CASE( cleared_on_exit )
	{
		bool flag = false ;
		{
			scoped_flag scope( flag ) ;
			BOOST_CHECK( flag ) ;
		}
		BOOST_CHECK( ! flag ) ;
	}
	BOOST_AUTO_TEST_CASE( cleared_by_exception )
	{
		bool flag = false ;
		try
		{
			scoped_flag scope( flag ) ;
			throw std::runtime_error( "test" ) ;
		}
		catch ( std::runtime_error & )
		{
		}
		BOOST_CHECK( ! flag ) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
