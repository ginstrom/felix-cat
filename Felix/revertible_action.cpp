#include "stdafx.h"
#include "revertible_action.h"
#include "boost/function.hpp"

namespace action
{
	namespace
	{
		//! Copies everything, including the ID and the last-modified date,
		//! which clone() doesn't keep.
		void copy_record(mem_engine::record_pointer from, mem_engine::record_pointer to)
		{
			to->internal_copy(from) ;
			to->set_creator(from->get_creator()) ;
			to->set_modified_by(from->get_modified_by()) ;
		}
	}

	void ActionRevertible::undo()
	{
		using namespace mem_engine;
		// clear_memory() doesn't check the lock, but add_record() does
		if (m_new->is_locked())
		{
			return ;
		}
		m_new->clear_memory() ;
		// Put back the records themselves, not the copies, so that they keep their IDs
		// and a record that's still shown is the one in the memory (#75).
		FOREACH(const backup_type &backup, m_backups)
		{
			copy_record(backup.second, backup.first) ;
			m_new->add_record(backup.first) ;
		}
		mem_engine::copy_mem_info(m_old, m_new) ;
	}

	mem_engine::memory_pointer ActionRevertible::locked_memory()
	{
		return m_new->is_locked() ? m_new : mem_engine::memory_pointer() ;
	}

	void ActionRevertible::back_up_tm(mem_engine::trans_set &records,
											boost::function<wstring (wstring text)> pred )
	{
		using namespace mem_engine;
		m_old->clear_memory() ;
		m_backups.clear() ;
		mem_engine::copy_mem_info(m_new, m_old) ;
		FOREACH(mem_engine::record_pointer rec, m_new->get_records() | ad::map_values)
		{
			mem_engine::record_pointer copy = rec->clone() ;
			copy_record(rec, copy) ;
			m_old->add_record(copy) ; // this throws if the record isn't valid, and undo() would too
			m_backups.push_back(backup_type(rec, copy)) ;
			rec->set_source(pred(rec->get_source_rich())) ;
			rec->set_trans(pred(rec->get_trans_rich())) ;
			rec->set_context(pred(rec->get_context_rich())) ;
			records.insert(rec) ;
		}
	}
}