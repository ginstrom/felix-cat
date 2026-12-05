/*!
	@brief Memory Serves connection strings (contract C7, design 5.6.3).

	Accepted, with an optional trailing slash and an optional http:// scheme:
	- http://host:port/api/v1/memories/<id>   (Memory Serves 3)
	- http://host:port/api/mems/<id>          (2.x, shown by 2.1.3's UI)
	- http://host:port/jsonapi/mems/<id>
	All of them give base http://host:port/api/v1 and the memory id.
	https:// is rejected: Memory Serves 3.0 has no HTTPS.
 */
#pragma once

#include <string>

namespace mem_engine
{
	struct connection_target
	{
		std::wstring base_url ;	//!< http://host:port/api/v1
		long memory_id ;
		connection_target() : memory_id(0) {}
	} ;

	//! Throws except::CException with the message the user sees.
	connection_target parse_connection_string(const std::wstring &conn) ;
}
