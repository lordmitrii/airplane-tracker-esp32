#include <unity.h>

#include <string>
#include <vector>

#include "config_sync.h"

namespace
{
    class FakeHttp : public HttpGetter
    {
    public:
        HttpResponse get(const std::string&) override
        {
            ++requests;
            return response;
        }

        HttpResponse response{HTTP_STATUS_OK, "{}"};
        int requests = 0;
    };

    class FakeClock : public Clock
    {
    public:
        uint32_t nowMs() const override
        {
            return now;
        }

        uint32_t now = 0;
    };

    class FakeStorage : public ConfigStorage
    {
    public:
        std::optional<std::string> load() override
        {
            return saved;
        }

        void save(const std::string& json) override
        {
            saved = json;
            ++saves;
        }

        std::optional<std::string> saved;
        int saves = 0;
    };

    const std::string URL = "https://example.test/config.json";
    constexpr uint32_t INTERVAL_MS = 300000;
    constexpr uint32_t RETRY_MS = 60000;
    const ConfigSyncTiming TIMING{INTERVAL_MS, RETRY_MS};

    FakeHttp http;
    FakeClock systemClock;
    FakeStorage storage;
}  // namespace

void setUp()
{
    http = FakeHttp();
    systemClock = FakeClock();
    storage = FakeStorage();
}

void tearDown() {}

void test_starts_with_the_defaults_when_nothing_is_saved()
{
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    TEST_ASSERT_TRUE(sync.config() == defaultRemoteConfig());
}

void test_starts_with_the_saved_config()
{
    storage.saved = R"({"brightness": 77})";
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    TEST_ASSERT_EQUAL(77, sync.config().brightness);
}

void test_ignores_a_corrupt_saved_config()
{
    storage.saved = "not json";
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    TEST_ASSERT_TRUE(sync.config() == defaultRemoteConfig());
}

void test_never_fetches_without_a_url()
{
    ConfigSync sync("", TIMING, http, systemClock, storage);

    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::NotDue);
    TEST_ASSERT_EQUAL(0, http.requests);
}

void test_fetches_immediately_and_applies_the_file()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);

    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::Updated);
    TEST_ASSERT_EQUAL(90, sync.config().brightness);
}

void test_saves_the_file_it_applied()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);

    sync.update();

    TEST_ASSERT_EQUAL(1, storage.saves);
    TEST_ASSERT_EQUAL_STRING(R"({"brightness": 90})", storage.saved->c_str());
}

void test_does_not_fetch_again_within_the_interval()
{
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    systemClock.now = INTERVAL_MS - 1;
    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::NotDue);
    TEST_ASSERT_EQUAL(1, http.requests);
}

void test_fetches_again_after_the_interval()
{
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    systemClock.now = INTERVAL_MS;
    sync.update();

    TEST_ASSERT_EQUAL(2, http.requests);
}

void test_an_unchanged_file_is_not_saved_again()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    systemClock.now = INTERVAL_MS;
    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::Unchanged);
    TEST_ASSERT_EQUAL(1, storage.saves);
}

void test_a_reformatted_file_with_the_same_values_is_unchanged()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    http.response = {HTTP_STATUS_OK, R"({  "brightness" :   90  })"};
    systemClock.now = INTERVAL_MS;
    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::Unchanged);
}

void test_a_changed_file_replaces_the_config()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    http.response = {HTTP_STATUS_OK, R"({"brightness": 20})"};
    systemClock.now = INTERVAL_MS;
    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::Updated);
    TEST_ASSERT_EQUAL(20, sync.config().brightness);
    TEST_ASSERT_EQUAL(2, storage.saves);
}

void test_a_field_removed_from_the_file_returns_to_its_default()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    http.response = {HTTP_STATUS_OK, "{}"};
    systemClock.now = INTERVAL_MS;
    sync.update();

    TEST_ASSERT_EQUAL(defaultRemoteConfig().brightness, sync.config().brightness);
}

