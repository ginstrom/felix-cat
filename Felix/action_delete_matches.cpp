#include "stdafx.h"
#include "action_delete_matches.h"

namespace action
{
	using namespace mem_engine ;

	ActionDeleteMatches::ActionDeleteMatches(model_iface_ptr controller,
		match_vec &matches) : 
		m_controller(controller),
		m_matches(matches)
	{

	}

	void ActionDeleteMatches::undo()
	{
		// Restore each memory's records together (#124)
		std::map<size_t, std::vector<record_pointer> > deleted ;
		FOREACH(search_match_ptr match, m_matches)
		{
			deleted[match->get_memory_id()].push_back(match->get_record()) ;
		}
		typedef std::pair<const size_t, std::vector<record_pointer> > memory_records ;
		FOREACH(const memory_records &entry, deleted)
		{
			memory_pointer mem = find_open_memory(entry.first) ;
			if (mem)
			{
				mem->restore_records(entry.second) ;
			}
		}
	}

	void ActionDeleteMatches::redo()
	{
		FOREACH(search_match_ptr match, m_matches)
		{
			memory_pointer mem = find_open_memory(match->get_memory_id()) ;
			if (mem)
			{
				mem->erase(match->get_record()) ;
			}
		}
	}

	// get_memory_by_id() throws if the memory has been closed since the delete (#136)
	memory_pointer ActionDeleteMatches::find_open_memory(size_t id)
	{
		FOREACH(memory_pointer mem, m_controller->get_memories()->get_memories())
		{
			if (mem->get_id() == id)
			{
				return mem ;
			}
		}
		return memory_pointer() ;
	}

	memory_pointer ActionDeleteMatches::locked_memory()
	{
		FOREACH(search_match_ptr match, m_matches)
		{
			memory_pointer mem = m_controller->get_locked_memory(match->get_memory_id()) ;
			if (mem)
			{
				return mem ;
			}
		}
		return memory_pointer() ;
	}

	wstring ActionDeleteMatches::name()
	{
		return R2WSTR(IDS_ACTION_DELETE_MATCHES) ;
	}
}
