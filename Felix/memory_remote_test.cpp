/*!
	@brief Unit tests for memory_remote, against the one shared FakeTransport,
	which replays the vendored Memory Serves contract exchanges
	(TestData\memory_serves\v1\contract). No Python, no COM, no sockets.
*/

#include "StdAfx.h"
#include "memory_remote.h"
#include "record_local.h"

#ifdef UNIT_TEST

#include "fake_transport.h"
#include "string_logger.h"
#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE( test_memory_remote )

	using namespace mem_engine ;
	using namespace except ;
	using std::shared_ptr ;
	using std::vector ;
	using std::pair ;
	namespace json = boost::json ;

	namespace
	{
		// The contract fixtures' memory 1 ("Printer manual", 10 records) and
		// glossary 2, and the fixture user.
		const wchar_t *CONN_V1 = L"http://localhost:8765/api/v1/memories/1" ;
		const wchar_t *CONN_2X = L"http://localhost:8765/api/mems/1/" ;
		const wchar_t *CONN_GLOSS = L"http://localhost:8765/api/v1/memories/2" ;
		const wchar_t *USER = L"translator" ;
		const wchar_t *PASS = L"translator-pass" ;

		std::string narrow(const wstring &text)
		{
			return std::string(CW2A(text.c_str(), CP_UTF8)) ;
		}

		http_response json_response(int status, const json::value &body)
		{
			http_response r ;
			r.status = status ;
			r.body = json::serialize(body) ;
			return r ;
		}

		http_response error_response(int status, const char *code, const char *message)
		{
			json::object detail ;
			detail["code"] = code ;
			detail["message"] = message ;
			json::object body ;
			body["error"] = detail ;
			return json_response(status, body) ;
		}

		//! An API Record (contract C5).
		json::object record_json(size_t id, const wstring &source, const wstring &trans, long memory_id = 1)
		{
			json::object rec ;
			rec["id"] = static_cast<std::uint64_t>(id) ;
			rec["memory_id"] = memory_id ;
			rec["source"] = narrow(source) ;
			rec["trans"] = narrow(trans) ;
			rec["context"] = "" ;
			rec["created_by"] = "translator" ;
			rec["modified_by"] = "translator" ;
			rec["date_created"] = "2026-11-02T09:00:00Z" ;
			rec["last_modified"] = "2026-11-03T09:00:00Z" ;
			rec["reliability"] = 0 ;
			rec["validated"] = false ;
			rec["ref_count"] = 0 ;
			return rec ;
		}

		//! A search or gloss answer: {"matches": [...]} from (source, trans) pairs.
		http_response matches_response(const vector<pair<wstring, wstring>> &hits)
		{
			json::array matches ;
			size_t id = 100 ;
			for (auto hit = hits.begin() ; hit != hits.end() ; ++hit)
			{
				json::object match = record_json(id++, hit->first, hit->second) ;
				match["score"] = 1.0 ;
				matches.push_back(match) ;
			}
			json::object body ;
			body["matches"] = matches ;
			return json_response(200, body) ;
		}

		http_response one_hit(const wstring &source, const wstring &trans)
		{
			return matches_response(vector<pair<wstring, wstring>>(1, std::make_pair(source, trans))) ;
		}

		//! GET /memories/2: the fixtures' glossary (from memories-list).
		http_response glossary_response(FakeTransport &fake)
		{
			const json::value list = json::parse(fake.fixture("memories-list").response.body) ;
			return json_response(200, list.at("memories").at(1)) ;
		}

		//! Connects to the glossary (no fixture serves GET /memories/2 with a token).
		void connect_glossary(FakeTransport &fake, memory_remote &mem)
		{
			fake.script(fake.fixture("info").response) ;
			fake.script(fake.fixture("login-ok").response) ;
			fake.script(glossary_response(fake)) ;
			mem.connect(CONN_GLOSS, USER, PASS) ;
		}

		//! GET /memories/1 with this size.
		http_response memory_response(FakeTransport &fake, long size)
		{
			json::value body = json::parse(fake.fixture("memory-get").response.body) ;
			body.as_object()["size"] = size ;
			return json_response(200, body) ;
		}

		wstring header(const http_request &req, const wstring &name)
		{
			for (auto h = req.headers.begin() ; h != req.headers.end() ; ++h)
			{
				if (_wcsicmp(h->first.c_str(), name.c_str()) == 0)
				{
					return h->second ;
				}
			}
			return L"<none>" ;
		}

		json::object body_of(const http_request &req)
		{
			return json::parse(req.body).as_object() ;
		}

		std::string path_of(const http_request &req)
		{
			return FakeTransport::path_of(req.url) ;
		}

		std::string method_and_path(const http_request &req)
		{
			return narrow(req.method) + " " + path_of(req) ;
		}

		//! The requests with this method and path.
		size_t count_requests(const FakeTransport &fake, const std::string &request)
		{
			size_t count = 0 ;
			FOREACH(const http_request &req, fake.requests)
			{
				if (method_and_path(req) == request)
				{
					++count ;
				}
			}
			return count ;
		}

		//! The message of the except::CException f throws, or "no error".
		template <class F>
		std::string error_of(F f)
		{
			try
			{
				f() ;
			}
			catch (CException &e)
			{
				return std::string(CW2A(static_cast<LPCWSTR>(e.what()), CP_UTF8)) ;
			}
			return "no error" ;
		}

		record_pointer make_record(const wstring &source, const wstring &trans)
		{
			record_pointer rec(new record_local()) ;
			rec->set_source(source) ;
			rec->set_trans(trans) ;
			return rec ;
		}

		//! A memory_remote on the fake, not connected yet.
		struct remote_fixture
		{
			shared_ptr<FakeTransport> fake ;
			memory_remote mem ;

			remote_fixture() :
				fake(FakeTransport::from_fixtures()),
				mem(app_props::get_props(), .5, fake)
			{
			}

			const http_request &last() const
			{
				BOOST_REQUIRE(! fake->requests.empty()) ;
				return fake->requests.back() ;
			}
		} ;

		//! Connected to memory 1 as the fixture user.
		struct connected_fixture : remote_fixture
		{
			connected_fixture()
			{
				mem.connect(CONN_V1, USER, PASS) ;
			}

			//! Adds a record; the server gives it this id.
			record_pointer add(const wstring &source, const wstring &trans, size_t id)
			{
				record_pointer rec = make_record(source, trans) ;
				fake->script(json_response(201, record_json(id, source, trans))) ;
				mem.add_record(rec) ;
				return rec ;
			}
		} ;
	}

	// ---------------------------------------------------------------- the 14 behaviors kept from 3.0.x

	BOOST_FIXTURE_TEST_CASE( update, connected_fixture )
	{
		record_pointer record = add(L"dummy", L"dummy", 7) ;

		record_pointer modified = record->clone() ;
		modified->set_source(L"The modified source") ;

		fake->script(json_response(200, record_json(7, L"The modified source", L"dummy"))) ;
		mem.replace(record, modified) ;

		BOOST_CHECK_EQUAL(method_and_path(last()), "PUT /api/v1/memories/1/records/7") ;
		BOOST_CHECK_EQUAL(body_of(last()).at("source").as_string(), "The modified source") ;

		fake->script(memory_response(*fake, 1)) ;
		BOOST_CHECK_EQUAL( 1u, mem.size() ) ;
	}

	BOOST_FIXTURE_TEST_CASE( AddRecord, connected_fixture )
	{
		add(L"dummy", L"dummy", 7) ;
		BOOST_CHECK_EQUAL(method_and_path(last()), "POST /api/v1/memories/1/records") ;

		fake->script(memory_response(*fake, 1)) ;	// the info refresh after the write
		BOOST_CHECK_EQUAL( 1u, mem.size() ) ;
		BOOST_CHECK_EQUAL( false, mem.empty() ) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_by_id_exists, connected_fixture )
	{
		const size_t before = mem.size() ;

		fake->script(json_response(200, record_json(1, L"dummy", L"dummy"))) ;	// GET .../records/1
		fake->script(json_response(200, record_json(1, L"source", L"trans"))) ;	// PUT .../records/1
		record_pointer record = mem.add_by_id(1, L"source", L"trans") ;

		BOOST_CHECK_EQUAL(mem.size(), before) ;	// read again from the fixture after the write
		BOOST_CHECK_EQUAL(count_requests(*fake, "GET /api/v1/memories/1/records/1"), 1u) ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "PUT /api/v1/memories/1/records/1"), 1u) ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "POST /api/v1/memories/1/records"), 0u) ;

		// The PUT carries the new source and translation.
		BOOST_REQUIRE(fake->requests.size() >= 2) ;
		const http_request &put = fake->requests[fake->requests.size() - 2] ;	// before the info read
		BOOST_REQUIRE_EQUAL(method_and_path(put), "PUT /api/v1/memories/1/records/1") ;
		BOOST_CHECK_EQUAL(body_of(put).at("source").as_string(), "source") ;
		BOOST_CHECK_EQUAL(body_of(put).at("trans").as_string(), "trans") ;

		BOOST_CHECK_EQUAL((int)record->get_id(), 1) ;
		BOOST_CHECK(L"source" == record->get_source_rich()) ;
		BOOST_CHECK(L"trans" == record->get_trans_rich()) ;
	}

	BOOST_FIXTURE_TEST_CASE( GetMatchesSize1, connected_fixture )
	{
		fake->script(one_hit(L"I luv spam", L"Yes I do")) ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		BOOST_CHECK_EQUAL(method_and_path(last()), "POST /api/v1/memories/1/search") ;
		BOOST_CHECK_EQUAL(body_of(last()).at("field").as_string(), "source") ;
	}

	// from bug found with increment_refcount
	BOOST_FIXTURE_TEST_CASE( increment_refcount, connected_fixture )
	{
		fake->script(one_hit(L"I luv spam", L"Yes I do")) ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;

		mem.find_matches(matches, params) ;
		BOOST_REQUIRE_EQUAL(1u, matches.size()) ;

		record_pointer record = (*matches.begin())->get_record() ;

		BOOST_CHECK_EQUAL(0u, record->get_refcount()) ;
		record->increment_refcount() ;
		BOOST_CHECK_EQUAL(1u, record->get_refcount()) ;
	}

	BOOST_FIXTURE_TEST_CASE( GetMatchesMarkup, connected_fixture )
	{
		fake->script(one_hit(L"baab", L"baab")) ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"aa" ;
		params.m_source = L"aa" ;

		mem.find_matches(matches, params) ;
		BOOST_REQUIRE_EQUAL(1u, matches.size()) ;

		search_match_ptr match = *matches.begin() ;
		std::string expected = "<span class=\"nomatch\">b</span>aa<span class=\"nomatch\">b</span>" ;
		std::string actual = CStringA(match->get_markup()->GetSource().c_str()) ;
		BOOST_CHECK_EQUAL(actual, expected) ;
	}

	// trans lookup
	BOOST_FIXTURE_TEST_CASE( GetTransMatchesMarkupWordAlgoIgnoreCaseQuery, connected_fixture )
	{
		fake->script(one_hit(L"I love ham and eggs.", L"Nailed to the perch.")) ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"NAILED TO THE PERCH." ;
		params.m_source = L"NAILED TO THE PERCH." ;
		params.m_match_algo = IDC_ALGO_WORD ;
		params.m_ignore_case = true ;

		mem.find_trans_matches(matches, params) ;
		BOOST_REQUIRE_EQUAL(1u, matches.size()) ;
		BOOST_CHECK_EQUAL(body_of(last()).at("field").as_string(), "trans") ;

		search_match_ptr match = *matches.begin() ;
		std::string expected = "NAILED TO THE PERCH." ;
		std::string actual = CStringA(match->get_markup()->GetQuery().c_str()) ;
		BOOST_CHECK_EQUAL(actual, expected) ;
	}

	BOOST_FIXTURE_TEST_CASE( test_get_best_match_score_0_5, connected_fixture )
	{
		vector<pair<wstring, wstring>> hits ;
		hits.push_back(std::make_pair(wstring(L"aaaa"), wstring(L"aaaa"))) ;
		hits.push_back(std::make_pair(wstring(L"bbbb"), wstring(L"bbbb"))) ;
		hits.push_back(std::make_pair(wstring(L"cccc"), wstring(L"cccc"))) ;
		fake->script(matches_response(hits)) ;

		BOOST_CHECK_CLOSE((double)0.5f, mem.get_best_match_score(L"aadd"), 0.001) ;
	}

	BOOST_FIXTURE_TEST_CASE( test_get_glossary_matches_50, connected_fixture )
	{
		fake->script(one_hit(L"eggs", L"trans")) ;

		search_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam, egg, sausage and spam" ;
		params.m_source = L"spam, egg, sausage and spam" ;
		params.m_ignore_case = true ;

		app_props::properties_glossary glossprops ;
		glossprops.m_data.m_min_score = 50 ;
		mem.set_properties_glossary(&glossprops) ;

		mem.get_glossary_matches(matches, params) ;
		BOOST_CHECK_EQUAL(method_and_path(last()), "POST /api/v1/memories/1/gloss") ;
		BOOST_CHECK_CLOSE(body_of(last()).at("min_score").to_number<double>(), 0.5, 0.001) ;

		BOOST_REQUIRE_EQUAL(1u, matches.size()) ;
		search_match_ptr match = *matches.begin() ;
		std::string expected = "<span class=\"partial_match1\">eggs</span>" ;
		std::string actual = string2string(match->get_markup()->GetSource()).c_str() ;
		BOOST_CHECK_EQUAL(expected, actual) ;
		BOOST_CHECK(match->get_markup()->GetTrans() == L"trans") ;
	}

	BOOST_FIXTURE_TEST_CASE( is_local, remote_fixture )
	{
		BOOST_CHECK(! mem.is_local()) ;
	}

	BOOST_FIXTURE_TEST_CASE( make_match, connected_fixture )
	{
		search_match_ptr match = mem.make_match() ;
		BOOST_CHECK_EQUAL(match->get_memory_id(), mem.get_id()) ;
		BOOST_CHECK_EQUAL(match->get_memory_location(), L"Printer manual") ;
	}

	BOOST_FIXTURE_TEST_CASE( get_perfect_matches_empty_mem, connected_fixture )
	{
		fake->script(matches_response(vector<pair<wstring, wstring>>())) ;

		search_match_container records ;
		mem.get_perfect_matches(records, L"foo") ;
		BOOST_CHECK_EQUAL(0u, records.size()) ;
		BOOST_CHECK_EQUAL(body_of(last()).at("min_score").to_number<double>(), 1.0) ;
	}

	BOOST_FIXTURE_TEST_CASE( get_perfect_matches_two_matches, connected_fixture )
	{
		vector<pair<wstring, wstring>> hits ;
		hits.push_back(std::make_pair(wstring(L"aaa"), wstring(L"111"))) ;
		hits.push_back(std::make_pair(wstring(L"aaa"), wstring(L"222"))) ;
		fake->script(matches_response(hits)) ;

		search_match_container records ;
		mem.get_perfect_matches(records, L"aaa") ;
		BOOST_CHECK_EQUAL(2u, records.size()) ;
	}

	// Was the set_trans test of the old COM record class (now deleted): the new
	// translation must reach the server in the PUT.
	BOOST_FIXTURE_TEST_CASE( set_trans, connected_fixture )
	{
		fake->script(one_hit(L"I luv spam", L"Yes I do")) ;
		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;
		mem.find_matches(matches, params) ;
		BOOST_REQUIRE_EQUAL(1u, matches.size()) ;

		record_pointer record = (*matches.begin())->get_record() ;
		const size_t id = record->get_id() ;
		record->set_trans(L"here is a wstring text") ;
		BOOST_CHECK(record->get_trans_plain() == L"here is a wstring text") ;

		fake->script(json_response(200, record_json(id, L"I luv spam", L"here is a wstring text"))) ;
		mem.replace(record, record) ;

		BOOST_CHECK_EQUAL(method_and_path(last()), "PUT /api/v1/memories/1/records/100") ;
		BOOST_CHECK_EQUAL(body_of(last()).at("trans").as_string(), "here is a wstring text") ;
	}

	// ---------------------------------------------------------------- connect

	BOOST_FIXTURE_TEST_CASE( connect_with_a_2x_string_checks_the_server_then_reads_the_memory, remote_fixture )
	{
		// Anonymous: the memory-get fixture expects a token, so script it.
		fake->script(fake->fixture("info").response) ;
		fake->script(fake->fixture("memory-get").response) ;
		BOOST_CHECK(mem.connect(CONN_2X)) ;

		BOOST_REQUIRE_EQUAL(fake->requests.size(), 2u) ;
		BOOST_CHECK(fake->requests[0].method == L"GET") ;
		BOOST_CHECK(fake->requests[0].url == L"http://localhost:8765/api/v1/info") ;
		BOOST_CHECK(fake->requests[1].method == L"GET") ;
		BOOST_CHECK(fake->requests[1].url == L"http://localhost:8765/api/v1/memories/1") ;
		BOOST_CHECK(header(fake->requests[1], L"Authorization") == L"<none>") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_keeps_the_original_string_as_the_key, remote_fixture )
	{
		fake->script(fake->fixture("info").response) ;
		fake->script(fake->fixture("memory-get").response) ;
		mem.connect(CONN_2X) ;
		BOOST_CHECK(mem.m_conn_str == CONN_2X) ;
		BOOST_CHECK(mem.get_fullpath() == CONN_2X) ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_uses_the_parsed_memory_id, remote_fixture )
	{
		connect_glossary(*fake, mem) ;
		BOOST_CHECK_EQUAL(method_and_path(last()), "GET /api/v1/memories/2") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_with_credentials_logs_in_and_later_requests_carry_the_token, remote_fixture )
	{
		mem.connect(CONN_V1, USER, PASS) ;

		BOOST_REQUIRE_EQUAL(fake->requests.size(), 3u) ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[0]), "GET /api/v1/info") ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[1]), "POST /api/v1/login") ;
		BOOST_CHECK(header(fake->requests[1], L"Authorization") == L"<none>") ;
		BOOST_CHECK_EQUAL(body_of(fake->requests[1]).at("username").as_string(), "translator") ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[2]), "GET /api/v1/memories/1") ;
		BOOST_CHECK(header(fake->requests[2], L"Authorization") == L"Bearer fake-token") ;

		fake->script(one_hit(L"spam", L"eggs")) ;
		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		mem.find_matches(matches, params) ;
		BOOST_CHECK(header(last(), L"Authorization") == L"Bearer fake-token") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_reads_the_memory_info, connected_fixture )
	{
		BOOST_CHECK_EQUAL(mem.size(), 10u) ;
		BOOST_CHECK_EQUAL(mem.get_count(), 10) ;
		BOOST_CHECK(mem.is_memory()) ;
		BOOST_CHECK(mem.get_location() == _T("Printer manual")) ;
		BOOST_CHECK(mem.get_creator() == L"admin") ;
		BOOST_CHECK(mem.get_client() == L"Acme") ;
		BOOST_CHECK(mem.get_source_language() == L"Japanese") ;
		BOOST_CHECK(mem.get_target_language() == L"English") ;
		BOOST_CHECK(mem.get_modified_by() == L"admin") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_glossary_is_not_a_memory, remote_fixture )
	{
		connect_glossary(*fake, mem) ;
		BOOST_CHECK(! mem.is_memory()) ;
		BOOST_CHECK(mem.get_location() == _T("Printer terms")) ;
	}

	BOOST_FIXTURE_TEST_CASE( info_dates_are_shown_as_local_time, connected_fixture )
	{
		// The server sends UTC; Felix shows local memories' dates as local
		// "yyyy/MM/dd HH:mm:ss", so remote ones are shown the same way.
		misc_wrappers::date utc ;
		BOOST_REQUIRE(parse_wire_time("2026-11-01T08:00:00Z", utc)) ;
		misc_wrappers::date local ;
		BOOST_REQUIRE(utc_to_local(utc, local)) ;
		const wstring expected = local.get_date_time_string() ;
		BOOST_CHECK_EQUAL(narrow(mem.get_created_on()), narrow(expected)) ;
		BOOST_CHECK_EQUAL(narrow(mem.get_modified_on()), narrow(expected)) ;
		// ... which reads back as the same date (CComMemory::get_CreatedOn).
		misc_wrappers::date parsed(mem.get_created_on()) ;
		BOOST_CHECK_EQUAL(parsed.wYear, local.wYear) ;
		BOOST_CHECK_EQUAL(parsed.wHour, local.wHour) ;
	}

	BOOST_FIXTURE_TEST_CASE( an_info_date_that_isnt_a_wire_time_is_shown_unchanged, remote_fixture )
	{
		json::value body = json::parse(fake->fixture("memory-get").response.body) ;
		body.as_object()["created_on"] = "sometime" ;
		fake->script(fake->fixture("info").response) ;
		fake->script(json_response(200, body)) ;
		mem.connect(CONN_V1) ;
		BOOST_CHECK(mem.get_created_on() == L"sometime") ;
	}

	// ---------------------------------------------------------------- connect errors (design 4.3)

	BOOST_FIXTURE_TEST_CASE( connect_unreachable_host, remote_fixture )
	{
		fake->fail_next(L"WinHTTP: cannot connect") ;
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_2X) ; }),
			"Could not reach Memory Serves at localhost:8765.") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_unreachable_during_login, remote_fixture )
	{
		fake->script(fake->fixture("info").response) ;
		fake->fail_next(L"WinHTTP: timed out") ;
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_V1, USER, PASS) ; }),
			"Could not reach Memory Serves at localhost:8765.") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_to_a_2x_server_is_not_v1, remote_fixture )
	{
		http_response old_server ;
		old_server.status = 200 ;
		old_server.body = "<html><body>Memory Serves 2.1.3</body></html>" ;
		fake->script(old_server) ;
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_2X) ; }),
			"This server is Memory Serves 2.x or older. Felix 3 needs Memory Serves 3.0 or later.") ;
		BOOST_CHECK_EQUAL(fake->requests.size(), 1u) ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_wrong_password, remote_fixture )
	{
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_V1, USER, L"wrong-pass") ; }),
			"The user name or password is wrong.") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_anonymous_to_a_memory_that_needs_a_login, remote_fixture )
	{
		fake->script(fake->fixture("info").response) ;
		fake->script(fake->fixture("unauthenticated-bad-token").response) ;
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_V1) ; }),
			"The user name or password is wrong.") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_forbidden, remote_fixture )
	{
		fake->script(fake->fixture("info").response) ;
		fake->script(fake->fixture("login-ok").response) ;
		fake->script(error_response(403, "forbidden", "Not authorized for privilege mem_read.")) ;
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_V1, USER, PASS) ; }),
			"This user can't read that memory.") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_no_such_memory, remote_fixture )
	{
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(L"http://localhost:8765/api/v1/memories/99", USER, PASS) ; }),
			"There is no memory with ID 99 on this server.") ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_https_is_rejected_before_any_request, remote_fixture )
	{
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(L"https://localhost:8765/api/v1/memories/1") ; }),
			"Memory Serves 3.0 doesn't support HTTPS yet.") ;
		BOOST_CHECK(fake->requests.empty()) ;
	}

	BOOST_FIXTURE_TEST_CASE( connect_garbage_is_rejected_before_any_request, remote_fixture )
	{
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(L"spam") ; }),
			"That isn't a Memory Serves connection string.") ;
		BOOST_CHECK(fake->requests.empty()) ;
	}

	// ---------------------------------------------------------------- only a refused login is a login error (#170)

	namespace
	{
		//! True if f throws a remote_login_error: the only error for which
		//! File > Connect says "check your user name and password".
		template <class F>
		bool throws_login_error(F f)
		{
			try
			{
				f() ;
			}
			catch (remote_login_error &)
			{
				return true ;
			}
			catch (CException &)
			{
			}
			return false ;
		}
	}

	BOOST_FIXTURE_TEST_CASE( a_wrong_password_on_connect_is_a_login_error, remote_fixture )
	{
		BOOST_CHECK(throws_login_error([&] { mem.connect(CONN_V1, USER, L"wrong-pass") ; })) ;
	}

	BOOST_FIXTURE_TEST_CASE( an_anonymous_connect_the_server_refuses_is_a_login_error, remote_fixture )
	{
		fake->script(fake->fixture("info").response) ;
		fake->script(fake->fixture("unauthenticated-bad-token").response) ;
		BOOST_CHECK(throws_login_error([&] { mem.connect(CONN_V1) ; })) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_wrong_password_on_login_is_a_login_error, connected_fixture )
	{
		BOOST_CHECK(throws_login_error([&] { mem.login(USER, L"wrong-pass") ; })) ;
	}

	BOOST_FIXTURE_TEST_CASE( other_connect_errors_are_not_login_errors, remote_fixture )
	{
		fake->fail_next(L"WinHTTP: cannot connect") ;
		BOOST_CHECK(! throws_login_error([&] { mem.connect(CONN_V1, USER, PASS) ; })) ;	// unreachable

		BOOST_CHECK(! throws_login_error([&] { mem.connect(L"https://localhost:8765/api/v1/memories/1", USER, PASS) ; })) ;	// HTTPS

		http_response old_server ;
		old_server.status = 200 ;
		old_server.body = "<html><body>Memory Serves 2.1.3</body></html>" ;
		fake->script(old_server) ;
		BOOST_CHECK(! throws_login_error([&] { mem.connect(CONN_2X) ; })) ;	// not v1

		fake->script(fake->fixture("info").response) ;
		fake->script(fake->fixture("login-ok").response) ;
		fake->script(error_response(403, "forbidden", "Not authorized for privilege mem_read.")) ;
		BOOST_CHECK(! throws_login_error([&] { mem.connect(CONN_V1, USER, PASS) ; })) ;	// can't read

		BOOST_CHECK(! throws_login_error([&] { mem.connect(L"http://localhost:8765/api/v1/memories/99", USER, PASS) ; })) ;	// no memory
	}

	// ---------------------------------------------------------------- user switches (no stale identity)

	BOOST_FIXTURE_TEST_CASE( a_failed_reconnect_as_another_user_drops_the_old_token, connected_fixture )
	{
		BOOST_CHECK_EQUAL(error_of([&] { mem.connect(CONN_V1, USER, L"wrong-pass") ; }),
			"The user name or password is wrong.") ;

		fake->script(one_hit(L"spam", L"eggs")) ;
		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		mem.find_matches(matches, params) ;
		BOOST_CHECK(header(last(), L"Authorization") == L"<none>") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_login_as_another_user_drops_the_old_token, connected_fixture )
	{
		BOOST_CHECK_EQUAL(error_of([&] { mem.login(USER, L"wrong-pass") ; }),
			"The user name or password is wrong.") ;

		fake->script(one_hit(L"spam", L"eggs")) ;
		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		mem.find_matches(matches, params) ;
		BOOST_CHECK(header(last(), L"Authorization") == L"<none>") ;
	}

	BOOST_FIXTURE_TEST_CASE( login_again_sends_the_new_token, connected_fixture )
	{
		BOOST_CHECK(mem.login(USER, PASS)) ;
		BOOST_CHECK_EQUAL(method_and_path(last()), "POST /api/v1/login") ;
		BOOST_CHECK(header(last(), L"Authorization") == L"<none>") ;
	}

	// ---------------------------------------------------------------- 401: log in again once (R16)

	BOOST_FIXTURE_TEST_CASE( a_401_on_search_logs_in_again_once_and_retries, connected_fixture )
	{
		const size_t before = fake->requests.size() ;
		fake->script(fake->fixture("unauthenticated-bad-token").response) ;
		fake->script(fake->fixture("login-ok").response) ;
		fake->script(one_hit(L"I luv spam", L"Yes I do")) ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;
		mem.find_matches(matches, params) ;

		BOOST_CHECK_EQUAL(1u, matches.size()) ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), before + 3) ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[before]), "POST /api/v1/memories/1/search") ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[before + 1]), "POST /api/v1/login") ;
		BOOST_CHECK_EQUAL(body_of(fake->requests[before + 1]).at("password").as_string(), "translator-pass") ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[before + 2]), "POST /api/v1/memories/1/search") ;
	}

	// ---------------------------------------------------------------- lookups that fail (R17)

	BOOST_FIXTURE_TEST_CASE( a_failed_search_gives_no_matches_and_logs, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next(L"WinHTTP: timed out") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"I luv spam" ;
		params.m_source = L"I luv spam" ;
		BOOST_CHECK_NO_THROW(mem.find_matches(matches, params)) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
		BOOST_CHECK(log.has_text("WinHTTP: timed out")) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_trans_search_gives_no_matches_and_logs, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next(L"WinHTTP: timed out") ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		BOOST_CHECK_NO_THROW(mem.find_trans_matches(matches, params)) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_gloss_gives_no_matches_and_logs, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next(L"WinHTTP: timed out") ;

		search_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		BOOST_CHECK_NO_THROW(mem.get_glossary_matches(matches, params)) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_concordance_gives_no_matches_and_logs, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next(L"WinHTTP: timed out") ;

		search_match_container matches ;
		search_query_params params ;
		params.m_source = L"spam" ;
		BOOST_CHECK_NO_THROW(mem.perform_search(matches, params)) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_server_error_on_search_gives_no_matches, connected_fixture )
	{
		StringLoggerTester log ;
		fake->script(error_response(500, "internal", "Memory Serves could not import Memory Serves 2.x data.")) ;

		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		BOOST_CHECK_NO_THROW(mem.find_matches(matches, params)) ;
		BOOST_CHECK_EQUAL(0u, matches.size()) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_best_score_lookup_is_zero, connected_fixture )
	{
		fake->fail_next(L"WinHTTP: timed out") ;
		double score = 1.0 ;
		BOOST_CHECK_NO_THROW(score = mem.get_best_match_score(L"spam")) ;
		BOOST_CHECK_EQUAL(score, 0.0) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_perfect_match_lookup_is_empty, connected_fixture )
	{
		fake->fail_next(L"WinHTTP: timed out") ;
		search_match_container records ;
		BOOST_CHECK_NO_THROW(mem.get_perfect_matches(records, L"spam")) ;
		BOOST_CHECK_EQUAL(records.size(), 0u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_record_exists_lookup_is_false, connected_fixture )
	{
		fake->fail_next(L"WinHTTP: timed out") ;
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(3) ;
		bool exists = true ;
		BOOST_CHECK_NO_THROW(exists = mem.record_exists(rec)) ;
		BOOST_CHECK(! exists) ;
	}

	// ---------------------------------------------------------------- the server's result limit

	namespace
	{
		//! A concordance answer with n records.
		http_response concordance_response(size_t n)
		{
			json::array records ;
			for (size_t i = 0 ; i < n ; ++i)
			{
				records.push_back(record_json(i + 1, L"spam " + std::to_wstring(i), L"eggs " + std::to_wstring(i))) ;
			}
			json::object body ;
			body["records"] = records ;
			return json_response(200, body) ;
		}

		const char *LIMIT_NOTE = "remote search results may be incomplete (server result limit reached)" ;
	}

	BOOST_FIXTURE_TEST_CASE( a_concordance_at_the_server_limit_logs_a_note, connected_fixture )
	{
		StringLoggerTester log ;
		fake->script(concordance_response(20)) ;	// the info fixture's max_results
		search_match_container matches ;
		search_query_params params ;
		params.m_source = L"spam" ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK_EQUAL(matches.size(), 20u) ;
		BOOST_CHECK(log.has_text(LIMIT_NOTE)) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_trans_concordance_at_the_server_limit_logs_a_note, connected_fixture )
	{
		StringLoggerTester log ;
		fake->script(concordance_response(20)) ;
		search_match_container matches ;
		search_query_params params ;
		params.m_trans = L"eggs" ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK(log.has_text(LIMIT_NOTE)) ;
	}

	BOOST_FIXTURE_TEST_CASE( after_login_a_concordance_at_the_server_limit_logs_a_note, connected_fixture )
	{
		BOOST_REQUIRE(mem.login(USER, PASS)) ;
		StringLoggerTester log ;
		fake->script(concordance_response(20)) ;
		search_match_container matches ;
		search_query_params params ;
		params.m_source = L"spam" ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK_EQUAL(matches.size(), 20u) ;
		BOOST_CHECK(log.has_text(LIMIT_NOTE)) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_concordance_under_the_server_limit_logs_no_note, connected_fixture )
	{
		StringLoggerTester log ;
		fake->script(concordance_response(19)) ;
		search_match_container matches ;
		search_query_params params ;
		params.m_source = L"spam" ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK_EQUAL(matches.size(), 19u) ;
		BOOST_CHECK(! log.has_text(LIMIT_NOTE)) ;
	}

	// ---------------------------------------------------------------- lookups on the fixtures

	BOOST_FIXTURE_TEST_CASE( concordance_on_trans_sends_field_trans, connected_fixture )
	{
		search_match_container matches ;
		search_query_params params ;
		params.m_trans = L"please" ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK_EQUAL(method_and_path(last()), "POST /api/v1/memories/1/concordance") ;
		BOOST_CHECK_EQUAL(body_of(last()).at("field").as_string(), "trans") ;
		BOOST_CHECK_EQUAL(matches.size(), 3u) ;	// concordance-trans
	}

	BOOST_FIXTURE_TEST_CASE( record_exists_reads_the_record, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(3) ;
		BOOST_CHECK(mem.record_exists(rec)) ;	// record-get
		BOOST_CHECK_EQUAL(method_and_path(last()), "GET /api/v1/memories/1/records/3") ;
	}

	// ---------------------------------------------------------------- writes

	BOOST_FIXTURE_TEST_CASE( add_record_sets_the_server_id, connected_fixture )
	{
		record_pointer rec = add(L"spam", L"eggs", 42) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 42u) ;
		BOOST_CHECK(! body_of(last()).contains("id")) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_record_existing_key_takes_the_existing_id, connected_fixture )
	{
		// record-add-existing answers 200 with the existing record's id (2).
		fake->script(fake->fixture("record-add-existing").response) ;
		record_pointer rec = make_record(L"spam", L"eggs") ;
		BOOST_CHECK(mem.add_record(rec)) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 2u) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_record_fills_in_the_default_context, connected_fixture )
	{
		mem.set_default_context(L"manual") ;
		add(L"spam", L"eggs", 42) ;
		BOOST_CHECK_EQUAL(body_of(last()).at("context").as_string(), "manual") ;
	}

	BOOST_FIXTURE_TEST_CASE( update_404_adds_the_record_instead, connected_fixture )
	{
		record_pointer old_rec = make_record(L"spam", L"eggs") ;
		old_rec->set_id(999) ;
		record_pointer new_rec = make_record(L"spam", L"ham") ;

		fake->script(fake->fixture("record-update-404").response) ;
		fake->script(json_response(201, record_json(43, L"spam", L"ham"))) ;
		BOOST_CHECK_NO_THROW(mem.replace(old_rec, new_rec)) ;

		const size_t n = fake->requests.size() ;
		BOOST_REQUIRE(n >= 2) ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[n - 2]), "PUT /api/v1/memories/1/records/999") ;
		BOOST_CHECK_EQUAL(method_and_path(fake->requests[n - 1]), "POST /api/v1/memories/1/records") ;
		BOOST_CHECK_EQUAL(body_of(fake->requests[n - 1]).at("trans").as_string(), "ham") ;
		BOOST_CHECK_EQUAL(new_rec->get_id(), 43u) ;
	}

	BOOST_FIXTURE_TEST_CASE( update_conflict_throws, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(16) ;
		fake->script(fake->fixture("record-update-conflict").response) ;
		const std::string message = error_of([&] { mem.replace(rec, rec) ; }) ;
		BOOST_CHECK(message.find("Another record in this memory has that key") != std::string::npos) ;
		// A conflict isn't a missing record: nothing is added instead.
		BOOST_CHECK_EQUAL(count_requests(*fake, "POST /api/v1/memories/1/records"), 0u) ;
	}

	// update_record (Correct Translation, add_by_id) keeps the record's ID, as
	// 3.0.3 does for local memories (#75): one PUT, not a delete and an add.
	BOOST_FIXTURE_TEST_CASE( update_record_keeps_the_id, connected_fixture )
	{
		record_pointer rec = add(L"spam", L"eggs", 7) ;

		fake->script(json_response(200, record_json(7, L"spam", L"ham"))) ;
		BOOST_CHECK_NO_THROW(BOOST_CHECK(mem.update_record(rec, L"spam", L"ham"))) ;

		BOOST_CHECK_EQUAL(count_requests(*fake, "DELETE /api/v1/memories/1/records/7"), 0u) ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "POST /api/v1/memories/1/records"), 1u) ;	// only add()
		BOOST_CHECK_EQUAL(method_and_path(last()), "PUT /api/v1/memories/1/records/7") ;
		BOOST_CHECK_EQUAL(body_of(last()).at("trans").as_string(), "ham") ;
		BOOST_CHECK_EQUAL(rec->get_id(), 7u) ;
		BOOST_CHECK(rec->get_trans_rich() == L"ham") ;
	}

	// Empty text is refused before anything is sent, so the record isn't lost (#75).
	BOOST_FIXTURE_TEST_CASE( update_record_with_empty_text_changes_nothing, connected_fixture )
	{
		record_pointer rec = add(L"spam", L"eggs", 7) ;
		const size_t before = fake->requests.size() ;

		BOOST_CHECK_THROW(mem.update_record(rec, L"spam", L""), CException) ;

		BOOST_CHECK_EQUAL(fake->requests.size(), before) ;
		BOOST_CHECK(rec->get_trans_rich() == L"eggs") ;
		BOOST_CHECK_EQUAL(rec->get_id(), 7u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_update_record_throws_and_keeps_the_record, connected_fixture )
	{
		record_pointer rec = add(L"spam", L"eggs", 7) ;
		fake->fail_next(L"WinHTTP: timed out") ;

		BOOST_CHECK_THROW(mem.update_record(rec, L"spam", L"ham"), CException) ;

		BOOST_CHECK(rec->get_trans_rich() == L"eggs") ;
		BOOST_CHECK_EQUAL(rec->get_id(), 7u) ;
	}

	BOOST_FIXTURE_TEST_CASE( erase_sends_delete, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(16) ;
		BOOST_CHECK(mem.erase(rec)) ;	// record-delete
		BOOST_CHECK_EQUAL(method_and_path(last()), "DELETE /api/v1/memories/1/records/16") ;
	}

	BOOST_FIXTURE_TEST_CASE( erase_404_is_success, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(999) ;
		BOOST_CHECK_NO_THROW(mem.erase(rec)) ;	// record-delete-404
		BOOST_CHECK_EQUAL(method_and_path(last()), "DELETE /api/v1/memories/1/records/999") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_add_throws, connected_fixture )
	{
		fake->fail_next(L"WinHTTP: timed out") ;
		BOOST_CHECK_THROW(mem.add_record(make_record(L"spam", L"eggs")), CException) ;
	}

	// ---------------------------------------------------------------- a failed write says why (#170)

	namespace
	{
		const char *SERVER = "http://localhost:8765" ;

		struct write_failure
		{
			bool is_write_error = false ;
			remote_write_error::kind_type kind = remote_write_error::failed ;
			std::string text = "no error" ;
		} ;

		//! What the UI would show for the exception f throws.
		template <class F>
		write_failure failure_of(F f)
		{
			write_failure result ;
			try
			{
				f() ;
			}
			catch (remote_write_error &e)
			{
				result.is_write_error = true ;
				result.kind = e.kind() ;
				result.text = std::string(CW2A(static_cast<LPCWSTR>(e.what()), CP_UTF8)) ;
			}
			catch (CException &e)
			{
				result.text = std::string(CW2A(static_cast<LPCWSTR>(e.what()), CP_UTF8)) ;
			}
			return result ;
		}

		std::string unreachable_text(const char *did)
		{
			return std::string("Felix couldn't ") + did + ": it can't reach the server at " + SERVER +
				". Check that Memory Serves is running, then try again." ;
		}

		const char *ADD = "add this record to Memory Serves" ;
		const char *SAVE = "save your changes to this record in Memory Serves" ;
		const char *DELETE_ = "delete this record from Memory Serves" ;

		const std::string REFUSED = ": the server refused your user name or password. Connect again with File > Connect, then make the change there." ;
		const std::string FORBIDDEN = ": you don't have permission to change this memory. If you didn't log in, connect again with File > Connect and a user name. Otherwise, ask the memory's owner for write access." ;

		record_pointer record_with_id(size_t id)
		{
			record_pointer rec = make_record(L"spam", L"eggs") ;
			rec->set_id(id) ;
			return rec ;
		}

		//! A 401 for the write, then a refusal of the new login.
		void script_login_refused(FakeTransport &fake)
		{
			fake.script(fake.fixture("unauthenticated-bad-token").response) ;
			fake.script(fake.fixture("login-bad").response) ;
		}
	}

	BOOST_FIXTURE_TEST_CASE( add_to_an_unreachable_server_says_so, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next_winhttp(12029, L"WinHttpSendRequest failed (error 12029)") ;
		const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
		BOOST_CHECK(failure.is_write_error) ;
		BOOST_CHECK(failure.kind == remote_write_error::unreachable) ;
		BOOST_CHECK_EQUAL(failure.text, unreachable_text(ADD)) ;
		BOOST_CHECK(failure.text.find("password") == std::string::npos) ;
		BOOST_CHECK(failure.text.find("12029") == std::string::npos) ;
	}

	BOOST_FIXTURE_TEST_CASE( the_technical_detail_of_an_unreachable_server_goes_to_the_log, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next_winhttp(12029, L"WinHttpSendRequest failed (error 12029)") ;
		BOOST_CHECK_THROW(mem.add_record(make_record(L"spam", L"eggs")), CException) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
		BOOST_CHECK(log.has_text("WinHttpSendRequest failed (error 12029)")) ;
	}

	BOOST_FIXTURE_TEST_CASE( every_winhttp_code_for_no_answer_is_unreachable, connected_fixture )
	{
		const unsigned long codes[] = { 12002, 12007, 12029, 12030 } ;	// timeout, name, connect, aborted
		for (size_t i = 0 ; i < sizeof(codes) / sizeof(codes[0]) ; ++i)
		{
			fake->fail_next_winhttp(codes[i], L"WinHttpSendRequest failed") ;
			const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
			BOOST_CHECK_MESSAGE(failure.kind == remote_write_error::unreachable, "code " << codes[i]) ;
			BOOST_CHECK_MESSAGE(failure.text == unreachable_text(ADD), "code " << codes[i] << ": " << failure.text) ;
		}
	}

	BOOST_FIXTURE_TEST_CASE( update_on_an_unreachable_server_says_so, connected_fixture )
	{
		fake->fail_next_winhttp(12029, L"WinHttpSendRequest failed (error 12029)") ;
		record_pointer rec = record_with_id(16) ;
		const write_failure failure = failure_of([&] { mem.replace(rec, rec) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::unreachable) ;
		BOOST_CHECK_EQUAL(failure.text, unreachable_text(SAVE)) ;
	}

	BOOST_FIXTURE_TEST_CASE( correct_translation_on_an_unreachable_server_says_so, connected_fixture )
	{
		fake->fail_next_winhttp(12029, L"WinHttpSendRequest failed (error 12029)") ;
		record_pointer rec = record_with_id(16) ;
		const write_failure failure = failure_of([&] { mem.update_record(rec, L"spam", L"ham") ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::unreachable) ;
		BOOST_CHECK_EQUAL(failure.text, unreachable_text(SAVE)) ;
	}

	BOOST_FIXTURE_TEST_CASE( delete_on_an_unreachable_server_says_so, connected_fixture )
	{
		fake->fail_next_winhttp(12029, L"WinHttpSendRequest failed (error 12029)") ;
		const write_failure failure = failure_of([&] { mem.erase(record_with_id(16)) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::unreachable) ;
		BOOST_CHECK_EQUAL(failure.text, unreachable_text(DELETE_)) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_with_a_refused_login_says_the_login_was_refused, connected_fixture )
	{
		StringLoggerTester log ;
		script_login_refused(*fake) ;
		const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::login_refused) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + ADD + REFUSED) ;
		BOOST_CHECK(log.has_text("401")) ;
	}

	BOOST_FIXTURE_TEST_CASE( update_with_a_refused_login_says_the_login_was_refused, connected_fixture )
	{
		script_login_refused(*fake) ;
		record_pointer rec = record_with_id(16) ;
		const write_failure failure = failure_of([&] { mem.replace(rec, rec) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::login_refused) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + SAVE + REFUSED) ;
	}

	BOOST_FIXTURE_TEST_CASE( delete_with_a_refused_login_says_the_login_was_refused, connected_fixture )
	{
		script_login_refused(*fake) ;
		const write_failure failure = failure_of([&] { mem.erase(record_with_id(16)) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::login_refused) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + DELETE_ + REFUSED) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_without_write_permission_says_so, connected_fixture )
	{
		StringLoggerTester log ;
		fake->script(error_response(403, "forbidden", "This user can't write to memory 1.")) ;
		const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::no_permission) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + ADD + FORBIDDEN) ;
		BOOST_CHECK(log.has_text("403")) ;
		BOOST_CHECK(log.has_text("This user can't write to memory 1.")) ;
	}

	BOOST_FIXTURE_TEST_CASE( update_without_write_permission_says_so, connected_fixture )
	{
		fake->script(error_response(403, "forbidden", "This user can't write to memory 1.")) ;
		record_pointer rec = record_with_id(16) ;
		const write_failure failure = failure_of([&] { mem.replace(rec, rec) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::no_permission) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + SAVE + FORBIDDEN) ;
	}

	BOOST_FIXTURE_TEST_CASE( delete_without_write_permission_says_so, connected_fixture )
	{
		fake->script(fake->fixture("forbidden-delete-anon").response) ;
		const write_failure failure = failure_of([&] { mem.erase(record_with_id(1)) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::no_permission) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + DELETE_ + FORBIDDEN) ;
	}

	BOOST_FIXTURE_TEST_CASE( another_server_error_gives_the_servers_message, connected_fixture )
	{
		StringLoggerTester log ;
		fake->script(error_response(500, "internal", "The database is locked.")) ;
		const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::server_error) ;
		BOOST_CHECK_EQUAL(failure.text,
			std::string("Felix couldn't ") + ADD + ": the server reported an error: The database is locked.") ;
		BOOST_CHECK(log.has_text("500")) ;
		BOOST_CHECK(log.has_text("internal")) ;
	}

	BOOST_FIXTURE_TEST_CASE( an_answer_that_isnt_memory_serves_json_points_to_the_log, connected_fixture )
	{
		StringLoggerTester log ;
		http_response proxy_error ;
		proxy_error.status = 502 ;
		proxy_error.body = "<html><body>Bad Gateway</body></html>" ;
		fake->script(proxy_error) ;
		const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::failed) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + ADD +
			": something went wrong while talking to the server at " + SERVER + ". The details are in felix.log.") ;
		BOOST_CHECK(log.has_text("502")) ;
		BOOST_CHECK(log.has_text("bad_response")) ;
	}

	BOOST_FIXTURE_TEST_CASE( an_unknown_winhttp_failure_points_to_the_log, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next_winhttp(12152, L"WinHttpReceiveResponse failed (error 12152)") ;
		const write_failure failure = failure_of([&] { mem.add_record(make_record(L"spam", L"eggs")) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::failed) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + ADD +
			": something went wrong while talking to the server at " + SERVER + ". The details are in felix.log.") ;
		BOOST_CHECK(log.has_text("WinHttpReceiveResponse failed (error 12152)")) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failure_without_a_winhttp_code_points_to_the_log, connected_fixture )
	{
		StringLoggerTester log ;
		fake->fail_next(L"The server's response is too large.") ;
		const write_failure failure = failure_of([&] { mem.erase(record_with_id(16)) ; }) ;
		BOOST_CHECK(failure.kind == remote_write_error::failed) ;
		BOOST_CHECK_EQUAL(failure.text, std::string("Felix couldn't ") + DELETE_ +
			": something went wrong while talking to the server at " + SERVER + ". The details are in felix.log.") ;
		BOOST_CHECK(log.has_text("The server's response is too large.")) ;
	}

	// The dialogs keep the entered text because the exception comes out of
	// the write; nothing is saved, and the same record can be sent again.
	BOOST_FIXTURE_TEST_CASE( a_failed_add_leaves_the_record_unsaved_and_it_can_be_added_again, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		fake->fail_next_winhttp(12029, L"WinHttpSendRequest failed (error 12029)") ;
		BOOST_CHECK_THROW(mem.add_record(rec), remote_write_error) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 0u) ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "POST /api/v1/memories/1/records"), 1u) ;

		// the server is back
		fake->script(json_response(201, record_json(31, L"spam", L"eggs"))) ;
		BOOST_CHECK(mem.add_record(rec)) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 31u) ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "POST /api/v1/memories/1/records"), 2u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_replace_throws, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(16) ;
		fake->fail_next(L"WinHTTP: timed out") ;
		BOOST_CHECK_THROW(mem.replace(rec, rec), CException) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_erase_throws, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(16) ;
		fake->fail_next(L"WinHTTP: timed out") ;
		BOOST_CHECK_THROW(mem.erase(rec), CException) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_forbidden_erase_throws, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(1) ;
		fake->script(fake->fixture("forbidden-delete-anon").response) ;
		BOOST_CHECK_THROW(mem.erase(rec), CException) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_by_id_not_found_adds_with_a_server_id, connected_fixture )
	{
		fake->script(error_response(404, "not_found", "There is no record with ID 5 in memory 1.")) ;
		fake->script(json_response(201, record_json(23, L"source", L"trans"))) ;
		record_pointer record = mem.add_by_id(5, L"source", L"trans") ;

		BOOST_CHECK_EQUAL(method_and_path(last()), "POST /api/v1/memories/1/records") ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK(! body.contains("id")) ;
		BOOST_CHECK_EQUAL(body.at("source").as_string(), "source") ;
		BOOST_CHECK_EQUAL(body.at("trans").as_string(), "trans") ;
		BOOST_CHECK_EQUAL(record->get_id(), 23u) ;
		BOOST_CHECK(record->get_source_rich() == L"source") ;
		BOOST_CHECK(record->get_trans_rich() == L"trans") ;
	}

	// ---------------------------------------------------------------- the info cache

	BOOST_FIXTURE_TEST_CASE( info_reads_within_the_lifetime_send_no_request, connected_fixture )
	{
		BOOST_CHECK_EQUAL(count_requests(*fake, "GET /api/v1/memories/1"), 1u) ;	// connect
		mem.get_memory_info()->get_creator() ;
		mem.get_memory_info()->get_client() ;
		mem.size() ;
		mem.is_memory() ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "GET /api/v1/memories/1"), 1u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_write_clears_the_info_cache, connected_fixture )
	{
		add(L"spam", L"eggs", 42) ;
		mem.size() ;
		mem.get_memory_info()->get_creator() ;
		BOOST_CHECK_EQUAL(count_requests(*fake, "GET /api/v1/memories/1"), 2u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_info_read_keeps_the_last_info_and_doesnt_throw, connected_fixture )
	{
		record_pointer rec = make_record(L"spam", L"eggs") ;
		rec->set_id(16) ;
		mem.erase(rec) ;	// clears the cache
		StringLoggerTester log ;
		fake->fail_next(L"WinHTTP: timed out") ;
		size_t size = 0 ;
		BOOST_CHECK_NO_THROW(size = mem.size()) ;
		BOOST_CHECK_EQUAL(size, 10u) ;
		BOOST_CHECK(mem.get_location() == _T("Printer manual")) ;
		BOOST_CHECK(log.has_text("ERROR")) ;
		// and isn't retried at once
		BOOST_CHECK_EQUAL(count_requests(*fake, "GET /api/v1/memories/1"), 2u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_memory_that_isnt_connected_has_no_info_and_no_matches, remote_fixture )
	{
		BOOST_CHECK_EQUAL(mem.size(), 0u) ;
		trans_match_container matches ;
		search_query_params params ;
		params.m_rich_source = L"spam" ;
		params.m_source = L"spam" ;
		BOOST_CHECK_NO_THROW(mem.find_matches(matches, params)) ;
		BOOST_CHECK_EQUAL(matches.size(), 0u) ;
		BOOST_CHECK(fake->requests.empty()) ;
	}


	// concordance searches an inactive memory; lookups don't (#65)
	BOOST_FIXTURE_TEST_CASE( an_inactive_memory_still_gives_concordances, connected_fixture )
	{
		mem.set_active_off() ;
		fake->script(concordance_response(2)) ;
		search_match_container matches ;
		search_query_params params ;
		params.m_source = L"spam" ;
		mem.perform_search(matches, params) ;
		BOOST_CHECK_EQUAL(matches.size(), 2u) ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif
