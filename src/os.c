#include "os.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ helpers */

static void event(OS *os, const char *format, ...) {
    if (!os->cb.event) return;
    char message[512];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof message, format, args);
    va_end(args);
    os->cb.event(os->cb.ctx, os->clock, message);
}

static void output(OS *os, int pid, const char *format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    if (os->cb.output) os->cb.output(os->cb.ctx, pid, text);
}

static void copy(char *dst, const char *src, size_t size) {
    size_t i = 0;
    if (src) {
        for (; i + 1 < size && src[i]; i++) dst[i] = src[i];
    }
    if (size) dst[i] = '\0';
}

static char *trim(char *s) {
    while (isspace((unsigned char) *s)) s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char) end[-1])) *--end = '\0';
    return s;
}

const char *os_scheduler_name(Scheduler s) {
    switch (s) {
        case SCHEDULER_FCFS: return "FCFS";
        case SCHEDULER_RR: return "Round Robin";
        case SCHEDULER_MLFQ: return "MLFQ";
    }
    return "?";
}

const char *os_state_name(ProcessState s) {
    switch (s) {
        case STATE_NOT_ARRIVED: return "Not arrived";
        case STATE_WAITING_MEMORY: return "Waiting for memory";
        case STATE_READY: return "Ready";
        case STATE_RUNNING: return "Running";
        case STATE_BLOCKED: return "Blocked";
        case STATE_TERMINATED: return "Terminated";
    }
    return "?";
}

const char *os_resource_name(Resource r) {
    switch (r) {
        case RES_USER_INPUT: return "userInput";
        case RES_USER_OUTPUT: return "userOutput";
        case RES_FILE: return "file";
        default: return "?";
    }
}

static int resource_from_name(const char *name) {
    for (int r = 0; r < RESOURCE_COUNT; r++) {
        if (strcmp(name, os_resource_name((Resource) r)) == 0) return r;
    }
    return -1;
}

Process *os_process(OS *os, int pid) {
    if (pid < 1 || pid > os->process_count) return NULL;
    return &os->processes[pid - 1];
}

int os_quantum_for(const OS *os, int level) {
    switch (os->scheduler) {
        case SCHEDULER_FCFS: return 0;           /* no time slices */
        case SCHEDULER_RR: return os->quantum;
        case SCHEDULER_MLFQ: return 1 << (level - 1); /* 1, 2, 4, 8 */
    }
    return 0;
}

static int program_words(const Process *p) {
    return PCB_WORDS + p->instruction_count + VARIABLE_SLOTS;
}

static int variable_start(const Process *p) {
    return p->upper - VARIABLE_SLOTS + 1;
}

/* Keeps the PCB words in memory in step with the process. */
static void sync_pcb(OS *os, const Process *p) {
    if (p->state == STATE_NOT_ARRIVED || p->state == STATE_WAITING_MEMORY) return;
    Word *w = &os->memory[p->lower];
    copy(w[0].value, os_state_name(p->state), VALUE_TEXT);
    snprintf(w[1].value, VALUE_TEXT, "%d", p->level);
    snprintf(w[2].value, VALUE_TEXT, "%d", p->pc);
    snprintf(w[3].value, VALUE_TEXT, "%d", p->pid);
    snprintf(w[4].value, VALUE_TEXT, "%d", p->lower);
    snprintf(w[5].value, VALUE_TEXT, "%d", p->upper);
}

static void set_state(OS *os, Process *p, ProcessState s) {
    p->state = s;
    sync_pcb(os, p);
}

/* ------------------------------------------------------------------ queues */

static void enqueue(OS *os, int level, int pid) {
    int i = level - 1;
    if (os->ready_count[i] < MAX_PROCESSES) os->ready[i][os->ready_count[i]++] = pid;
}

