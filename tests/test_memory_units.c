/*
 * Unit tests for sysinfo_to_bytes() in src/memory_info.c.
 *
 * A 64-bit development machine normally reports mem_unit = 1, so the scaling
 * and overflow paths are tested here with chosen values instead.
 */

#include "memory_info.h"

#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

#define SENTINEL UINT64_C(0x5EED5EED5EED5EED)

static int failed;

static void expect(unsigned long count, unsigned int mem_unit, int expected_result,
                   uint64_t expected_bytes, const char *purpose)
{
    uint64_t bytes = SENTINEL;
    int result = sysinfo_to_bytes(count, mem_unit, &bytes);
    uint64_t wanted = (expected_result == 0) ? expected_bytes : SENTINEL;

    if (result != expected_result || bytes != wanted) {
        failed++;
        printf("FAIL  %s: result %d, bytes %" PRIu64 "\n", purpose, result, bytes);
    } else {
        printf("ok    %s\n", purpose);
    }
}

int main(void)
{
    int overflow_expected = (uint64_t)ULONG_MAX > UINT64_MAX / 2;

    expect(1000UL, 1u, 0, UINT64_C(1000), "mem_unit 1 leaves the value in bytes");
    expect(1000UL, 4096u, 0, UINT64_C(4096000), "mem_unit 4096 multiplies the count");
    expect(0UL, 4096u, 0, UINT64_C(0), "zero stays zero");
    expect(5UL, 0u, 0, UINT64_C(5), "mem_unit 0 means bytes (pre-2.3.23 kernels)");
    expect(ULONG_MAX, 1u, 0, (uint64_t)ULONG_MAX, "largest count with mem_unit 1");

    /* Doubling ULONG_MAX overflows 64 bits only where unsigned long is 64 bits. */
    expect(ULONG_MAX, 2u, overflow_expected ? -1 : 0, (uint64_t)ULONG_MAX * 2u,
           overflow_expected ? "overflow is detected, output unchanged"
                             : "32-bit count times 2 fits in 64 bits");

    if (sysinfo_to_bytes(1000UL, 1u, NULL) != -1) {
        failed++;
        printf("FAIL  NULL output pointer is rejected\n");
    } else {
        printf("ok    NULL output pointer is rejected\n");
    }

    printf("%s: sysinfo_to_bytes, %d failed\n", failed == 0 ? "PASS" : "FAIL", failed);
    return failed == 0 ? 0 : 1;
}
