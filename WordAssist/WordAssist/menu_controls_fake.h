#pragma once

#include <stdexcept>
#include <vector>

#include "felix_menu.h"

//! A menu bar, menu or submenu in memory. It counts the deleted menus, which
//! Word would keep in the Normal template. Like Word, it refuses to delete an
//! item whose click is being handled.
class menu_controls_fake : public menu_controls
{
public:
	struct control
	{
		std::wstring text ;
		std::shared_ptr< menu_controls_fake > menu ;	//!< Null for a button.
		bool clicked ;	//!< Its click is being handled.
	} ;

	std::vector< control > controls ;
	std::shared_ptr< int > deleted_menus ;

	menu_controls_fake() : deleted_menus( std::make_shared< int >( 0 ) ) {}
	explicit menu_controls_fake( std::shared_ptr< int > counter ) : deleted_menus( counter ) {}

	void add_button( int position )
	{
		const control button = { L"", nullptr, false } ;
		controls.insert( controls.begin() + ( position - 1 ), button ) ;
	}

	menu_controls_fake &menu_at( int position ) { return *controls.at( position - 1 ).menu ; }

	//! The captions in order; a menu is followed by its own in brackets.
	std::wstring captions() const
	{
		std::wstring all ;
		for ( size_t i = 0 ; i < controls.size() ; ++i )
		{
			all += ( i ? L" " : L"" ) + controls[ i ].text ;
			if ( controls[ i ].menu )
			{
				all += L"(" + controls[ i ].menu->captions() + L")" ;
			}
		}
		return all ;
	}

	int count() { return static_cast< int >( controls.size() ) ; }
	std::wstring caption( int position ) { return controls.at( position - 1 ).text ; }
	bool is_menu( int position ) { return controls.at( position - 1 ).menu != nullptr ; }

	void remove( int position )
	{
		if ( controls.at( position - 1 ).clicked )
		{
			throw std::runtime_error( "Can't delete the item that was clicked" ) ;
		}
		if ( is_menu( position ) )
		{
			++*deleted_menus ;
		}
		controls.erase( controls.begin() + ( position - 1 ) ) ;
	}

	void add_menu()
	{
		const control menu = { L"", std::make_shared< menu_controls_fake >( deleted_menus ), false } ;
		controls.push_back( menu ) ;
	}
} ;
