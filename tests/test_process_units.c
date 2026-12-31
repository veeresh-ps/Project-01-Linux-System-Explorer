/*
 * Unit tests for the Module 03 helpers that do not need a live process:
 * PID arguments, state names, command-line printing, the Uid line of
 * /proc/PID/status, and the /proc/uptime and /proc/loadavg parsers.
 *
 * Build and run: make test-process-units
 */

#include "process_info.h"
#include "runtime_info.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failed;
static int passed;

static void check(int ok, const char *what)
{
    if (ok) {
        passed++;
    } else {
        failed++;
        printf("FAIL  %s\n", what);
    }
}

static void check_pid(const char *text, int expected_result, pid_t expected_pid)
{
    pid_t pid = 777;
    char what[96];
    int result = parse_pid_argument(text, &pid);

    snprintf(what, sizeof what, "parse_pid_argument(\"%s\")", text != NULL ? text : "NULL");
    check(result == expected_result && pid == (expected_result == 0 ? expected_pid : 777), what);
}

/* Print with print_cmdline() into a temporary file and compare the result. */
static void check_cmdline(const char *data, size_t length, const char *expected)
{
    char printed[256];
    size_t count;
    FILE *out = tmpfile();

    if (out == NULL) {
        check(0, "tmpfile() for print_cmdline");
        return;
    }
    print_cmdline(out, data, length);
    rewind(out);
    count = fread(printed, 1, sizeof printed - 1, out);
    printed[count] = '\0';
    fclose(out);

    if (strcmp(printed, expected) != 0) {
        printf("      print_cmdline: expected <%s>, got <%s>\n", expected, printed);
    }
    check(strcmp(printed, expected) == 0, "print_cmdline output");
}

static int uids_from(const char *text, unsigned long *real, unsigned long *effective)
{
    FILE *stream = tmpfile();
    int result;

    if (stream == NULL) {
        return -2;
    }
    fputs(text, stream);
    rewind(stream);
    result = status_find_uids(stream, real, effective);
    fclose(stream);
    return result;
}

static void test_pid_arguments(void)
{
    check_pid("1", 0, 1);
    check_pid("4194304", 0, 4194304);
    check_pid("2147483647", 0, 2147483647);
    check_pid("007", 0, 7);
    check_pid("0", -1, 0);
    check_pid("-1", -1, 0);
    check_pid("+1", -1, 0);
    check_pid("", -1, 0);
    check_pid(" 1", -1, 0);
    check_pid("1 ", -1, 0);
    check_pid("12a", -1, 0);
    check_pid("2147483648", -1, 0);
    check_pid("99999999999999999999", -1, 0);
    check_pid(NULL, -1, 0);
}

static void test_state_text(void)
{
    check(strcmp(process_state_text('R'), "R (running)") == 0, "state R");
    check(strcmp(process_state_text('S'), "S (sleeping)") == 0, "state S");
    check(strcmp(process_state_text('D'), "D (disk sleep)") == 0, "state D");
    check(strcmp(process_state_text('T'), "T (stopped)") == 0, "state T");
    check(strcmp(process_state_text('t'), "t (tracing stop)") == 0, "state t");
    check(strcmp(process_state_text('Z'), "Z (zombie)") == 0, "state Z");
    check(strcmp(process_state_text('I'), "I (idle)") == 0, "state I");
    check(process_state_text('W') == NULL, "letter W is not reported by current kernels");
}

static void test_cmdline(void)
{
    check_cmdline("sleep\0" "30\0", 9, "sleep 30");
    check_cmdline("echo\0" "a b\0", 9, "echo a\\040b");
    check_cmdline("x\0" "a\\b\0", 6, "x a\\134b");
    check_cmdline("x\0" "line\n\0", 8, "x line\\012");
    check_cmdline("printf\0" "\0", 8, "printf ");
    check_cmdline("no-terminator", 13, "no-terminator");
    check_cmdline("caf\xc3\xa9\0", 6, "caf\xc3\xa9");
}

