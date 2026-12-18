/*
 * Milestone 1: run three threads pinned to one CPU under a real-time
 * scheduling policy (FIFO or Round Robin) and measure how each one fares.
 *
 *   gcc -O2 -pthread threads.c -o threads
 *   sudo ./threads rr      # or: sudo ./threads fifo
 *
 * Real-time policies need root (or CAP_SYS_NICE). Without it the program
 * says so and runs the threads under the normal scheduler instead.
 *
 * Thread 1 reads two characters and prints the letters between them,
 * thread 2 prints its id and a greeting, thread 3 reads two integers and
 * prints the sum, average and product of the range between them.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

typedef struct {
    struct timespec release, start, finish, cpu_start, cpu_end;
} Timing;

static double seconds(struct timespec t) { return (double) t.tv_sec + (double) t.tv_nsec / 1e9; }
static double between(struct timespec a, struct timespec b) { return seconds(b) - seconds(a); }

static void begin(Timing *t) {
    clock_gettime(CLOCK_MONOTONIC, &t->start);
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t->cpu_start);
}

static void end(Timing *t) {
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t->cpu_end);
    clock_gettime(CLOCK_MONOTONIC, &t->finish);
}

/* Inputs are read before the threads start, so waiting at the keyboard doesn't count as run time. */
static char letter_from, letter_to;
static int number_from, number_to;

static void *letters(void *arg) {
    Timing *t = arg;
    begin(t);
    char lo = letter_from < letter_to ? letter_from : letter_to;
    char hi = letter_from < letter_to ? letter_to : letter_from;
    printf("Thread 1:");
    for (char c = lo; c <= hi; c++) printf(" %c", c);
    printf("\n");
    end(t);
    return NULL;
}

static void *greeting(void *arg) {
    Timing *t = arg;
    begin(t);
    printf("Thread 2: my id is %lu\nThread 2: Hello\nThread 2: World\n", (unsigned long) pthread_self());
    end(t);
    return NULL;
}

static void *numbers(void *arg) {
    Timing *t = arg;
    begin(t);
    int lo = number_from < number_to ? number_from : number_to;
    int hi = number_from < number_to ? number_to : number_from;
    long long sum = 0, product = 1;
    for (int i = lo; i <= hi; i++) {
        sum += i;
        product *= i;
    }
    printf("Thread 3: sum %lld, average %.2f, product %lld\n", sum, (double) sum / (hi - lo + 1), product);
    end(t);
    return NULL;
}

int main(int argc, char **argv) {
    int policy = SCHED_RR;
    if (argc > 1 && strcmp(argv[1], "fifo") == 0) policy = SCHED_FIFO;
    else if (argc > 1 && strcmp(argv[1], "rr") != 0) {
        fprintf(stderr, "usage: %s [rr|fifo]\n", argv[0]);
        return 2;
    }

    printf("Two characters separated by a space: ");
    if (scanf(" %c %c", &letter_from, &letter_to) != 2) return 1;
    printf("Two integers separated by a space: ");
    if (scanf("%d %d", &number_from, &number_to) != 2) return 1;

    cpu_set_t one_cpu;
    CPU_ZERO(&one_cpu);
    CPU_SET(0, &one_cpu);

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setaffinity_np(&attr, sizeof one_cpu, &one_cpu);
    /* Without this the policy below is ignored and threads inherit the normal scheduler. */
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, policy);
    struct sched_param param = {.sched_priority = 20};
    pthread_attr_setschedparam(&attr, &param);

    void *(*work[3])(void *) = {letters, greeting, numbers};
    Timing timing[3];
    pthread_t threads[3];
    const char *used = policy == SCHED_RR ? "Round Robin" : "FIFO";

    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < 3; i++) {
        clock_gettime(CLOCK_MONOTONIC, &timing[i].release);
        int err = pthread_create(&threads[i], &attr, work[i], &timing[i]);
        if (err == EPERM) {
            if (i == 0) fprintf(stderr, "No permission for real-time scheduling (run with sudo); using the normal scheduler.\n");
            used = "normal (SCHED_OTHER)";
            pthread_attr_setinheritsched(&attr, PTHREAD_INHERIT_SCHED);
            err = pthread_create(&threads[i], &attr, work[i], &timing[i]);
        }
        if (err) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            return 1;
        }
    }
    for (int i = 0; i < 3; i++) pthread_join(threads[i], NULL);
    struct timespec finish;
    clock_gettime(CLOCK_MONOTONIC, &finish);
    pthread_attr_destroy(&attr);

    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    double wall = between(start, finish);
    double cpu = (double) usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1e6 + (double) usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1e6;

    printf("\nPolicy: %s, all threads on CPU 0\n\n", used);
    printf("Thread  Response (us)  Run time (us)  Waiting (us)  Turnaround (us)\n");
    for (int i = 0; i < 3; i++) {
        double response = between(timing[i].release, timing[i].start) * 1e6;
        double run = between(timing[i].cpu_start, timing[i].cpu_end) * 1e6;
        double turnaround = between(timing[i].release, timing[i].finish) * 1e6;
        printf("%6d  %13.1f  %13.1f  %12.1f  %15.1f\n", i + 1, response, run, turnaround - run, turnaround);
    }
    printf("\nWall time %.1f us, process CPU time %.1f us, peak memory %ld KB\n", wall * 1e6, cpu * 1e6, usage.ru_maxrss);
    return 0;
}