static bool dequeue_pid(OS *os, int pid) {
    for (int l = 0; l < MLFQ_LEVELS; l++) {
        for (int i = 0; i < os->ready_count[l]; i++) {
            if (os->ready[l][i] != pid) continue;
            memmove(&os->ready[l][i], &os->ready[l][i + 1], (size_t) (os->ready_count[l] - i - 1) * sizeof(int));
            os->ready_count[l]--;
            return true;
        }
    }
    return false;
}

static int next_ready(const OS *os) {
    for (int l = 0; l < MLFQ_LEVELS; l++) {
        if (os->ready_count[l] > 0) return os->ready[l][0];
    }
    return 0;
}

/* ------------------------------------------------------------------ setup */

void os_init(OS *os, Scheduler scheduler, int quantum, const char *file_dir, Callbacks cb) {
    memset(os, 0, sizeof *os);
    os->scheduler = scheduler;
    os->quantum = quantum > 0 ? quantum : 2;
    copy(os->file_dir, file_dir && *file_dir ? file_dir : ".", sizeof os->file_dir);
    os->cb = cb;
}

static bool known_variable_name(const char *s) {
    if (!*s || strlen(s) >= WORD_TEXT) return false;
    for (const char *c = s; *c; c++) {
        if (!isalnum((unsigned char) *c) && *c != '_') return false;
    }
    return true;
}

/* Checks one instruction's shape. Returns an error message or NULL. */
static const char *check_instruction(const char *line) {
    char buf[WORD_TEXT * 2];
    copy(buf, line, sizeof buf);
    char *words[4] = {0};
    int n = 0;
    char *save = NULL;
    for (char *t = strtok_r(buf, " \t", &save); t && n < 4; t = strtok_r(NULL, " \t", &save)) words[n++] = t;
    if (n == 0) return "empty instruction";
    const char *op = words[0];
    if (strcmp(op, "print") == 0 || strcmp(op, "readFile") == 0) {
        return n == 2 ? NULL : "expects one variable";
    }
    if (strcmp(op, "writeFile") == 0 || strcmp(op, "printFromTo") == 0) {
        return n == 3 ? NULL : "expects two variables";
    }
    if (strcmp(op, "assign") == 0) {
        if (n < 3) return "expects a variable and a value";
        if (!known_variable_name(words[1])) return "has an invalid variable name";
        if (strcmp(words[2], "readFile") == 0) return n == 4 ? NULL : "readFile expects one variable";
        return n == 3 ? NULL : "expects a single value";
    }
    if (strcmp(op, "semWait") == 0 || strcmp(op, "semSignal") == 0) {
        if (n != 2) return "expects a resource";
        return resource_from_name(words[1]) >= 0 ? NULL : "expects userInput, userOutput or file";
    }
    return "is not an instruction (use print, assign, writeFile, readFile, printFromTo, semWait or semSignal)";
}

int os_add_program(OS *os, const char *name, const char *text, int arrival, char *error, size_t error_size) {
    if (os->process_count >= MAX_PROCESSES) {
        snprintf(error, error_size, "At most %d programs can run at once.", MAX_PROCESSES);
        return 0;
    }
    if (arrival < 0) {
        snprintf(error, error_size, "Arrival time can't be negative.");
        return 0;
    }
    Process *p = &os->processes[os->process_count];
    memset(p, 0, sizeof *p);
    char *copyText = strdup(text);
    int lineNumber = 0;
    char *lines = NULL;
    for (char *line = strtok_r(copyText, "\n", &lines); line; line = strtok_r(NULL, "\n", &lines)) {
        lineNumber++;
        char *t = trim(line);
        if (!*t || *t == '#') continue;
        if (p->instruction_count >= MAX_INSTRUCTIONS) {
            snprintf(error, error_size, "%s has more than %d instructions.", name, MAX_INSTRUCTIONS);
            free(copyText);
            return 0;
        }
        if (strlen(t) >= WORD_TEXT) {
            snprintf(error, error_size, "%s, line %d: the instruction is too long.", name, lineNumber);
            free(copyText);
            return 0;
        }
        const char *problem = check_instruction(t);
        if (problem) {
            snprintf(error, error_size, "%s, line %d: \"%s\" %s.", name, lineNumber, t, problem);
            free(copyText);
            return 0;
        }
        copy(p->instructions[p->instruction_count++], t, WORD_TEXT);
    }
    free(copyText);
    if (p->instruction_count == 0) {
        snprintf(error, error_size, "%s has no instructions.", name);
        return 0;
    }
    if (program_words(p) > MEMORY_WORDS) {
        snprintf(error, error_size, "%s needs %d words but memory has %d.", name, program_words(p), MEMORY_WORDS);
        return 0;
    }
    p->pid = ++os->process_count;
    copy(p->name, name, WORD_TEXT);
    p->arrival = arrival;
    p->state = STATE_NOT_ARRIVED;
    p->level = 1;
    p->first_run = p->finish = -1;
    return p->pid;
}

