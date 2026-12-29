// App2.cpp : Implementation of CApp2

#include "stdafx.h"
#include "App2.h"
#include "FelixApp.h"
#include "query.h"
#include "TranslationMemory.h"

using namespace except ;

// CApp2

STDMETHODIMP CApp2::InterfaceSupportsErrorInfo(REFIID riid)
{
	static const IID* arr[] = 
	{
		&IID_IApp2
	};

	return supports_error_info(arr, 1u, riid) ;
}

// A new object for one read of a property. The holder takes the first reference,
// so the object is freed if anything fails later.
namespace
{
	template< class OBJECT, class INTERFACE >
	HRESULT create_for_caller( CComObject< OBJECT > **object, CComPtr< INTERFACE > &holder )
	{
		HRESULT hr = CComObject< OBJECT >::CreateInstance( object ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		hr = (*object)->QueryInterface( &holder ) ;
		if ( FAILED( hr ) )
		{
			delete *object ;
		}
		return hr ;
	}

	// #139: one shared collection, refilled on every read, broke a For Each loop
	// that was still running over it. So each read gets its own, as Records does (#114).
	HRESULT get_memory_list( model_iface_ptr model, IMemories **pVal )
	{
		CComObject< CMemories > *memories = NULL ;
		CComPtr< IMemories > holder ;
		HRESULT hr = create_for_caller( &memories, holder ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		hr = memories->set_model( model ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		*pVal = holder.Detach() ;
		return S_OK ;
	}

	// The same for match lists (#139). No matches to copy (no glossary window) gives
	// an empty list.
	HRESULT get_match_list( mem_engine::felix_query *matches, ISearchResults **pVal )
	{
		CComObject< CSearchResults > *results = NULL ;
		CComPtr< ISearchResults > holder ;
		HRESULT hr = create_for_caller( &results, holder ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		if ( matches )
		{
			hr = results->set_matches( matches ) ;
			if ( FAILED( hr ) )
			{
				return hr ;
			}
		}
		*pVal = holder.Detach() ;
		return S_OK ;
	}
}

// memories/glossaries
STDMETHODIMP CApp2::get_Memories(IMemories **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		return get_memory_list( app::get_app().get_model(), pVal ) ;
	}
	FELIX_AUTO_CATCH("get_Memories method of App2 class")

	return E_FAIL ;
}
STDMETHODIMP CApp2::get_Glossaries(IMemories **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		return get_memory_list( app::get_app().get_glossary_window()->get_model(), pVal ) ;
	}
	FELIX_AUTO_CATCH("get_Glossaries method of App2 class")

	return E_FAIL ;
}

// memory/glossary windows
STDMETHODIMP CApp2::get_MemoryWindow(IMemoryWindow **pVal)
{
	try
	{
		if (m_memory_window)
		{
			m_memory_window->set_window(app::get_app().get_window_interface()) ;
			return m_memory_window->QueryInterface(pVal) ;
		}
	}
	FELIX_AUTO_CATCH("get_MemoryWindow method of App2 class")

	return E_FAIL ;
}
STDMETHODIMP CApp2::get_GlossaryWindow(IMemoryWindow **pVal)
{
	try
	{
		if (m_glossary_window)
		{
			m_glossary_window->set_window(app::get_app().get_glossary_window()->get_window_interface()) ;
			return m_glossary_window->QueryInterface(pVal) ;
		}
	}
	FELIX_AUTO_CATCH("get_GlossaryWindow method of App2 class")

	return E_FAIL ;
}

// active memory/glossary
namespace
{
	// #76: each read gets a new object connected to the model's first memory, so a
	// reference a script read earlier doesn't switch to another memory. If nothing is
	// loaded, the blank object is returned as before (decision 4), because
	// get_first_memory() would add a memory.
	HRESULT get_first_loaded( model_iface_ptr model, CComObject<CComMemory> *blank, IMemory **pVal )
	{
		if ( model->empty() )
		{
			return blank->QueryInterface( pVal ) ;
		}
		CComObject<CComMemory> *mem = NULL ;
		CComPtr< IMemory > holder ;
		HRESULT hr = create_for_caller( &mem, holder ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		mem->set_memory( model->get_first_memory() ) ;
		*pVal = holder.Detach() ;
		return S_OK ;
	}
}

STDMETHODIMP CApp2::get_ActiveMemory(IMemory **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		if (m_active_memory)
		{
			return get_first_loaded( app::get_app().get_model(), m_active_memory, pVal ) ;
		}
	}
	FELIX_AUTO_CATCH("get_ActiveMemory method of App2 class")

	return E_FAIL ;
}
STDMETHODIMP CApp2::get_ActiveGlossary(IMemory **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		if ( m_active_glossary)
		{
			// Only an open glossary window: get_glossary_window() would create one, which
			// can load glossaries from the history (decision 4: reading adds none).
			gloss_window_pointer gloss = app::get_app().get_open_glossary_window() ;
			if ( ! gloss )
			{
				return m_active_glossary->QueryInterface( pVal ) ;
			}
			return get_first_loaded( gloss->get_model(), m_active_glossary, pVal ) ;
		}
	}
	FELIX_AUTO_CATCH("get_ActiveGlossary method of App2 class")

	return E_FAIL ;
}

// current match
// Also a new object each time, so a match a script read earlier doesn't turn into
// another match (#139).
STDMETHODIMP CApp2::get_CurrentMatch(ISearchResult **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		CComObject< CSearchResult > *result = NULL ;
		CComPtr< ISearchResult > holder ;
		HRESULT hr = create_for_caller( &result, holder ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		result->set_match(app::get_app().get_current_match());
		*pVal = holder.Detach() ;
		return S_OK ;
	}
	FELIX_AUTO_CATCH("get_CurrentMatch method of App2 class")
		
	return E_FAIL ;
}


STDMETHODIMP CApp2::put_CurrentMatch(ISearchResult *pVal)
{
	try
	{
		pVal ;
		return S_OK ;
	}
	FELIX_AUTO_CATCH("put_CurrentMatch method of App2 class")
}

// current matches
STDMETHODIMP CApp2::get_CurrentMatches(ISearchResults **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		return get_match_list( app::get_app().get_current_matches(), pVal ) ;
	}
	FELIX_AUTO_CATCH("get_CurrentMatches method of App2 class")

