#ifndef EFA_PROCESS_INFO_H
#define EFA_PROCESS_INFO_H

#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

/*
 * Parse a PID given on the command line: decimal digits only, with no sign
 * or spaces, from 1 to the largest pid_t value. Returns 0 on success and
 * -1 otherwise, leaving *pid unchanged.
 */
int parse_pid_argument(const char *text, pid_t *pid);

/*
 * The kernel's text for a one-letter process state, as shown in
 * /proc/PID/status (for example "S (sleeping)"), or NULL for a letter that
 * current kernels do not report.
 */
const char *process_state_text(char state);

/*
 * Print the bytes of /proc/PID/cmdline: arguments separated by single
 * spaces. Within an argument, a space, a backslash or a control character
 * is printed as a three-digit octal escape such as \040, so an argument
 * that contains a space stays distinguishable from two arguments.
 */
void print_cmdline(FILE *out, const char *data, size_t length);

/*
 * Find the real and effective user IDs in /proc/PID/status-format text,
 * from the line "Uid:<TAB>real<TAB>effective<TAB>saved<TAB>filesystem".
 * Returns 0 on success, or -1 if the line is missing or malformed or the
 * stream fails.
 */
int status_find_uids(FILE *stream, unsigned long *real, unsigned long *effective);

/*
 * Print identity, state and runtime details of process `pid` from
 * /proc/PID. Fields that the caller is not permitted to see, or that do not
 * exist for this kind of process, are reported as unavailable with a reason.
 * Returns 0 on success, or -1 if the process does not exist, exited during
 * inspection, or a required source could not be read or parsed.
 */
int report_process(FILE *out, pid_t pid);

#endif
