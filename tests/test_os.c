/* Tests for the simulator engine. Run with `make test`. */
#include "os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0, checks = 0;

#define CHECK(cond) do { checks++; if (!(cond)) { failures++; printf("  failed: %s (line %d)\n", #cond, __LINE__); } } while (0)

typedef struct {
    const char *inputs[16];
    int next;
    char output[1024];
    char events[8192];
} Fake;

static void fake_output(void *ctx, int pid, const char *text) {
    Fake *f = ctx;
    size_t n = strlen(f->output);
    snprintf(f->output + n, sizeof f->output - n, "P%d:%s;", pid, text);
}

static bool fake_input(void *ctx, int pid, const char *variable, char *buf, size_t size) {
    (void) pid; (void) variable;
    Fake *f = ctx;
    if (!f->inputs[f->next]) return false;
    snprintf(buf, size, "%s", f->inputs[f->next++]);
    return true;
}

static void fake_event(void *ctx, int clock, const char *message) {
    Fake *f = ctx;
    size_t n = strlen(f->events);
    snprintf(f->events + n, sizeof f->events - n, "[%d] %s\n", clock, message);
}

static OS *fresh(Scheduler s, int quantum, Fake *f) {
    static OS os;
    memset(f, 0, sizeof *f);
    Callbacks cb = {fake_output, fake_input, fake_event, f};
    os_init(&os, s, quantum, "build", cb);
    return &os;
}

static int add(OS *os, const char *name, const char *text, int arrival) {
    char error[256] = "";
    int pid = os_add_program(os, name, text, arrival, error, sizeof error);
    if (!pid) printf("  could not add %s: %s\n", name, error);
    return pid;
}

/* The pid that ran each tick, as a string like "1122.3". */
static void timeline(const OS *os, char *out) {
    for (int i = 0; i < os->clock; i++) out[i] = os->ticks[i].pid ? (char) ('0' + os->ticks[i].pid) : '.';
    out[os->clock] = '\0';
}

static const char *P1 = "semWait userInput\nassign a input\nassign b input\nsemSignal userInput\n"
                        "semWait userOutput\nprintFromTo a b\nsemSignal userOutput\n";
static const char *P2 = "semWait userInput\nassign a input\nassign b input\nsemSignal userInput\n"
                        "semWait file\nwriteFile a b\nsemSignal file\n";
static const char *P3 = "semWait userInput\nassign a input\nsemSignal userInput\nsemWait file\n"
                        "assign b readFile a\nsemSignal file\nsemWait userOutput\nprint b\nsemSignal userOutput\n";

static void test_fcfs_runs_each_program_to_the_end(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    f.inputs[0] = "3"; f.inputs[1] = "6";
    add(os, "one", P1, 0);
    add(os, "two", "assign x 5\nprint x\n", 0);
    os_run(os, 100);
    char t[128];
    timeline(os, t);
    CHECK(strcmp(t, "111111122") == 0);
    CHECK(strstr(f.output, "P1:3 4 5 6;") != NULL);
    CHECK(strstr(f.output, "P2:5;") != NULL);
    CHECK(os_finished(os) && !os->deadlocked);
    CHECK(os->processes[0].finish == 7 && os->processes[1].finish == 9);
}

static void test_round_robin_rotates_by_quantum(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_RR, 2, &f);
    add(os, "a", "assign x 1\nassign x 2\nassign x 3\n", 0);
    add(os, "b", "assign y 1\nassign y 2\nassign y 3\n", 0);
    os_run(os, 100);
    char t[128];
    timeline(os, t);
    CHECK(strcmp(t, "112212") == 0);
    CHECK(strcmp(os_variable(os, 1, "x"), "3") == 0);
}

static void test_late_arrival_and_idle_cpu(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_RR, 2, &f);
    add(os, "late", "assign x 1\n", 3);
    os_run(os, 100);
    char t[128];
    timeline(os, t);
    CHECK(strcmp(t, "...1") == 0);
    CHECK(os->processes[0].first_run == 3 && os->processes[0].finish == 4);
}

