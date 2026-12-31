#include "termatrix/glyphs.h"

#include <string.h>

#include "test_support.h"

static bool set_contains(const tm_glyphset *set, uint32_t codepoint) {
    size_t index;

    for (index = 0U; index < set->count; index += 1U) {
        if (set->items[index] == codepoint) {
            return true;
        }
    }
    return false;
}

static void expect_spec_ok(const char *spec, tm_glyphset *set) {
    char error[160] = "";

    REQUIRE(tm_glyphset_from_spec(spec, set, error, sizeof(error)));
    CHECK(error[0] == '\0');
}

static void expect_spec_error(const char *spec, const char *needle) {
    tm_glyphset set;
    char error[160] = "";

    CHECK(!tm_glyphset_from_spec(spec, &set, error, sizeof(error)));
    CHECK(strstr(error, needle) != NULL);
}

static void test_builtin_sets(void) {
    tm_glyphset set;
    size_t index;

    expect_spec_ok("ascii", &set);
    CHECK(set.count > 62U);
    CHECK(set.count <= TM_GLYPHS_MAX);
    CHECK(set_contains(&set, (uint32_t)'a'));
    CHECK(set_contains(&set, (uint32_t)'Z'));
    CHECK(set_contains(&set, (uint32_t)'0'));
    CHECK(set_contains(&set, (uint32_t)'!'));
    CHECK(!set_contains(&set, (uint32_t)' '));
    for (index = 0U; index < set.count; index += 1U) {
        CHECK(set.items[index] >= 0x21U);
        CHECK(set.items[index] <= 0x7EU);
    }

    expect_spec_ok("digits", &set);
    CHECK(set.count == 10U);
    for (index = 0U; index < set.count; index += 1U) {
        CHECK(set.items[index] == (uint32_t)('0' + index));
    }

    expect_spec_ok("binary", &set);
    CHECK(set.count == 2U);
    CHECK(set.items[0] == (uint32_t)'0');
    CHECK(set.items[1] == (uint32_t)'1');

    expect_spec_ok("katakana", &set);
    CHECK(set.count == (size_t)(0xFF9D - 0xFF66 + 1));
    CHECK(set.items[0] == 0xFF66U);
    CHECK(set.items[set.count - 1U] == 0xFF9DU);
    for (index = 0U; index < set.count; index += 1U) {
        char encoded[5];

        CHECK(tm_utf8_encode(set.items[index], encoded) == 3U);
    }
}

static void test_custom_sets(void) {
    tm_glyphset set;
    char encoded[5];

    expect_spec_ok("@#", &set);
    CHECK(set.count == 2U);
    CHECK(set.items[0] == (uint32_t)'@');
    CHECK(set.items[1] == (uint32_t)'#');

    expect_spec_ok("a\xC3\xA9\xEF\xBD\xA6", &set);
    CHECK(set.count == 3U);
    CHECK(set.items[0] == 0x61U);
    CHECK(set.items[1] == 0xE9U);
    CHECK(set.items[2] == 0xFF66U);
    CHECK(tm_utf8_encode(set.items[1], encoded) == 2U);
    CHECK(strcmp(encoded, "\xC3\xA9") == 0);
    CHECK(tm_utf8_encode(set.items[2], encoded) == 3U);
    CHECK(strcmp(encoded, "\xEF\xBD\xA6") == 0);
}

static void test_custom_limits(void) {
    char spec[258];
    tm_glyphset set;
    char error[160] = "";
    size_t index;

    for (index = 0U; index < TM_GLYPHS_MAX; index += 1U) {
        spec[index] = (char)('a' + (int)(index % 26U));
    }
    spec[TM_GLYPHS_MAX] = '\0';
    CHECK(tm_glyphset_from_spec(spec, &set, error, sizeof(error)));
    CHECK(set.count == TM_GLYPHS_MAX);

    spec[TM_GLYPHS_MAX] = 'z';
    spec[TM_GLYPHS_MAX + 1U] = '\0';
    CHECK(!tm_glyphset_from_spec(spec, &set, error, sizeof(error)));
    CHECK(strstr(error, "more than 256") != NULL);
}

static void test_invalid_specs(void) {
    tm_glyphset set;
    char error[160] = "";

    CHECK(!tm_glyphset_from_spec(NULL, &set, error, sizeof(error)));
    CHECK(strstr(error, "must not be empty") != NULL);
    error[0] = '\0';
    CHECK(!tm_glyphset_from_spec("", &set, error, sizeof(error)));
    CHECK(strstr(error, "must not be empty") != NULL);
    error[0] = '\0';
    CHECK(!tm_glyphset_from_spec("abc", NULL, error, sizeof(error)));
    CHECK(strstr(error, "must not be NULL") != NULL);

    expect_spec_error("\xFF", "not valid UTF-8");
    expect_spec_error("\xC0\xAF", "not valid UTF-8");
    expect_spec_error("\xED\xA0\x80", "not valid UTF-8");
    expect_spec_error("\xF4\x90\x80\x80", "not valid UTF-8");
    expect_spec_error("ab\xE2\x82", "not valid UTF-8");

    expect_spec_error("a b", "single-column");
    expect_spec_error("a\tb", "single-column");
    expect_spec_error("a\x7F", "single-column");
    expect_spec_error("a\xC2\xA0", "single-column");
    expect_spec_error("a\xE4\xB8\xAD", "single-column");
    expect_spec_error("a\xEF\xBC\xA1", "single-column");
    expect_spec_error("a\xF0\x9F\x98\x80", "single-column");
    expect_spec_error("e\xCC\x81", "single-column");
}

static void test_utf8_encode(void) {
    char encoded[5];

    CHECK(tm_utf8_encode(0x24U, encoded) == 1U);
    CHECK(strcmp(encoded, "$") == 0);
    CHECK(tm_utf8_encode(0xA2U, encoded) == 2U);
    CHECK(strcmp(encoded, "\xC2\xA2") == 0);
    CHECK(tm_utf8_encode(0x20ACU, encoded) == 3U);
    CHECK(strcmp(encoded, "\xE2\x82\xAC") == 0);
    CHECK(tm_utf8_encode(0x1F600U, encoded) == 4U);
    CHECK(strcmp(encoded, "\xF0\x9F\x98\x80") == 0);
    CHECK(tm_utf8_encode(0xD800U, encoded) == 0U);
    CHECK(encoded[0] == '\0');
    CHECK(tm_utf8_encode(0x110000U, encoded) == 0U);
    CHECK(encoded[0] == '\0');
}

int main(void) {
    test_builtin_sets();
    test_custom_sets();
    test_custom_limits();
    test_invalid_specs();
    test_utf8_encode();
    return test_summary("glyphs");
}
