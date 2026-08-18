#include <xboxkrnl/xboxkrnl.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

#include "global.h" // for seed var
#include "util/output.h"
#include "util/misc.h"
#include "util/string_extra.h"
#include "assertions/defines.h"
#include "assertions/common.h"

TEST_FUNC(RtlUpcaseUnicodeChar)
{
    TEST_BEGIN();

    InitializeCaseTransformationsTables();
    for (uint32_t i = 0; i <= 0xFFFF; i++) {
        WCHAR input = (WCHAR)i;
        WCHAR result = RtlUpcaseUnicodeChar(input);
        WCHAR expected_char = expected_uppercase_transformations[input] ? expected_uppercase_transformations[input] : input;
        if (input == expected_char) {
            GEN_CHECK_ARRAY_DIRECT(result, ==, input, "no_conversion", i);
            continue;
        }

        GEN_CHECK_ARRAY_DIRECT(result, ==, expected_char, "upcase", i);
    }

    TEST_END();
}

TEST_FUNC(RtlUpcaseUnicodeString)
{
    TEST_BEGIN();

    // TODO: Need to test

    UNICODE_STRING src_str, dest_str;
    WCHAR dest_buf[128];
    NTSTATUS status;

    // Test #1: Check invalid pre-allocated length
    dest_str.Buffer = dest_buf;
    dest_str.Length = 2;
    dest_str.MaximumLength = 1;
    status = RtlUpcaseUnicodeString(&dest_str, &src_str, FALSE);
    assert_NTSTATUS(status, STATUS_ACCESS_VIOLATION, TEST_GET_API_NAME);

    // For use with test #2 and 3
    typedef struct {
        PWSTR Buffer;
        USHORT Length;
    } upcase_test;
    upcase_test upcase_tests[] = {
        { CASE_ENTRY(STANDARD_ASCII_WSTR) },
        { CASE_ENTRY(EXTENDED_LATIN_WSTR) },
        { CASE_ENTRY(LATIN_EXTENDED_A_WSTR) },
        { CASE_ENTRY(LATIN_EXTENDED_B_WSTR) },
        { CASE_ENTRY(GREEK_ALPHA_TOXIKO_WSTR) },
        { CASE_ENTRY(GREEK_STANDARD_SPECTRUM_WSTR) },
        { CASE_ENTRY(COPTIC_WSTR) },
        { CASE_ENTRY(CYRILLIC_MAIN_ALPHABET_WSTR) },
        { CASE_ENTRY(CYRILLIC_EXTENSION_ALPHABET_WSTR) },
        { CASE_ENTRY(CYRILLIC_HISTORIC__OCS_WSTR) },
        { CASE_ENTRY(CYRILLIC_EXTENSION_WSTR) },
        { CASE_ENTRY(CYRILLIC_EXTENDED_WSTR) },
        { CASE_ENTRY(ARMENIAN_WSTR) },
        { CASE_ENTRY(LATIN_EXTENDED_ADDITIONAL_WSTR) },
        { CASE_ENTRY(GREEK_EXTENDED_WSTR) },
        { CASE_ENTRY(ROMAN_NUMERALS_WSTR) },
        { CASE_ENTRY(ENCLOSED_ALPHANUMERICS_CIRCLE_LETTER_WSTR) },
        { CASE_ENTRY(FULLWIDTH_ANOMALY_WSTR) },
    };

    // Test #2: Perform array of tests pre-allocated dest string
    dest_str.Buffer = dest_buf;
    dest_str.Length = 0;
    dest_str.MaximumLength = sizeof(dest_buf);
    for (unsigned i = 0; i < ARRAY_SIZE(upcase_tests); i++) {
        src_str.Buffer = upcase_tests[i].Buffer;
        src_str.Length = upcase_tests[i].Length;
        src_str.MaximumLength = src_str.MaximumLength + sizeof(WCHAR);
        status = RtlUpcaseUnicodeString(&dest_str, &src_str, FALSE);
        GEN_CHECK_ARRAY_MEMBER_DIRECT(status, ==, STATUS_SUCCESS, "upcase_tests1", i, "status");
        if (TEST_IS_FAILED) {
            TEST_END();
        }
        GEN_CHECK_ARRAY_MEMBER_DIRECT(dest_str.Length, ==, src_str.Length, "upcase_tests1", i, "Length");
        GEN_CHECK_ARRAY_MEMBER_DIRECT(dest_str.MaximumLength, ==, src_str.MaximumLength, "upcase_tests1", i, "MaximumLength");
        for (unsigned ii = 0; ii < src_str.Length; ii++) {
            WCHAR expected_char = expected_uppercase_transformations[src_str.Buffer[ii]] ?
                              expected_uppercase_transformations[src_str.Buffer[ii]] :
                              src_str.Buffer[ii];
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(dest_str.Buffer[ii], ==, expected_char, "upcase_tests1", i, "Buffer", ii);
        }
    }

    // Test #3: Perform array of tests allocated dest string
    // Test with AllocateDestinationString = TRUE
    for (unsigned i = 0; i < ARRAY_SIZE(upcase_tests); i++) {
        dest_str = (UNICODE_STRING){ 0 };
        src_str.Buffer = upcase_tests[i].Buffer;
        src_str.Length = upcase_tests[i].Length;
        src_str.MaximumLength = src_str.MaximumLength + sizeof(WCHAR);
        status = RtlUpcaseUnicodeString(&dest_str, &src_str, TRUE);
        GEN_CHECK_ARRAY_MEMBER_DIRECT(status, ==, STATUS_SUCCESS, "upcase_tests2", i, "status");
        if (TEST_IS_FAILED) {
            TEST_END();
        }
        GEN_CHECK_ARRAY_MEMBER_DIRECT(dest_str.Length, ==, src_str.Length, "upcase_tests2", i, "Length");
        GEN_CHECK_ARRAY_MEMBER_DIRECT(dest_str.MaximumLength, ==, src_str.MaximumLength, "upcase_tests2", i, "MaximumLength");
        for (unsigned ii = 0; ii < src_str.Length; ii++) {
            WCHAR expected_char = expected_uppercase_transformations[src_str.Buffer[ii]] ?
                              expected_uppercase_transformations[src_str.Buffer[ii]] :
                              src_str.Buffer[ii];
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(dest_str.Buffer[ii], ==, expected_char, "upcase_tests2", i, "Buffer", ii);
        }
        RtlFreeUnicodeString(&dest_str);
    }

    // Test #4: Check oversized memory length (not tested)
    MM_STATISTICS stats;
    MmQueryStatistics(&stats);
    PVOID temp_mem = malloc(stats.AvailablePages * PAGE_SIZE);
    if (temp_mem) {
        dest_str.Length = 1;
        dest_str.MaximumLength = 2;
        status = RtlUpcaseUnicodeString(&dest_str, &src_str, TRUE);
        free(temp_mem);
        assert_NTSTATUS(status, STATUS_NO_MEMORY, TEST_GET_API_NAME);
    } else {
        TEST_FAILED();
        print("  Unable to test due to allocated maximum memory failed.");
    }

    TEST_END();
}