int os_add_program_file(OS *os, const char *path, int arrival, char *error, size_t error_size) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(error, error_size, "Can't open %s.", path);
        return 0;
    }
    char text[8192];
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = '\0';
    const char *base = strrchr(path, '/');
    const char *base2 = strrchr(path, '\\');
    if (base2 && (!base || base2 > base)) base = base2;
    char name[WORD_TEXT];
    copy(name, base ? base + 1 : path, sizeof name);
    char *dot = strrchr(name, '.');
    if (dot && dot != name) *dot = '\0';
    return os_add_program(os, name, text, arrival, error, error_size);
}

/* First fit over free words and words of finished processes. */
static int find_space(const OS *os, int size) {
    int run = 0;
    for (int i = 0; i < MEMORY_WORDS; i++) {
        int owner = os->memory[i].owner;
        bool usable = owner == 0 || os->processes[owner - 1].state == STATE_TERMINATED;
        run = usable ? run + 1 : 0;
        if (run == size) return i - size + 1;
    }
    return -1;
}

static bool load(OS *os, Process *p) {
    int size = program_words(p);
    int start = find_space(os, size);
    if (start < 0) return false;
    for (int i = start; i < start + size; i++) {
        int owner = os->memory[i].owner;
        if (owner) {
            event(os, "P%d's memory (words %d-%d) is reused.", owner, os->processes[owner - 1].lower, os->processes[owner - 1].upper);
            /* clear the whole old block so it doesn't look half-owned */
            Process *old = &os->processes[owner - 1];
            for (int j = old->lower; j <= old->upper; j++) memset(&os->memory[j], 0, sizeof(Word));
        }
    }
    p->lower = start;
    p->upper = start + size - 1;
    p->pc = start + PCB_WORDS;
    const char *pcb[PCB_WORDS] = {"State", "Priority", "PC", "PID", "Lower bound", "Upper bound"};
    for (int i = 0; i < PCB_WORDS; i++) {
        Word *w = &os->memory[start + i];
        w->owner = p->pid;
        copy(w->name, pcb[i], WORD_TEXT);
    }
    for (int i = 0; i < p->instruction_count; i++) {
        Word *w = &os->memory[p->pc + i];
        w->owner = p->pid;
        copy(w->name, "Instruction", WORD_TEXT);
        copy(w->value, p->instructions[i], VALUE_TEXT);
    }
    for (int i = variable_start(p); i <= p->upper; i++) {
        os->memory[i].owner = p->pid;
        os->memory[i].name[0] = os->memory[i].value[0] = '\0';
    }
    set_state(os, p, STATE_READY);
    return true;
}