static void test_mlfq_demotes_and_uses_growing_quanta(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_MLFQ, 0, &f);
    add(os, "long", "assign x 1\nassign x 2\nassign x 3\nassign x 4\nassign x 5\nassign x 6\nassign x 7\nassign x 8\n", 0);
    add(os, "short", "assign y 1\nassign y 2\n", 0);
    os_run(os, 100);
    char t[128];
    timeline(os, t);
    /* level 1 (quantum 1): 1, 2; level 2 (quantum 2): 1 1, 2; level 3 (quantum 4): 1 1 1 1; then 1 */
    CHECK(strcmp(t, "12112" "11111") == 0);
    CHECK(os->processes[0].level == 4);
    CHECK(os->processes[1].level == 2);
}

static void test_mutex_blocks_and_hands_over(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_RR, 1, &f);
    add(os, "a", "semWait file\nassign x 1\nsemSignal file\n", 0);
    add(os, "b", "semWait file\nassign y 2\nsemSignal file\n", 0);
    os_step(os); /* a takes the file */
    CHECK(os->mutexes[RES_FILE].locked && os->mutexes[RES_FILE].owner == 1);
    os_step(os); /* b blocks */
    CHECK(os->processes[1].state == STATE_BLOCKED);
    CHECK(os->mutexes[RES_FILE].waiting_count == 1);
    os_run(os, 100);
    CHECK(os_finished(os) && !os->deadlocked);
    CHECK(strcmp(os_variable(os, 2, "y"), "2") == 0);
    CHECK(!os->mutexes[RES_FILE].locked);
    CHECK(strstr(f.events, "P2 gets it") != NULL);
}

static void test_signal_prefers_the_highest_priority_waiter(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_MLFQ, 0, &f);
    add(os, "holder", "semWait file\nassign x 1\nassign x 2\nassign x 3\nsemSignal file\n", 0);
    add(os, "low", "assign z 0\nassign z 1\nsemWait file\nsemSignal file\n", 0);
    add(os, "high", "semWait file\nsemSignal file\n", 1);
    os_run(os, 200);
    CHECK(os_finished(os) && !os->deadlocked);
    /* "low" has been demoted by the time both are waiting, so "high" gets the file first */
    CHECK(os->processes[2].finish < os->processes[1].finish);
}

static void test_detects_deadlock(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_RR, 1, &f);
    add(os, "a", "semWait file\nsemWait userOutput\nsemSignal userOutput\nsemSignal file\n", 0);
    add(os, "b", "semWait userOutput\nsemWait file\nsemSignal file\nsemSignal userOutput\n", 0);
    os_run(os, 100);
    CHECK(os->deadlocked);
    CHECK(os_finished(os));
    CHECK(!os_step(os));
    CHECK(os->clock == 4);
}

static void test_files_round_trip(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    f.inputs[0] = "notes.txt"; f.inputs[1] = "hello";
    f.inputs[2] = "notes.txt";
    add(os, "writer", P2, 0);
    add(os, "reader", P3, 0);
    os_run(os, 100);
    CHECK(strstr(f.output, "P2:hello;") != NULL);
    CHECK(strcmp(os_variable(os, 2, "b"), "hello") == 0);
    remove("build/notes.txt");
}

static void test_file_names_cannot_escape_the_folder(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    add(os, "sneaky", "assign a ../escape.txt\nassign b x\nwriteFile a b\n", 0);
    os_run(os, 100);
    FILE *file = fopen("escape.txt", "r");
    CHECK(file == NULL);
    if (file) fclose(file);
    CHECK(strstr(f.events, "not a plain file name") != NULL);
}

static void test_memory_layout(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    add(os, "one", P1, 0);
    add(os, "three", P3, 0);
    os_step(os);
    const Process *a = &os->processes[0], *b = &os->processes[1];
    CHECK(a->lower == 0 && a->upper == 15);       /* 6 PCB + 7 instructions + 3 variables */
    CHECK(b->lower == 16 && b->upper == 33);      /* 6 PCB + 9 instructions + 3 variables */
    CHECK(strcmp(os->memory[0].name, "State") == 0);
    CHECK(strcmp(os->memory[0].value, "Running") == 0);
    CHECK(strcmp(os->memory[16].value, "Ready") == 0);
    CHECK(strcmp(os->memory[6].value, "semWait userInput") == 0);
    CHECK(strcmp(os->memory[2].value, "7") == 0); /* PC moved to the second instruction */
    CHECK(os->memory[34].owner == 0);
}

