/*
 * A small operating system simulator: processes loaded into a 60-word
 * memory, scheduled by FCFS, Round Robin or a multi-level feedback queue,
 * and synchronised with three mutexes. One instruction runs per clock tick.
 *
 * The engine has no user interface of its own. It reports what happens
 * through callbacks, so the GTK dashboard and the command-line runner can
 * share it.
 */
#ifndef OS_H
#define OS_H

#include <stdbool.h>
#include <stddef.h>

#define MEMORY_WORDS 60
#define PCB_WORDS 6
#define VARIABLE_SLOTS 3
#define MAX_PROCESSES 8
#define MAX_INSTRUCTIONS 30
#define MLFQ_LEVELS 4
#define MAX_TICKS 2000
#define WORD_TEXT 64
#define VALUE_TEXT 256

typedef enum { SCHEDULER_FCFS, SCHEDULER_RR, SCHEDULER_MLFQ } Scheduler;

typedef enum {
    STATE_NOT_ARRIVED,   /* arrival time not reached yet */
    STATE_WAITING_MEMORY,/* arrived, but there is no room in memory */
    STATE_READY,
    STATE_RUNNING,
    STATE_BLOCKED,
    STATE_TERMINATED
} ProcessState;

typedef enum { RES_USER_INPUT, RES_USER_OUTPUT, RES_FILE, RESOURCE_COUNT } Resource;

/* One memory word: a name ("State", "PC", "a", "instruction") and a value. */
typedef struct {
    int owner;                  /* pid, or 0 if free */
    char name[WORD_TEXT];
    char value[VALUE_TEXT];
} Word;

typedef struct {
    int pid;
    char name[WORD_TEXT];       /* shown in the interface, e.g. Program_1 */
    char instructions[MAX_INSTRUCTIONS][WORD_TEXT];
    int instruction_count;
    int arrival;
    ProcessState state;
    int level;                  /* MLFQ level 1 (highest) to 4; 1 otherwise */
    int pc;                     /* memory index of the next instruction */
    int lower, upper;           /* memory bounds */
    int first_run, finish;      /* clock ticks, -1 if not yet */
    int executed;               /* instructions run so far */
    Resource blocked_on;
} Process;

typedef struct {
    bool locked;
    int owner;                  /* pid, or 0 */
    int waiting[MAX_PROCESSES]; /* pids in the order they blocked */
    int waiting_count;
} Mutex;

/* What ran in one clock tick. pid 0 means the CPU was idle. */
typedef struct {
    int pid;
    char instruction[WORD_TEXT];
    int word;                   /* memory index of the instruction, -1 when idle */
    ProcessState after;         /* the process's state after the tick */
    ProcessState states[MAX_PROCESSES]; /* every process's state during the tick */
} Tick;

typedef struct OS OS;

typedef struct {
    /* A program printed something. */
    void (*output)(void *ctx, int pid, const char *text);
    /* A program needs a value for `variable`. Write it to buf and return true. */
    bool (*input)(void *ctx, int pid, const char *variable, char *buf, size_t size);
    /* Something worth logging happened (scheduling decisions, blocking, errors). */
    void (*event)(void *ctx, int clock, const char *message);
    void *ctx;
} Callbacks;

struct OS {
    Scheduler scheduler;
    int quantum;                /* Round Robin time slice */
    char file_dir[VALUE_TEXT];  /* where writeFile and readFile work */
    Callbacks cb;

    Word memory[MEMORY_WORDS];
    Process processes[MAX_PROCESSES];
    int process_count;

    int ready[MLFQ_LEVELS][MAX_PROCESSES]; /* FCFS and RR use level 1 only */
    int ready_count[MLFQ_LEVELS];
    Mutex mutexes[RESOURCE_COUNT];

    int clock;                  /* ticks run so far */
    int running;                /* pid holding the CPU between ticks, 0 if none */
    int slice;                  /* ticks the running process has used of its quantum */
    bool deadlocked;

    Tick ticks[MAX_TICKS];
};

void os_init(OS *os, Scheduler scheduler, int quantum, const char *file_dir, Callbacks cb);

/* Adds a program to run, read from text. Returns the pid, or 0 with a message in error. */
int os_add_program(OS *os, const char *name, const char *text, int arrival, char *error, size_t error_size);
/* Same, reading the program from a file. */
int os_add_program_file(OS *os, const char *path, int arrival, char *error, size_t error_size);

/* Runs one clock tick. Returns false, doing nothing, once every process has finished or deadlocked. */
bool os_step(OS *os);
/* Runs until done or `max_ticks` have passed in total. */
void os_run(OS *os, int max_ticks);
bool os_finished(const OS *os);

int os_quantum_for(const OS *os, int level);
const char *os_scheduler_name(Scheduler s);
const char *os_state_name(ProcessState s);
const char *os_resource_name(Resource r);
Process *os_process(OS *os, int pid);
/* The variable's value in the process's memory, or NULL. */
const char *os_variable(const OS *os, int pid, const char *name);

#endif
