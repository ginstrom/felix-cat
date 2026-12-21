/*!
	@file trans_history.h
	@brief Whether the translation history component is installed (#94, #14).
 */

#pragma once

/** Returns true if the translation history COM server is registered.

	Felix's installer doesn't include it, and using translation history without it
	gives a COM error. "Use translation history" is ignored if this is false.
 */
inline bool is_trans_history_installed(LPCWSTR server_name)
{
	CLSID class_id ;
	return SUCCEEDED(::CLSIDFromProgID(server_name, &class_id)) ;
}

const LPCWSTR WORD_TRANS_HISTORY_SERVER = L"FelixTransHistory.Word" ;
const LPCWSTR EXCEL_TRANS_HISTORY_SERVER = L"FelixTransHistory.Excel" ;
