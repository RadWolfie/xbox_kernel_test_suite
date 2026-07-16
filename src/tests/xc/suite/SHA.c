#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"
#include "assertions/xc.h"

#define DIGEST_SIZE 20

TEST_FUNC(XcSHAInit)
{
    TEST_BEGIN();

    // Reuseable for all tests
    BOOL not_found;

    // XcSHAInit initializes a SHA-1 context buffer.
    // Context must be at least 116 bytes.
    UCHAR ctx[116];
    memset(ctx, 0xFF, sizeof(ctx));
    ULONG* ctx_var = (ULONG*)ctx;
    const unsigned total_ctx_elements = ARRAY_SIZE(ctx) / sizeof(ULONG);

    XcSHAInit(ctx);

    // Test #1: Verify that the 5 DWORDs match the strict SHA-1 H0-H4 initialization constraints
    // H0=0x67452301, H1=0xEFCDAB89, H2=0x98BADCFE, H3=0x10325476, H4=0xC3D2E1F0
    not_found = TRUE;
    for (unsigned i = 0; i <= (total_ctx_elements - 5); i++) {
        if (ctx_var[i] == 0x67452301) {
            not_found = FALSE;
            GEN_CHECK(ctx_var[i + 0], ==, 0x67452301, "H0");
            GEN_CHECK(ctx_var[i + 1], ==, 0xEFCDAB89, "H1");
            GEN_CHECK(ctx_var[i + 2], ==, 0x98BADCFE, "H2");
            GEN_CHECK(ctx_var[i + 3], ==, 0x10325476, "H3");
            GEN_CHECK(ctx_var[i + 4], ==, 0xC3D2E1F0, "H4");
            break;
        }
    }
    if (not_found) {
        TEST_FAILED();
        print("  ERROR: H0-H4 initialization could not be found.");
    }

    // Test #2: Verify that the 8-byte internal bit counter is cleared to 0
    not_found = TRUE;
    for (unsigned i = 0; i <= (total_ctx_elements - 2); i++) {
        if (ctx_var[i] == 0) {
            not_found = FALSE;
            ULONG bits_low  = ctx_var[i + 0];
            ULONG bits_high = ctx_var[i + 1];
            GEN_CHECK(bits_low, ==, 0, "counters_bits_low");
            GEN_CHECK(bits_high, ==, 0, "counters_bits_high");
            break;
        }
    }
    if (not_found) {
        TEST_FAILED();
        print("  ERROR: 8-byte internal bit counter could not be found.");
    }

    TEST_END();
}

TEST_FUNC(XcSHAUpdate)
{
    TEST_BEGIN();

    // XcSHAUpdate feeds data into the SHA-1 context.
    UCHAR ctx1[116];
    XcSHAInit(ctx1);

    // Feed some data
    UCHAR data[3] = "abc";
    XcSHAUpdate(ctx1, data, sizeof(data));

    // Test #1: Context should be different from just-initialized
    UCHAR ctx2[116];
    XcSHAInit(ctx2);
    BOOL different = (memcmp(ctx1, ctx2, sizeof(ctx1)) != 0);
    GEN_CHECK(different, ==, TRUE, "context_mutation_check");

    // Test #2: Multiple updates should accumulate and produce the same final hash as a single update
    UCHAR ctx3[116];
    UCHAR digest1[DIGEST_SIZE], digest3[DIGEST_SIZE];
    XcSHAInit(ctx3);
    XcSHAUpdate(ctx3, (PUCHAR)"a", 1);
    XcSHAUpdate(ctx3, (PUCHAR)"b", 1);
    XcSHAUpdate(ctx3, (PUCHAR)"c", 1);
    XcSHAFinal(ctx1, digest1);
    XcSHAFinal(ctx3, digest3);
    GEN_CHECK_ARRAY(digest1, ==, digest3, DIGEST_SIZE, "single_vs_multi_result");

    TEST_END();
}

TEST_FUNC(XcSHAFinal)
{
    TEST_BEGIN();

    // Test #1: Verify known SHA-1 digest
    // Data = "abc"
    // Digest = A9993E364706816ABA3E25717850C26C9CD0D89D
    UCHAR expected_abc[] = {
        0xA9, 0x99, 0x3E, 0x36, 0x47, 0x06, 0x81, 0x6A, 0xBA, 0x3E,
        0x25, 0x71, 0x78, 0x50, 0xC2, 0x6C, 0x9C, 0xD0, 0xD8, 0x9D
    };
    assert_hashed_result((PUCHAR)"abc", 3, expected_abc, "digest_abc");

    // Test #2: Verify known SHA-1 digest for empty input boundary
    // Data = "" (empty)
    // Digest = DA39A3EE5E6B4B0D3255BFEF95601890AFD80709
    UCHAR expected_empty[] = {
        0xDA, 0x39, 0xA3, 0xEE, 0x5E, 0x6B, 0x4B, 0x0D, 0x32, 0x55,
        0xBF, 0xEF, 0x95, 0x60, 0x18, 0x90, 0xAF, 0xD8, 0x07, 0x09
    };
    assert_hashed_result((PUCHAR)"", 0, expected_empty, "digest_empty");

    // Test #3: Verify maximum single-block capacity condition
    // Data = As repeat 55 times
    // Digest = 5021B3D42AA093BFFC34EEDD7A1455F3624BC552
    UCHAR block_saturation_input[55];
    memset(block_saturation_input, 'A', sizeof(block_saturation_input));
    UCHAR expected_saturation[] = {
        0x50, 0x21, 0xB3, 0xD4, 0x2A, 0xA0, 0x93, 0xBF, 0xFC, 0x34,
        0xEE, 0xDD, 0x7A, 0x14, 0x55, 0xF3, 0x62, 0x4B, 0xC5, 0x52
    };
    assert_hashed_result(block_saturation_input, sizeof(block_saturation_input), expected_saturation, "digest_block_saturation");

    // Test #4: Verify padding spillover condition (across multiple internal blocks?)
    // Data = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"
    // Digest = 84983E441C3BD26EBAAE4AA1F95129E5E54670F1
    UCHAR padding_spill_input[56] = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    UCHAR expected_spill[] = {
        0x84, 0x98, 0x3E, 0x44, 0x1C, 0x3B, 0xD2, 0x6E, 0xBA, 0xAE,
        0x4A, 0xA1, 0xF9, 0x51, 0x29, 0xE5, 0xE5, 0x46, 0x70, 0xF1
    };
    assert_hashed_result(padding_spill_input, sizeof(padding_spill_input), expected_spill, "digest_padding_spill");

    TEST_END();
}
