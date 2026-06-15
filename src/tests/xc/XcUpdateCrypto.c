#include <xboxkrnl/xboxkrnl.h>
#include <string.h>
#include <stdio.h> // for snprintf

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"

enum { total_func_pointers = sizeof(CRYPTO_VECTOR) / sizeof(void*) };

static const char* crypto_api_names[total_func_pointers] = {
    "XcSHAInit",
    "XcSHAUpdate",
    "XcSHAFinal",
    "XcRC4Key",
    "XcRC4Crypt",
    "XcHMAC",
    "XcPKEncPublic",
    "XcPKDecPrivate",
    "XcPKGetKeyLen",
    "XcVerifyPKCS1Signature",
    "XcModExp",
    "XcDESKeyParity",
    "XcKeyTable",
    "XcBlockCrypt",
    "XcBlockCryptCBC",
    "XcCryptService"
};

// --- stub crypto functions counter begin ---
static unsigned g_called_count[total_func_pointers] = { 0 };

static void NTAPI stub_pXcSHAInit(void *p1)
{
    g_called_count[0]++;
}
static void NTAPI stub_pXcSHAUpdate(void *p1, void *p2, unsigned long p3)
{
    g_called_count[1]++;
}
static void NTAPI stub_pXcSHAFinal(void *p1, void *p2)
{
    g_called_count[2]++;
}
static void NTAPI stub_pXcRC4Key(void *p1, unsigned long p2, void *p3)
{
     g_called_count[3]++;
}
static void NTAPI stub_pXcRC4Crypt(void *p1, unsigned long p2, void *p3)
{
     g_called_count[4]++;
}
static void NTAPI stub_pXcHMAC(void *p1, unsigned long p2, void *p3, unsigned long p4, void *p5, unsigned long p6, void *p7)
{
     g_called_count[5]++;
}
static unsigned long NTAPI stub_pXcPKEncPublic(void *p1, void *p2, void *p3)
{
    g_called_count[6]++;
    return 0;
}
static unsigned long NTAPI stub_pXcPKDecPrivate(void *p1, void *p2, void *p3)
{
    g_called_count[7]++;
    return 0;
}
static unsigned long NTAPI stub_pXcPKGetKeyLen(void *p1)
{
    g_called_count[8]++;
    return 0;
}
static unsigned char NTAPI stub_pXcVerifyPKCS1Signature(void *p1, void *p2, void *p3)
{
    g_called_count[9]++;
    return 0;
}
static unsigned long NTAPI stub_pXcModExp(void *p1, void *p2, void *p3, void *p4, unsigned long p5)
{
    g_called_count[10]++;
    return 0;
}
static void NTAPI stub_pXcDESKeyParity(void *p1, unsigned long p2)
{
     g_called_count[11]++;
}
static void NTAPI stub_pXcKeyTable(unsigned long p1, void *p2, void *p3)
{
     g_called_count[12]++;
}
static void NTAPI stub_pXcBlockCrypt(unsigned long p1, void *p2, void *p3, void *p4, unsigned long p5)
{
     g_called_count[13]++;
}
static void NTAPI stub_pXcBlockCryptCBC(unsigned long p1, unsigned long p2, void *p3, void *p4, void *p5, unsigned long p6, void *p7)
{
     g_called_count[14]++;
}
static unsigned long NTAPI stub_pXcCryptService(unsigned long p1, void *p2)
{
    g_called_count[15]++;
    return 0;
}

static void* stub_vector_funcs[total_func_pointers] = {
    (void*)stub_pXcSHAInit,
    (void*)stub_pXcSHAUpdate,
    (void*)stub_pXcSHAFinal,
    (void*)stub_pXcRC4Key,
    (void*)stub_pXcRC4Crypt,
    (void*)stub_pXcHMAC,
    (void*)stub_pXcPKEncPublic,
    (void*)stub_pXcPKDecPrivate,
    (void*)stub_pXcPKGetKeyLen,
    (void*)stub_pXcVerifyPKCS1Signature,
    (void*)stub_pXcModExp,
    (void*)stub_pXcDESKeyParity,
    (void*)stub_pXcKeyTable,
    (void*)stub_pXcBlockCrypt,
    (void*)stub_pXcBlockCryptCBC,
    (void*)stub_pXcCryptService
};
// --- stub crypto functions counter end ---

