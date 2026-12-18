#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <sched.h>
#include <time.h>
#include <sys/resource.h>
#include <sys/resource.h>
#include <sys/time.h>



#define NANO_TO_SEC 1.0e9

struct thread_info {
    struct timespec release_time, start_time, finish_time;
    struct timespec cpu_start_time, cpu_end_time;
    double exec_time, waiting_time, turnaround_time, response_time;
};

void calculate_metrics(struct thread_info *info) {
    info->exec_time = (info->cpu_end_time.tv_sec - info->cpu_start_time.tv_sec) +
                      (info->cpu_end_time.tv_nsec - info->cpu_start_time.tv_nsec) / NANO_TO_SEC;

    info->turnaround_time = (info->finish_time.tv_sec - info->release_time.tv_sec) +
                            (info->finish_time.tv_nsec - info->release_time.tv_nsec) / NANO_TO_SEC;

    info->waiting_time = info->turnaround_time - info->exec_time;

    info->response_time = (info->start_time.tv_sec - info->release_time.tv_sec) +
                          (info->start_time.tv_nsec - info->release_time.tv_nsec) / NANO_TO_SEC;

   
}

void* myFunction1(void* arg) {
    struct thread_info *info = (struct thread_info *)arg;
    clock_gettime(CLOCK_MONOTONIC, &info->start_time);
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &info->cpu_start_time);

    char x, y;
    printf("Please input two characters separated by a space: \n");

    if (scanf(" %c %c", &x, &y) != 2) {
        printf("Invalid input.\n");
        pthread_exit(NULL);
    }

    if (x < y) {
        while (x != y) {
            printf(" %c", x);
            x++;
        }
        printf(" %c\n", x);
    } else {
        while (y != x) {
            printf(" %c", y);
            y++;
        }
        printf(" %c\n", y);
    }

    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &info->cpu_end_time);
    clock_gettime(CLOCK_MONOTONIC, &info->finish_time);
    
    pthread_exit(NULL);
}

void* myFunction2(void* arg) {
    struct thread_info *info = (struct thread_info *)arg;
    clock_gettime(CLOCK_MONOTONIC, &info->start_time);
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &info->cpu_start_time);

    pthread_t id = pthread_self();
    printf("The id of the second thread is %lu\n", (unsigned long) id);
    printf("Hello\n");
    printf("World\n");

    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &info->cpu_end_time);
    clock_gettime(CLOCK_MONOTONIC, &info->finish_time);
    pthread_exit(NULL);
} 

void* myFunction3(void* arg) {
    struct thread_info *info = (struct thread_info *)arg;
    clock_gettime(CLOCK_MONOTONIC, &info->start_time);
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &info->cpu_start_time);

    int x, y;
    printf("Please input two integers separated by a space: \n");
    if (scanf(" %d %d", &x, &y) != 2) {
        printf("Invalid input.\n");
        pthread_exit(NULL);
    }

    int sum = 0, count = 0, product = 1;

    if (x < y) {
        while (x != y) {
            sum += x;
            product *= x;
            count++;
            x++;
        }
        sum += y;
        product *= y;
        count++;
    } else {
        while (y != x) {
            sum += y;
            product *= y;
            count++;
            y++;
        }
        sum += x;
        product *= x;
        count++;
    }

    double average = (double)sum / count;
    printf("The sum of the numbers is %d\n", sum);
    printf("The average of the numbers is %.2f\n", average);
    printf("The product of the numbers is %d\n", product);

    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &info->cpu_end_time);
    clock_gettime(CLOCK_MONOTONIC, &info->finish_time);
    pthread_exit(NULL);
}
double get_time_ms()
{
 struct timespec ts;
 clock_gettime(CLOCK_MONOTONIC, &ts);
 return ts.tv_sec + ts.tv_nsec / 1.0e9; // Convert to milliseconds
}

