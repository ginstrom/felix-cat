#pragma once

#include "ui.h"


CString save_memory_file(const wstring last_save, const CString filename);
CString save_glossary_file(const wstring last_save, const CString filename);

CString save_file(
	const wstring last_save,
	const CString filename,
	const CString title,
	filter_array file_filter,
	const CString default_ext);

/**
 * The folder an Open or Save dialog starts in, from the last location used:
 * `last_save` itself if it is a folder, otherwise its folder part. Empty if
 * it has none, such as "" or a bare file name (CPath::RemoveFileSpec would
 * assert on those: common/Path.h:463).
 */
inline wstring dialog_start_folder(const wstring &last_save)
{
	if (last_save.empty())
	{
		return wstring();
	}
	if (file::CPath(CString(last_save.c_str())).IsDirectory())
	{
		return last_save;
	}
	if (last_save.find_first_of(L"\\/:") == wstring::npos)
	{
		return wstring();
	}
	std::vector<wchar_t> buffer(last_save.begin(), last_save.end());
	buffer.resize((std::max)(buffer.size() + 1, static_cast<size_t>(MAX_PATH)), L'\0');
	if (::PathRemoveFileSpecW(&buffer[0]))
	{
		return wstring(&buffer[0]);
	}
	return wstring();
}

/**
 * Wraps the new file open dialog 
 */
class file_open_dialog
{

	CComPtr<IFileOpenDialog> m_dialog;

	wstring m_last_save;
	CString m_title;
	filter_array m_file_filter;
	CString m_default_ext;
	bool m_allow_multi{ false };

public:
	void set_last_save(const wstring last_save)
	{
		m_last_save = dialog_start_folder(last_save);
	}
	wstring get_last_save() const
	{
		return m_last_save;
	}
	void set_title(const CString title)
	{
		m_title = title;
	}
	void set_file_filter(filter_array file_filter)
	{
		m_file_filter = file_filter;
	}
	void set_default_ext(const CString default_ext)
	{
		m_default_ext = default_ext;
	}
	void allow_multi_select()
	{
		m_allow_multi = true;
	}

	bool show()
	{
		COM_ENFORCE(m_dialog.CoCreateInstance(CLSID_FileOpenDialog), L"Failed to create file open dialog");
		m_dialog->SetFileTypes(m_file_filter.size(), &m_file_filter[0]);
		m_dialog->SetTitle(m_title);

		if (!m_last_save.empty() && file::CPath(CString(m_last_save.c_str())).IsDirectory())
		{
			PIDLIST_ABSOLUTE pidl;
			if (SUCCEEDED(::SHParseDisplayName(m_last_save.c_str(), nullptr, &pidl, SFGAO_FOLDER, 0)))
			{
				CComPtr<IShellItem> psi;
				if (SUCCEEDED(::SHCreateShellItem(nullptr, nullptr, pidl, &psi)))
				{
					m_dialog->SetFolder(psi);
					ILFree(pidl);
				}
			}
		}
		m_dialog->SetDefaultExtension(m_default_ext);

		if (m_allow_multi)
		{
			DWORD options{ 0 };
			COM_ENFORCE(m_dialog->GetOptions(&options), L"Failed to get dialog options");
			COM_ENFORCE(m_dialog->SetOptions(options | FOS_ALLOWMULTISELECT), L"Failed to allow multi-select in open file dialog");
		}

		HRESULT hr = m_dialog->Show(::GetForegroundWindow());

		if (!SUCCEEDED(hr))
		{
			return false;
		}
		return true;
	}

	CString get_open_destination()
	{
		CComPtr<IShellItem> item;

		COM_ENFORCE(m_dialog->GetResult(&item), L"Failed to get result from open file dialog");

		LPOLESTR pwsz = nullptr;
		COM_ENFORCE(item->GetDisplayName(SIGDN_FILESYSPATH, &pwsz), L"Failed to get display name");
		CString destination(pwsz);
		::CoTaskMemFree(pwsz);
		return destination;
	}

	std::vector<CString> get_open_destinations()
	{
		std::vector<CString> destinations;

		CComPtr<IShellItemArray> item_array;
		COM_ENFORCE(m_dialog->GetResults(&item_array), L"Failed to get results from open file dialog");

		DWORD count{ 0 };
		COM_ENFORCE(item_array->GetCount(&count), L"Failed to get item count from open file dialog");
		for (DWORD i = 0; i < count; i++)
		{
			CComPtr<IShellItem> item;
			ATLTRACE("Getting shell item at position %d", i);
			COM_ENFORCE(item_array->GetItemAt(i, &item), L"Failed to retrieve shell item");
			LPWSTR pszName = nullptr;
			COM_ENFORCE(item->GetDisplayName(SIGDN_FILESYSPATH, &pszName), L"Failed to get display name");
			destinations.push_back(CString(pszName));
			::CoTaskMemFree(pszName);
		}

		return destinations;
	}

