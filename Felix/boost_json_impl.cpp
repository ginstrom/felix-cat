// Boost.JSON is used through its separately compiled form: this is the one
// translation unit that includes <boost/json/src.hpp>, which holds the library's
// definitions. Every other file includes only <boost/json.hpp>.
#include "stdafx.h"

#pragma warning(push)
#pragma warning(disable : 4244 4267 4702)
#include <boost/json/src.hpp>
#pragma warning(pop)
