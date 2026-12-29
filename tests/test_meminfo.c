/*
 * Fixture-based tests for the /proc/meminfo parser declared in src/meminfo.h.
 *
 * Usage: test-meminfo FIXTURE_DIRECTORY
 * Build: make test-meminfo [MEMINFO_IMPL=path/to/meminfo.c]
 */

#include "meminfo.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define SENTINEL UINT64_C(0x5EED5EED5EED5EED)

struct test_case {
    const char *fixture;
    const char *field;
    enum meminfo_status expected_status;
    uint64_t expected_bytes;
    const char *purpose;
};

static const struct test_case cases[] = {
    { "typical.txt", "MemTotal", MEMINFO_OK, UINT64_C(2097152000), "reads a field and converts kB to bytes" },
    { "typical.txt", "MemAvailable", MEMINFO_OK, UINT64_C(1228800000), "reads MemAvailable" },
    { "typical.txt", "Cached", MEMINFO_OK, UINT64_C(921600000), "Cached is not confused with SwapCached" },
    { "typical.txt", "SwapCached", MEMINFO_OK, UINT64_C(1048576), "reads SwapCached" },
    { "typical.txt", "Hugepagesize", MEMINFO_OK, UINT64_C(2097152), "reads a field after a unitless field" },
    { "typical.txt", "HugePages_Total", MEMINFO_BAD_UNIT, 0, "a count without kB is rejected" },
    { "typical.txt", "Mem", MEMINFO_NOT_FOUND, 0, "a prefix of a field name does not match" },
    { "typical.txt", "memtotal", MEMINFO_NOT_FOUND, 0, "field names are case-sensitive" },
    { "typical.txt", "NoSuchField", MEMINFO_NOT_FOUND, 0, "an absent field is reported as not found" },
    { "reordered.txt", "Cached", MEMINFO_OK, UINT64_C(524288), "fields in any order, tab separator" },
    { "reordered.txt", "MemTotal", MEMINFO_OK, UINT64_C(8388608), "reads the last line" },
    { "reordered.txt", "SwapTotal", MEMINFO_OK, UINT64_C(0), "zero is a valid value" },
    { "no-memavailable.txt", "MemAvailable", MEMINFO_NOT_FOUND, 0, "optional field missing on an older kernel" },
    { "no-memavailable.txt", "MemTotal", MEMINFO_OK, UINT64_C(512000000), "other fields still readable" },
    { "malformed.txt", "MemTotal", MEMINFO_MALFORMED, 0, "letter inside the number" },
    { "malformed.txt", "MemFree", MEMINFO_MALFORMED, 0, "negative number" },
    { "malformed.txt", "Buffers", MEMINFO_MALFORMED, 0, "unit without a number" },
    { "malformed.txt", "Cached", MEMINFO_MALFORMED, 0, "empty value" },
    { "malformed.txt", "Shmem", MEMINFO_MALFORMED, 0, "text after the unit" },
    { "malformed.txt", "Slab", MEMINFO_BAD_UNIT, 0, "wrong unit MB" },
    { "malformed.txt", "SReclaimable", MEMINFO_BAD_UNIT, 0, "missing unit" },
    { "malformed.txt", "SwapTotal", MEMINFO_BAD_UNIT, 0, "unit is case-sensitive (KB)" },
    { "malformed.txt", "SwapFree", MEMINFO_OVERFLOW, 0, "kB value overflows when converted to bytes" },
    { "malformed.txt", "Mlocked", MEMINFO_OK, UINT64_C(18446744073709550592), "largest convertible kB value" },
    { "malformed.txt", "Active", MEMINFO_OVERFLOW, 0, "number larger than 64 bits" },
    { "malformed.txt", "Dirty", MEMINFO_MALFORMED, 0, "explicit plus sign" },
    { "malformed.txt", "Writeback", MEMINFO_MALFORMED, 0, "field appears twice" },
    { "malformed.txt", "MemAvailable", MEMINFO_NOT_FOUND, 0, "a line without a colon does not match" },
    { "malformed.txt", "Inactive", MEMINFO_OK, UINT64_C(43008), "malformed lines do not affect other fields" },
    { "empty.txt", "MemTotal", MEMINFO_NOT_FOUND, 0, "empty input" },
    { "no-trailing-newline.txt", "SwapFree", MEMINFO_OK, UINT64_C(2097152), "last line without a newline" },
    { "long-lines.txt", "MemFree", MEMINFO_OK, UINT64_C(7168), "the tail of an overlong line is not a new line" },
    { "long-lines.txt", "MemTotal", MEMINFO_OK, UINT64_C(1024000), "field after an overlong line" },
    { "long-lines.txt", "Committed_AS", MEMINFO_MALFORMED, 0, "overlong line for the requested field" },
};

static int passed;
static int failed;

/* The test's own names, so messages stay clear whatever the parser under test prints. */
static const char *status_name(enum meminfo_status status)
{
    switch (status) {
    case MEMINFO_OK:
        return "MEMINFO_OK";
    case MEMINFO_NOT_FOUND:
        return "MEMINFO_NOT_FOUND";
    case MEMINFO_MALFORMED:
        return "MEMINFO_MALFORMED";
    case MEMINFO_BAD_UNIT:
        return "MEMINFO_BAD_UNIT";
    case MEMINFO_OVERFLOW:
        return "MEMINFO_OVERFLOW";
    case MEMINFO_READ_ERROR:
        return "MEMINFO_READ_ERROR";
    case MEMINFO_INVALID_ARGUMENT:
        return "MEMINFO_INVALID_ARGUMENT";
    default:
        return "unknown status";
    }
}