void test_a_failed_request_keeps_the_current_config()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    http.response = {500, ""};
    systemClock.now = INTERVAL_MS;
    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::RequestFailed);
    TEST_ASSERT_EQUAL(500, result.httpStatus);
    TEST_ASSERT_EQUAL(90, sync.config().brightness);
}

void test_a_failed_request_is_retried_sooner_than_the_interval()
{
    http.response = {500, ""};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    systemClock.now = RETRY_MS - 1;
    TEST_ASSERT_TRUE(sync.update().status == ConfigSyncStatus::NotDue);

    systemClock.now = RETRY_MS;
    TEST_ASSERT_TRUE(sync.update().status == ConfigSyncStatus::RequestFailed);
    TEST_ASSERT_EQUAL(2, http.requests);
}

void test_a_missing_file_counts_as_a_failed_request()
{
    http.response = {HTTP_STATUS_NOT_FOUND, "404: Not Found"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);

    TEST_ASSERT_TRUE(sync.update().status == ConfigSyncStatus::RequestFailed);
}

void test_an_invalid_file_is_rejected_and_not_saved()
{
    http.response = {HTTP_STATUS_OK, R"({"brightness": 90})"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    http.response = {HTTP_STATUS_OK, "<html>maintenance</html>"};
    systemClock.now = INTERVAL_MS;
    const ConfigSyncResult result = sync.update();

    TEST_ASSERT_TRUE(result.status == ConfigSyncStatus::Rejected);
    TEST_ASSERT_EQUAL(90, sync.config().brightness);
    TEST_ASSERT_EQUAL(1, storage.saves);
}

void test_an_oversized_file_is_rejected()
{
    http.response = {HTTP_STATUS_OK, "{}" + std::string(MAX_REMOTE_CONFIG_BYTES, ' ')};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);

    TEST_ASSERT_TRUE(sync.update().status == ConfigSyncStatus::Rejected);
    TEST_ASSERT_EQUAL(0, storage.saves);
}

void test_a_rejected_file_waits_the_full_interval_before_trying_again()
{
    http.response = {HTTP_STATUS_OK, "not json"};
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    systemClock.now = RETRY_MS;
    TEST_ASSERT_TRUE(sync.update().status == ConfigSyncStatus::NotDue);
}

void test_the_schedule_survives_the_clock_wrap()
{
    systemClock.now = UINT32_MAX - 1000;
    ConfigSync sync(URL, TIMING, http, systemClock, storage);
    sync.update();

    systemClock.now = 2000;
    TEST_ASSERT_TRUE(sync.update().status == ConfigSyncStatus::NotDue);

    systemClock.now = INTERVAL_MS - 1001;
    TEST_ASSERT_TRUE(sync.update().status != ConfigSyncStatus::NotDue);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_with_the_defaults_when_nothing_is_saved);
    RUN_TEST(test_starts_with_the_saved_config);
    RUN_TEST(test_ignores_a_corrupt_saved_config);
    RUN_TEST(test_never_fetches_without_a_url);
    RUN_TEST(test_fetches_immediately_and_applies_the_file);
    RUN_TEST(test_saves_the_file_it_applied);
    RUN_TEST(test_does_not_fetch_again_within_the_interval);
    RUN_TEST(test_fetches_again_after_the_interval);
    RUN_TEST(test_an_unchanged_file_is_not_saved_again);
    RUN_TEST(test_a_reformatted_file_with_the_same_values_is_unchanged);
    RUN_TEST(test_a_changed_file_replaces_the_config);
    RUN_TEST(test_a_field_removed_from_the_file_returns_to_its_default);
    RUN_TEST(test_a_failed_request_keeps_the_current_config);
    RUN_TEST(test_a_failed_request_is_retried_sooner_than_the_interval);
    RUN_TEST(test_a_missing_file_counts_as_a_failed_request);
    RUN_TEST(test_an_invalid_file_is_rejected_and_not_saved);
    RUN_TEST(test_an_oversized_file_is_rejected);
    RUN_TEST(test_a_rejected_file_waits_the_full_interval_before_trying_again);
    RUN_TEST(test_the_schedule_survives_the_clock_wrap);
    return UNITY_END();
}
