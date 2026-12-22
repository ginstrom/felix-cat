#pragma once

/*!
 * Makes the Felix menu in Word's menu bar again without leaving the old one
 * in the user's Normal template.
 *
 * Word saves the add-in's menu in the template, and never lets go of a menu
 * or submenu that has been deleted: what is left of it stays there for good,
 * with its items. The menu is made again at each start, mode switch and
 * shortcut toggle, so templates grew without end (#195). Adding it as
 * temporary doesn't help.
 *
 * So use the menu, its submenu and its items again, and change their text.
 * Deleting just the items leaves nothing behind either, but Word refuses to
 * delete an item while it handles a click on it, as when the user switches
 * modes from the menu.
 *
 * Kept apart from Office so it can be tested: Connect.cpp implements
 * menu_controls with Office's controls, and the tests use a fake.
 */

#include <memory>
#include <string>

#include "mode_display.h"

//! The controls in the menu bar, a menu or a submenu. Positions start at 1,
//! as in Office.
class menu_controls
{
public:
	virtual ~menu_controls() {}
	virtual int count() = 0 ;
	virtual std::wstring caption( int position ) = 0 ;
	//! True for a menu or submenu, false for a button.
	virtual bool is_menu( int position ) = 0 ;
	virtual void remove( int position ) = 0 ;
	//! Adds a button at this position, before the control that is there.
	virtual void add_button( int position ) = 0 ;
	//! Adds an empty menu after the other controls.
	virtual void add_menu() = 0 ;
} ;

//! Returns the position of the Felix menu in the menu bar, adding it if it
//! isn't there. The menu still has its old items: use menu_filler on it.
inline int find_felix_menu( menu_controls &menu_bar )
{
	int found = 0 ;
	for ( int i = 1 ; i <= menu_bar.count() ; )
	{
		if ( ! is_felix_menu( menu_bar.caption( i ) ) )
		{
			++i ;
		}
		else if ( ! found && menu_bar.is_menu( i ) )
		{
			found = i ;
			++i ;
		}
		else
		{
			menu_bar.remove( i ) ;
		}
	}
	if ( ! found )
	{
		menu_bar.add_menu() ;
		found = menu_bar.count() ;
	}
	return found ;
}

//! Gives out the items of a menu in order: the ones that are there, then new
//! ones. The caller sets everything about them.
class menu_filler
{
	menu_controls &m_controls ;
	int m_filled ;

public:
	explicit menu_filler( menu_controls &controls ) : m_controls( controls ), m_filled( 0 ) {}

	//! Returns the position of the next item, a button.
	int next_button()
	{
		++m_filled ;
		if ( m_filled > m_controls.count() || m_controls.is_menu( m_filled ) )
		{
			m_controls.add_button( m_filled ) ;
		}
		return m_filled ;
	}

	//! Returns the position of the next item, a submenu.
	int next_menu()
	{
		++m_filled ;
		while ( m_filled <= m_controls.count() && ! m_controls.is_menu( m_filled ) )
		{
			m_controls.remove( m_filled ) ;
		}
		if ( m_filled > m_controls.count() )
		{
			m_controls.add_menu() ;
		}
		return m_filled ;
	}

	//! Call after the last item: deletes the old items that are left.
	void finish()
	{
		while ( m_controls.count() > m_filled )
		{
			m_controls.remove( m_controls.count() ) ;
		}
	}
} ;
