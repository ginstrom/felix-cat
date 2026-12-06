#pragma once

#include "record.h"
#include "TranslationMemory.h"
#include "miscwrappers.h"
#include "matcher.h"

namespace mem_search
{
	using namespace mem_engine ;

	// This class runs searches using the search terms provided.
	class search_runner
	{
		std::vector<wstring> m_terms ;
		std::vector<matcher_ptr> m_matchers ;
		wstring m_required_name ;

	public:
		// term management...
		const std::vector<wstring> &get_terms();
		void add_term(const wstring term);
		void remove_term(const size_t i);
		void clear_terms();

		// Get all the matches for a given memory
		void get_matches(memory_pointer mem, search_match_container& matches);
		// The same for a remote memory, which has no record list: the server's
		// concordance gives the candidates for the longest plain-text term
		// (untagged, source: or trans:; not regex:), and every term filters
		// them. Without such a term, nothing is asked and nothing matches.
		// A remote search can miss records that a local search would find:
		// - concordance returns at most the server's max_results records per
		//   field (memory_remote logs a note when an answer is that full);
		// - the server doesn't search context, which an untagged term does;
		// - a memory with normalize_case off matches case-sensitively on the
		//   server, while the local filter ignores case;
		// - the server matches tag-stripped text, so a term containing markup
		//   finds nothing remotely.
		void get_remote_matches(memory_pointer mem, search_match_container& matches);

		void set_matchers();
		bool is_wanted_mem(memory_pointer mem);
		// Does the record match our terms?
		bool is_match(const record_pointer rec) const;

	};

}