#include "stdafx.h"
#include "FelixApp.h"
#include "FelixModel.h"

app_props::props_ptr app::get_props()
{
	return app_props::get_props() ;
}

model_iface_ptr app::get_model_interface()
{
	app_props::props_ptr props = get_props(); 
	return model_iface_ptr(new FelixModel(props)) ;
}

MemoryWindowFrame& app::get_app( void )
{
	static model_iface_ptr the_model = get_model_interface();
	app_props::props_ptr props = get_props(); 
	static MemoryWindowFrame main_frame( the_model, props ) ;

	return main_frame ;
}

void app::read_preferences( app_props::properties &props )
{
	props.read_from_registry() ;
}

// A failure mustn't stop Felix starting. The names are then left as they are,
// and the main window reads the preferences again.
void app::load_user_name( app_props::props_ptr props,
	boost::function< void( app_props::properties& ) > load )
{
	const string failed = "Failed to load the preferences at start-up" ;
	try
	{
		load( *props ) ;
		mem_engine::set_record_username( props->m_gen_props.get_user_name() ) ;
	}
	catch ( except::CException &e )
	{
		logging::log_error( failed ) ;
		logging::log_exception( e ) ;
	}
	catch ( _com_error &e )
	{
		logging::log_error( failed ) ;
		logging::log_exception( e ) ;
	}
	catch ( std::exception &e )
	{
		logging::log_error( failed ) ;
		logging::log_exception( e ) ;
	}
}
