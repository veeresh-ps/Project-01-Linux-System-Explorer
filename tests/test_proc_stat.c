/*
 * Tests for the /proc/PID/stat parser declared in src/proc_stat.h.
 *
 * Build and run: make test-proc-stat [PROCSTAT_IMPL=path/to/proc_stat.c]
 *
 * Each case runs in its own child process, so a parser that crashes on one
 * input is reported as a failure of that case and the other cases still run.
 */

#include "proc_stat.h"

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Fields 5-19, surrounded by the spaces that separate them from fields 4 and 20. */
#define MID " 1234 1234 34816 1234 4194560 100 0 0 0 1 2 0 0 20 0 "
/* Fields 23-52, as printed by a 5.15 kernel for an ordinary process. */
#define TAIL "6344704 250 18446744073709551615 94025674846208 94025674858705 " \
    "140726603849296 0 0 0 0 6 0 1 0 0 17 10 0 0 0 0 0 94025674873776 " \
    "94025674875032 94026027986944 140726603850796 140726603850808 " \
    "140726603850808 140726603857902 0"
/* A standard line for process 1234 with the given "(comm) state" part. */
#define LINE(comm_and_state) "1234 " comm_and_state " 1" MID "1 0 5000 " TAIL "\n"

#define TEN "0123456789"

struct test_case {
    const char *text;
    enum proc_stat_status expected_status;
    long pid;
    const char *comm;
    char state;
    long ppid;
    long num_threads;
    unsigned long long start_time;
    const char *purpose;
};

