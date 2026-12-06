#include "StdAfx.h"
#include "distance.h"
#include "../Felix/segment.h"
#include "test_paths.h"

#ifdef UNIT_TEST

#include <boost/test/unit_test.hpp>
#include <boost/json.hpp>

#include <fstream>
#include <iterator>
#include <sstream>

// The shared scoring vectors (contract C3): fixtures/scoring/vectors.json from the
// Memory Serves server, vendored in TestData\memory_serves\v1. They pin that the
// server's normalization and scores agree with Felix's CmpMaker and Distance.
// Felix is the reference; a failing vector means the vectors or the server are wrong.

BOOST_AUTO_TEST_SUITE( test_scoring_vectors )

	using namespace std ;
	namespace json = boost::json ;

	namespace
	{
		const double TOLERANCE = 1e-6 ;
		const char *FIELDS[] = { "name", "a", "b", "flags", "normalized_a", "normalized_b",
			"min_score", "score", "subscore" } ;
		const char *FLAGS[] = { "case", "width", "hira" } ;

		json::value load_vectors()
		{
			const CString path = test_paths::repo_path(_T("TestData\\memory_serves\\v1\\scoring\\vectors.json")) ;
			ifstream in(static_cast<LPCTSTR>(path), ios::binary) ;
			BOOST_REQUIRE_MESSAGE(in.good(), "can't open " << test_paths::narrow(path)) ;
			const string text((istreambuf_iterator<char>(in)), istreambuf_iterator<char>()) ;
			boost::system::error_code ec ;
			json::value parsed = json::parse(text, ec) ;
			BOOST_REQUIRE_MESSAGE(! ec, "vectors.json is not valid JSON: " << ec.message()) ;
			return parsed ;
		}

		wstring widen(const json::string &utf8)
		{
			if (utf8.empty())
			{
				return wstring() ;
			}
			const int size = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
				utf8.data(), static_cast<int>(utf8.size()), NULL, 0) ;
			BOOST_REQUIRE_MESSAGE(size > 0, "invalid UTF-8 in vectors.json") ;
			wstring result(size, 0) ;
			::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
				utf8.data(), static_cast<int>(utf8.size()), &result[0], size) ;
			return result ;
		}

		bool has_string(const json::object &o, const char *key)
		{
			const json::value *v = o.if_contains(key) ;
			return v && v->is_string() ;
		}
		bool has_number(const json::object &o, const char *key)
		{
			const json::value *v = o.if_contains(key) ;
			return v && v->is_number() ;
		}
		bool has_flag(const json::object &o, const char *key)
		{
			const json::value *v = o.if_contains(key) ;
			return v && v->is_bool() ;
		}
	}

	// A truncated or damaged copy must fail loudly, not pass on fewer vectors.
	BOOST_AUTO_TEST_CASE( test_vectors_file_has_the_c3_shape )
	{
		const json::value root = load_vectors() ;
		BOOST_REQUIRE( root.is_array() ) ;
		const json::array &vectors = root.as_array() ;
		BOOST_REQUIRE( ! vectors.empty() ) ;

		for (size_t i = 0 ; i < vectors.size() ; ++i)
		{
			BOOST_REQUIRE_MESSAGE( vectors[i].is_object(), "vector #" << i << " is not an object" ) ;
			const json::object &v = vectors[i].as_object() ;
			const string label = has_string(v, "name") ? string(v.at("name").as_string().c_str()) : string("#") + to_string(i) ;

			for (const char *field : FIELDS)
			{
				BOOST_CHECK_MESSAGE( v.contains(field), "vector " << label << " lacks \"" << field << "\"" ) ;
			}
			BOOST_CHECK_MESSAGE( has_string(v, "name") && has_string(v, "a") && has_string(v, "b")
				&& has_string(v, "normalized_a") && has_string(v, "normalized_b"),
				"vector " << label << ": name, a, b, normalized_a and normalized_b must be strings" ) ;
			BOOST_CHECK_MESSAGE( has_number(v, "min_score") && has_number(v, "score") && has_number(v, "subscore"),
				"vector " << label << ": min_score, score and subscore must be numbers" ) ;

			const json::value *flags = v.if_contains("flags") ;
			bool flags_ok = flags && flags->is_object() ;
			if (flags_ok)
			{
				for (const char *flag : FLAGS)
				{
					flags_ok = flags_ok && has_flag(flags->as_object(), flag) ;
				}
			}
			BOOST_CHECK_MESSAGE( flags_ok, "vector " << label << ": flags must hold booleans case, width and hira" ) ;
		}
	}

	// For every vector: CmpMaker's normalization of a and b, then Distance's score and
	// subscore on the normalized pair. Exactly four checks per vector.
	BOOST_AUTO_TEST_CASE( test_felix_agrees_with_every_vector )
	{
		const json::value root = load_vectors() ;
		BOOST_REQUIRE( root.is_array() && ! root.as_array().empty() ) ;

		for (const json::value &item : root.as_array())
		{
			BOOST_REQUIRE( item.is_object() ) ;
			const json::object &v = item.as_object() ;
			BOOST_REQUIRE( has_string(v, "name") && has_string(v, "a") && has_string(v, "b")
				&& has_string(v, "normalized_a") && has_string(v, "normalized_b")
				&& has_number(v, "min_score") && has_number(v, "score") && has_number(v, "subscore")
				&& v.contains("flags") && v.at("flags").is_object() ) ;
			const string name = v.at("name").as_string().c_str() ;
			const json::object &flags = v.at("flags").as_object() ;
			BOOST_REQUIRE( has_flag(flags, "case") && has_flag(flags, "width") && has_flag(flags, "hira") ) ;

			// CmpMaker(ignore_width, ignore_hira_kata, ignore_case)
			const CmpMaker cmp(flags.at("width").as_bool(), flags.at("hira").as_bool(), flags.at("case").as_bool()) ;
			const wstring normalized_a = widen(v.at("normalized_a").as_string()) ;
			const wstring normalized_b = widen(v.at("normalized_b").as_string()) ;

			BOOST_CHECK_MESSAGE( cmp.make_cmp(widen(v.at("a").as_string())) == normalized_a,
				"vector " << name << ": Felix's normalization of a differs from normalized_a" ) ;
			BOOST_CHECK_MESSAGE( cmp.make_cmp(widen(v.at("b").as_string())) == normalized_b,
				"vector " << name << ": Felix's normalization of b differs from normalized_b" ) ;

			Distance d(v.at("min_score").to_number<double>()) ;
			const double score = d.edist_score(normalized_a, normalized_b) ;
			const double expected_score = v.at("score").to_number<double>() ;
			BOOST_CHECK_MESSAGE( fabs(score - expected_score) <= TOLERANCE,
				"vector " << name << ": Felix's edist_score is " << score << ", the vector says " << expected_score ) ;

			const double subscore = d.subdist_score(normalized_a, normalized_b) ;
			const double expected_subscore = v.at("subscore").to_number<double>() ;
			BOOST_CHECK_MESSAGE( fabs(subscore - expected_subscore) <= TOLERANCE,
				"vector " << name << ": Felix's subdist_score is " << subscore << ", the vector says " << expected_subscore ) ;
		}
	}

BOOST_AUTO_TEST_SUITE_END()

#endif // UNIT_TEST
