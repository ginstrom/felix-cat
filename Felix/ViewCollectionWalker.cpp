#include "StdAfx.h"
#include "ViewCollectionWalker.h"

using namespace except ;

bool is_source_tag( wstring id, tag_name_holder &tags )
{
	return id == tags.source_tag || id == tags.dummy_source_id;
}
bool is_trans_tag( wstring id, tag_name_holder &tags )
{
	return id == tags.trans_tag || id == tags.dummy_trans_id;
}
bool is_other_tag( wstring id, tag_name_holder &tags )
{
	return id != tags.refcount_id
		&& id != tags.created_id
		&& id != tags.modified_id
		&& id != tags.memory_id
		&& id != tags.rich_query_id
		&& id != tags.rich_source_id
		&& id != L"context_tmp"	// the "No context" text of a new glossary entry (#126)
		// other rows on the full pages that aren't extra fields (#131)
		&& id != L"mem"
		&& id != L"created"
		&& id != L"refcount";
}

void CViewCollectionWalker::CheckLinkUrl( element_wrapper_ptr element, const wstring doc_path ) const
{
	const wstring tag_name = element->get_tag() ;

	if ( boost::iequals( tag_name, L"A" ))
	{
		RepairLinkUrl(element, doc_path);
	}
}

void CViewCollectionWalker::RepairLinkUrl( element_wrapper_ptr element, const wstring doc_path ) const
{
	wstring href = element->get_attribute(L"HREF") ;

	if (str::left(href, 8) != L"file:///")
	{
		return ;
	}

	href = href.substr(8) ;

	// doc_url = "file://D:\Users\RyanVista\AppData\Local\Felix\html\en\start.html"
	wstring doc ;
	if (str::left(doc_path, 7) == L"file://")
	{
		doc = doc_path.substr(7) ;
	}
	else
	{
		doc = doc_path ;
	}

	// "bar.html" -> "file:///C:/Users/RyanVista/AppData/Local/Felix/html/en/bar.html"
	if ( str::left( href, doc.size() ) == doc )
	{
		element->set_attribute(L"HREF", href.substr(doc.size())) ;
	}
	// "/foo.html" -> "file:///C:/foo.html"
	else
	{
		element->set_attribute(L"HREF", href.substr(href.find_last_of(L':')+1)) ;
	}
}

void CViewCollectionWalker::SetReliabilityFromElement( element_wrapper_ptr element, record_pointer & record ) const
{
	// a space typed at the end is saved as "&nbsp;"
	wstring rel_text = element->get_inner_text() ;
	boost::replace_all( rel_text, L"&nbsp;", L" " ) ;
	boost::trim( rel_text ) ;
	if ( ! rel_text.empty() ) 
	{
		record->set_reliability( boost::lexical_cast< size_t >( rel_text ) ) ;
	}
}

void CViewCollectionWalker::SetValidatedFromElement( element_wrapper_ptr element, record_pointer & record ) const
{
	wstring val = element->get_inner_text();

	boost::to_lower( val ) ;

	if ( val == L"true" || val == L"yes" )	
	{
		record->set_validated_on() ;
	}
	else
	{
		record->set_validated_off() ;
	}
}

void CViewCollectionWalker::SetItemFromElement( element_wrapper_ptr element, record_pointer rec, wstring id ) const
{
	const wstring tag_str = element->get_tag() ;

	if (boost::iequals(tag_str, L"td"))
	{
		rec->set_item( id, element->get_inner_text() ) ;
	}
}

void CViewCollectionWalker::ElementToRecord( element_wrapper_ptr element, record_pointer rec ) const
{
	tag_name_holder &tags = tag_name_holder::instance() ;
	const wstring id = element->get_id() ;

	if ( id.empty() )
	{
		return ;
	}

	if ( is_source_tag(id, tags) )	
	{
		rec->set_source( element->get_inner_text() ) ;
		return ;
	}

	if ( is_trans_tag(id, tags) )		
	{
		rec->set_trans( element->get_inner_text() ) ;
		return ;
	}

	if ( id == tags.context_tag )		
	{
		rec->set_context( element->get_inner_text() ) ;
		return ;
	}

	if ( id == tags.reliability_tag ) 
	{
		try
		{
			SetReliabilityFromElement( element, rec ) ;
		}
		catch (boost::bad_lexical_cast &)
		{
			// the rest of the record must still be saved
			logging::log_warn("Edit Mode: the reliability isn't a number, so it wasn't changed") ;
		}
		return ;
	}

	if ( id == tags.validated_tag )	
	{
		SetValidatedFromElement( element, rec ) ;
		return ;
	}


	// final check
	if ( is_other_tag(id, tags)
		)
	{
		SetItemFromElement( element, rec, id ) ;
	}
}

void CViewCollectionWalker::AddRecordToList( record_pointer rec,  
											MemoryControllerType memories,  
											SearchMatchType match,  
											MatchListType &match_list ) const
{
	BANNER("CViewCollectionWalker::AddRecordToList") ;
	rec->modify() ;

	MemPtr mem ;
	try
	{
		mem = memories->get_memory_by_id(match->get_memory_id()) ;
	}
	catch (CProgramException& )
	{
		mem = memories->get_first_memory() ;
	}

	mem->add_record( rec ) ;

	match->set_record( rec ) ;
	match->set_values_to_record() ;

	// add the match to our match list
	match_list += match ;
	ATLTRACE(" ... Record added\n\n") ;
}

void CViewCollectionWalker::RecordToElement( element_wrapper_ptr element, record_pointer rec ) const
{
	tag_name_holder &tags = tag_name_holder::instance() ;
	const wstring id = element->get_id() ;

	if ( id == tags.source_tag )
	{
		element->set_inner_text( rec->get_source_rich() ) ;
		return ;
	}

	if ( id == tags.trans_tag )
	{
		element->set_inner_text( rec->get_trans_rich() ) ;
		return ;
	}

	if ( id == tags.context_tag )
	{
		element->set_inner_text( rec->get_context_rich() ) ;
		return ;
	}

	// dummy stuff
	if ( id == tags.dummy_source_id || id == tags.dummy_trans_id )
	{
		element->set_inner_text( wstring() ) ;
		return ;
	}
}

CViewCollectionWalker::CViewCollectionWalker( void )
{

}

CViewCollectionWalker::~CViewCollectionWalker( void )
{

}

void CViewCollectionWalker::EraseRecord( SearchMatchType match, MemoryControllerType memories ) const
{
	BANNER("CViewCollectionWalker::EraseRecord") ;
	try
	{
		memories->remove_record( match->get_record(), match->get_memory_id() ) ;
		ATLTRACE(" ... Record erased\n\n") ;
	}
	catch (except::CProgramException &e)
	{
		logging::log_error("Failed to delete record: memory not found") ;
		logging::log_exception(e) ;
		e.notify_user("Failed to delete record: memory not found") ;
	}
}