#pragma once

#include "TranslationMemory.h"

/**
Support for undo/redo

Group of classes that provide undable/redoable actions.
*/
namespace action
{
	/**
	Base class for undoable/redoable actions.
	*/
	class UndoableAction
	{
	public:
		//! Returns the name for display in UI
		virtual wstring name() = 0 ;
		//! Undoes the action
		virtual void undo() = 0 ;
		//! Performs/re-performs the action
		virtual void redo() = 0 ;
		//! A locked memory that undo() or redo() would change, or NULL if there isn't one
		virtual mem_engine::memory_pointer locked_memory() { return mem_engine::memory_pointer() ; }
		//! Anything to add to the message after redo(), or empty
		virtual wstring notice() { return wstring() ; }
	};

	typedef std::shared_ptr<UndoableAction> undo_action_ptr ;
}