static void admit_arrivals(OS *os) {
    for (int i = 0; i < os->process_count; i++) {
        Process *p = &os->processes[i];
        bool due = p->state == STATE_NOT_ARRIVED && p->arrival <= os->clock;
        if (!due && p->state != STATE_WAITING_MEMORY) continue;
        if (load(os, p)) {
            enqueue(os, p->level, p->pid);
            event(os, "P%d (%s) arrived and was loaded into words %d-%d.", p->pid, p->name, p->lower, p->upper);
        } else if (p->state == STATE_NOT_ARRIVED) {
            p->state = STATE_WAITING_MEMORY;
            event(os, "P%d (%s) arrived but needs %d free words; it waits for memory.", p->pid, p->name, program_words(p));
        }
    }
}

/* ------------------------------------------------------------------ variables and files */

const char *os_variable(const OS *os, int pid, const char *name) {
    const Process *p = (pid >= 1 && pid <= os->process_count) ? &os->processes[pid - 1] : NULL;
    if (!p || p->state == STATE_NOT_ARRIVED || p->state == STATE_WAITING_MEMORY) return NULL;
    for (int i = variable_start(p); i <= p->upper; i++) {
        if (os->memory[i].owner == pid && strcmp(os->memory[i].name, name) == 0) return os->memory[i].value;
    }
    return NULL;
}

static bool set_variable(OS *os, Process *p, const char *name, const char *value) {
    int free_slot = -1;
    for (int i = variable_start(p); i <= p->upper; i++) {
        Word *w = &os->memory[i];
        if (strcmp(w->name, name) == 0) {
            copy(w->value, value, VALUE_TEXT);
            return true;
        }
        if (!w->name[0] && free_slot < 0) free_slot = i;
    }
    if (free_slot < 0) {
        event(os, "P%d has no free variable slot for %s (each process has %d).", p->pid, name, VARIABLE_SLOTS);
        return false;
    }
    copy(os->memory[free_slot].name, name, WORD_TEXT);
    copy(os->memory[free_slot].value, value, VALUE_TEXT);
    return true;
}

/* A variable's value, or the text itself when it isn't a variable. */
static const char *value_of(OS *os, int pid, const char *token) {
    const char *v = os_variable(os, pid, token);
    return v ? v : token;
}

static bool safe_file_name(const char *name) {
    if (!*name || *name == '.') return false;
    for (const char *c = name; *c; c++) {
        if (*c == '/' || *c == '\\' || *c == ':') return false;
    }
    return true;
}

static bool file_path(OS *os, Process *p, const char *name, char *path, size_t size) {
    if (!safe_file_name(name)) {
        event(os, "P%d: \"%s\" is not a plain file name, so the file was not used.", p->pid, name);
        return false;
    }
    snprintf(path, size, "%s/%s", os->file_dir, name);
    return true;
}

static bool read_file(OS *os, Process *p, const char *name, char *out, size_t size) {
    char path[VALUE_TEXT * 2];
    if (!file_path(os, p, name, path, sizeof path)) return false;
    FILE *f = fopen(path, "rb");
    if (!f) {
        event(os, "P%d: there is no file called %s.", p->pid, name);
        return false;
    }
    size_t n = fread(out, 1, size - 1, f);
    fclose(f);
    out[n] = '\0';
    return true;
}

/* ------------------------------------------------------------------ mutexes */

/* Returns true if the process got the resource, false if it blocked. */
static bool sem_wait(OS *os, Process *p, Resource r) {
    Mutex *m = &os->mutexes[r];
    if (!m->locked) {
        m->locked = true;
        m->owner = p->pid;
        event(os, "P%d took %s.", p->pid, os_resource_name(r));
        return true;
    }
    dequeue_pid(os, p->pid);
    m->waiting[m->waiting_count++] = p->pid;
    p->blocked_on = r;
    set_state(os, p, STATE_BLOCKED);
    event(os, "P%d is blocked: %s is held by P%d.", p->pid, os_resource_name(r), m->owner);
    return false;
}