	return E_FAIL ;
}
STDMETHODIMP CApp2::get_CurrentGlossMatches(ISearchResults **pVal)
{
	CHECK_OUT_PTR( pVal ) ;

	try
	{
		return get_match_list( app::get_app().get_current_gloss_matches(), pVal ) ;
	}
	FELIX_AUTO_CATCH("get_CurrentGlossMatches method of App2 class")

	return E_FAIL ;
}


STDMETHODIMP CApp2::ReflectChanges(ULONG RecId, BSTR Source, BSTR Trans)
{
	try
	{
		app::get_app().add_by_id(static_cast<size_t>(RecId),
			BSTR2wstring(Source),
			BSTR2wstring(Trans)) ;
	}
	FELIX_AUTO_CATCH( "ReflectChanges method of App2 class" ) ;

	return S_OK;
}
STDMETHODIMP CApp2::ReviewTranslation(ULONG RecId, BSTR Source, BSTR Trans)
{
	try
	{
		app::get_app().view_by_id(static_cast<size_t>(RecId),
			BSTR2wstring(Source),
			BSTR2wstring(Trans)) ;
	}
	FELIX_AUTO_CATCH( "ReviewTranslation method of App2 class" ) ;

	return S_OK;
}

HRESULT CApp2::FinalConstruct()
{
	HRESULT hr = CComObject<CComMemory>::CreateInstance(&m_active_memory) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_active_memory->AddRef() ;

	hr = CComObject<CComMemory>::CreateInstance(&m_active_glossary) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_active_glossary->AddRef() ;

	hr = CComObject<CMemoryWindow>::CreateInstance(&m_memory_window) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_memory_window->AddRef() ;

	hr = CComObject<CMemoryWindow>::CreateInstance(&m_glossary_window) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_glossary_window->AddRef() ;

	return hr ;
}

void CApp2::FinalRelease()
{
	if (m_active_memory)
	{
		m_active_memory->Release() ;
	}
	if (m_active_glossary)
	{
		m_active_glossary->Release() ;
	}
	// Every object created in FinalConstruct must be released: one that isn't
	// keeps a COM server lock for good, and a Felix started over COM never
	// exits once its clients let go.
	if (m_memory_window)
	{
		m_memory_window->Release() ;
	}
	if (m_glossary_window)
	{
		m_glossary_window->Release() ;
	}
}
