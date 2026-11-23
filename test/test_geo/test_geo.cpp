#include <unity.h>

#include "geo.h"

void setUp() {}
void tearDown() {}

void test_distance_to_same_point_is_zero() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.0, distanceKm(40.4168, -3.7038, 40.4168, -3.7038));
}

void test_distance_madrid_to_barcelona() {
    TEST_ASSERT_FLOAT_WITHIN(1.0, 505.0, distanceKm(40.4168, -3.7038, 41.3874, 2.1686));
}

void test_distance_is_symmetric() {
    const double forward = distanceKm(40.4168, -3.7038, 41.3874, 2.1686);
    const double backward = distanceKm(41.3874, 2.1686, 40.4168, -3.7038);
    TEST_ASSERT_FLOAT_WITHIN(0.001, forward, backward);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_distance_to_same_point_is_zero);
    RUN_TEST(test_distance_madrid_to_barcelona);
    RUN_TEST(test_distance_is_symmetric);
    return UNITY_END();
}
