/*
 * Runs the simulator without a window and prints a trace, the programs'
 * output and per-process statistics.
 *
 *   os-sim-cli [--scheduler fcfs|rr|mlfq] [--quantum N] [--input a,b,c]
 *              [--files DIR] [--quiet] program.txt[@arrival] ...
 */
#include "os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *values[64];
    int count, next;
    bool quiet;
    char notes[4096];   /* events of the current tick */
    char outputs[64][320];
    int output_count;
} Session;

static void on_output(void *ctx, int pid, const char *text) {
    Session *s = ctx;
    if (s->output_count < 64) snprintf(s->outputs[s->output_count++], sizeof s->outputs[0], "P%d: %s", pid, text);
    size_t len = strlen(s->notes);
    snprintf(s->notes + len, sizeof s->notes - len, "%sP%d prints \"%s\".", len ? "\n" : "", pid, text);
}

static void on_event(void *ctx, int clock, const char *message) {
    (void) clock;
    Session *s = ctx;
    size_t len = strlen(s->notes);
    snprintf(s->notes + len, sizeof s->notes - len, "%s%s", len ? "\n" : "", message);
}

static bool on_input(void *ctx, int pid, const char *variable, char *buf, size_t size) {
    Session *s = ctx;
    if (s->next < s->count) {
        snprintf(buf, size, "%s", s->values[s->next++]);
        return true;
    }
    fprintf(stderr, "P%d asks for %s: ", pid, variable);
    if (!fgets(buf, (int) size, stdin)) return false;
    buf[strcspn(buf, "\r\n")] = '\0';
    return true;
}

static void usage(void) {
    fprintf(stderr,
            "usage: os-sim-cli [--scheduler fcfs|rr|mlfq] [--quantum N] [--input a,b,c]\n"
            "                  [--files DIR] [--quiet] program.txt[@arrival] ...\n");
}

/* Prints `text` in a column starting at `indent`, one event per line. */
static void print_notes(const char *text, int indent) {
    const char *line = text;
    bool first = true;
    while (*line) {
        const char *end = strchr(line, '\n');
        int len = end ? (int) (end - line) : (int) strlen(line);
        printf("%*s%.*s\n", first ? 0 : indent, "", len, line);
        first = false;
        if (!end) break;
        line = end + 1;
    }
    if (first) printf("\n");
}