int main() {
    double startyy, endyy,kopop;
    struct timespec uop,pop;
    startyy = get_time_ms();
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &uop);

    struct thread_info info1, info2, info3;
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(0, &mask);
    
   

    pthread_t tid1, tid2, tid3;

    pthread_attr_t attr;
    struct sched_param param;

    pthread_attr_init(&attr);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);  // Change to Round-Robin
    pthread_attr_setaffinity_np(&attr, sizeof(cpu_set_t), &mask);

    // Set the same priority for all threads (required for SCHED_RR)
    param.sched_priority = 20;  
    pthread_attr_setschedparam(&attr, &param);


    clock_gettime(CLOCK_MONOTONIC, &info1.release_time);

    pthread_create(&tid1, &attr, myFunction1, &info1);

    clock_gettime(CLOCK_MONOTONIC, &info2.release_time);
    pthread_create(&tid2, &attr, myFunction2, &info2);

    clock_gettime(CLOCK_MONOTONIC, &info3.release_time);
    pthread_create(&tid3, &attr, myFunction3, &info3);

    pthread_join(tid1, NULL);
    pthread_join(tid2, NULL);
    pthread_join(tid3, NULL);
    endyy = get_time_ms();
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &pop);
    double mopo;
    
     kopop=endyy-startyy;
    
    

    struct rusage usage;
getrusage(RUSAGE_SELF, &usage); 
double cpu_time = usage.ru_utime.tv_sec + usage.ru_utime.tv_usec / 1.0e6 +
usage.ru_stime.tv_sec + usage.ru_stime.tv_usec / 1.0e6;
 mopo= cpu_time/kopop;


    calculate_metrics(&info1);
    calculate_metrics(&info2);
    calculate_metrics(&info3);
    double loadavg[3];

    // Get the load averages
    if (getloadavg(loadavg, 3) == -1) {
        perror("Failed to get load averages");
        return 1;
    }

    printf("\n--- Performance Metrics ---\n");
    printf("=== PROGRAM METRICS ===\n");
printf("Program Start Time: %.6f s\n", startyy);
printf("Program End Time: %.6f s\n", endyy);
printf("Total Turnaround Time: %.6f s\n", kopop);
printf("Execution Time (getrusage): %.6f s\n", cpu_time);
printf("Execution Time (Threads): %.6f s\n", 
       (pop.tv_sec - uop.tv_sec) + 
       (pop.tv_nsec - uop.tv_nsec) / NANO_TO_SEC);
printf("CPU Utilization: %.6f s\n", 
       ((pop.tv_sec - uop.tv_sec) +
       (pop.tv_nsec - uop.tv_nsec) / NANO_TO_SEC) / kopop);
printf("Total Waiting Time: %.6f s\n", kopop - cpu_time);

printf("\n=== CPU USEFUL WORK ===\n");
printf("Thread 1 CPU Useful Work: %.6f\n", info1.exec_time / info1.turnaround_time);
printf("Thread 2 CPU Useful Work: %.6f\n", info2.exec_time / info2.turnaround_time);
printf("Thread 3 CPU Useful Work: %.6f\n", info3.exec_time / info3.turnaround_time);

printf("\n=== SYSTEM LOAD AVERAGES ===\n");
printf("1-minute load average: %.2f\n", loadavg[0]);
printf("5-minute load average: %.2f\n", loadavg[1]);
printf("15-minute load average: %.2f\n", loadavg[2]);

printf("\n=== MEMORY USAGE ===\n");
printf("Maximum Resident Set Size: %ld KB\n", usage.ru_maxrss);

printf("\n=== THREAD DETAILS ===\n");
#define PRINT_THREAD_INFO(info, id) \
    printf("Thread %d:\n" \
           "  Release Time: %.6f s\n" \
           "  Start Time: %.6f s\n" \
           "  Finish Time: %.6f s\n" \
           "  Execution Time: %.6f s\n" \
           "  Waiting Time: %.6f s\n" \
           "  Turnaround Time: %.6f s\n" \
           "  Response Time: %.6f s\n", \
           id, \
           info.release_time.tv_sec + info.release_time.tv_nsec / NANO_TO_SEC, \
           info.start_time.tv_sec + info.start_time.tv_nsec / NANO_TO_SEC, \
           info.finish_time.tv_sec + info.finish_time.tv_nsec / NANO_TO_SEC, \
           info.exec_time, info.waiting_time, info.turnaround_time, info.response_time);

PRINT_THREAD_INFO(info1, 1);
PRINT_THREAD_INFO(info2, 2);
PRINT_THREAD_INFO(info3, 3);



          
    return 0;
}