static const struct test_case cases[] = {
    { LINE("(bash) S"), PROC_STAT_OK, 1234, "bash", 'S', 1, 1, 5000ULL,
      "reads pid, comm, state, ppid, threads and start time" },
    { "6368 (x) S (y) S 6349 6348 6348 0 -1 1077936128 108 0 0 0 0 0 0 0 20 0 1 0 63767 " TAIL "\n",
      PROC_STAT_OK, 6368, "x) S (y", 'S', 6349, 1, 63767ULL,
      "comm containing ') S (' (captured from a real process)" },
    { LINE("(Web Content) R"), PROC_STAT_OK, 1234, "Web Content", 'R', 1, 1, 5000ULL,
      "comm containing a space" },
    { LINE("(a)) S"), PROC_STAT_OK, 1234, "a)", 'S', 1, 1, 5000ULL,
      "comm ending in ')'" },
    { LINE("((sd-pam)) S"), PROC_STAT_OK, 1234, "(sd-pam)", 'S', 1, 1, 5000ULL,
      "comm in parentheses, as systemd names one process" },
    { LINE("(n\nl) S"), PROC_STAT_OK, 1234, "n\nl", 'S', 1, 1, 5000ULL,
      "comm containing a newline" },
    { LINE("() S"), PROC_STAT_OK, 1234, "", 'S', 1, 1, 5000ULL,
      "empty comm" },
    { LINE("(" TEN TEN TEN TEN TEN TEN "abc) I"), PROC_STAT_OK, 1234,
      TEN TEN TEN TEN TEN TEN "abc", 'I', 1, 1, 5000ULL,
      "63-byte comm of a kernel thread, idle state" },
    { LINE("(" TEN TEN TEN TEN TEN TEN "abcd) S"), PROC_STAT_COMM_TOO_LONG, 0, NULL, 0, 0, 0, 0,
      "64-byte comm does not fit" },
    { "2 (kthreadd) S 0 0 0 0 -1 2129984 0 0 0 0 0 0 0 0 20 0 1 0 0 " TAIL "\n",
      PROC_STAT_OK, 2, "kthreadd", 'S', 0, 1, 0ULL,
      "kernel thread: parent 0 and start time 0" },
    { "777 (sleep) Z 1 776 776 0 -1 4228164 0 0 0 0 0 0 0 0 20 0 1 0 63000 " TAIL "\n",
      PROC_STAT_OK, 777, "sleep", 'Z', 1, 1, 63000ULL,
      "zombie" },
    { "42 (rt) S 1 1 1 -1 -1 64 0 0 0 0 0 0 -5 -9 -100 -20 7 0 900 " TAIL "\n",
      PROC_STAT_OK, 42, "rt", 'S', 1, 7, 900ULL,
      "negative values in fields that are not required" },
    { "1234 (bash) S 1" MID "1 0 5000\n", PROC_STAT_OK, 1234, "bash", 'S', 1, 1, 5000ULL,
      "exactly 22 fields" },
    { "1234 (bash) S 1" MID "1 0 5000 " TAIL, PROC_STAT_OK, 1234, "bash", 'S', 1, 1, 5000ULL,
      "no final newline" },
    { "1234 (bash) S 1" MID "1 0 18446744073709551615\n", PROC_STAT_OK, 1234, "bash", 'S', 1, 1,
      18446744073709551615ULL, "largest start time" },
    { "1234 (bash) S 1" MID "1 0 5000 99999999999999999999999 0\n", PROC_STAT_OK, 1234, "bash", 'S',
      1, 1, 5000ULL, "a huge value in a field that is not required" },
    { "1234 (bash) S 1" MID "1 0\n", PROC_STAT_TOO_FEW_FIELDS, 0, NULL, 0, 0, 0, 0,
      "21 fields" },
    { "1234 (bash)\n", PROC_STAT_TOO_FEW_FIELDS, 0, NULL, 0, 0, 0, 0,
      "nothing after comm" },
    { "", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0, "empty text" },
    { "1234 bash S 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "comm without parentheses" },
    { "1234 (bash S 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "comm without ')'" },
    { "1234 (bash)S 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "no space after ')'" },
    { " 1234 (bash) S 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "leading space" },
    { "abc (bash) S 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "non-numeric pid" },
    { "1234 (bash) 5 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "state is not a letter" },
    { "1234 (bash) SS 1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "state of two letters" },
    { "1234 (bash) S x" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "non-numeric ppid" },
    { "1234 (bash) S -1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "negative ppid" },
    { "1234 (bash) S +1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "ppid with a plus sign" },
    { "1234 (bash) S  1" MID "1 0 5000\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "two spaces between fields" },
    { "1234 (bash) S 1" MID "1 0 5000 \n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "trailing space" },
    { "1234 (bash) S 1" MID "1 0 5000\r\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "carriage return" },
    { "1234 (bash) S 1" MID "1 0 5000\n7\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "text after the final newline" },
    { "1234 (bash) S 1" MID "1 0 5x00\n", PROC_STAT_MALFORMED, 0, NULL, 0, 0, 0, 0,
      "letter inside the start time" },
    { "9223372036854775808 (bash) S 1" MID "1 0 5000\n", PROC_STAT_OVERFLOW, 0, NULL, 0, 0, 0, 0,
      "pid larger than LONG_MAX" },
    { "1234 (bash) S 1" MID "9223372036854775808 0 5000\n", PROC_STAT_OVERFLOW, 0, NULL, 0, 0, 0, 0,
      "thread count larger than LONG_MAX" },
    { "1234 (bash) S 1" MID "1 0 18446744073709551616\n", PROC_STAT_OVERFLOW, 0, NULL, 0, 0, 0, 0,
      "start time larger than 64 bits" },
};

static int passed;
static int failed;

static const char *status_name(enum proc_stat_status status)
{
    switch (status) {
    case PROC_STAT_OK:
        return "PROC_STAT_OK";
    case PROC_STAT_MALFORMED:
        return "PROC_STAT_MALFORMED";
    case PROC_STAT_TOO_FEW_FIELDS:
        return "PROC_STAT_TOO_FEW_FIELDS";
    case PROC_STAT_COMM_TOO_LONG:
        return "PROC_STAT_COMM_TOO_LONG";
    case PROC_STAT_OVERFLOW:
        return "PROC_STAT_OVERFLOW";
    case PROC_STAT_INVALID_ARGUMENT:
        return "PROC_STAT_INVALID_ARGUMENT";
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

static void run_isolated(const char *purpose, void (*check)(const void *), const void *data)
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
        check(data);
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

static void run_case(const void *data)
{
    const struct test_case *test = data;
    struct proc_stat sentinel;
    struct proc_stat result;
    enum proc_stat_status status;
    char detail[256];

    memset(&sentinel, 0x5a, sizeof sentinel);
    result = sentinel;
    status = proc_stat_parse(test->text, &result);

    if (status != test->expected_status) {
        snprintf(detail, sizeof detail, "expected %s, got %s",
                 status_name(test->expected_status), status_name(status));
        report(0, test->purpose, detail);
    } else if (status != PROC_STAT_OK) {
        report(memcmp(&result, &sentinel, sizeof result) == 0, test->purpose,
               "the output structure was modified on failure");
    } else if (result.pid != test->pid || result.ppid != test->ppid
               || result.num_threads != test->num_threads || result.state != test->state
               || result.start_time != test->start_time) {
        snprintf(detail, sizeof detail,
                 "expected pid %ld state %c ppid %ld threads %ld start %llu, "
                 "got pid %ld state %c ppid %ld threads %ld start %llu",
                 test->pid, test->state, test->ppid, test->num_threads, test->start_time,
                 result.pid, result.state, result.ppid, result.num_threads, result.start_time);
        report(0, test->purpose, detail);
    } else if (memchr(result.comm, '\0', sizeof result.comm) == NULL
               || strcmp(result.comm, test->comm) != 0) {
        report(0, test->purpose, "wrong or unterminated comm");
    } else {
        report(1, test->purpose, NULL);
    }
}

static void run_argument_checks(const void *unused)
{
    struct proc_stat result;

    (void)unused;
    report(proc_stat_parse(NULL, &result) == PROC_STAT_INVALID_ARGUMENT,
           "NULL text is rejected", "expected invalid argument");
    report(proc_stat_parse(LINE("(bash) S"), NULL) == PROC_STAT_INVALID_ARGUMENT,
           "NULL output pointer is rejected", "expected invalid argument");
}

int main(void)
{
    size_t i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        run_isolated(cases[i].purpose, run_case, &cases[i]);
    }
    run_isolated("argument checks", run_argument_checks, NULL);

    printf("%s: %d cases passed, %d failed\n", failed == 0 ? "PASS" : "FAIL", passed, failed);
    return failed == 0 ? 0 : 1;
}
