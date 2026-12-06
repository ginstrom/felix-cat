/*!
	@brief Small WinHTTP helpers shared by the update check and the
	Memory Serves transport.
 */
#pragma once

#include <winhttp.h>
#include <sstream>
#include <string>

#pragma comment(lib, "winhttp.lib")

namespace winhttp
{
	//! Closes a WinHTTP handle on scope exit.
	class internet_handle
	{
		HINTERNET m_handle ;
		internet_handle(const internet_handle&) ;
		internet_handle& operator=(const internet_handle&) ;
	public:
		explicit internet_handle(HINTERNET handle) : m_handle(handle) {}
		~internet_handle() { if (m_handle) { ::WinHttpCloseHandle(m_handle) ; } }
		operator HINTERNET() const { return m_handle ; }
	} ;

	//! "<step> failed (error <code>)", with the code from GetLastError.
	//! Call it straight after the failing WinHTTP call.
	inline std::string last_error(const char *step)
	{
		const DWORD code = ::GetLastError() ;	// before anything can overwrite it
		std::ostringstream out ;
		out << step << " failed (error " << code << ")" ;
		return out.str() ;
	}
}
