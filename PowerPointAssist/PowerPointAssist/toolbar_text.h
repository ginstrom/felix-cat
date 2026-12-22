#pragma once

/*!
 * The text of the Felix toolbar's buttons, which depends on the mode and the
 * language, kept apart from Office so it can be tested. CConnect puts each
 * string on its button as both caption and tooltip.
 */

#include "mode_menu_text.h"
#include "toolbar_text_target.h"

//! The string ID of a button's caption and tooltip, for the mode and the
//! saved GUI language.
inline int toolbar_text( toolbar_button button, bool translation_mode, int preferred_gui_lang )
{
	const bool japanese = gui_is_japanese( preferred_gui_lang ) ;

	if ( translation_mode )
	{
		switch ( button )
		{
		case toolbar_lookup:		return japanese ? IDS_LOOKUP_J : IDB_LOOKUP ;
		case toolbar_lookup_next:	return japanese ? IDS_LOOKUP_NEXT_J : IDB_LOOKUP_NEXT ;
		case toolbar_get:			return japanese ? IDS_GET_J : IDB_GET ;
		case toolbar_get_and_next:	return japanese ? IDS_GET_AND_NEXT_J : IDB_GET_AND_NEXT ;
		case toolbar_set:			return japanese ? IDS_SET_J : IDB_SET ;
		case toolbar_set_and_next:	return japanese ? IDS_SET_AND_NEXT_J : IDB_SET_AND_NEXT ;
		case toolbar_switch_mode:	return japanese ? IDS_TO_REVIEW_MODE_J : IDS_TO_REVIEW_MODE_E ;
		default:					return japanese ? IDS_HELP_J : IDB_HELP ;
		}
	}

	switch ( button )
	{
	case toolbar_lookup:		return japanese ? IDS_LOOKUP_REVIEW_TB_J : IDS_LOOKUP_REVIEW_TB_E ;
	case toolbar_lookup_next:	return japanese ? IDS_LOOKUP_NEXT_REVIEW_TB_J : IDS_LOOKUP_NEXT_REVIEW_TB_E ;
	case toolbar_get:			return japanese ? IDS_GET_REVIEW_TB_J : IDS_GET_REVIEW_TB_E ;
	case toolbar_get_and_next:	return japanese ? IDS_GET_AND_NEXT_REVIEW_TB_J : IDS_GET_AND_NEXT_REVIEW_TB_E ;
	case toolbar_set:			return japanese ? IDS_SET_REVIEW_TB_J : IDS_SET_REVIEW_TB_E ;
	case toolbar_set_and_next:	return japanese ? IDS_SET_AND_NEXT_REVIEW_TB_J : IDS_SET_AND_NEXT_REVIEW_TB_E ;
	case toolbar_switch_mode:	return japanese ? IDS_TO_TRANS_MODE_J : IDS_TO_TRANS_MODE_E ;
	// Review Mode used to leave Help alone, in the old language after a
	// language change.
	default:					return japanese ? IDS_HELP_J : IDB_HELP ;
	}
}

//! Sets the text of the toolbar's buttons, for the mode and the saved GUI language.
inline void set_toolbar_text( toolbar_text_target &target, bool translation_mode, int preferred_gui_lang )
{
	for ( int index = 0 ; index < toolbar_button_count ; ++index )
	{
		const toolbar_button button = static_cast< toolbar_button >( index ) ;
		target.set_button_text( button, toolbar_text( button, translation_mode, preferred_gui_lang ) ) ;
	}
}