TEST_FUNC(RtlUpcaseUnicodeToMultiByteN)
{
    TEST_BEGIN();

    // TODO: Need to redo

    WCHAR src[] = L"xbox";
    CHAR dest[16] = { 0 };
    ULONG bytes_written = 0;
    NTSTATUS status;

    // Convert unicode to multibyte with upcase
    status = RtlUpcaseUnicodeToMultiByteN(dest, sizeof(dest), &bytes_written, src, 8);
    GEN_CHECK(status, ==, STATUS_SUCCESS, "upcase multi status");
    GEN_CHECK(bytes_written, ==, 4, "bytes_written");
    GEN_CHECK(dest[0], ==, 'X', "dest[0]");
    GEN_CHECK(dest[1], ==, 'B', "dest[1]");
    GEN_CHECK(dest[2], ==, 'O', "dest[2]");
    GEN_CHECK(dest[3], ==, 'X', "dest[3]");

    // Test with limited buffer
    RtlZeroMemory(dest, sizeof(dest));
    bytes_written = 0;
    status = RtlUpcaseUnicodeToMultiByteN(dest, 2, &bytes_written, src, 8);
    GEN_CHECK(status, ==, STATUS_BUFFER_OVERFLOW, "overflow status");
    GEN_CHECK(bytes_written, ==, 2, "limited bytes_written");
    GEN_CHECK(dest[0], ==, 'X', "limited dest[0]");
    GEN_CHECK(dest[1], ==, 'B', "limited dest[1]");

    TEST_END();
}

