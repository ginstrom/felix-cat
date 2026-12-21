/*!
	@brief A private, empty HKEY_CURRENT_USER for unit tests.

	While the object exists, this process's HKEY_CURRENT_USER is a new, empty
	key, so a test neither depends on nor changes the settings of the machine
	it runs on. The key is deleted when the object goes out of scope.
 */
#pragma once

#ifdef UNIT_TEST

#include <stdexcept>

class TestHkcu
{
	CString m_path ;
	HKEY m_key ;

	TestHkcu(const TestHkcu&) ;
	TestHkcu& operator=(const TestHkcu&) ;

public:
	TestHkcu() : m_key(NULL)
	{
		m_path.Format(_T("Software\\FelixUnitTest-%lu"), ::GetCurrentProcessId()) ;
		// Left over only if an earlier test process was killed.
		::RegDeleteTree(HKEY_CURRENT_USER, m_path) ;
		// Not REG_OPTION_VOLATILE: a volatile key can't have ordinary subkeys.
		if (::RegCreateKeyEx(HKEY_CURRENT_USER, m_path, 0, NULL, REG_OPTION_NON_VOLATILE,
				KEY_ALL_ACCESS, NULL, &m_key, NULL) != ERROR_SUCCESS)
		{
			throw std::runtime_error("Failed to create the test registry key") ;
		}
		if (::RegOverridePredefKey(HKEY_CURRENT_USER, m_key) != ERROR_SUCCESS)
		{
			remove_key() ;
			throw std::runtime_error("Failed to redirect HKEY_CURRENT_USER") ;
		}
	}

	~TestHkcu()
	{
		::RegOverridePredefKey(HKEY_CURRENT_USER, NULL) ;
		remove_key() ;
	}

private:
	void remove_key()
	{
		::RegCloseKey(m_key) ;
		::RegDeleteTree(HKEY_CURRENT_USER, m_path) ;
	}
} ;

#endif // UNIT_TEST
