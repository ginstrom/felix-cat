#include "stdafx.h"
#include "revertible_action.h"
#include "boost/function.hpp"
#include "logging.h"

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

		//! A record and its new text
		struct record_change
		{
			mem_engine::record_pointer record ;
			wstring source ;
			wstring trans ;
			wstring context ;
		} ;
	}

	void ActionRevertible::undo()
	{
		using namespace mem_engine;
		// clear_memory() doesn't check the lock, but add_record() does
		if (m_new->is_locked())
		{
			return ;
		}
		// The action didn't change anything, so there's nothing to put back (#122)
		if (! m_done)
		{
			return ;
		}
		restore(m_backups) ;
	}

	// Put back the records themselves, not the copies, so that they keep their IDs
	// and a record that's still shown is the one in the memory (#75). restore_record()
	// also keeps a record whose source or translation is empty (#122).
	void ActionRevertible::restore(const std::vector<backup_type> &backups)
	{
		using namespace mem_engine;
		m_new->clear_memory() ;
		std::vector<record_pointer> records ;
		FOREACH(const backup_type &backup, backups)
		{
			copy_record(backup.second, backup.first) ;
			records.push_back(backup.first) ;
		}
		m_new->restore_records(records) ;
		mem_engine::copy_mem_info(m_old, m_new) ;
	}

	mem_engine::memory_pointer ActionRevertible::locked_memory()
	{
		return m_new->is_locked() ? m_new : mem_engine::memory_pointer() ;
	}

	void ActionRevertible::change_records(text_change change, if_empty empty)
	{
		using namespace mem_engine;
		if (m_new->is_locked())
		{
			return ;
		}
		m_done = false ;

		// 1. Back up every record and work out its new text. Nothing is changed yet.
		std::vector<backup_type> backups ;
		std::vector<record_change> changes ;
		std::vector<record_pointer> left ;
		FOREACH(record_pointer rec, m_new->get_records() | ad::map_values)
		{
			record_pointer copy = rec->clone() ;
			copy_record(rec, copy) ;
			backups.push_back(backup_type(rec, copy)) ;

			record_change next = { rec,
				change(rec->get_source_rich()),
				change(rec->get_trans_rich()),
				change(rec->get_context_rich()) } ;
			// add_record() refuses an empty source or translation
			if (next.source.empty() || next.trans.empty())
			{
				if (empty == LEAVE_AS_IT_WAS)
				{
					left.push_back(rec) ;
				}
				else
				{
					logging::log_warn("Dropped a record whose source or translation became empty") ;
				}
				continue ;
			}
			changes.push_back(next) ;
		}
		m_old->clear_memory() ;
		mem_engine::copy_mem_info(m_new, m_old) ;

		// 2. Change the memory. If that fails, put it back as it was.
		const bool was_saved = m_new->is_saved() ;
		// add_record() would give these records new IDs if they still counted as used
		const std::set<size_t> used_ids = m_new->forget_used_ids() ;
		try
		{
			m_new->clear_memory() ;
			mem_engine::copy_mem_info(m_old, m_new) ;
			// As before, records that now have the same text are added only once.
			trans_set records ;
			FOREACH(const record_change &next, changes)
			{
				next.record->set_source(next.source) ;
				next.record->set_trans(next.trans) ;
				next.record->set_context(next.context) ;
				records.insert(next.record) ;
			}
			FOREACH(record_pointer rec, records)
			{
				m_new->add_record(rec) ;
			}
			// last, so that a changed record with the same text isn't refused
			m_new->restore_records(left) ;
		}
		catch (...)
		{
			restore(backups) ;
			m_new->remember_used_ids(used_ids) ;
			m_new->set_saved_flag(was_saved) ;
			throw ;
		}

		// including the IDs of records that were dropped (#150)
		m_new->remember_used_ids(used_ids) ;
		m_backups.swap(backups) ;
		m_num_left = left.size() ;
		m_done = true ;
	}
}