int main(int argc, char **argv) {
    Scheduler scheduler = SCHEDULER_FCFS;
    int quantum = 2;
    const char *files = ".";
    static Session session;
    static OS os;
    char *inputs = NULL;
    const char *programs[MAX_PROCESSES];
    int arrivals[MAX_PROCESSES];
    int program_count = 0;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--scheduler") == 0 && i + 1 < argc) {
            const char *v = argv[++i];
            if (strcmp(v, "fcfs") == 0) scheduler = SCHEDULER_FCFS;
            else if (strcmp(v, "rr") == 0) scheduler = SCHEDULER_RR;
            else if (strcmp(v, "mlfq") == 0) scheduler = SCHEDULER_MLFQ;
            else { fprintf(stderr, "Unknown scheduler %s: use fcfs, rr or mlfq.\n", v); return 2; }
        } else if (strcmp(a, "--quantum") == 0 && i + 1 < argc) {
            quantum = atoi(argv[++i]);
            if (quantum < 1) { fprintf(stderr, "The quantum must be at least 1.\n"); return 2; }
        } else if (strcmp(a, "--input") == 0 && i + 1 < argc) {
            inputs = argv[++i];
        } else if (strcmp(a, "--files") == 0 && i + 1 < argc) {
            files = argv[++i];
        } else if (strcmp(a, "--quiet") == 0) {
            session.quiet = true;
        } else if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
            usage();
            return 0;
        } else if (a[0] == '-') {
            usage();
            return 2;
        } else if (program_count < MAX_PROCESSES) {
            static char paths[MAX_PROCESSES][512];
            snprintf(paths[program_count], sizeof paths[0], "%s", a);
            char *at = strrchr(paths[program_count], '@');
            arrivals[program_count] = 0;
            if (at) {
                *at = '\0';
                arrivals[program_count] = atoi(at + 1);
            }
            programs[program_count] = paths[program_count];
            program_count++;
        }
    }
    if (program_count == 0) {
        usage();
        return 2;
    }
    if (inputs) {
        for (char *t = strtok(inputs, ","); t && session.count < 64; t = strtok(NULL, ",")) session.values[session.count++] = t;
    }

    Callbacks cb = {on_output, on_input, on_event, &session};
    os_init(&os, scheduler, quantum, files, cb);
    for (int i = 0; i < program_count; i++) {
        char error[256];
        if (!os_add_program_file(&os, programs[i], arrivals[i], error, sizeof error)) {
            fprintf(stderr, "%s\n", error);
            return 1;
        }
    }

    printf("Scheduler: %s", os_scheduler_name(scheduler));
    if (scheduler == SCHEDULER_RR) printf(", quantum %d", quantum);
    if (scheduler == SCHEDULER_MLFQ) printf(", quanta 1, 2, 4, 8");
    printf("\n");
    for (int i = 0; i < os.process_count; i++) {
        const Process *p = &os.processes[i];
        printf("P%d  %-12s arrives at %d, %d instructions\n", p->pid, p->name, p->arrival, p->instruction_count);
    }
    printf("\n");

    if (!session.quiet) printf("Clock  Process  Instruction            What happened\n");
    while (true) {
        session.notes[0] = '\0';
        int clock = os.clock;
        if (!os_step(&os)) break;
        if (session.quiet) continue;
        const Tick *t = &os.ticks[clock];
        char who[8] = "-";
        if (t->pid) snprintf(who, sizeof who, "P%d", t->pid);
        printf("%5d  %-7s  %-21s  ", clock, who, t->pid ? t->instruction : "(idle)");
        print_notes(session.notes, 40);
    }

    printf("\nOutput\n");
    if (session.output_count == 0) printf("  (nothing was printed)\n");
    for (int i = 0; i < session.output_count; i++) printf("  %s\n", session.outputs[i]);

    printf("\nTimeline\n  ");
    for (int c = 0; c < os.clock; c++) {
        int pid = os.ticks[c].pid;
        putchar(pid ? '0' + pid : '.');
    }
    printf("\n  ");
    for (int c = 0; c < os.clock; c++) putchar(c % 5 == 0 ? '|' : ' ');
    printf("\n  ");
    for (int c = 0; c < os.clock; c += 5) printf("%-5d", c);
    printf("\n");

    printf("\nProcess  Arrival  First run  Finish  Turnaround  Waiting\n");
    double total_turnaround = 0, total_waiting = 0;
    int finished = 0;
    for (int i = 0; i < os.process_count; i++) {
        const Process *p = &os.processes[i];
        if (p->finish < 0) {
            char first[16], state[64];
            if (p->first_run < 0) snprintf(first, sizeof first, "-");
            else snprintf(first, sizeof first, "%d", p->first_run);
            if (p->state == STATE_BLOCKED) snprintf(state, sizeof state, "blocked on %s", os_resource_name(p->blocked_on));
            else snprintf(state, sizeof state, "%s", os_state_name(p->state));
            printf("P%-7d  %7d  %9s  %6s  %10s  %7s   %s\n", p->pid, p->arrival, first, "-", "-", "-", state);
            continue;
        }
        int turnaround = p->finish - p->arrival;
        int waiting = turnaround - p->instruction_count;
        total_turnaround += turnaround;
        total_waiting += waiting;
        finished++;
        printf("P%-7d  %7d  %9d  %6d  %10d  %7d\n", p->pid, p->arrival, p->first_run, p->finish, turnaround, waiting);
    }
    if (finished) printf("Average                              %10.2f  %7.2f\n", total_turnaround / finished, total_waiting / finished);
    printf("\n%s after %d clock ticks.\n", os.deadlocked ? "Deadlocked" : "Finished", os.clock);
    return os.deadlocked ? 3 : 0;
}
