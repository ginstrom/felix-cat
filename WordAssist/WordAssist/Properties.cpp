// Properties.cpp: implementation of the CProperties class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Properties.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

/*!
  Constructor for CPropertiesDlgE class
 */
CPropertiesDlgE::CPropertiesDlgE( const app_state &props ) :
	m_properties( props )
{
	m_psh.dwFlags |= PSH_NOAPPLYNOW  ;

	m_title.LoadString( IDS_PROPSHEET_TITLE_E ) ;
	m_psh.pszCaption = (LPCTSTR)m_title ;
	
	AddPage(m_page1) ;
	AddPage(m_page2) ;
	AddPage(m_segmentation_page) ;
	if ( is_trans_history_installed( WORD_TRANS_HISTORY_SERVER ) )
	{
		AddPage(m_page4) ;
	}

	// Show the properties the caller passed: it has read and corrected them (#82).

	m_page1.set_props( &m_properties ) ;
	m_page2.set_props( &m_properties ) ;
	m_segmentation_page.set_props( &m_properties ) ;
	m_page4.set_props( &m_properties ) ;

	SetActivePage(0);
}

	app_state CPropertiesDlgE::get_properties()
	{
		_tcscpy_s(m_properties.m_data.m_segChars, m_segmentation_page.m_segChars) ;
		return m_properties ;
	}
/*!
  Constructor for CPropertiesDlgJ class
 */
CPropertiesDlgJ::CPropertiesDlgJ( const app_state &props ) :
	m_properties( props )
{
	m_psh.dwFlags |= PSH_NOAPPLYNOW  ;
	
	m_title.LoadString( IDS_PROPSHEET_TITLE_J ) ;
	m_psh.pszCaption = (LPCTSTR)m_title ;
	
	AddPage(m_page1) ;
	AddPage(m_page2) ;
	AddPage(m_segmentation_page) ;
	if ( is_trans_history_installed( WORD_TRANS_HISTORY_SERVER ) )
	{
		AddPage(m_page4) ;
	}

	// Show the properties the caller passed: it has read and corrected them (#82).

	m_page1.set_props( &m_properties ) ;
	m_page2.set_props( &m_properties ) ;
	m_segmentation_page.set_props( &m_properties ) ;
	m_page4.set_props( &m_properties ) ;
	
	SetActivePage(0);
	}

	app_state CPropertiesDlgJ::get_properties()
	{
		_tcscpy_s(m_properties.m_data.m_segChars, m_segmentation_page.m_segChars) ;
		return m_properties ;
	}