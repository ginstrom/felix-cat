#include "stdafx.h"
#include "action_strip_tags.h"
#include "tag_stripper.h"

namespace action
{
	//! Strips the tags from all records in the TM.
	//! A record whose source or translation becomes empty is dropped; Undo puts it back.
	void ActionStripTags::redo()
	{
		this->change_records(strip_tags_only, DROP) ;
	}

	wstring ActionStripTags::name()
	{
		return R2WSTR(IDS_ACTION_STRIP_TAGS) ;
	}
}
