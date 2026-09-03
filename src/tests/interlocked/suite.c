#include <xboxkrnl/xboxkrnl.h>
#include <windows.h>
#include <limits.h>

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"

#include "util/nxdk_patch.h" // TODO: Remove this line once SLIST_ENTRY and SLIST_HEADER patched are upstream.

typedef struct {
    LONG initial;
    LONG expected_output;
} counter_test;

// Shared state for thread-safety contention tests
#define CONTENTION_ITERATIONS 10000

typedef struct {
    volatile LONG* shared_counter;
    LONG iterations;
    volatile LONG threads_ready;
    volatile LONG start_flag;
} interlocked_thread_data;

static void NTAPI increment_thread_func(void* arg)
{
    interlocked_thread_data* data = (interlocked_thread_data*)arg;
    InterlockedIncrement(&data->threads_ready);
    // Spin until start flag is set to maximize contention
    while (!data->start_flag) { }
    for (LONG i = 0; i < data->iterations; i++) {
        InterlockedIncrement(data->shared_counter);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static void NTAPI decrement_thread_func(void* arg)
{
    interlocked_thread_data* data = (interlocked_thread_data*)arg;
    InterlockedIncrement(&data->threads_ready);
    while (!data->start_flag) { }
    for (LONG i = 0; i < data->iterations; i++) {
        InterlockedDecrement(data->shared_counter);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static void NTAPI exchange_add_thread_func(void* arg)
{
    interlocked_thread_data* data = (interlocked_thread_data*)arg;
    InterlockedIncrement(&data->threads_ready);
    while (!data->start_flag) { }
    for (LONG i = 0; i < data->iterations; i++) {
        InterlockedExchangeAdd(data->shared_counter, 1);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static void NTAPI cmpxchg_spinlock_thread_func(void* arg)
{
    interlocked_thread_data* data = (interlocked_thread_data*)arg;
    InterlockedIncrement(&data->threads_ready);
    while (!data->start_flag) { }
    // Use CompareExchange as a spinlock to safely increment a non-atomic counter
    // shared_counter[0] = spinlock, shared_counter[1] = protected value
    volatile LONG* lock = &data->shared_counter[0];
    volatile LONG* value = &data->shared_counter[1];
    for (LONG i = 0; i < data->iterations; i++) {
        // Acquire spinlock
        while (InterlockedCompareExchange((PLONG)lock, 1, 0) != 0) { }
        // Critical section - non-atomic increment of protected value
        (*value)++;
        // Release spinlock
        InterlockedExchange((PLONG)lock, 0);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

TEST_FUNC(InterlockedCompareExchange)
{
    TEST_BEGIN();

    typedef struct {
        LONG initial;
        LONG comparand;
        LONG exchange;
        LONG expected_return;
        LONG expected_dest;
    } cmpxchg_test;

    const cmpxchg_test tests[] = {
        // Test #1: Match: comparand == initial, so exchange happens
        { .initial = 0x00000011, .comparand = 0x00000011, .exchange = 0x00000022, .expected_return = 0x00000011, .expected_dest = 0x00000022 },
        { .initial = 0x00002100, .comparand = 0x00002100, .exchange = 0x00004200, .expected_return = 0x00002100, .expected_dest = 0x00004200 },
        { .initial = 0x00440000, .comparand = 0x00440000, .exchange = 0x00180000, .expected_return = 0x00440000, .expected_dest = 0x00180000 },
        { .initial = 0x53000000, .comparand = 0x53000000, .exchange = 0x44000000, .expected_return = 0x53000000, .expected_dest = 0x44000000 },
        { .initial = 0x11224488, .comparand = 0x11224488, .exchange = 0x66666666, .expected_return = 0x11224488, .expected_dest = 0x66666666 },
        { .initial = 0x22222222, .comparand = 0x22222222, .exchange = 0x22222222, .expected_return = 0x22222222, .expected_dest = 0x22222222 },
        // Test #2: No match: comparand != initial, so no exchange
        { .initial = 0x00000011, .comparand = 0x00000033, .exchange = 0x00000022, .expected_return = 0x00000011, .expected_dest = 0x00000011 },
        { .initial = 0x00002100, .comparand = 0x00007700, .exchange = 0x00004200, .expected_return = 0x00002100, .expected_dest = 0x00002100 },
        { .initial = 0x00440000, .comparand = 0x00AA0000, .exchange = 0x00180000, .expected_return = 0x00440000, .expected_dest = 0x00440000 },
        { .initial = 0x53000000, .comparand = 0x99000000, .exchange = 0x44000000, .expected_return = 0x53000000, .expected_dest = 0x53000000 },
        { .initial = 0x11111111, .comparand = 0x77777777, .exchange = 0x66666666, .expected_return = 0x11111111, .expected_dest = 0x11111111 },
        // Test #3: Zero case
        { .initial = 0x00000000, .comparand = 0x00000000, .exchange = 0x00000001, .expected_return = 0x00000000, .expected_dest = 0x00000001 },
        { .initial = 0x00000001, .comparand = 0x00000001, .exchange = 0x00000000, .expected_return = 0x00000001, .expected_dest = 0x00000000 },
        // Test #4: Negative values
        { .initial = (LONG)0xFFFFFFFF, .comparand = (LONG)0xFFFFFFFF, .exchange = 0x0000002A, .expected_return = (LONG)0xFFFFFFFF, .expected_dest = 0x0000002A },
        { .initial = (LONG)0xFFFFFFFF, .comparand = 0x00000000, .exchange = 0x0000002A, .expected_return = (LONG)0xFFFFFFFF, .expected_dest = (LONG)0xFFFFFFFF },
        { .initial = (LONG)0xFFFFFFFF, .comparand = (LONG)0xFFFFFFFF, .exchange = 0x7FFFFFFF, .expected_return = (LONG)0xFFFFFFFF, .expected_dest = 0x7FFFFFFF },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG prev = InterlockedCompareExchange(&dest, tests[i].exchange, tests[i].comparand);
        GEN_CHECK_ARRAY_DIRECT(prev, tests[i].expected_return, "prev", i);
        GEN_CHECK_ARRAY_DIRECT(dest, tests[i].expected_dest, "dest", i);
    }

#if 0 // Disabled due to no thread switching implemented, and likely cause softlock
    // TODO: Verify and fix the possible softlock from occur

    // Thread-safety test: Use CompareExchange as a spinlock to protect a
    // non-atomic increment. Two threads each increment CONTENTION_ITERATIONS times.
    // If CompareExchange is truly atomic, the spinlock works and no updates are lost.
    {
        volatile LONG shared[2] = { 0, 0 }; // [0]=spinlock, [1]=protected counter
        interlocked_thread_data data = {
            .shared_counter = shared,
            .iterations = CONTENTION_ITERATIONS,
            .threads_ready = 0,
            .start_flag = 0
        };
        HANDLE h1, h2;
        PsCreateSystemThread(&h1, NULL, cmpxchg_spinlock_thread_func, &data, 0);
        PsCreateSystemThread(&h2, NULL, cmpxchg_spinlock_thread_func, &data, 0);
        while (data.threads_ready < 2) { }
        InterlockedExchange((PLONG)&data.start_flag, 1);
        NtWaitForSingleObject(h1, FALSE, NULL);
        NtWaitForSingleObject(h2, FALSE, NULL);
        NtClose(h1);
        NtClose(h2);
        GEN_CHECK(shared[0], 0, "spinlock released");
        GEN_CHECK(shared[1], 2 * CONTENTION_ITERATIONS, "spinlock-protected counter");
    }
#endif

    TEST_END();
}

TEST_FUNC(InterlockedDecrement)
{
    TEST_BEGIN();

    const counter_test tests[] = {
        // Test #1: Positive values
        { .initial = 0x1000, .expected_output = 0x0FFF },
        { .initial = 0x0002, .expected_output = 0x0001 },
        { .initial = 0x0001, .expected_output = 0x0000 },
        // Test #2: Zero case transitioning to negative
        { .initial = 0x0000, .expected_output = -1 },
        // Test #3: Negative values
        { .initial = -1, .expected_output = -2 },
        { .initial = -0x1000, .expected_output = -0x1001 },
        // Test #4: Underflow wrap case
        { .initial = (LONG)0x80000000, .expected_output = 0x7FFFFFFF },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedDecrement(&dest);
        GEN_CHECK_ARRAY_DIRECT(ret, tests[i].expected_output, "ret", i);
        GEN_CHECK_ARRAY_DIRECT(dest, tests[i].expected_output, "dest", i);
    }

#if 0 // Disabled due to no thread switching implemented, and likely cause softlock
    // TODO: Verify and fix the possible softlock from occur

    // Thread-safety test: Two threads each decrement CONTENTION_ITERATIONS times.
    // If atomic, final value = initial - 2*CONTENTION_ITERATIONS
    {
        volatile LONG shared = 2 * CONTENTION_ITERATIONS;
        interlocked_thread_data data = {
            .shared_counter = &shared,
            .iterations = CONTENTION_ITERATIONS,
            .threads_ready = 0,
            .start_flag = 0
        };
        HANDLE h1, h2;
        PsCreateSystemThread(&h1, NULL, decrement_thread_func, &data, 0);
        PsCreateSystemThread(&h2, NULL, decrement_thread_func, &data, 0);
        // Wait for both threads to be ready
        while (data.threads_ready < 2) { }
        // Release both simultaneously for maximum contention
        InterlockedExchange((PLONG)&data.start_flag, 1);
        NtWaitForSingleObject(h1, FALSE, NULL);
        NtWaitForSingleObject(h2, FALSE, NULL);
        NtClose(h1);
        NtClose(h2);
        GEN_CHECK(shared, 0, "concurrent decrement result");
    }
#endif

    TEST_END();
}

typedef struct {
    unsigned A_counter;
    unsigned B_counter;
} thread_test;

static volatile thread_test thread_tester = { 0 };
static const unsigned g_counter_total = 10000;

// Global pointers to the test threads
volatile PKTHREAD g_threadA_ptr = NULL;
volatile PKTHREAD g_threadB_ptr = NULL;

#define KE_CALL_TEST 0

static void notify_and_yield(PKTHREAD target_thread) {
    if (!target_thread) {
        return;
    }
#if KE_CALL_TEST
    // 1. Forcefully wake up the target thread from its alertable sleep
    KeAlertThread(target_thread, KernelMode);

    // 2. Instantly put the current thread to sleep until the other thread alerts us back.
    // This thread drops to 0 CPU cycles here
    LARGE_INTEGER timeout;
    timeout.QuadPart = -500000; // 50ms interval check
    (void)KeDelayExecutionThread(KernelMode, TRUE, &timeout);
#else
    (void)NtYieldExecution();
#endif
}

static void NTAPI TestThreadA(PVOID context) {
    g_threadA_ptr = KeGetCurrentThread();

#if KE_CALL_TEST
    { // Delay thread until get alerted
        LARGE_INTEGER monitor_delay = { .QuadPart = -10000000LL }; // 1s interval check
        (void)KeDelayExecutionThread(KernelMode, TRUE, &monitor_delay);
    }
#else
    (void)NtYieldExecution();
#endif

    while (thread_tester.A_counter < g_counter_total) {
        if (thread_tester.A_counter != thread_tester.B_counter) {
            break;
        }
        thread_tester.A_counter++;
        // Alert Thread B and put Thread A to sleep
        notify_and_yield(g_threadB_ptr);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static void NTAPI TestThreadB(PVOID context) {
    g_threadB_ptr = KeGetCurrentThread();

#if KE_CALL_TEST
    { // Delay thread until get alerted
        LARGE_INTEGER monitor_delay = { .QuadPart = -10000000LL }; // 1s interval check
        (void)KeDelayExecutionThread(KernelMode, TRUE, &monitor_delay);
    }
#else
    (void)NtYieldExecution();
#endif

    while (thread_tester.B_counter < g_counter_total) {
        thread_tester.B_counter++;
        if (thread_tester.A_counter != thread_tester.B_counter) {
            break;
        }
        // Alert Thread A and put Thread B to sleep
        notify_and_yield(g_threadA_ptr);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}


TEST_FUNC(InterlockedIncrement)
{
    TEST_BEGIN();

#if 0 // Temp disabled to verify and timed multithreaded tests
    const counter_test tests[] = {
        // Test #1: Negative values
        { .initial = -0x1001, .expected_output = -0x1000 },
        { .initial = -2, .expected_output = -1 },
        { .initial = -1, .expected_output = 0 },
        // Test #2: Zero case transitioning to positive
        { .initial = 0, .expected_output = 1 },
        // Test #3: Positive values
        { .initial = 1, .expected_output = 2 },
        { .initial = 0x0FFF, .expected_output = 0x1000 },
        // Test #4: Overflow wrap case
        { .initial = 0x7FFFFFFF, .expected_output = (LONG)0x80000000 },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedIncrement(&dest);
        GEN_CHECK_ARRAY_DIRECT(ret, tests[i].expected_output, "ret", i);
        GEN_CHECK_ARRAY_DIRECT(dest, tests[i].expected_output, "dest", i);
    }
#endif

#if 0 // Disabled due to no thread switching implemented, and likely cause softlock
    // TODO: Verify and fix the possible softlock from occur

    // Thread-safety test: Two threads each increment CONTENTION_ITERATIONS times.
    // If atomic, final value = 2*CONTENTION_ITERATIONS
    {
        volatile LONG shared = 0;
        interlocked_thread_data data = {
            .shared_counter = &shared,
            .iterations = CONTENTION_ITERATIONS,
            .threads_ready = 0,
            .start_flag = 0
        };
        HANDLE h1, h2;
        PsCreateSystemThread(&h1, NULL, increment_thread_func, &data, 0);
        PsCreateSystemThread(&h2, NULL, increment_thread_func, &data, 0);
        while (data.threads_ready < 2) { }
        InterlockedExchange((PLONG)&data.start_flag, 1);
        NtWaitForSingleObject(h1, FALSE, NULL);
        NtWaitForSingleObject(h2, FALSE, NULL);
        NtClose(h1);
        NtClose(h2);
        GEN_CHECK(shared, 2 * CONTENTION_ITERATIONS, "concurrent increment result");
    }
#else
    HANDLE tA, tB;
    (void)PsCreateSystemThread(&tA, NULL, TestThreadA, NULL, FALSE);
    (void)PsCreateSystemThread(&tB, NULL, TestThreadB, NULL, FALSE);
#if KE_CALL_TEST
    while (g_threadA_ptr == NULL || g_threadB_ptr == NULL) {
        LARGE_INTEGER monitor_delay = { .QuadPart = -50000 }; // 5ms interval check
        (void)KeDelayExecutionThread(KernelMode, FALSE, &monitor_delay);
    }

    KeAlertThread(g_threadA_ptr, KernelMode);
#else
    //(void)NtYieldExecution();
#endif

    (void)NtWaitForSingleObject(tA, FALSE, NULL);
    KeAlertThread(g_threadB_ptr, KernelMode); // Required to wake up thread B to self-terminated
    (void)NtWaitForSingleObject(tB, FALSE, NULL);
    NtClose(tA);
    NtClose(tB);

    GEN_CHECK(thread_tester.A_counter, g_counter_total, "A_counter");
    GEN_CHECK(thread_tester.B_counter, g_counter_total, "B_counter");
#endif

    TEST_END();
}

TEST_FUNC(InterlockedExchange)
{
    TEST_BEGIN();

    typedef struct {
        LONG initial;
        LONG expected_dest;
    } xchg_test;

    const xchg_test tests[] = {
        // Test #1: Positive values
        { .initial = 0x00000011, .expected_dest = 0x00000022 },
        { .initial = 0x00002100, .expected_dest = 0x00004200 },
        { .initial = 0x00440000, .expected_dest = 0x00180000 },
        { .initial = 0x53000000, .expected_dest = 0x44000000 },
        { .initial = 0x11224488, .expected_dest = 0x66666666 },
        { .initial = 0x22222222, .expected_dest = 0x22222222 },
        // Test #2: Zero case
        { .initial = 0x00000000, .expected_dest = 0x00000001 },
        { .initial = 0x00000001, .expected_dest = 0x00000000 },
        // Test #3: Negative values
        { .initial = (LONG)0xFFFFFFFF, .expected_dest = 0x0000002A },
        { .initial = (LONG)0xFFFFFFFF, .expected_dest = 0x7FFFFFFF },
        { .initial = (LONG)0xFFFFFFFF, .expected_dest = (LONG)0xFFFFFFFF },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG prev = InterlockedExchange(&dest, tests[i].expected_dest);
        GEN_CHECK_ARRAY_DIRECT(prev, tests[i].initial, "prev", i);
        GEN_CHECK_ARRAY_DIRECT(dest, tests[i].expected_dest, "dest", i);
    }

    // TODO: Missing multithreaded tests

    TEST_END();
}

TEST_FUNC(InterlockedExchangeAdd)
{
    TEST_BEGIN();

    typedef struct {
        LONG initial;
        LONG addend;
        LONG expected_dest;
    } xchgadd_test;

    const xchgadd_test tests[] = {
        // Test #1: Positive values
        { .initial = 0x00000001, .addend = 0x00000001, .expected_dest = 0x00000002 },
        { .initial = 0x00000011, .addend = 0x00000022, .expected_dest = 0x00000033 },
        { .initial = 0x00002100, .addend = 0x00002100, .expected_dest = 0x00004200 },
        { .initial = 0x00440000, .addend = 0x00180000, .expected_dest = 0x005C0000 },
        { .initial = 0x53000000, .addend = 0x44000000, .expected_dest = 0x97000000 },
        { .initial = 0x11224488, .addend = 0x66666666, .expected_dest = 0x7788AAEE },
        // Test #2: Zero case
        { .initial = 0x00000000, .addend = 0x00000005, .expected_dest = 0x00000005 },
        { .initial = 0x00000010, .addend = 0x00000000, .expected_dest = 0x00000010 },
        { .initial = 0x00000000, .addend = -0x00000005, .expected_dest = -0x00000005 },
        // Test #3: Negative values
        { .initial = -0x00000005, .addend = -0x00000005, .expected_dest = -0x0000000A },
        { .initial = 0x00000010, .addend = -0x00000003, .expected_dest = 0x0000000D },
        // Test #4: Overflow wrap case
        { .initial = 0x7FFFFFFF, .addend = 0x00000001, .expected_dest = (LONG)0x80000000 },
        // Test #5: Underflow wrap case
        { .initial = (LONG)0x80000000, .addend = -0x00000001, .expected_dest = 0x7FFFFFFF },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG prev = InterlockedExchangeAdd(&dest, tests[i].addend);
        GEN_CHECK_ARRAY_DIRECT(prev, tests[i].initial, "prev", i);
        GEN_CHECK_ARRAY_DIRECT(dest, tests[i].expected_dest, "dest", i);
    }

#if 0 // Disabled due to no thread switching implemented, and likely cause softlock
    // TODO: Verify and fix the possible softlock from occur

    // Thread-safety test: Two threads each add 1, CONTENTION_ITERATIONS times.
    // If atomic, final value = 2*CONTENTION_ITERATIONS
    {
        volatile LONG shared = 0;
        interlocked_thread_data data = {
            .shared_counter = &shared,
            .iterations = CONTENTION_ITERATIONS,
            .threads_ready = 0,
            .start_flag = 0
        };
        HANDLE h1, h2;
        PsCreateSystemThread(&h1, NULL, exchange_add_thread_func, &data, 0);
        PsCreateSystemThread(&h2, NULL, exchange_add_thread_func, &data, 0);
        while (data.threads_ready < 2) { }
        InterlockedExchange((PLONG)&data.start_flag, 1);
        NtWaitForSingleObject(h1, FALSE, NULL);
        NtWaitForSingleObject(h2, FALSE, NULL);
        NtClose(h1);
        NtClose(h2);
        GEN_CHECK(shared, 2 * CONTENTION_ITERATIONS, "concurrent ExchangeAdd result");
    }
#endif

    TEST_END();
}

TEST_FUNC(InterlockedFlushSList)
{
    TEST_BEGIN();

    // Initialize an SList head
    SLIST_HEADER2 list_head = { .Alignment = 0 }; // Initializes Depth=0, Sequence=0, Next.Next=NULL

    // Test #1: Flushing an empty list should return NULL
    PSINGLE_LIST_ENTRY result = InterlockedFlushSList((PSLIST_HEADER)&list_head);
    GEN_CHECK(result, NULL, "list_empty");

    // Push some entries then perform a flush
    SLIST_ENTRY entry1, entry2, entry3;
    InterlockedPushEntrySList((PSLIST_HEADER)&list_head, &entry1);
    InterlockedPushEntrySList((PSLIST_HEADER)&list_head, &entry2);
    InterlockedPushEntrySList((PSLIST_HEADER)&list_head, &entry3);

    // Test #2a: Flush should return pointer to the last pushed entry
    result = InterlockedFlushSList((PSLIST_HEADER)&list_head);
    GEN_CHECK(result, &entry3, "entry_last");
    GEN_CHECK(entry3.Next, &entry2, "entry_last.Next");
    // Test #2b: Verify the header internals are cleared out properly
    GEN_CHECK(list_head.Next.Next, NULL, "list_head.Next");
    GEN_CHECK(list_head.Depth, 0, "list_head.Depth");
    GEN_CHECK(list_head.Sequence, 0, "list_head.Sequence");

    // Test #3a: After flush again, the list should be empty
    result = InterlockedFlushSList((PSLIST_HEADER)&list_head);
    GEN_CHECK(result, NULL, "entry_empty");
    // Test #3b: Re-verify the header internals are cleared out properly
    GEN_CHECK(list_head.Next.Next, NULL, "list_empty.Next");
    GEN_CHECK(list_head.Depth, 0, "list_empty.Depth");
    GEN_CHECK(list_head.Sequence, 0, "list_empty.Sequence");

    // TODO: Maybe do push of entry 1 - 3, then re-push entry 1. It may cause softlock.

    // TODO: Missing multithreaded tests

    TEST_END();
}

TEST_FUNC(InterlockedPopEntrySList)
{
    TEST_BEGIN();

    const USHORT tests[] = {
        // Test #1: Empty pop
        0,
        // Test #2: Single push/pop
        1,
        // Test #3: Three push/pop
        3,
        // Test #4: Upper bound push/pop
        UCHAR_MAX + 1,
    };

    SLIST_ENTRY nodes[UCHAR_MAX + 1];

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        SLIST_HEADER2 list_head;
        list_head.Alignment = 0;

        const USHORT count = tests[i];
        for (unsigned push_i = 0; push_i < count; push_i++) {
            (void)InterlockedPushEntrySList((PSLIST_HEADER)&list_head, &nodes[push_i]);
        }

        USHORT tracking_sequence = list_head.Sequence;
        USHORT expected_depth = (USHORT)count;

        for (unsigned pop_i = count + 1; pop_i > 0;) {
            pop_i--;
            PSINGLE_LIST_ENTRY expected_ptr;
            
            if (expected_depth > 0) {
                // S-List is LIFO: expected node index matches current depth - 1
                expected_depth--;
                tracking_sequence++;
                expected_ptr = (PSINGLE_LIST_ENTRY)&nodes[expected_depth];
            } else {
                // This is the extra pop on an empty list
                expected_ptr = NULL;
                expected_depth = 0;
            }
            PSINGLE_LIST_ENTRY result = InterlockedPopEntrySList((PSLIST_HEADER)&list_head);

            // Verify returned node pointer, list depth, and sequence counter
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(result, expected_ptr, "tests", i, "returned_entry", pop_i);
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(list_head.Depth, expected_depth, "tests", i, "list_head.Depth", pop_i);
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(list_head.Sequence, tracking_sequence, "tests", i, "list_head.Sequence", pop_i);

            // Verify the next internal header pointer matches the upcoming node
            PSINGLE_LIST_ENTRY expected_next_link = NULL;
            if (expected_depth > 0) {
                expected_next_link = (PSINGLE_LIST_ENTRY)&nodes[expected_depth - 1];
            }
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(list_head.Next.Next, expected_next_link, "tests", i, "list_head.Next", pop_i);
        }
    }

    // TODO: Missing multithreaded tests

    TEST_END();
}

TEST_FUNC(InterlockedPushEntrySList)
{
    TEST_BEGIN();

    const USHORT tests[] = {
        // Test #1: Single push
        1,
        // Test #2: Three pushes
        3,
        // Test #3: Upper bound pushes
        UCHAR_MAX + 1,
    };

    SLIST_ENTRY nodes[UCHAR_MAX + 1];

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        SLIST_HEADER2 list_head;
        list_head.Alignment = 0;

        const USHORT count = tests[i];
        USHORT tracking_sequence = 0;
        USHORT expected_depth = 0;
        for (unsigned push_i = 0; push_i < count; push_i++) {
            expected_depth++;
            tracking_sequence++;

            PSINGLE_LIST_ENTRY result = InterlockedPushEntrySList((PSLIST_HEADER)&list_head, &nodes[push_i]);

            // InterlockedPushEntrySList returns the PREVIOUS first entry in the list
            PSINGLE_LIST_ENTRY expected_prev_ptr = NULL;
            if (push_i > 0) {
                expected_prev_ptr = (PSINGLE_LIST_ENTRY)&nodes[push_i - 1];
            }

            // Verify returned previous node pointer, list depth, and sequence counter after each push
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(result, expected_prev_ptr, "tests", i, "returned_entry", push_i);
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(list_head.Depth, expected_depth, "tests", i, "list_head.Depth", push_i);
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(list_head.Sequence, tracking_sequence, "tests", i, "list_head.Sequence", push_i);

            // Verify the header's Next pointer now anchors the newly pushed top entry
            PSINGLE_LIST_ENTRY expected_top_link = (PSINGLE_LIST_ENTRY)&nodes[push_i];
            GEN_CHECK_ARRAY_MEMBER_ARRAY_DIRECT(list_head.Next.Next, expected_top_link, "tests", i, "list_head.Next", push_i);
        }
    }

    // TODO: Missing multithreaded tests

    TEST_END();
}