TEST_FUNC(RtlUpperChar)
{
    TEST_BEGIN();

    // These results are taken from running inputs 0 through 255 on a NTSC Xbox
    CHAR expected_outputs[] = {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
        0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
        0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
        0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
        0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
        0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
        0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
        0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
        0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
        0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
        0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
        0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
        0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
        0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xF7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0x3F,
    };
    enum { expected_length = ARRAY_SIZE(expected_outputs) };
    CHAR results[expected_length];

    for (unsigned i = 0; i < expected_length; i++) {
        results[i] = RtlUpperChar((CHAR)i);
    }
    GEN_CHECK_ARRAY(results, ==, expected_outputs, expected_length, "results");

    TEST_END();
}

TEST_FUNC(RtlUpperString)
{
    TEST_BEGIN();

    char rnd_letter;
    char rnd_letters[101];
    char rnd_letters_upper[101];

    srand(seed);
    for (int k = 0; k < 100; k++) {
        rnd_letter = "abcdefghijklmnopqrstuvwxyz"[rand() % 26];
        rnd_letters[k] = rnd_letter;
        rnd_letters_upper[k] = toupper(rnd_letter);
    }
    rnd_letters[100] = '\0';
    rnd_letters_upper[100] = '\0';

    ANSI_STRING src_str;
    ANSI_STRING res_str;
    char res_buf[256];

    /* Initialize res_buf so RtlInitAnsiString works correctly */
    for (int i = 0; i < 255; i++)
        res_buf[i] = '0';
    res_buf[255] = 0;

    RtlInitAnsiString(&res_str, res_buf);

    /* Empty String Test */
    RtlInitAnsiString(&src_str, "");
    RtlUpperString(&res_str, &src_str);
    GEN_CHECK(strncmp(res_str.Buffer, "", res_str.Length), ==, 0, "empty");

    /* Lowercase String Test */
    RtlInitAnsiString(&src_str, "xbox");
    RtlUpperString(&res_str, &src_str);
    GEN_CHECK(strncmp(res_str.Buffer, "XBOX", res_str.Length), ==, 0, "compare");

    /* Lowercase Single Character Test */
    RtlInitAnsiString(&src_str, "x");
    RtlUpperString(&res_str, &src_str);
    GEN_CHECK(strncmp(res_str.Buffer, "X", res_str.Length), ==, 0, "compare");

    /* Uppercase Single Character Test */
    RtlInitAnsiString(&src_str, "X");
    RtlUpperString(&res_str, &src_str);
    GEN_CHECK(strncmp(res_str.Buffer, "X", res_str.Length), ==, 0, "compare");

    /* 100 Lowercase Characters Test */
    RtlInitAnsiString(&src_str, rnd_letters);
    RtlUpperString(&res_str, &src_str);
    GEN_CHECK_ARRAY(res_str.Buffer, ==, rnd_letters_upper, ARRAY_SIZE(rnd_letters_upper) - 1, "compare");

    /* Uppercase String Test */
    RtlInitAnsiString(&src_str, "XBOX");
    RtlUpperString(&res_str, &src_str);
    GEN_CHECK(strncmp(res_str.Buffer, "XBOX", res_str.Length), ==, 0, "compare");

    TEST_END();
}
