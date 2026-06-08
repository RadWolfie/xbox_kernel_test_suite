#include <xboxkrnl/xboxkrnl.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <limits.h>

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"
#include "assertions/rtl.h"

#define WSTR_MAX (USHRT_MAX / 2)

TEST_FUNC(RtlInitAnsiString)
{
    TEST_BEGIN();

    ANSI_STRING ansi_string;
    CHAR string[] = "Xbox";

    ansi_string.Length = 100;
    ansi_string.MaximumLength = 200;
    RtlInitAnsiString(&ansi_string, NULL);
    assert_ansi_string(
        &ansi_string,
        0,
        0,
        NULL,
        "Src str = NULL, Length = 0"
    );

    RtlInitAnsiString(&ansi_string, string);
    assert_ansi_string(
        &ansi_string,
        strlen(string),
        strlen(string) + 1,
        string,
        "Use char array to create ansi string"
    );

    TEST_END();
}

TEST_FUNC(RtlFreeAnsiString)
{
    TEST_BEGIN();

    const BOOL alloc_buffer = 1;
    ANSI_STRING ansi_string;
    UNICODE_STRING unicode_string;
    WCHAR unicode_text[] = L"Xbox";

    RtlInitUnicodeString(&unicode_string, unicode_text);
    RtlUnicodeStringToAnsiString(&ansi_string, &unicode_string, alloc_buffer);
    RtlFreeAnsiString(&ansi_string);
    assert_ansi_string(
        &ansi_string,
        0,
        0,
        NULL,
        "Free ansi string"
    );

    TEST_END();
}

TEST_FUNC(RtlCopyString)
{
    TEST_BEGIN();

    char src_char_arr[] = "xbox is cool";
    char dst_char_arr[] = "            ";
    STRING src_str;
    STRING dst_str;

    RtlInitAnsiString(&src_str, src_char_arr);
    RtlInitAnsiString(&dst_str, dst_char_arr);
    RtlCopyString(&dst_str, &src_str);

    if (strncmp(src_str.Buffer, dst_char_arr, src_str.Length) != 0) {
        TEST_FAILED();
    }

    TEST_END();
}

TEST_FUNC(RtlCreateUnicodeString)
{
    TEST_BEGIN();

    typedef struct {
        const char* test_name;
        const WCHAR* expected_Buffer;
        USHORT expected_Len;
        USHORT expected_MaxLen;
    } create_unicode_test;

    PWSTR max_string = calloc(USHRT_MAX, sizeof(WCHAR));
    wmemset(max_string, L'B', WSTR_MAX - 1);
    PWSTR overflow_string = calloc(USHRT_MAX, sizeof(WCHAR));
    wmemset(overflow_string, L'A', WSTR_MAX);

    create_unicode_test create_unicode_tests[] = {
        // Create from null string (NOTE: SourceString cannot be null, otherwise it will cause an exception)
        //{ .test_name = "null_string", .expected_Len = 0, .expected_MaxLen = 0, .expected_Buffer = NULL },
        // Test #1: Create from empty string
        { .test_name = "empty_string", .expected_Len = 0, .expected_MaxLen = sizeof(WCHAR), .expected_Buffer = L"" },
        // Test #2: Create from single character string
        { .test_name = "x_string", .expected_Len = sizeof(WCHAR), .expected_MaxLen = sizeof(WCHAR[2]), .expected_Buffer = L"X" },
        // Test #3: Create from a normal string
        { .test_name = "xbox_string", .expected_Len = 8, .expected_MaxLen = 10, .expected_Buffer = L"Xbox" },
        // Test #4: Create from max string
        {
            .test_name = "max_string",
            .expected_Len = (USHORT)((WSTR_MAX - 1) * sizeof(WCHAR)),
            .expected_MaxLen = WSTR_MAX * sizeof(WCHAR),
            .expected_Buffer = max_string
        },
        // Test #5: Create from overflow string
        {
            .test_name = "overflow_string",
            .expected_Len = WSTR_MAX * sizeof(WCHAR),
            .expected_MaxLen = 0,
            .expected_Buffer = overflow_string
        }
    };

    for (unsigned i = 0; i < ARRAY_SIZE(create_unicode_tests); i++) {
        UNICODE_STRING dest_str = { 0 };
        create_unicode_test* test = create_unicode_tests + i;
        BOOLEAN ret = RtlCreateUnicodeString(&dest_str, test->expected_Buffer);
        GEN_CHECK(ret, ==, TRUE, "return_status");
        assert_unicode_string(&dest_str, test->expected_Len, test->expected_MaxLen, test->expected_Buffer, test->test_name);
        // Buffer should be newly allocated (not same as source)
        GEN_CHECK(dest_str.Buffer, !=, test->expected_Buffer, "buffer_allocated");
        RtlFreeUnicodeString(&dest_str);
    }

    free(overflow_string);
    free(max_string);

    TEST_END();
}

TEST_FUNC(RtlInitUnicodeString)
{
    TEST_BEGIN();

    UNICODE_STRING unicode_string;
    WCHAR string[] = L"Xbox";

    unicode_string.Length = 100;
    unicode_string.MaximumLength = 200;
    RtlInitUnicodeString(&unicode_string, NULL);
    assert_unicode_string(
        &unicode_string,
        0,
        0,
        NULL,
        "Src str = NULL, Length = 0"
    );

    RtlInitUnicodeString(&unicode_string, string);
    assert_unicode_string(
        &unicode_string,
        4*2,
        (4+1)*2,
        string,
        "Use char array to create unicode string"
    );

    TEST_END();
}

TEST_FUNC(RtlFreeUnicodeString)
{
    TEST_BEGIN();

    const BOOL alloc_buffer = 1;
    ANSI_STRING ansi_string;
    UNICODE_STRING unicode_string;
    char ansi_text[] = "Xbox";

    RtlInitAnsiString(&ansi_string, ansi_text);
    RtlAnsiStringToUnicodeString(&unicode_string, &ansi_string, alloc_buffer);
    RtlFreeUnicodeString(&unicode_string);
    assert_unicode_string(
        &unicode_string,
        0,
        0,
        NULL,
        "Free unicode string"
    );

    TEST_END();
}

TEST_FUNC(RtlCopyUnicodeString)
{
    TEST_BEGIN();

    UNICODE_STRING dest_str, shorter_str, longer_str;
    WCHAR buffer[8];
    const USHORT num_buf_bytes = sizeof(buffer);

    RtlInitUnicodeString(&shorter_str, L"Xbox");
    RtlInitUnicodeString(&longer_str, L"Xbox Original");
    dest_str.Length = 8;
    dest_str.MaximumLength = num_buf_bytes;
    dest_str.Buffer = buffer;

    RtlCopyUnicodeString(&dest_str, NULL);
    assert_unicode_string(&dest_str, 0, num_buf_bytes, buffer, "NULL src_str");

    dest_str.Length = 0;
    RtlCopyUnicodeString(&dest_str, &shorter_str);
    assert_unicode_string(
        &dest_str,
        shorter_str.Length,
        num_buf_bytes,
        buffer,
        "Copy shorter str into str"
    );

    dest_str.Length = 0;
    RtlCopyUnicodeString(&dest_str, &longer_str);
    assert_unicode_string(
        &dest_str,
        num_buf_bytes,
        num_buf_bytes,
        buffer,
        "Copy longer str into str"
    );

    TEST_END();
}