// A helper function to call all of the export vector APIs
static void call_export_vector_apis()
{
    for (unsigned i = 0; i < total_func_pointers; i++) {
        unsigned char dummy[1024] = { 0 };
        switch(i) {
            case 0: {
                XcSHAInit(dummy);
                break;
            }
            case 1: {
                XcSHAUpdate(dummy, dummy, 0);
                break;
            }
            case 2: {
                XcSHAFinal(dummy, dummy);
                break;
            }
            case 3: {
                XcRC4Key(dummy, 0, dummy);
                break;
            }
            case 4: {
                XcRC4Crypt(dummy, 0, dummy);
                break;
            }
            case 5: {
                XcHMAC(dummy, 0, dummy, 0, dummy, 0, dummy);
                break;
            }
            case 6: {
                XcPKEncPublic(dummy, dummy, dummy);
                break;
            }
            case 7: {
                XcPKDecPrivate(dummy, dummy, dummy);
                break;
            }
            case 8: {
                XcPKGetKeyLen(dummy);
                break;
            }
            case 9: {
                XcVerifyPKCS1Signature(dummy, dummy, dummy);
                break;
            }
            case 10: {
                // NOTE: We cannot use 0 for dwN input.
                XcModExp((PULONG)dummy, (PULONG)dummy, (PULONG)dummy, (PULONG)dummy, 1);
                break;
            }
            case 11: {
                XcDESKeyParity(dummy, 0);
                break;
            }
            case 12: {
                XcKeyTable(0, dummy, dummy);
                break;
            }
            case 13: {
                XcBlockCrypt(0, dummy, dummy, dummy, 0);
                break;
            }
            case 14: {
                XcBlockCryptCBC(0, 0, dummy, dummy, dummy, 0, dummy);
                break;
            }
            case 15: {
                XcCryptService(0, dummy);
                break;
            }
            default: {
                print("%s: no case found at %u, total size is %d", __FUNCTION__, i, total_func_pointers);
            }
        }
    }
}

TEST_FUNC(XcUpdateCrypto)
{
    TEST_BEGIN();

    char vector_i[128];

    const CRYPTO_VECTOR blank_vector = { 0 };
    // Get the default vector table
    CRYPTO_VECTOR rom_vector = blank_vector;
    XcUpdateCrypto((PCRYPTO_VECTOR)&blank_vector, &rom_vector);

    // Test #1: ROM vector should have valid function pointers
    void** p_default_func = (void**)&rom_vector;
    for (unsigned i = 0; i < total_func_pointers; i++) {
        snprintf(vector_i, ARRAY_SIZE(vector_i), "rom_vector.%s_is_set", crypto_api_names[i]);
        GEN_CHECK(p_default_func[i], !=, NULL, vector_i);
    }

    // For test 2 and 3 reuse purpose
    CRYPTO_VECTOR test_vector;
    void** p_test_func = (void**)&test_vector;

    // Test #2: Verify each function pointer is set once
    for (unsigned i = 0; i < total_func_pointers; i++) {
        // Set one of the function pointer and update the vector table
        test_vector = blank_vector;
        p_test_func[i] = stub_vector_funcs[i];
        XcUpdateCrypto(&test_vector, NULL);

        call_export_vector_apis();

        // Verify only one of the function pointer has been set.
        for (unsigned ii = 0; ii < total_func_pointers; ii++) {
            snprintf(vector_i, ARRAY_SIZE(vector_i), "vector_hooked_%s._%s_called_count", crypto_api_names[i], crypto_api_names[ii]);
            if (i == ii) {
                GEN_CHECK(g_called_count[ii], ==, 1, vector_i);
                continue;
            }
            GEN_CHECK(g_called_count[ii], ==, 0, vector_i);
        }

        // Reset to default
        XcUpdateCrypto(&rom_vector, NULL);
        memset((void*)g_called_count, 0, sizeof(g_called_count));
    }

    // Test #3: Set all function pointers and verify the result
    for (unsigned i = 0; i < total_func_pointers; i++) {
        p_test_func[i] = stub_vector_funcs[i];
    }
    XcUpdateCrypto(&test_vector, NULL);

    call_export_vector_apis();

    // Verify the results for each one did get called exactly once
    for (unsigned i = 0; i < total_func_pointers; i++) {
        snprintf(vector_i, ARRAY_SIZE(vector_i), "test_vector.%s_called_count", crypto_api_names[i]);
        GEN_CHECK(g_called_count[i], ==, 1, vector_i);
    }

    // Restore back to pristine ROM vector state
    XcUpdateCrypto(&rom_vector, NULL);

    TEST_END();
}