static void test_uids(void)
{
    unsigned long real = 1;
    unsigned long effective = 1;

    check(uids_from("Name:\tsleep\nUid:\t1000\t1001\t1002\t1003\nGid:\t5\t5\t5\t5\n",
                    &real, &effective) == 0 && real == 1000 && effective == 1001,
          "Uid line gives real and effective UIDs");
    check(uids_from("Uid:\t0\t0\t0\t0", &real, &effective) == 0 && real == 0 && effective == 0,
          "Uid line without a final newline");
    check(uids_from("Name:\tx\nGid:\t5\t5\t5\t5\n", &real, &effective) == -1, "missing Uid line");
    check(uids_from("Uid:\t1000\n", &real, &effective) == -1, "Uid line with one value");
    check(uids_from("Uid:\t10a0\t0\t0\t0\n", &real, &effective) == -1, "Uid line with a letter");
    check(uids_from("Uid: 1000 1000 1000 1000\n", &real, &effective) == -1, "Uid line with spaces");
    check(uids_from("XUid:\t1\t1\t1\t1\nUid:\t5\t6\t7\t8\n", &real, &effective) == 0
          && real == 5 && effective == 6, "a name ending in Uid does not match");
}

static void test_uptime(void)
{
    struct uptime_reading reading = { 1, 1 };

    check(parse_uptime("350735.47 234388.90\n", &reading) == 0
          && reading.uptime_cs == 35073547 && reading.idle_cs == 23438890, "typical /proc/uptime");
    check(parse_uptime("0.05 0.00", &reading) == 0 && reading.uptime_cs == 5 && reading.idle_cs == 0,
          "uptime without a final newline");
    check(parse_uptime("1.5 2.00\n", &reading) == -1, "one decimal digit");
    check(parse_uptime("1 2\n", &reading) == -1, "no decimal point");
    check(parse_uptime("-1.00 2.00\n", &reading) == -1, "negative uptime");
    check(parse_uptime("1.00  2.00\n", &reading) == -1, "two spaces");
    check(parse_uptime("1.00 2.00 3.00\n", &reading) == -1, "third value");
    check(parse_uptime("", &reading) == -1, "empty uptime");
    check(parse_uptime("184467440737095516.16 0.00\n", &reading) == -1, "uptime overflow");
    check(parse_uptime("184467440737095516.15 0.00\n", &reading) == 0
          && reading.uptime_cs == UINT64_MAX, "largest uptime");
}

static void test_loadavg(void)
{
    struct loadavg_reading reading;

    check(parse_loadavg("0.15 0.11 0.03 5/500 8721\n", &reading) == 0
          && reading.load_hundredths[0] == 15 && reading.load_hundredths[1] == 11
          && reading.load_hundredths[2] == 3 && reading.runnable == 5 && reading.total == 500,
          "typical /proc/loadavg");
    check(parse_loadavg("12.50 3.00 100.25 1/1 1", &reading) == 0
          && reading.load_hundredths[0] == 1250 && reading.load_hundredths[2] == 10025,
          "large loads, no final newline");
    check(parse_loadavg("0.15 0.11 0.03 5 500 8721\n", &reading) == -1, "missing slash");
    check(parse_loadavg("0.15 0.11 0.03 5/500\n", &reading) == -1, "missing last PID");
    check(parse_loadavg("0.15 0.11 5/500 8721\n", &reading) == -1, "two load values");
    check(parse_loadavg("0,15 0,11 0,03 5/500 8721\n", &reading) == -1, "decimal comma");
}

int main(void)
{
    test_pid_arguments();
    test_state_text();
    test_cmdline();
    test_uids();
    test_uptime();
    test_loadavg();

    printf("%s: %d process and runtime unit checks passed, %d failed\n",
           failed == 0 ? "PASS" : "FAIL", passed, failed);
    return failed == 0 ? 0 : 1;
}
