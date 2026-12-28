#pragma once

#include "MemoryWindowFrame.h"			//!< main app window class
#include "FelixModelInterface.h"

/**
@class app
@brief Singleton class for mainframe.
*/
class app
{
	// Operations
public:
	static app_props::props_ptr get_props();

	static model_iface_ptr get_model_interface();
	/** Get the MainFrame.
	*/
	static MemoryWindowFrame& get_app(void);

	//! How load_user_name() reads the preferences
	static void read_preferences( app_props::properties &props ) ;
	/** Load the preferences and give new records the user name in them. For
	*	start-up, before COM clients can make records and memories (#175).
	*/
	static void load_user_name( app_props::props_ptr props,
		boost::function< void( app_props::properties& ) > load = &app::read_preferences ) ;

};
