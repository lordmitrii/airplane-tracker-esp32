#include <unity.h>

#include "ota_manifest.h"

namespace
{
    constexpr char MANIFEST_URL[] = "https://updates.example.com/display/manifest.json";
    constexpr char MANIFEST[] = R"({
        "target":"seengreat-esp32s3-audio",
        "revision":2,
        "size":2048,
        "url":"https://updates.example.com/display/firmware-2.bin",
        "sha256":"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    })";

    std::string replaceField(std::string_view from, std::string_view to)
    {
        std::string json = MANIFEST;
        json.replace(json.find(from), from.size(), to);
        return json;
    }

    void accepts_a_new_release()
    {
        const auto manifest = parseOtaManifest(MANIFEST, MANIFEST_URL, 1, 4096);
        TEST_ASSERT_TRUE(manifest.has_value());
        TEST_ASSERT_EQUAL_UINT32(2, manifest->revision);
        TEST_ASSERT_EQUAL_UINT32(2048, manifest->size);
        TEST_ASSERT_EQUAL_HEX8(0x01, manifest->sha256.front());
        TEST_ASSERT_EQUAL_HEX8(0xef, manifest->sha256.back());
    }

    void rejects_an_old_or_oversized_release()
    {
        TEST_ASSERT_FALSE(parseOtaManifest(MANIFEST, MANIFEST_URL, 2, 4096).has_value());
        TEST_ASSERT_FALSE(parseOtaManifest(MANIFEST, MANIFEST_URL, 1, 2047).has_value());
    }

    void rejects_untrusted_urls()
    {
        auto spoofed = replaceField("updates.example.com/display/firmware", "updates.example.com@other.test/firmware");
        auto insecure = replaceField("https://updates.example.com/display/firmware",
                                     "http://updates.example.com/display/firmware");
        TEST_ASSERT_FALSE(parseOtaManifest(spoofed, MANIFEST_URL, 1, 4096).has_value());
        TEST_ASSERT_FALSE(parseOtaManifest(insecure, MANIFEST_URL, 1, 4096).has_value());
    }

    void rejects_wrong_target_and_invalid_digest()
    {
        const auto target = replaceField("seengreat-esp32s3-audio", "other-target");
        const auto hash = replaceField("0123456789abcdef", "z123456789abcdef");
        TEST_ASSERT_FALSE(parseOtaManifest(target, MANIFEST_URL, 1, 4096).has_value());
        TEST_ASSERT_FALSE(parseOtaManifest(hash, MANIFEST_URL, 1, 4096).has_value());
    }
}

void setUp() {}
void tearDown() {}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(accepts_a_new_release);
    RUN_TEST(rejects_an_old_or_oversized_release);
    RUN_TEST(rejects_untrusted_urls);
    RUN_TEST(rejects_wrong_target_and_invalid_digest);
    return UNITY_END();
}
