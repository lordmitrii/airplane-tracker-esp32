#include <unity.h>

#include "route_cache.h"

namespace
{
    constexpr size_t CAPACITY = 2;
    constexpr uint32_t ROUTE_TTL = 3600;
    constexpr uint32_t UNKNOWN_TTL = 600;

    const Route MADRID_MEXICO{"Iberia Airlines", "MAD", "MEX"};
} // namespace

void setUp() {}
void tearDown() {}

void test_unseen_callsign_is_missing()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    TEST_ASSERT_EQUAL(CacheState::Missing, cache.get("IBE303", 0).state);
}

void test_stored_route_is_returned()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    cache.putRoute("IBE303", MADRID_MEXICO, 100);

    const CacheResult result = cache.get("IBE303", 200);
    TEST_ASSERT_EQUAL(CacheState::Known, result.state);
    TEST_ASSERT_EQUAL_STRING("MEX", result.route.destinationIata.c_str());
}

void test_route_expires_after_its_ttl()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    cache.putRoute("IBE303", MADRID_MEXICO, 100);

    TEST_ASSERT_EQUAL(CacheState::Known, cache.get("IBE303", 100 + ROUTE_TTL - 1).state);
    TEST_ASSERT_EQUAL(CacheState::Missing, cache.get("IBE303", 100 + ROUTE_TTL).state);
}

void test_unknown_is_remembered_then_expires_sooner()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    cache.putUnknown("PRIVATE1", 100);

    TEST_ASSERT_EQUAL(CacheState::Unknown, cache.get("PRIVATE1", 100 + UNKNOWN_TTL - 1).state);
    TEST_ASSERT_EQUAL(CacheState::Missing, cache.get("PRIVATE1", 100 + UNKNOWN_TTL).state);
}

void test_oldest_entry_is_evicted_when_full()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    cache.putRoute("FIRST", MADRID_MEXICO, 0);
    cache.putRoute("SECOND", MADRID_MEXICO, 1);
    cache.putRoute("THIRD", MADRID_MEXICO, 2);

    TEST_ASSERT_EQUAL(CacheState::Missing, cache.get("FIRST", 3).state);
    TEST_ASSERT_EQUAL(CacheState::Known, cache.get("SECOND", 3).state);
    TEST_ASSERT_EQUAL(CacheState::Known, cache.get("THIRD", 3).state);
}

void test_storing_again_refreshes_the_entry()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    cache.putRoute("FIRST", MADRID_MEXICO, 0);
    cache.putRoute("SECOND", MADRID_MEXICO, 1);
    cache.putRoute("FIRST", MADRID_MEXICO, 2);
    cache.putRoute("THIRD", MADRID_MEXICO, 3);

    TEST_ASSERT_EQUAL(CacheState::Known, cache.get("FIRST", 4).state);
    TEST_ASSERT_EQUAL(CacheState::Missing, cache.get("SECOND", 4).state);
}

void test_unknown_can_be_replaced_by_a_found_route()
{
    RouteCache cache(CAPACITY, ROUTE_TTL, UNKNOWN_TTL);
    cache.putUnknown("IBE303", 0);
    cache.putRoute("IBE303", MADRID_MEXICO, 10);

    TEST_ASSERT_EQUAL(CacheState::Known, cache.get("IBE303", 20).state);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_unseen_callsign_is_missing);
    RUN_TEST(test_stored_route_is_returned);
    RUN_TEST(test_route_expires_after_its_ttl);
    RUN_TEST(test_unknown_is_remembered_then_expires_sooner);
    RUN_TEST(test_oldest_entry_is_evicted_when_full);
    RUN_TEST(test_storing_again_refreshes_the_entry);
    RUN_TEST(test_unknown_can_be_replaced_by_a_found_route);
    return UNITY_END();
}