static void report(int ok, const char *purpose, const char *detail)
{
    if (ok) {
        passed++;
        printf("ok    %s\n", purpose);
    } else {
        failed++;
        printf("FAIL  %s: %s\n", purpose, detail);
    }
}

/*
 * Run one check in a child process so that a parser which crashes on one
 * input is reported as a failure for that case, and the remaining cases
 * still run. The child exits with 0 for pass and 1 for fail.
 */
static void run_isolated(const char *purpose, void (*check)(const char *, const void *),
                         const char *directory, const void *data)
{
    int wait_status;
    pid_t child;

    fflush(stdout);
    child = fork();
    if (child == -1) {
        perror("fork");
        report(0, purpose, "could not start the test process");
        return;
    }

    if (child == 0) {
        passed = 0;
        failed = 0;
        check(directory, data);
        fflush(stdout);
        _exit(failed == 0 ? 0 : 1);
    }

    if (waitpid(child, &wait_status, 0) == -1) {
        perror("waitpid");
        report(0, purpose, "could not wait for the test process");
    } else if (WIFSIGNALED(wait_status)) {
        char detail[64];

        snprintf(detail, sizeof detail, "CRASHED with signal %d", WTERMSIG(wait_status));
        report(0, purpose, detail);
    } else if (WIFEXITED(wait_status) && WEXITSTATUS(wait_status) == 0) {
        passed++;
    } else {
        failed++;
    }
}

static void run_case(const char *directory, const void *data)
{
    const struct test_case *test = data;
    char path[1024];
    char detail[256];
    uint64_t bytes = SENTINEL;
    enum meminfo_status status;
    FILE *stream;

    snprintf(path, sizeof path, "%s/%s", directory, test->fixture);
    stream = fopen(path, "r");
    if (stream == NULL) {
        perror(path);
        report(0, test->purpose, "cannot open fixture");
        return;
    }

    status = meminfo_find_bytes(stream, test->field, &bytes);
    fclose(stream);

    if (status != test->expected_status) {
        snprintf(detail, sizeof detail, "%s %s: expected %s, got %s",
                 test->fixture, test->field,
                 status_name(test->expected_status), status_name(status));
        report(0, test->purpose, detail);
    } else if (status == MEMINFO_OK && bytes != test->expected_bytes) {
        snprintf(detail, sizeof detail, "%s %s: expected %" PRIu64 " bytes, got %" PRIu64,
                 test->fixture, test->field, test->expected_bytes, bytes);
        report(0, test->purpose, detail);
    } else if (status != MEMINFO_OK && bytes != SENTINEL) {
        report(0, test->purpose, "the output value was modified on failure");
    } else {
        report(1, test->purpose, NULL);
    }
}

static void run_argument_checks(const char *directory, const void *unused)
{
    char path[1024];
    uint64_t bytes = SENTINEL;
    FILE *stream;

    (void)unused;

    report(meminfo_find_bytes(NULL, "MemTotal", &bytes) == MEMINFO_INVALID_ARGUMENT,
           "NULL stream is rejected", "expected invalid argument");

    snprintf(path, sizeof path, "%s/typical.txt", directory);
    stream = fopen(path, "r");
    if (stream == NULL) {
        perror(path);
        report(0, "argument checks", "cannot open fixture");
        return;
    }
    report(meminfo_find_bytes(stream, "", &bytes) == MEMINFO_INVALID_ARGUMENT,
           "empty field name is rejected", "expected invalid argument");
    report(meminfo_find_bytes(stream, "MemTotal:", &bytes) == MEMINFO_INVALID_ARGUMENT,
           "field name containing a colon is rejected", "expected invalid argument");
    report(meminfo_find_bytes(stream, "MemTotal", NULL) == MEMINFO_INVALID_ARGUMENT,
           "NULL output pointer is rejected", "expected invalid argument");
    fclose(stream);

    /* Reading a directory stream fails with EISDIR, which is a genuine read error. */
    stream = fopen(directory, "r");
    if (stream == NULL) {
        perror(directory);
        report(0, "read error is reported", "cannot open fixture directory");
        return;
    }
    report(meminfo_find_bytes(stream, "MemTotal", &bytes) == MEMINFO_READ_ERROR && bytes == SENTINEL,
           "read error is reported", "expected read error and unchanged output");
    fclose(stream);
}

int main(int argc, char *argv[])
{
    size_t i;

    if (argc != 2) {
        fprintf(stderr, "usage: %s FIXTURE_DIRECTORY\n", argv[0]);
        return 2;
    }

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        run_isolated(cases[i].purpose, run_case, argv[1], &cases[i]);
    }
    run_isolated("argument and read-error checks", run_argument_checks, argv[1], NULL);

    printf("%s: %d cases passed, %d failed\n", failed == 0 ? "PASS" : "FAIL", passed, failed);
    return failed == 0 ? 0 : 1;
}