static void test_memory_is_reused_after_a_process_ends(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    /* 6 + 30 + 3 = 39 words, so two of these can't fit together */
    char big[1024] = "";
    for (int i = 0; i < 30; i++) strcat(big, "assign x 1\n");
    add(os, "first", big, 0);
    add(os, "second", big, 0);
    os_step(os);
    CHECK(os->processes[1].state == STATE_WAITING_MEMORY);
    os_run(os, 200);
    CHECK(os_finished(os) && !os->deadlocked);
    CHECK(os->processes[1].lower == 0);
    CHECK(os->processes[1].finish == 60);
}

static void test_rejects_bad_programs(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    char error[256];
    CHECK(os_add_program(os, "x", "jump 4\n", 0, error, sizeof error) == 0);
    CHECK(strstr(error, "line 1") != NULL);
    CHECK(os_add_program(os, "x", "assign a\n", 0, error, sizeof error) == 0);
    CHECK(os_add_program(os, "x", "semWait printer\n", 0, error, sizeof error) == 0);
    CHECK(os_add_program(os, "x", "# only a comment\n\n", 0, error, sizeof error) == 0);
    CHECK(os_add_program(os, "x", "print a\n", -1, error, sizeof error) == 0);
    CHECK(os_add_program(os, "x", "# comment\nprint a\n", 0, error, sizeof error) == 1);
    CHECK(os->processes[0].instruction_count == 1);
}

static void test_only_three_variables_fit(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    add(os, "x", "assign a 1\nassign b 2\nassign c 3\nassign d 4\nassign a 5\n", 0);
    os_run(os, 100);
    CHECK(os_variable(os, 1, "d") == NULL);
    CHECK(strcmp(os_variable(os, 1, "a"), "5") == 0);
    CHECK(strstr(f.events, "no free variable slot") != NULL);
}

static void test_print_from_to_counts_down_too(void) {
    Fake f;
    OS *os = fresh(SCHEDULER_FCFS, 2, &f);
    add(os, "x", "assign a 4\nassign b 1\nprintFromTo a b\n", 0);
    os_run(os, 100);
    CHECK(strcmp(f.output, "P1:4 3 2 1;") == 0);
}

int main(void) {
    struct { const char *name; void (*fn)(void); } tests[] = {
        {"FCFS runs each program to the end", test_fcfs_runs_each_program_to_the_end},
        {"Round Robin rotates by quantum", test_round_robin_rotates_by_quantum},
        {"late arrival leaves the CPU idle", test_late_arrival_and_idle_cpu},
        {"MLFQ demotes and uses growing quanta", test_mlfq_demotes_and_uses_growing_quanta},
        {"mutex blocks and hands over", test_mutex_blocks_and_hands_over},
        {"semSignal prefers the highest priority", test_signal_prefers_the_highest_priority_waiter},
        {"deadlock is detected", test_detects_deadlock},
        {"files round trip", test_files_round_trip},
        {"file names can't leave the folder", test_file_names_cannot_escape_the_folder},
        {"memory layout", test_memory_layout},
        {"memory is reused after a process ends", test_memory_is_reused_after_a_process_ends},
        {"bad programs are rejected", test_rejects_bad_programs},
        {"only three variables fit", test_only_three_variables_fit},
        {"printFromTo counts down too", test_print_from_to_counts_down_too},
    };
    int n = (int) (sizeof tests / sizeof tests[0]);
    for (int i = 0; i < n; i++) {
        int before = failures;
        tests[i].fn();
        printf("%s %s\n", failures == before ? "ok  " : "FAIL", tests[i].name);
    }
    printf("\n%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