static void sem_signal(OS *os, Process *p, Resource r) {
    Mutex *m = &os->mutexes[r];
    if (!m->locked) {
        event(os, "P%d released %s, which was already free.", p->pid, os_resource_name(r));
        return;
    }
    if (m->waiting_count == 0) {
        m->locked = false;
        m->owner = 0;
        event(os, "P%d released %s.", p->pid, os_resource_name(r));
        return;
    }
    /* Hand the resource to the waiting process with the highest priority
       (lowest MLFQ level); among equals, the one that has waited longest. */
    int best = 0;
    for (int i = 1; i < m->waiting_count; i++) {
        if (os->processes[m->waiting[i] - 1].level < os->processes[m->waiting[best] - 1].level) best = i;
    }
    int pid = m->waiting[best];
    memmove(&m->waiting[best], &m->waiting[best + 1], (size_t) (m->waiting_count - best - 1) * sizeof(int));
    m->waiting_count--;
    m->owner = pid;
    Process *q = &os->processes[pid - 1];
    set_state(os, q, STATE_READY);
    enqueue(os, q->level, pid);
    event(os, "P%d released %s; P%d gets it and is ready again.", p->pid, os_resource_name(r), pid);
}

/* ------------------------------------------------------------------ instructions */

static void execute(OS *os, Process *p, const char *instruction) {
    char buf[WORD_TEXT * 2];
    copy(buf, instruction, sizeof buf);
    char *words[4] = {0};
    int n = 0;
    char *save = NULL;
    for (char *t = strtok_r(buf, " \t", &save); t && n < 4; t = strtok_r(NULL, " \t", &save)) words[n++] = t;
    const char *op = words[0];
    p->pc++; /* the PC moves on even if the process blocks: it resumes after semWait */

    if (strcmp(op, "print") == 0) {
        const char *v = os_variable(os, p->pid, words[1]);
        if (v) output(os, p->pid, "%s", v);
        else event(os, "P%d: %s has no value yet.", p->pid, words[1]);
    } else if (strcmp(op, "assign") == 0) {
        char value[VALUE_TEXT] = "";
        if (strcmp(words[2], "input") == 0) {
            bool ok = os->cb.input && os->cb.input(os->cb.ctx, p->pid, words[1], value, sizeof value);
            if (!ok) {
                value[0] = '\0';
                event(os, "P%d asked for %s but got no input.", p->pid, words[1]);
            }
        } else if (strcmp(words[2], "readFile") == 0) {
            if (!read_file(os, p, value_of(os, p->pid, words[3]), value, sizeof value)) value[0] = '\0';
        } else {
            copy(value, value_of(os, p->pid, words[2]), sizeof value);
        }
        if (set_variable(os, p, words[1], value)) event(os, "P%d set %s = %s.", p->pid, words[1], value);
    } else if (strcmp(op, "writeFile") == 0) {
        const char *name = value_of(os, p->pid, words[1]);
        const char *data = value_of(os, p->pid, words[2]);
        char path[VALUE_TEXT * 2];
        if (file_path(os, p, name, path, sizeof path)) {
            FILE *f = fopen(path, "wb");
            if (f) {
                fputs(data, f);
                fclose(f);
                event(os, "P%d wrote \"%s\" to the file %s.", p->pid, data, name);
            } else {
                event(os, "P%d couldn't write the file %s.", p->pid, name);
            }
        }
    } else if (strcmp(op, "readFile") == 0) {
        char content[VALUE_TEXT];
        if (read_file(os, p, value_of(os, p->pid, words[1]), content, sizeof content)) output(os, p->pid, "%s", content);
    } else if (strcmp(op, "printFromTo") == 0) {
        int from = atoi(value_of(os, p->pid, words[1]));
        int to = atoi(value_of(os, p->pid, words[2]));
        char line[1024] = "";
        size_t len = 0;
        int step = from <= to ? 1 : -1;
        for (int i = from;; i += step) {
            int w = snprintf(line + len, sizeof line - len, "%s%d", len ? " " : "", i);
            if (w < 0 || (size_t) w >= sizeof line - len) break;
            len += (size_t) w;
            if (i == to) break;
        }
        output(os, p->pid, "%s", line);
    } else if (strcmp(op, "semWait") == 0 || strcmp(op, "semSignal") == 0) {
        int r = resource_from_name(words[1]);
        if (r < 0 || r >= RESOURCE_COUNT) return; /* rejected when the program was loaded */
        if (op[3] == 'W') sem_wait(os, p, (Resource) r);
        else sem_signal(os, p, (Resource) r);
    }
}

