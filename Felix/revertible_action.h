#pragma once

#include "undoable_action.h"
#include "memory_local.h"
#include <boost/function.hpp>

namespace action
{
	/** Base class for actions that are rolled back by restoring old TM.
	*/
	class ActionRevertible : public UndoableAction
	{
	public:
		mem_engine::memory_pointer m_old ;
		mem_engine::memory_pointer m_new ;

		//! The memory's own records, each with a copy of how it was before the action
		typedef std::pair<mem_engine::record_pointer, mem_engine::record_pointer> backup_type ;
		std::vector<backup_type> m_backups ;
		//! True once redo() has changed the memory. Until then, undo() does nothing.
		bool m_done ;
		//! How many records the last redo() left as they were
		size_t m_num_left ;

		ActionRevertible(mem_engine::memory_pointer mem) :
			m_new(mem),
			m_old(new mem_engine::memory_local(mem->get_properties())),
			m_done(false),
			m_num_left(0)
		{
		}

		//! Undoes the action by rolling back the TM
		void undo();

		mem_engine::memory_pointer locked_memory();

		typedef boost::function<wstring (wstring text)> text_change ;
		//! What to do with a record whose source or translation would be empty
		enum if_empty { LEAVE_AS_IT_WAS, DROP } ;

		//! Applies `change` to the source, translation and context of every record.
		//! It backs up every record and works out every new text first, and changes
		//! nothing if that fails. If putting the records back fails, it restores the
		//! memory as it was. Either way, the error is passed on and there is nothing
		//! to undo (#122).
		void change_records(text_change change, if_empty empty) ;

	private:
		//! Puts back the records and memory info from `backups`
		void restore(const std::vector<backup_type> &backups) ;
	} ;
}
