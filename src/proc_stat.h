#ifndef EFA_PROC_STAT_H
#define EFA_PROC_STAT_H

/*
 * The kernel prints the command name (comm) of /proc/PID/stat from a 64-byte
 * buffer (fs/proc/array.c), so it is at most 63 bytes long. For most
 * processes it is at most 15 bytes (TASK_COMM_LEN - 1).
 */
#define PROC_STAT_COMM_SIZE 64

/* Selected fields of /proc/PID/stat, numbered as in proc_pid_stat(5). */
struct proc_stat {
    long pid;                      /* (1)  process ID */
    char comm[PROC_STAT_COMM_SIZE]; /* (2)  command name, without the parentheses */
    char state;                    /* (3)  one-letter state, such as 'S' */
    long ppid;                     /* (4)  parent process ID */
    long num_threads;              /* (20) number of threads */
    unsigned long long start_time; /* (22) start time after boot, in clock ticks */
};

enum proc_stat_status {
    PROC_STAT_OK = 0,
    PROC_STAT_MALFORMED,        /* bad structure, separator, state letter or number */
    PROC_STAT_TOO_FEW_FIELDS,   /* the text ends before field 22 */
    PROC_STAT_COMM_TOO_LONG,    /* comm does not fit in PROC_STAT_COMM_SIZE */
    PROC_STAT_OVERFLOW,         /* a required number does not fit its type */
    PROC_STAT_INVALID_ARGUMENT  /* NULL pointer */
};

/*
 * Parse the complete text of a /proc/PID/stat file.
 *
 * Format: "PID (COMM) STATE F4 F5 ... FN", fields separated by single spaces,
 * optionally followed by one '\n' at the very end. COMM may contain any
 * character, including spaces, parentheses and newlines: it runs from the
 * first '(' to the LAST ')' in the text. Fields after STATE are decimal
 * integers, which may be negative unless they are required below. At least
 * 22 fields must be present; later fields are checked for syntax but
 * otherwise ignored. The PID, PPID and number of threads must be
 * non-negative and fit in a long; the start time must fit in an
 * unsigned long long.
 *
 * On any status other than PROC_STAT_OK, *out is left unchanged.
 */
enum proc_stat_status proc_stat_parse(const char *text, struct proc_stat *out);

/* A short, human-readable description of a status value. */
const char *proc_stat_status_text(enum proc_stat_status status);

#endif
