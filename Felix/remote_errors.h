/*!
	@brief The errors memory_remote throws for the user to read (#170).
 */
#pragma once

#include "Exceptions.h"

namespace mem_engine
{
	//! A failed add, update or delete on the server. what() is the whole
	//! message for the user: what couldn't be done and why, in plain words.
	//! The technical detail (WinHTTP function and code, HTTP status, the
	//! server's answer) goes to felix.log, not into the message.
	class remote_write_error : public except::CException
	{
	public:
		enum kind_type
		{
			unreachable,	//!< no HTTP answer: can't connect, name not found, timed out (the server may still have saved it)
			login_refused,	//!< 401, after the client's one new login
			no_permission,	//!< 403
			server_error,	//!< another HTTP error, with the server's message
			failed			//!< anything else
		} ;
		remote_write_error(kind_type kind, const CString message) :
			except::CException(message),
			m_kind(kind)
		{
		}
		kind_type kind() const { return m_kind ; }
	private:
		kind_type m_kind ;
	} ;

	//! The server refused the user name or password (401) while connecting
	//! or logging in. File > Connect adds its "check your user name and
	//! password" hint only to this.
	class remote_login_error : public except::CException
	{
	public:
		remote_login_error(const CString message) : except::CException(message) {}
	} ;
}