	UINT get_selected_index()
	{
		UINT result = 0;
		COM_ENFORCE(m_dialog->GetFileTypeIndex(&result), L"Failed to get file type index");
		return result;
	}
};

class file_save_dialog
{
	wstring m_last_save;
	CString m_filename;
	CString m_title;
	filter_array m_file_filter;
	CString m_default_ext;

	CComPtr<IFileSaveDialog> m_dialog;

public:

	void set_last_save(const wstring last_save)
	{
		m_last_save = dialog_start_folder(last_save);
	}
	wstring get_last_save() const
	{
		return m_last_save;
	}
	void set_filename(const CString filename)
	{
		if (! filename.IsEmpty())
		{
			file::CPath path(filename);
			m_filename = path.FindFileName();
		}
		else
		{
			m_filename = filename;
		}
	}
	void set_title(const CString title)
	{
		m_title = title;
	}
	void set_file_filter(filter_array file_filter)
	{
		m_file_filter = file_filter;
	}
	void set_default_ext(const CString default_ext)
	{
		m_default_ext = default_ext;
	}

	bool show()
	{
		COM_ENFORCE(m_dialog.CoCreateInstance(CLSID_FileSaveDialog), L"Failed to create file save dialog");

		m_dialog->SetFileTypes(m_file_filter.size(), &m_file_filter[0]);
		m_dialog->SetTitle(m_title);
		if (!m_filename.IsEmpty())
		{
			m_dialog->SetFileName(m_filename);
		}
		if (!m_last_save.empty() && file::CPath(CString(m_last_save.c_str())).IsDirectory())
		{
			PIDLIST_ABSOLUTE pidl;
			if (SUCCEEDED(::SHParseDisplayName(m_last_save.c_str(), nullptr, &pidl, SFGAO_FOLDER, 0)))
			{
				CComPtr<IShellItem> psi;
				if (SUCCEEDED(::SHCreateShellItem(nullptr, nullptr, pidl, &psi)))
				{
					m_dialog->SetFolder(psi);
					ILFree(pidl);
				}
			}
		}
		m_dialog->SetDefaultExtension(m_default_ext);

		HRESULT hr = m_dialog->Show(::GetForegroundWindow());

		if (!SUCCEEDED(hr))
		{
			return false;
		}
		return true;
	}

	CString get_save_destination()
	{
		CComPtr<IShellItem> item;

		COM_ENFORCE(m_dialog->GetResult(&item), L"Failed to get result from save file dialog");

		LPOLESTR pwsz = nullptr;
		COM_ENFORCE(item->GetDisplayName(SIGDN_FILESYSPATH, &pwsz), L"Failed to get display name");
		CString destination(pwsz);
		::CoTaskMemFree(pwsz);
		return destination;
	}

	UINT get_selected_index()
	{
		UINT result = 0;
		COM_ENFORCE(m_dialog->GetFileTypeIndex(&result), L"Failed to get file type index");
		return result;
	}

};

inline CString save_file(
	const wstring last_save,
	const CString filename,
	const CString title,
	filter_array file_filter,
	const CString default_ext)
{
	file_save_dialog dialog; 
	dialog.set_filename(filename);
	dialog.set_title(title);
	dialog.set_file_filter(file_filter);
	dialog.set_default_ext(default_ext);
	dialog.set_last_save(last_save);

	if (!dialog.show())
	{
		return L"";
	}
	return dialog.get_save_destination();
}

inline CString save_memory_file(const wstring last_save, const CString filename)
{
	CString dialog_title;
	dialog_title.FormatMessage(IDS_SAVE, resource_string(IDS_MEMORY));

	return save_file(last_save, filename, dialog_title, get_mem_save_filter(), L"ftm");
}
inline CString save_glossary_file(const wstring last_save, const CString filename)
{
	CString dialog_title;
	dialog_title.FormatMessage(IDS_SAVE, resource_string(IDS_GLOSSARY));

	return save_file(last_save, filename, dialog_title, get_gloss_save_filter(), L"fgloss");
}
