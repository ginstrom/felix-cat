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

// memories/glossaries
STDMETHODIMP CApp2::get_Memories(IMemories **pVal)
{
	try
	{
		if (m_memories)
		{
			m_memories->set_model(app::get_app().get_model()) ;
			return m_memories->QueryInterface(pVal) ;
		}
	}
	FELIX_AUTO_CATCH("get_Memories method of App2 class")

	return E_FAIL ;
}
STDMETHODIMP CApp2::get_Glossaries(IMemories **pVal)
{
	try
	{
		if (m_glossaries)
		{
			m_glossaries->set_model(app::get_app().get_glossary_window()->get_model()) ;
			return m_glossaries->QueryInterface(pVal) ;
		}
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
		HRESULT hr = CComObject<CComMemory>::CreateInstance( &mem ) ;
		if ( FAILED( hr ) )
		{
			return hr ;
		}
		// The holder takes the first reference, so the object is freed if anything fails.
		CComPtr< IMemory > holder ;
		hr = mem->QueryInterface( &holder ) ;
		if ( FAILED( hr ) )
		{
			delete mem ;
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
			gloss_window_pointer gloss = app::get_app().m_glossary_windows.first_open() ;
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
STDMETHODIMP CApp2::get_CurrentMatch(ISearchResult **pVal)
{
	try
	{
		if ( m_current_match )
		{
			m_current_match->set_match(app::get_app().get_current_match());
			return m_current_match->QueryInterface(pVal) ;
		}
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
	try
	{
		if ( m_current_matches )
		{
			m_current_matches->set_matches(app::get_app().get_current_matches());
			return m_current_matches->QueryInterface(pVal) ;
		}
	}
	FELIX_AUTO_CATCH("get_CurrentMatches method of App2 class")

	return E_FAIL ;
}
STDMETHODIMP CApp2::get_CurrentGlossMatches(ISearchResults **pVal)
{
	try
	{
		if ( m_current_gloss_matches )
		{
			mem_engine::felix_query *matches = app::get_app().get_current_gloss_matches() ;
			if (matches)
			{
				m_current_gloss_matches->set_matches(matches);
			}
			return m_current_gloss_matches->QueryInterface(pVal) ;
		}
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
	HRESULT hr = MatchObject::CreateInstance( &m_current_match ) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_current_match->AddRef() ;

	hr = CComObject<CSearchResults>::CreateInstance(&m_current_matches) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_current_matches->AddRef() ;

	hr = CComObject<CSearchResults>::CreateInstance(&m_current_gloss_matches) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_current_gloss_matches->AddRef() ;

	hr = CComObject<CComMemory>::CreateInstance(&m_active_memory) ;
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

	hr = CComObject<CMemories>::CreateInstance(&m_glossaries) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_glossaries->AddRef() ;

	hr = CComObject<CMemories>::CreateInstance(&m_memories) ;
	if ( FAILED( hr ) )
	{
		return hr ;
	}
	m_memories->AddRef() ;

	return hr ;
}

void CApp2::FinalRelease()
{
	if ( m_current_match )
	{
		m_current_match->Release() ;
	}
	if ( m_current_matches )
	{
		m_current_matches->Release() ;
	}
	if ( m_current_gloss_matches )
	{
		m_current_gloss_matches->Release() ;
	}
	if (m_active_memory)
	{
		m_active_memory->Release() ;
	}
	if (m_active_glossary)
	{
		m_active_glossary->Release() ;
	}
	// These four were created in FinalConstruct but never released, so each
	// kept a COM server lock for good, and a Felix started over COM never
	// exited once its clients let go.
	if (m_memory_window)
	{
		m_memory_window->Release() ;
	}
	if (m_glossary_window)
	{
		m_glossary_window->Release() ;
	}
	if (m_glossaries)
	{
		m_glossaries->Release() ;
	}
	if (m_memories)
	{
		m_memories->Release() ;
	}
}