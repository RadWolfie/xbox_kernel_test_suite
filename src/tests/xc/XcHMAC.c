#include <xboxkrnl/xboxkrnl.h>
#include <string.h>
#include <stdio.h> // for snprintf

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"

#define DIGEST_SIZE 20

typedef struct {
    const char* test_name;              // Base identification name
    const PUCHAR key;                   // Secret verification key
    ULONG key_len;                      // Length of key
    const PUCHAR data;                  // The complete unfragmented data payload
    ULONG data_len;                     // Length of complete data payload
    const UCHAR expected[DIGEST_SIZE];  // Expected 20-byte SHA-1 HMAC output
} hmac_sha1_test;

TEST_FUNC(XcHMAC)
{
    TEST_BEGIN();

    // For all tests purpose
    char test_name[128];
    UCHAR digest[DIGEST_SIZE];

    UCHAR key_rfc_xAA[80]; // Reuseable key for other tests
    memset(key_rfc_xAA, 0xAA, sizeof(key_rfc_xAA));
    UCHAR data_kernel_default_key_range[] = "Kernel Default Key Range Limit Test";

    UCHAR key_rfc1[20];
    memset(key_rfc1, 0x0B, sizeof(key_rfc1));
    UCHAR data_rfc1[] = "Hi There";

    UCHAR key_rfc2[] = "Jefe";
    UCHAR data_rfc2[]  = "what do ya want for nothing?";

    // reuse the key_rfc_xAA variable here
    UCHAR data_rfc3[50];
    memset(data_rfc3, 0xDD, sizeof(data_rfc3));

    UCHAR key_rfc5[20];
    memset(key_rfc5, 0x0C, sizeof(key_rfc5));
    UCHAR data_rfc5[] = "Test With Truncation";

#if 0 // NOTE: Read the disabled marco below for the reason
    // reuse the key_rfc_xAA variable here
    UCHAR data_rfc6[] = "Test Using Larger Than Block-Size Key - Hash Key First";

    // reuse the key_rfc_xAA variable here
    UCHAR data_rfc7[] = "Test Using Larger Than Block-Size Key and Larger Than One Block-Size Data";
#endif

    const hmac_sha1_test hmac_sha1_tests[] = {
        {
            // Test #1: Zero-Length Key State
            // Key = No length
            // Data = "Kernel Default Key Range Limit Test"
            // HMAC = 09407DFF5F2D4006D0A68B08B931DA98952A6D68
            .test_name = "zero_length_key",
            .key       = NULL,
            .key_len   = 0,
            .data      = data_kernel_default_key_range,
            .data_len  = ARRAY_SIZE(data_kernel_default_key_range) - 1,
            .expected  = {
                0x09, 0x40, 0x7D, 0xFF, 0x5F, 0x2D, 0x40, 0x06, 0xD0, 0xA6,
                0x8B, 0x08, 0xB9, 0x31, 0xDA, 0x98, 0x95, 0x2A, 0x6D, 0x68
            }
        },
        {
            // Test #2: Maximum Default Key Limit (Up to 64 Bytes)
            // Key = 0xAA repeat 64 times
            // Data = "Kernel Default Key Range Limit Test"
            // HMAC = 7C4DA88038FC5718840E835241C7951122677C65
            .test_name = "kernel_default_max_key",
            .key       = key_rfc_xAA,
            .key_len   = 64,
            .data      = (const PUCHAR)data_kernel_default_key_range,
            .data_len  = ARRAY_SIZE(data_kernel_default_key_range) - 1,
            .expected  = {
                0x7C, 0x4D, 0xA8, 0x80, 0x38, 0xFC, 0x57, 0x18, 0x84, 0x0E,
                0x83, 0x52, 0x41, 0xC7, 0x95, 0x11, 0x22, 0x67, 0x7C, 0x65
            }
        },
        {
            // Test #3 - source: HMAC-SHA1 test case #1 from RFC 2202
            // Key = 0x0B repeated 20 times
            // Data = "Hi There"
            // HMAC = B617318655057264E28BC0B6FB378C8EF146BE00
            .test_name = "RFC2202_case_1",
            .key       = key_rfc1,
            .key_len   = ARRAY_SIZE(key_rfc1),
            .data      = data_rfc1,
            .data_len  = ARRAY_SIZE(data_rfc1) - 1,
            .expected  = {
                0xB6, 0x17, 0x31, 0x86, 0x55, 0x05, 0x72, 0x64, 0xE2, 0x8B,
                0xC0, 0xB6, 0xFB, 0x37, 0x8C, 0x8E, 0xF1, 0x46, 0xBE, 0x00
            }
        },
        {
            // Test #4 - source: HMAC-SHA1 test case #2 from RFC 2202
            // Key = "Jefe"
            // Data = "what do ya want for nothing?"
            // HMAC = EFFCDF6AE5EB2FA2D27416D5F184DF9C259A7C79
            .test_name = "RFC2202_case_2",
            .key       = key_rfc2,
            .key_len   = ARRAY_SIZE(key_rfc2) - 1,
            .data      = data_rfc2,
            .data_len  = ARRAY_SIZE(data_rfc2) - 1,
            .expected  = {
                0xEF, 0xFC, 0xDF, 0x6A, 0xE5, 0xEB, 0x2F, 0xA2, 0xD2, 0x74,
                0x16, 0xD5, 0xF1, 0x84, 0xDF, 0x9C, 0x25, 0x9A, 0x7C, 0x79
            }
        },
        {
            // Test #5 - source: HMAC-SHA1 test case #3 from RFC 2202
            // Key = 0xAA repeated 20 times
            // Data = 0xDD repeated 50 times
            // HMAC = 125D7342B9AC11CD91A39AF48AA17B4F63F175D3
            .test_name = "RFC2202_case_3",
            .key       = key_rfc_xAA,
            .key_len   = 20,
            .data      = data_rfc3,
            .data_len  = ARRAY_SIZE(data_rfc3),
            .expected  = {
                0x12, 0x5D, 0x73, 0x42, 0xB9, 0xAC, 0x11, 0xCD, 0x91, 0xA3,
                0x9A, 0xF4, 0x8A, 0xA1, 0x7B, 0x4F, 0x63, 0xF1, 0x75, 0xD3
            }
        },
        {
            // Test #6 - source: HMAC-SHA1 test case #5 from RFC 2202
            // Key = 0x0C repeated 20 times
            // Data = "Test With Truncation"
            // HMAC = 4C1A03424B55E07FE7F27BE1D58BB9324A9A5A04
            .test_name = "RFC2202_case_5",
            .key       = key_rfc5,
            .key_len   = ARRAY_SIZE(key_rfc5),
            .data      = data_rfc5,
            .data_len  = ARRAY_SIZE(data_rfc5) - 1,
            .expected  = {
                0x4C, 0x1A, 0x03, 0x42, 0x4B, 0x55, 0xE0, 0x7F, 0xE7, 0xF2,
                0x7B, 0xE1, 0xD5, 0x8B, 0xB9, 0x32, 0x4A, 0x9A, 0x5A, 0x04
            }
        },
#if 0 // NOTE: Do NOT use these test cases, they are not compatible with the xbox kernel's default implementation
        {
            // Test #7 - source: HMAC-SHA1 test case #6 from RFC 2202
            // Key = 0xAA repeated 80 times
            // Data = "Test Using Larger Than Block-Size Key - Hash Key First"
            // HMAC = AA4AE5E15272D00E95705637CE8A3B55ED402112
            .test_name = "RFC2202_case_6",
            .key       = key_rfc_xAA,
            .key_len   = ARRAY_SIZE(key_rfc_xAA),
            .data      = data_rfc6,
            .data_len  = ARRAY_SIZE(data_rfc6) - 1,
            .expected  = {
                0xAA, 0x4A, 0xE5, 0xE1, 0x52, 0x72, 0xD0, 0x0E, 0x95, 0x70,
                0x56, 0x37, 0xCE, 0x8A, 0x3B, 0x55, 0xED, 0x40, 0x21, 0x12
            }
        },
        {
            // Test #8 - source: HMAC-SHA1 test case #7 from RFC 2202
            // Key = 0xAA repeated 80 times
            // Data = "Test Using Larger Than Block-Size Key and Larger Than One Block-Size Data"
            // HMAC = E8E99D0F45237D786D6BBAA7965C7808BBFF1A91
            .test_name = "RFC2202_case_7",
            .key       = key_rfc_xAA,
            .key_len   = ARRAY_SIZE(key_rfc_xAA),
            .data      = data_rfc7,
            .data_len  = ARRAY_SIZE(data_rfc7) - 1,
            .expected  = {
                0xE8, 0xE9, 0x9D, 0x0F, 0x45, 0x23, 0x7D, 0x78, 0x6D, 0x6B,
                0xBA, 0xA7, 0x96, 0x5C, 0x78, 0x08, 0xBB, 0xFF, 0x1A, 0x91
            }
        },
#endif
    };

    for (unsigned i = 0; i < ARRAY_SIZE(hmac_sha1_tests); i++) {
        const hmac_sha1_test* test = &hmac_sha1_tests[i];

        // Test all data from input 1
        memset(digest, 0, sizeof(digest));
        XcHMAC(test->key, test->key_len, test->data, test->data_len, NULL, 0, digest);

        snprintf(test_name, sizeof(test_name), "HMAC_SHA1_%s_input1", test->test_name);
        GEN_CHECK_ARRAY(digest, ==, test->expected, sizeof(digest), test_name);

        // Test all data from input 2
        memset(digest, 0, sizeof(digest));
        XcHMAC(test->key, test->key_len, NULL, 0, test->data, test->data_len, digest);

        snprintf(test_name, sizeof(test_name), "HMAC_SHA1_%s_input2", test->test_name);
        GEN_CHECK_ARRAY(digest, ==, test->expected, sizeof(digest), test_name);

        // Test split data across both inputs
        {
            memset(digest, 0, sizeof(digest));
            
            ULONG input1_len = test->data_len / 2;
            ULONG input2_len = test->data_len - input1_len; // Safe from odd-length truncation drop-offs
            
            PUCHAR frag1_ptr = test->data;
            PUCHAR frag2_ptr = (test->data != NULL) ? (test->data + input1_len) : NULL;

            XcHMAC(test->key, test->key_len, frag1_ptr, input1_len, frag2_ptr, input2_len, digest);

            snprintf(test_name, sizeof(test_name), "HMAC_SHA1_%s_split_input", test->test_name);
            GEN_CHECK_ARRAY(digest, ==, test->expected, sizeof(digest), test_name);
        }
    }

    TEST_END();
}
