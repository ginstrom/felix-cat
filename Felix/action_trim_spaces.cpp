#include "stdafx.h"
#include "action_trim_spaces.h"
#include "RegisterGlossDlg.h" // trim_spaces

namespace action
{
	//! Trims the spaces from all records in the TM.
	//! Backs up TM so it can be undone.
	//! A record whose source or translation is empty, or would be empty after
	//! trimming, is left as it was (#122).
	void ActionTrimSpaces::redo()
	{
		this->change_records(trim_text, LEAVE_AS_IT_WAS) ;
	}

	//! Says how many records were left as they were, if any
	wstring ActionTrimSpaces::notice()
	{
		if (! m_done || ! m_num_left)
		{
			return wstring() ;
		}
		return wstring(static_cast<LPCWSTR>(system_message_w(IDS_TRIM_SPACES_LEFT, static_cast<LPCWSTR>(int_arg_w(static_cast<int>(m_num_left)))))) ;
	}

	//! Returns string value of resource ID (for localization)
	wstring ActionTrimSpaces::name()
	{
		return R2WSTR(IDS_ACTION_TRIM_SPACES) ;
	}
}