/* ------------------------------------------------------------------ scheduling */

bool os_finished(const OS *os) {
    if (os->deadlocked) return true;
    for (int i = 0; i < os->process_count; i++) {
        if (os->processes[i].state != STATE_TERMINATED) return false;
    }
    return true;
}

static void check_deadlock(OS *os) {
    bool blocked = false;
    for (int i = 0; i < os->process_count; i++) {
        ProcessState s = os->processes[i].state;
        if (s == STATE_READY || s == STATE_RUNNING || s == STATE_NOT_ARRIVED) return;
        if (s == STATE_BLOCKED) blocked = true;
    }
    if (blocked) {
        os->deadlocked = true;
        event(os, "Deadlock: no process can run. Every remaining one is blocked on a resource or waiting for memory that blocked processes hold.");
    }
}

bool os_step(OS *os) {
    if (os_finished(os) || os->clock >= MAX_TICKS) return false;
    admit_arrivals(os);

    Tick *tick = &os->ticks[os->clock];
    memset(tick, 0, sizeof *tick);
    tick->word = -1;

    /* A process keeps the CPU until its slice ends (MLFQ does not preempt mid-slice). */
    int pid = os->running;
    if (pid == 0) {
        pid = next_ready(os);
        if (pid) dequeue_pid(os, pid);
    }
    if (pid == 0) {
        event(os, "The CPU is idle.");
        for (int i = 0; i < os->process_count; i++) tick->states[i] = os->processes[i].state;
        os->clock++;
        return true;
    }

    Process *p = &os->processes[pid - 1];
    int index = p->pc - (p->lower + PCB_WORDS);
    const char *instruction = p->instructions[index];
    tick->pid = pid;
    tick->word = p->pc;
    copy(tick->instruction, instruction, WORD_TEXT);
    if (p->first_run < 0) p->first_run = os->clock;
    set_state(os, p, STATE_RUNNING);

    execute(os, p, instruction);
    p->executed++;
    os->slice++;

    int quantum = os_quantum_for(os, p->level);
    if (p->state == STATE_BLOCKED) {
        if (os->scheduler == SCHEDULER_MLFQ && os->slice >= quantum && p->level < MLFQ_LEVELS) p->level++;
        os->running = 0;
        os->slice = 0;
    } else if (p->pc > p->lower + PCB_WORDS + p->instruction_count - 1) {
        p->finish = os->clock + 1;
        set_state(os, p, STATE_TERMINATED);
        event(os, "P%d finished.", pid);
        os->running = 0;
        os->slice = 0;
    } else if (quantum > 0 && os->slice >= quantum) {
        if (os->scheduler == SCHEDULER_MLFQ && p->level < MLFQ_LEVELS) {
            p->level++;
            event(os, "P%d used its whole quantum and moves down to level %d.", pid, p->level);
        }
        enqueue(os, p->level, pid);
        set_state(os, p, STATE_READY);
        os->running = 0;
        os->slice = 0;
    } else {
        os->running = pid; /* keeps the CPU next tick */
    }
    sync_pcb(os, p);
    tick->after = p->state;
    for (int i = 0; i < os->process_count; i++) {
        ProcessState st = os->processes[i].state;
        /* the process that ran shows as running for this tick, whatever it did */
        tick->states[i] = (i == pid - 1) ? STATE_RUNNING : st;
    }
    os->clock++;
    check_deadlock(os);
    return true;
}

void os_run(OS *os, int max_ticks) {
    while (os->clock < max_ticks && os_step(os)) { }
}
