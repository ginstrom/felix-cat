#include "StdAfx.h"
#include "memory_serves_client.h"

#ifdef UNIT_TEST

#include "fake_transport.h"
#include "string_logger.h"
#include <boost/test/unit_test.hpp>

// The Memory Serves v1 client against the one shared fake transport, which
// replays the vendored contract exchanges (TestData\memory_serves\v1\contract).

BOOST_AUTO_TEST_SUITE( test_memory_serves_client )

	using namespace std ;
	using namespace mem_engine ;
	namespace json = boost::json ;

	namespace
	{
		const wchar_t *BASE = L"http://localhost:8765/api/v1" ;

		struct client_fixture
		{
			shared_ptr<FakeTransport> fake ;
			memory_serves_client client ;

			client_fixture() :
				fake(FakeTransport::from_fixtures()),
				client(fake, BASE)
			{
			}

			void log_in()
			{
				client.login(L"translator", L"translator-pass") ;
			}

			const http_request &last() const
			{
				return fake->requests.back() ;
			}
		} ;

		//! The value of a header, or "<none>".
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

		string narrow(const wstring &text)
		{
			return string(CW2A(text.c_str(), CP_UTF8)) ;
		}

		//! (status, code) of the memory_serves_error f throws; (0, "no error") if none.
		template <class F>
		pair<int, string> error_of(F f)
		{
			try
			{
				f() ;
			}
			catch (memory_serves_error &e)
			{
				return make_pair(e.status(), e.code()) ;
			}
			return make_pair(0, string("no error")) ;
		}

		http_response response(int status, const string &body)
		{
			http_response r ;
			r.status = status ;
			r.body = body ;
			return r ;
		}

		const char *UNAUTHENTICATED = "{\"error\":{\"code\":\"unauthenticated\",\"message\":\"Log in again.\"}}" ;

		//! The local time Felix should show for a UTC wire time, worked out here
		//! with the Windows API directly.
		SYSTEMTIME local_for(WORD y, WORD mo, WORD d, WORD h, WORD mi, WORD s)
		{
			SYSTEMTIME utc = {} ;
			utc.wYear = y ; utc.wMonth = mo ; utc.wDay = d ;
			utc.wHour = h ; utc.wMinute = mi ; utc.wSecond = s ;
			SYSTEMTIME local = {} ;
			::SystemTimeToTzSpecificLocalTime(NULL, &utc, &local) ;
			return local ;
		}

		bool same_time(const SYSTEMTIME &a, const SYSTEMTIME &b)
		{
			return a.wYear == b.wYear && a.wMonth == b.wMonth && a.wDay == b.wDay &&
				a.wHour == b.wHour && a.wMinute == b.wMinute && a.wSecond == b.wSecond ;
		}

		record_pointer make_record(const wstring &source, const wstring &trans)
		{
			record_pointer rec(new record_local()) ;
			rec->set_source(source) ;
			rec->set_trans(trans) ;
			return rec ;
		}
	}

	// ---------------------------------------------------------------- the fake

	BOOST_AUTO_TEST_CASE( fake_loads_every_exchange_in_file_name_order )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		BOOST_REQUIRE_EQUAL(fake->exchanges.size(), 24u) ;
		BOOST_CHECK_EQUAL(fake->exchanges.front().name, "info") ;
		BOOST_CHECK_EQUAL(fake->exchanges.back().name, "old-api-gone") ;
		BOOST_CHECK_EQUAL(fake->fixture("login-ok").response.body.find("\"fake-token\"") != string::npos, true) ;
	}

	BOOST_AUTO_TEST_CASE( fake_answers_599_to_an_unmatched_request )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		http_request req ;
		req.method = L"GET" ;
		req.url = L"http://localhost:8765/api/v1/nowhere" ;
		const http_response r = fake->send(req) ;
		BOOST_CHECK_EQUAL(r.status, 599) ;
		BOOST_CHECK(r.body.find("fake_unmatched") != string::npos) ;
		BOOST_CHECK(r.body.find("GET /api/v1/nowhere") != string::npos) ;
		BOOST_CHECK_EQUAL(fake->requests.size(), 1u) ;
	}

	BOOST_AUTO_TEST_CASE( fake_scripted_responses_come_first_in_order )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		fake->script(response(500, "a")) ;
		fake->fail_next(L"down") ;
		http_request req ;
		req.method = L"GET" ;
		req.url = L"http://localhost:8765/api/v1/info" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 500) ;
		BOOST_CHECK_THROW(fake->send(req), except::CException) ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 200) ;
	}

	BOOST_AUTO_TEST_CASE( fake_matches_the_authorization_header )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		http_request req ;
		req.method = L"GET" ;
		req.url = L"http://localhost:8765/api/v1/memories/2" ;
		req.headers.push_back(make_pair(wstring(L"Authorization"), wstring(L"Bearer not-a-real-token"))) ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 401) ;	// a literal token matches exactly
		req.headers.back().second = L"Bearer fake-token" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 599) ;

		req.url = L"http://localhost:8765/api/v1/memories/1" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 200) ;	// "Bearer <token>" matches any Bearer token
		req.headers.clear() ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 599) ;	// ... but not a request without one

		req.method = L"DELETE" ;
		req.url = L"http://localhost:8765/api/v1/memories/1/records/1" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 403) ;	// no header in the fixture: anonymous only
		req.headers.push_back(make_pair(wstring(L"Authorization"), wstring(L"Bearer fake-token"))) ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 599) ;
	}

	BOOST_AUTO_TEST_CASE( fake_body_needs_every_fixture_field )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		http_request req ;
		req.method = L"POST" ;
		req.url = L"http://localhost:8765/api/v1/login" ;
		req.body = "{\"username\":\"translator\"}" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 599) ;
		req.body = "{\"username\":\"translator\",\"password\":\"translator-pass\",\"extra\":1}" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 200) ;
		req.body = "{\"username\":\"translator\",\"password\":\"translator-pass2\"}" ;
		BOOST_CHECK_EQUAL(fake->send(req).status, 599) ;
	}

	// ---------------------------------------------------------------- check_server

	BOOST_FIXTURE_TEST_CASE( check_server_accepts_info, client_fixture )
	{
		BOOST_CHECK_NO_THROW(client.check_server()) ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), 1u) ;
		BOOST_CHECK(last().method == L"GET") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/info") ;
		BOOST_CHECK(last().body.empty()) ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_404_is_not_v1, client_fixture )
	{
		fake->script(response(404, "<html><body>Not Found</body></html>")) ;
		const pair<int, string> e = error_of([&] { client.check_server() ; }) ;
		BOOST_CHECK_EQUAL(e.first, 404) ;
		BOOST_CHECK_EQUAL(e.second, "not_v1") ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_410_is_not_v1, client_fixture )
	{
		fake->script(response(410, "{\"error\":{\"code\":\"gone\",\"message\":\"old\"}}")) ;
		BOOST_CHECK_EQUAL(error_of([&] { client.check_server() ; }).second, "not_v1") ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_html_200_is_not_v1, client_fixture )
	{
		fake->script(response(200, "<html><body>Memory Serves 2.1.3</body></html>")) ;
		const pair<int, string> e = error_of([&] { client.check_server() ; }) ;
		BOOST_CHECK_EQUAL(e.first, 200) ;
		BOOST_CHECK_EQUAL(e.second, "not_v1") ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_api_version_2_is_not_v1, client_fixture )
	{
		fake->script(response(200, "{\"product\":\"Memory Serves\",\"api_version\":2}")) ;
		BOOST_CHECK_EQUAL(error_of([&] { client.check_server() ; }).second, "not_v1") ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_missing_api_version_is_not_v1, client_fixture )
	{
		fake->script(response(200, "{\"product\":\"Memory Serves\"}")) ;
		BOOST_CHECK_EQUAL(error_of([&] { client.check_server() ; }).second, "not_v1") ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_learns_max_results, client_fixture )
	{
		BOOST_CHECK_EQUAL(client.max_results(), 0u) ;	// unknown before /info
		client.check_server() ;
		BOOST_CHECK_EQUAL(client.max_results(), 20u) ;	// the info fixture
	}

	BOOST_FIXTURE_TEST_CASE( max_results_stays_unknown_without_a_number, client_fixture )
	{
		fake->script(response(200, "{\"api_version\":1,\"max_results\":\"lots\"}")) ;
		client.check_server() ;
		BOOST_CHECK_EQUAL(client.max_results(), 0u) ;
	}

	BOOST_FIXTURE_TEST_CASE( check_server_after_login_sends_no_token, client_fixture )
	{
		log_in() ;
		BOOST_CHECK_NO_THROW(client.check_server()) ;	// the info fixture has no Authorization
		BOOST_CHECK(header(last(), L"Authorization") == L"<none>") ;
	}

	// ---------------------------------------------------------------- requests

	BOOST_FIXTURE_TEST_CASE( every_request_sends_json_headers_and_the_base_url, client_fixture )
	{
		client.check_server() ;	// /info takes no token
		log_in() ;
		client.get_memory(1) ;
		FOREACH(const http_request &req, fake->requests)
		{
			BOOST_CHECK(header(req, L"Content-Type") == L"application/json; charset=utf-8") ;
			BOOST_CHECK(header(req, L"Accept") == L"application/json") ;
			BOOST_CHECK(req.url.find(L"http://localhost:8765/api/v1/") == 0) ;
		}
		BOOST_CHECK(fake->requests[2].url == L"http://localhost:8765/api/v1/memories/1") ;
	}

	BOOST_AUTO_TEST_CASE( a_trailing_slash_on_the_base_url_is_dropped )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		memory_serves_client client(fake, L"http://localhost:8765/api/v1/") ;
		client.check_server() ;
		BOOST_CHECK(fake->requests.back().url == L"http://localhost:8765/api/v1/info") ;
	}

	// ---------------------------------------------------------------- login

	BOOST_FIXTURE_TEST_CASE( login_ok_sends_credentials_and_later_requests_carry_the_token, client_fixture )
	{
		log_in() ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), 1u) ;
		BOOST_CHECK(last().method == L"POST") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/login") ;
		BOOST_CHECK(header(last(), L"Authorization") == L"<none>") ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK_EQUAL(body.at("username").as_string(), "translator") ;
		BOOST_CHECK_EQUAL(body.at("password").as_string(), "translator-pass") ;

		client.get_memory(1) ;
		BOOST_CHECK(header(last(), L"Authorization") == L"Bearer fake-token") ;
	}

	BOOST_FIXTURE_TEST_CASE( requests_before_login_carry_no_token, client_fixture )
	{
		fake->script(fake->fixture("memory-get").response) ;	// memory-get expects a token
		client.get_memory(1) ;
		BOOST_CHECK(header(last(), L"Authorization") == L"<none>") ;
	}

	BOOST_FIXTURE_TEST_CASE( login_bad_throws_401, client_fixture )
	{
		const pair<int, string> e = error_of([&] { client.login(L"translator", L"wrong-pass") ; }) ;
		BOOST_CHECK_EQUAL(e.first, 401) ;
		BOOST_CHECK_EQUAL(e.second, "unauthenticated") ;
		BOOST_CHECK_EQUAL(fake->requests.size(), 1u) ;	// a failed login isn't retried
	}

	BOOST_FIXTURE_TEST_CASE( login_writes_no_password_or_token_to_the_log, client_fixture )
	{
		StringLoggerTester log ;
		log_in() ;
		client.get_memory(1) ;
		BOOST_CHECK(! log.has_text("translator-pass")) ;
		BOOST_CHECK(! log.has_text("fake-token")) ;
	}

	// ---------------------------------------------------------------- 401 re-login

	BOOST_FIXTURE_TEST_CASE( a_401_logs_in_again_once_and_retries, client_fixture )
	{
		log_in() ;
		fake->script(response(401, UNAUTHENTICATED)) ;
		const remote_memory_info info = client.get_memory(1) ;
		BOOST_CHECK(info.name == L"Printer manual") ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), 4u) ;
		BOOST_CHECK(fake->requests[1].url == L"http://localhost:8765/api/v1/memories/1") ;
		BOOST_CHECK(fake->requests[2].url == L"http://localhost:8765/api/v1/login") ;
		// The stale token must not go to /login: the server answers 401 to any unknown token.
		BOOST_CHECK(header(fake->requests[2], L"Authorization") == L"<none>") ;
		BOOST_CHECK_EQUAL(body_of(fake->requests[2]).at("password").as_string(), "translator-pass") ;
		BOOST_CHECK(fake->requests[3].url == L"http://localhost:8765/api/v1/memories/1") ;
		BOOST_CHECK(header(fake->requests[3], L"Authorization") == L"Bearer fake-token") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_second_401_throws, client_fixture )
	{
		log_in() ;
		fake->script(response(401, UNAUTHENTICATED)) ;
		fake->script(fake->fixture("login-ok").response) ;
		fake->script(response(401, UNAUTHENTICATED)) ;
		const pair<int, string> e = error_of([&] { client.get_memory(1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 401) ;
		BOOST_CHECK_EQUAL(e.second, "unauthenticated") ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), 4u) ;	// login, get, login, get
		BOOST_CHECK(fake->requests[2].url == L"http://localhost:8765/api/v1/login") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_401_without_credentials_throws_at_once, client_fixture )
	{
		fake->script(response(401, UNAUTHENTICATED)) ;
		const pair<int, string> e = error_of([&] { client.get_memory(1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 401) ;
		BOOST_CHECK_EQUAL(fake->requests.size(), 1u) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_failed_re_login_throws_its_401, client_fixture )
	{
		log_in() ;
		fake->script(response(401, UNAUTHENTICATED)) ;
		fake->script(response(401, "{\"error\":{\"code\":\"unauthenticated\",\"message\":\"User name or password incorrect.\"}}")) ;
		const pair<int, string> e = error_of([&] { client.get_memory(1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 401) ;
		BOOST_CHECK_EQUAL(fake->requests.size(), 3u) ;	// login, get, login
	}

	BOOST_FIXTURE_TEST_CASE( after_a_failed_re_login_calls_keep_the_token_and_dont_log_in_again, client_fixture )
	{
		log_in() ;
		fake->script(response(401, UNAUTHENTICATED)) ;
		fake->script(response(401, "{\"error\":{\"code\":\"unauthenticated\",\"message\":\"User name or password incorrect.\"}}")) ;
		BOOST_CHECK_EQUAL(error_of([&] { client.get_memory(1) ; }).first, 401) ;
		// The next call must not go out anonymously: with no token the server
		// would treat Felix as anon and never answer 401 again.
		error_of([&] { client.get_memory(1) ; }) ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), 4u) ;	// login, get, failed login, get: no further login
		BOOST_CHECK(header(last(), L"Authorization") == L"Bearer fake-token") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_bad_login_after_a_good_one_keeps_the_token_and_drops_the_credentials, client_fixture )
	{
		log_in() ;
		BOOST_CHECK_EQUAL(error_of([&] { client.login(L"translator", L"wrong-pass") ; }).first, 401) ;
		fake->script(response(401, UNAUTHENTICATED)) ;
		const pair<int, string> e = error_of([&] { client.get_memory(1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 401) ;
		BOOST_REQUIRE_EQUAL(fake->requests.size(), 3u) ;	// login, bad login, get: no re-login
		BOOST_CHECK(header(last(), L"Authorization") == L"Bearer fake-token") ;
	}

	// ---------------------------------------------------------------- errors

	BOOST_FIXTURE_TEST_CASE( a_transport_failure_propagates_unchanged, client_fixture )
	{
		fake->fail_next(L"connection refused") ;
		bool wrapped = false ;
		bool thrown = false ;
		try
		{
			client.get_memory(1) ;
		}
		catch (memory_serves_error &)
		{
			wrapped = true ;
		}
		catch (except::CException &e)
		{
			thrown = true ;
			BOOST_CHECK(wstring(static_cast<LPCWSTR>(e.what())) == L"connection refused") ;
		}
		BOOST_CHECK(thrown) ;
		BOOST_CHECK(! wrapped) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_json_error_maps_status_code_and_message, client_fixture )
	{
		fake->script(response(500, "{\"error\":{\"code\":\"internal\",\"message\":\"Memory Serves could not import Memory Serves 2.x data. See the server log.\"}}")) ;
		try
		{
			client.get_memory(1) ;
			BOOST_FAIL("expected memory_serves_error") ;
		}
		catch (memory_serves_error &e)
		{
			BOOST_CHECK_EQUAL(e.status(), 500) ;
			BOOST_CHECK_EQUAL(e.code(), "internal") ;
			BOOST_CHECK(wstring(static_cast<LPCWSTR>(e.what())).find(L"could not import") != wstring::npos) ;
		}
	}

	BOOST_FIXTURE_TEST_CASE( an_html_error_is_bad_response, client_fixture )
	{
		fake->script(response(502, "<html><body>Bad Gateway</body></html>")) ;
		const pair<int, string> e = error_of([&] { client.get_memory(1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 502) ;
		BOOST_CHECK_EQUAL(e.second, "bad_response") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_success_that_isnt_json_is_bad_response, client_fixture )
	{
		fake->script(response(200, "<html></html>")) ;
		const pair<int, string> e = error_of([&] { client.get_memory(1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 200) ;
		BOOST_CHECK_EQUAL(e.second, "bad_response") ;
	}

	BOOST_FIXTURE_TEST_CASE( a_success_with_the_wrong_shape_is_bad_response, client_fixture )
	{
		fake->script(response(200, "{\"matches\":\"not a list\"}")) ;
		BOOST_CHECK_EQUAL(error_of([&] { client.search(1, L"x", 0.5, false) ; }).second, "bad_response") ;
	}

	// ---------------------------------------------------------------- get_memory

	BOOST_FIXTURE_TEST_CASE( get_memory_maps_every_field, client_fixture )
	{
		log_in() ;
		const remote_memory_info info = client.get_memory(1) ;
		BOOST_CHECK(last().method == L"GET") ;
		BOOST_CHECK_EQUAL(info.id, 1) ;
		BOOST_CHECK(info.name == L"Printer manual") ;
		BOOST_CHECK(info.memtype == L"m") ;
		BOOST_CHECK_EQUAL(info.size, 10) ;
		BOOST_CHECK(info.creator == L"admin") ;
		BOOST_CHECK(info.created_on == L"2026-11-01T08:00:00Z") ;
		BOOST_CHECK(info.client == L"Acme") ;
		BOOST_CHECK(info.notes == L"Contract fixture memory") ;
		BOOST_CHECK(info.source_language == L"Japanese") ;
		BOOST_CHECK(info.target_language == L"English") ;
		BOOST_CHECK(info.modified_by == L"admin") ;
		BOOST_CHECK(info.modified_on == L"2026-11-01T08:00:00Z") ;
	}

	BOOST_FIXTURE_TEST_CASE( get_memory_404_throws, client_fixture )
	{
		log_in() ;
		const pair<int, string> e = error_of([&] { client.get_memory(99) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 404) ;
		BOOST_CHECK_EQUAL(e.second, "not_found") ;
	}

	// ---------------------------------------------------------------- search

	BOOST_FIXTURE_TEST_CASE( search_source_sends_field_source_and_maps_the_match, client_fixture )
	{
		log_in() ;
		const vector<remote_match> matches = client.search(1, L"用紙トレイが空でした。", 0.5, false) ;
		BOOST_CHECK(last().method == L"POST") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/search") ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK_EQUAL(body.at("field").as_string(), "source") ;
		BOOST_CHECK_EQUAL(body.at("min_score").to_number<double>(), 0.5) ;
		BOOST_CHECK_EQUAL(body.size(), 3u) ;

		BOOST_REQUIRE_EQUAL(matches.size(), 1u) ;
		BOOST_CHECK_CLOSE(matches[0].score, 0.818182, 1e-9) ;
		record_pointer rec = matches[0].record ;
		BOOST_CHECK_EQUAL(rec->get_id(), 1u) ;
		BOOST_CHECK(rec->get_source_rich() == L"用紙トレイが空です。") ;
		BOOST_CHECK(rec->get_trans_rich() == L"The paper tray is empty.") ;
		BOOST_CHECK(rec->get_context_rich() == L"") ;
		BOOST_CHECK(rec->get_creator() == L"admin") ;
		BOOST_CHECK(rec->get_modified_by() == L"admin") ;
		BOOST_CHECK_EQUAL(rec->get_reliability(), 0u) ;
		BOOST_CHECK(rec->is_validated()) ;
		BOOST_CHECK_EQUAL(rec->get_refcount(), 0u) ;
		BOOST_CHECK(same_time(rec->get_created(), local_for(2026, 11, 2, 9, 0, 0))) ;
		BOOST_CHECK(same_time(rec->get_modified(), local_for(2026, 11, 3, 9, 0, 0))) ;
	}

	BOOST_FIXTURE_TEST_CASE( search_trans_sends_field_trans, client_fixture )
	{
		log_in() ;
		const vector<remote_match> matches = client.search(1, L"Please check the paper tray", 0.6, true) ;
		BOOST_CHECK_EQUAL(body_of(last()).at("field").as_string(), "trans") ;
		BOOST_REQUIRE_EQUAL(matches.size(), 1u) ;
		BOOST_CHECK_EQUAL(matches[0].record->get_id(), 9u) ;
		BOOST_CHECK_CLOSE(matches[0].score, 0.964286, 1e-9) ;
	}

	BOOST_FIXTURE_TEST_CASE( a_japanese_query_is_sent_as_utf8, client_fixture )
	{
		log_in() ;
		client.search(1, L"用紙トレイが空でした。", 0.5, false) ;
		const string expected = "\"query\":\"\xE7\x94\xA8\xE7\xB4\x99\xE3\x83\x88\xE3\x83\xAC\xE3\x82\xA4\xE3\x81\x8C\xE7\xA9\xBA\xE3\x81\xA7\xE3\x81\x97\xE3\x81\x9F\xE3\x80\x82\"" ;
		BOOST_CHECK_MESSAGE(last().body.find(expected) != string::npos, last().body) ;
	}

	// ---------------------------------------------------------------- gloss

	BOOST_FIXTURE_TEST_CASE( gloss_exact_keeps_the_server_order, client_fixture )
	{
		log_in() ;
		const vector<remote_match> matches = client.gloss(2, L"プリンターの用紙トレイを確認してください。", 1.0) ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/2/gloss") ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK(! body.contains("field")) ;
		BOOST_CHECK_EQUAL(body.at("min_score").to_number<double>(), 1.0) ;
		BOOST_REQUIRE_EQUAL(matches.size(), 2u) ;
		BOOST_CHECK_EQUAL(matches[0].record->get_id(), 11u) ;
		BOOST_CHECK_EQUAL(matches[1].record->get_id(), 13u) ;
		BOOST_CHECK_EQUAL(matches[0].score, 1.0) ;
	}

	BOOST_FIXTURE_TEST_CASE( gloss_fuzzy, client_fixture )
	{
		log_in() ;
		const vector<remote_match> matches = client.gloss(2, L"ネットワーク設定とエラーコド", 0.7) ;
		BOOST_REQUIRE_EQUAL(matches.size(), 2u) ;
		BOOST_CHECK_EQUAL(matches[0].record->get_id(), 14u) ;
		BOOST_CHECK_EQUAL(matches[1].record->get_id(), 15u) ;
		BOOST_CHECK_CLOSE(matches[1].score, 0.833333, 1e-9) ;
	}

	// ---------------------------------------------------------------- concordance

	BOOST_FIXTURE_TEST_CASE( concordance_source, client_fixture )
	{
		log_in() ;
		const vector<record_pointer> records = client.concordance(1, L"用紙トレイ", false) ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/concordance") ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK_EQUAL(body.at("field").as_string(), "source") ;
		BOOST_CHECK(! body.contains("min_score")) ;
		BOOST_REQUIRE_EQUAL(records.size(), 2u) ;
		BOOST_CHECK_EQUAL(records[0]->get_id(), 1u) ;
		BOOST_CHECK_EQUAL(records[1]->get_id(), 9u) ;
	}

	BOOST_FIXTURE_TEST_CASE( concordance_trans, client_fixture )
	{
		log_in() ;
		const vector<record_pointer> records = client.concordance(1, L"please", true) ;
		BOOST_CHECK_EQUAL(body_of(last()).at("field").as_string(), "trans") ;
		BOOST_REQUIRE_EQUAL(records.size(), 3u) ;
		BOOST_CHECK_EQUAL(records[0]->get_id(), 2u) ;
		BOOST_CHECK_EQUAL(records[1]->get_id(), 3u) ;
		BOOST_CHECK_EQUAL(records[2]->get_id(), 9u) ;
	}

	// ---------------------------------------------------------------- record_by_id

	BOOST_FIXTURE_TEST_CASE( record_by_id_maps_the_record, client_fixture )
	{
		log_in() ;
		record_pointer rec = client.record_by_id(1, 3) ;
		BOOST_CHECK(last().method == L"GET") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/records/3") ;
		BOOST_REQUIRE(rec) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 3u) ;
		BOOST_CHECK(rec->get_source_rich() == L"プリンターの電源を入れてください。") ;
		BOOST_CHECK(rec->get_trans_rich() == L"Please turn on the printer.") ;
		BOOST_CHECK_EQUAL(rec->get_reliability(), 2u) ;
		BOOST_CHECK(! rec->is_validated()) ;
		BOOST_CHECK_EQUAL(rec->get_refcount(), 2u) ;
		BOOST_CHECK(rec->get_creator() == L"admin") ;
		BOOST_CHECK(same_time(rec->get_created(), local_for(2026, 11, 2, 11, 0, 0))) ;
		BOOST_CHECK(same_time(rec->get_modified(), local_for(2026, 11, 3, 11, 0, 0))) ;
	}

	BOOST_FIXTURE_TEST_CASE( record_by_id_404_is_null, client_fixture )
	{
		log_in() ;
		fake->script(response(404, "{\"error\":{\"code\":\"not_found\",\"message\":\"There is no record with ID 999 in memory 1.\"}}")) ;
		BOOST_CHECK(! client.record_by_id(1, 999)) ;
	}

	BOOST_FIXTURE_TEST_CASE( record_by_id_other_errors_throw, client_fixture )
	{
		fake->script(response(403, "{\"error\":{\"code\":\"forbidden\",\"message\":\"Not authorized for privilege rec_read.\"}}")) ;
		BOOST_CHECK_EQUAL(error_of([&] { client.record_by_id(1, 3) ; }).first, 403) ;
	}

	// ---------------------------------------------------------------- add_record

	BOOST_FIXTURE_TEST_CASE( add_record_new_returns_the_server_id, client_fixture )
	{
		log_in() ;
		record_pointer rec = make_record(L"トナーが少なくなっています。", L"The toner is low.") ;
		rec->set_context(L"status") ;
		rec->set_reliability(2) ;
		rec->set_id(77) ;
		record_pointer added = client.add_record(1, rec) ;
		BOOST_CHECK(last().method == L"POST") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/records") ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK(! body.contains("id")) ;
		BOOST_CHECK_EQUAL(body.at("validated").as_bool(), false) ;
		BOOST_REQUIRE(added) ;
		BOOST_CHECK_EQUAL(added->get_id(), 16u) ;
		BOOST_CHECK(added->get_context_rich() == L"status") ;
		BOOST_CHECK(added->get_creator() == L"translator") ;
		BOOST_CHECK(same_time(added->get_created(), local_for(2026, 1, 1, 0, 0, 0))) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 77u) ;	// the argument isn't changed
	}

	BOOST_FIXTURE_TEST_CASE( add_record_existing_key_returns_the_existing_id, client_fixture )
	{
		log_in() ;
		record_pointer rec = make_record(L"新しいカートリッジを入れてください。", L"Please insert a new cartridge.") ;
		rec->set_reliability(5) ;
		record_pointer added = client.add_record(1, rec) ;
		BOOST_REQUIRE(added) ;
		BOOST_CHECK_EQUAL(added->get_id(), 2u) ;
		BOOST_CHECK(added->get_modified_by() == L"translator") ;
	}

	BOOST_FIXTURE_TEST_CASE( add_record_sends_every_record_field, client_fixture )
	{
		record_pointer rec = make_record(L"s", L"t") ;
		rec->set_context(L"c") ;
		rec->set_reliability(4) ;
		rec->set_refcount(3) ;
		rec->set_validated_on() ;
		rec->set_creator(L"Ryan") ;
		rec->set_modified_by(L"Mika") ;
		const misc_wrappers::date created(2026, 7, 1, 9, 30, 15) ;
		const misc_wrappers::date modified(2026, 12, 24, 18, 5, 0) ;
		rec->set_created(created) ;
		rec->set_modified(modified) ;
		fake->script(fake->fixture("record-add-new").response) ;	// no fixture has this body
		client.add_record(1, rec) ;

		const json::object body = body_of(last()) ;
		BOOST_CHECK_EQUAL(body.at("source").as_string(), "s") ;
		BOOST_CHECK_EQUAL(body.at("trans").as_string(), "t") ;
		BOOST_CHECK_EQUAL(body.at("context").as_string(), "c") ;
		BOOST_CHECK_EQUAL(body.at("reliability").to_number<int>(), 4) ;
		BOOST_CHECK_EQUAL(body.at("validated").as_bool(), true) ;
		BOOST_CHECK_EQUAL(body.at("ref_count").to_number<int>(), 3) ;
		BOOST_CHECK_EQUAL(body.at("created_by").as_string(), "Ryan") ;
		BOOST_CHECK_EQUAL(body.at("modified_by").as_string(), "Mika") ;

		// Local time goes out as UTC, worked out here with the Windows API.
		SYSTEMTIME utc_created = {}, utc_modified = {} ;
		::TzSpecificLocalTimeToSystemTime(NULL, &created, &utc_created) ;
		::TzSpecificLocalTimeToSystemTime(NULL, &modified, &utc_modified) ;
		char expected_created[32], expected_modified[32] ;
		sprintf_s(expected_created, "%04u-%02u-%02uT%02u:%02u:%02uZ", utc_created.wYear, utc_created.wMonth,
			utc_created.wDay, utc_created.wHour, utc_created.wMinute, utc_created.wSecond) ;
		sprintf_s(expected_modified, "%04u-%02u-%02uT%02u:%02u:%02uZ", utc_modified.wYear, utc_modified.wMonth,
			utc_modified.wDay, utc_modified.wHour, utc_modified.wMinute, utc_modified.wSecond) ;
		BOOST_CHECK_EQUAL(body.at("date_created").as_string(), expected_created) ;
		BOOST_CHECK_EQUAL(body.at("last_modified").as_string(), expected_modified) ;
	}

	BOOST_FIXTURE_TEST_CASE( add_record_leaves_out_empty_names_and_invalid_times, client_fixture )
	{
		record_pointer rec = make_record(L"s", L"t") ;
		rec->set_creator(L"") ;
		rec->set_modified_by(L"") ;
		rec->set_created(misc_wrappers::date()) ;
		rec->set_modified(misc_wrappers::date()) ;
		fake->script(fake->fixture("record-add-new").response) ;	// no fixture has this body
		client.add_record(1, rec) ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK(! body.contains("created_by")) ;
		BOOST_CHECK(! body.contains("modified_by")) ;
		BOOST_CHECK(! body.contains("date_created")) ;
		BOOST_CHECK(! body.contains("last_modified")) ;
	}

	BOOST_FIXTURE_TEST_CASE( text_outside_the_bmp_is_sent_as_utf8, client_fixture )
	{
		fake->script(fake->fixture("record-add-new").response) ;	// no fixture has this body
		client.add_record(1, make_record(L"smile \U0001F600", L"t")) ;
		BOOST_CHECK_MESSAGE(last().body.find("\"smile \xF0\x9F\x98\x80\"") != string::npos, last().body) ;
	}

	// ---------------------------------------------------------------- update_record

	BOOST_FIXTURE_TEST_CASE( update_record_puts_to_the_record_id, client_fixture )
	{
		log_in() ;
		record_pointer rec = make_record(L"トナーが少なくなっています。", L"Toner is low.") ;
		rec->set_context(L"status") ;
		rec->set_reliability(3) ;
		rec->set_validated_on() ;
		rec->set_id(16) ;
		record_pointer updated = client.update_record(1, rec) ;
		BOOST_CHECK(last().method == L"PUT") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/records/16") ;
		BOOST_REQUIRE(updated) ;
		BOOST_CHECK_EQUAL(updated->get_id(), 16u) ;
		BOOST_CHECK(updated->get_trans_rich() == L"Toner is low.") ;
		BOOST_CHECK(updated->is_validated()) ;
	}

	BOOST_FIXTURE_TEST_CASE( update_record_404_throws, client_fixture )
	{
		log_in() ;
		record_pointer rec = make_record(L"存在しない", L"Does not exist") ;
		rec->set_id(999) ;
		const pair<int, string> e = error_of([&] { client.update_record(1, rec) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 404) ;
		BOOST_CHECK_EQUAL(e.second, "not_found") ;
	}

	BOOST_FIXTURE_TEST_CASE( update_record_conflict_throws_409, client_fixture )
	{
		log_in() ;
		record_pointer rec = make_record(L"用紙トレイが空です。", L"The paper tray is empty.") ;
		rec->set_id(16) ;
		const pair<int, string> e = error_of([&] { client.update_record(1, rec) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 409) ;
		BOOST_CHECK_EQUAL(e.second, "conflict") ;
	}

	BOOST_FIXTURE_TEST_CASE( update_record_leaves_out_date_created, client_fixture )
	{
		// Re-sending a local creation time in a repeated (DST fall-back) hour
		// would move it an hour on every update; the server keeps its own.
		record_pointer rec = make_record(L"s", L"t") ;
		rec->set_id(16) ;
		fake->script(fake->fixture("record-update").response) ;
		client.update_record(1, rec) ;
		const json::object body = body_of(last()) ;
		BOOST_CHECK(! body.contains("date_created")) ;
		BOOST_CHECK(body.contains("last_modified")) ;
	}

	// ---------------------------------------------------------------- delete_record

	BOOST_FIXTURE_TEST_CASE( delete_record_succeeds, client_fixture )
	{
		log_in() ;
		BOOST_CHECK_NO_THROW(client.delete_record(1, 16)) ;
		BOOST_CHECK(last().method == L"DELETE") ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/records/16") ;
		BOOST_CHECK(last().body.empty()) ;
	}

	BOOST_FIXTURE_TEST_CASE( delete_record_404_is_not_an_error, client_fixture )
	{
		log_in() ;
		BOOST_CHECK_NO_THROW(client.delete_record(1, 999)) ;
		BOOST_CHECK(last().url == L"http://localhost:8765/api/v1/memories/1/records/999") ;
	}

	BOOST_FIXTURE_TEST_CASE( forbidden_delete_anon_throws_403, client_fixture )
	{
		const pair<int, string> e = error_of([&] { client.delete_record(1, 1) ; }) ;
		BOOST_CHECK_EQUAL(e.first, 403) ;
		BOOST_CHECK_EQUAL(e.second, "forbidden") ;
	}

	// ---------------------------------------------------------------- wire times

	BOOST_AUTO_TEST_CASE( wire_times_parse_and_format )
	{
		misc_wrappers::date utc ;
		BOOST_REQUIRE(parse_wire_time("2026-11-30T08:05:09Z", utc)) ;
		BOOST_CHECK_EQUAL(utc.wYear, 2026) ;
		BOOST_CHECK_EQUAL(utc.wMonth, 11) ;
		BOOST_CHECK_EQUAL(utc.wDay, 30) ;
		BOOST_CHECK_EQUAL(utc.wHour, 8) ;
		BOOST_CHECK_EQUAL(utc.wMinute, 5) ;
		BOOST_CHECK_EQUAL(utc.wSecond, 9) ;
		BOOST_CHECK_EQUAL(format_wire_time(utc), "2026-11-30T08:05:09Z") ;
	}

	BOOST_AUTO_TEST_CASE( malformed_wire_times_are_rejected )
	{
		misc_wrappers::date utc ;
		BOOST_CHECK(! parse_wire_time("", utc)) ;
		BOOST_CHECK(! parse_wire_time("2026-11-30 08:05:09", utc)) ;
		BOOST_CHECK(! parse_wire_time("2026-11-30T08:05:09+09:00", utc)) ;
		BOOST_CHECK(! parse_wire_time("2026-13-30T08:05:09Z", utc)) ;
		BOOST_CHECK(! parse_wire_time("2026-02-30T08:05:09Z", utc)) ;
		BOOST_CHECK(! parse_wire_time("2026-11-30T08:05:09Zjunk", utc)) ;
	}

	BOOST_AUTO_TEST_CASE( local_and_utc_round_trip )
	{
		const misc_wrappers::date local(2026, 7, 1, 9, 30, 15) ;
		misc_wrappers::date utc, back ;
		BOOST_REQUIRE(local_to_utc(local, utc)) ;
		BOOST_REQUIRE(utc_to_local(utc, back)) ;
		BOOST_CHECK(same_time(local, back)) ;
		BOOST_CHECK(! local_to_utc(misc_wrappers::date(), utc)) ;
	}

	BOOST_AUTO_TEST_CASE( text_outside_the_bmp_is_read_from_utf8_and_escapes )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		memory_serves_client client(fake, BASE) ;
		fake->script(response(200, "{\"id\":5,\"source\":\"a\xF0\x9F\x98\x80\",\"trans\":\"b\\ud83d\\ude00\"}")) ;
		record_pointer rec = client.record_by_id(1, 5) ;
		BOOST_REQUIRE(rec) ;
		BOOST_CHECK(rec->get_source_rich() == wstring(L"a\xD83D\xDE00")) ;
		BOOST_CHECK(rec->get_trans_rich() == wstring(L"b\xD83D\xDE00")) ;
	}

	namespace
	{
		//! A US-Eastern-like zone with fixed rules and no registry key name:
		//! UTC-5 in winter, UTC-4 from the second Sunday of March to the first
		//! Sunday of November, 02:00.
		DYNAMIC_TIME_ZONE_INFORMATION fixed_eastern_zone()
		{
			DYNAMIC_TIME_ZONE_INFORMATION zone = {} ;
			zone.Bias = 300 ;
			zone.StandardBias = 0 ;
			zone.DaylightBias = -60 ;
			zone.StandardDate.wMonth = 11 ;
			zone.StandardDate.wDayOfWeek = 0 ;
			zone.StandardDate.wDay = 1 ;
			zone.StandardDate.wHour = 2 ;
			zone.DaylightDate.wMonth = 3 ;
			zone.DaylightDate.wDayOfWeek = 0 ;
			zone.DaylightDate.wDay = 2 ;
			zone.DaylightDate.wHour = 2 ;
			zone.DynamicDaylightTimeDisabled = TRUE ;
			return zone ;
		}

		//! Windows' "Eastern Standard Time" with its rules for each year.
		DYNAMIC_TIME_ZONE_INFORMATION registry_eastern_zone()
		{
			DYNAMIC_TIME_ZONE_INFORMATION zone = fixed_eastern_zone() ;
			wcscpy_s(zone.TimeZoneKeyName, L"Eastern Standard Time") ;
			zone.DynamicDaylightTimeDisabled = FALSE ;
			return zone ;
		}
	}

	namespace
	{
		//! 2026 in US Eastern: UTC-4 on 1 July, UTC-5 on 15 January.
		void check_eastern_2026(const DYNAMIC_TIME_ZONE_INFORMATION &zone)
		{
			misc_wrappers::date local, utc ;
			BOOST_REQUIRE(utc_to_local(misc_wrappers::date(2026, 7, 1, 12, 0, 0), local, &zone)) ;
			BOOST_CHECK(same_time(local, misc_wrappers::date(2026, 7, 1, 8, 0, 0))) ;
			BOOST_REQUIRE(utc_to_local(misc_wrappers::date(2026, 1, 15, 12, 0, 0), local, &zone)) ;
			BOOST_CHECK(same_time(local, misc_wrappers::date(2026, 1, 15, 7, 0, 0))) ;

			BOOST_REQUIRE(local_to_utc(misc_wrappers::date(2026, 7, 1, 8, 0, 0), utc, &zone)) ;
			BOOST_CHECK(same_time(utc, misc_wrappers::date(2026, 7, 1, 12, 0, 0))) ;
			BOOST_REQUIRE(local_to_utc(misc_wrappers::date(2026, 1, 15, 7, 0, 0), utc, &zone)) ;
			BOOST_CHECK(same_time(utc, misc_wrappers::date(2026, 1, 15, 12, 0, 0))) ;
		}
	}

	BOOST_AUTO_TEST_CASE( times_convert_with_a_registry_zone )
	{
		check_eastern_2026(registry_eastern_zone()) ;
	}

	BOOST_AUTO_TEST_CASE( times_convert_with_a_zone_that_has_no_key_name )
	{
		check_eastern_2026(fixed_eastern_zone()) ;
	}

	BOOST_AUTO_TEST_CASE( times_keep_standard_time_when_automatic_dst_is_off )
	{
		// "Adjust for daylight saving time automatically" off: Windows still
		// reports the key name, but with DynamicDaylightTimeDisabled set and no
		// transition dates. The time is then UTC-5 all year.
		DYNAMIC_TIME_ZONE_INFORMATION zone = registry_eastern_zone() ;
		zone.DynamicDaylightTimeDisabled = TRUE ;
		SYSTEMTIME none = {} ;
		zone.DaylightDate = none ;
		zone.StandardDate = none ;
		misc_wrappers::date local, utc ;
		BOOST_REQUIRE(utc_to_local(misc_wrappers::date(2026, 7, 1, 12, 0, 0), local, &zone)) ;
		BOOST_CHECK(same_time(local, misc_wrappers::date(2026, 7, 1, 7, 0, 0))) ;
		BOOST_REQUIRE(local_to_utc(misc_wrappers::date(2026, 7, 1, 7, 0, 0), utc, &zone)) ;
		BOOST_CHECK(same_time(utc, misc_wrappers::date(2026, 7, 1, 12, 0, 0))) ;
	}

	BOOST_AUTO_TEST_CASE( a_key_name_windows_doesnt_know_falls_back_to_the_zone_rules )
	{
		DYNAMIC_TIME_ZONE_INFORMATION zone = fixed_eastern_zone() ;
		wcscpy_s(zone.TimeZoneKeyName, L"No Such Zone For Felix Tests") ;
		zone.DynamicDaylightTimeDisabled = FALSE ;
		check_eastern_2026(zone) ;
	}

	BOOST_AUTO_TEST_CASE( times_use_the_rules_of_their_own_year )
	{
		// US DST began on the first Sunday of April until 2006 (second Sunday of
		// March since 2007), so 20 March 2006 was still standard time: UTC-5.
		const DYNAMIC_TIME_ZONE_INFORMATION zone = registry_eastern_zone() ;
		misc_wrappers::date local, utc ;
		BOOST_REQUIRE(utc_to_local(misc_wrappers::date(2006, 3, 20, 12, 0, 0), local, &zone)) ;
		BOOST_CHECK(same_time(local, misc_wrappers::date(2006, 3, 20, 7, 0, 0))) ;
		BOOST_REQUIRE(local_to_utc(misc_wrappers::date(2006, 3, 20, 7, 0, 0), utc, &zone)) ;
		BOOST_CHECK(same_time(utc, misc_wrappers::date(2006, 3, 20, 12, 0, 0))) ;
	}

	BOOST_AUTO_TEST_CASE( an_unparseable_record_time_keeps_the_record )
	{
		shared_ptr<FakeTransport> fake = FakeTransport::from_fixtures() ;
		memory_serves_client client(fake, BASE) ;
		fake->script(response(200, "{\"id\":5,\"source\":\"s\",\"trans\":\"t\",\"date_created\":null,\"last_modified\":\"yesterday\"}")) ;
		record_pointer rec = client.record_by_id(1, 5) ;
		BOOST_REQUIRE(rec) ;
		BOOST_CHECK_EQUAL(rec->get_id(), 5u) ;
		BOOST_CHECK(rec->get_source_rich() == L"s") ;
	}

BOOST_AUTO_TEST_SUITE_END()

#endif // UNIT_TEST
