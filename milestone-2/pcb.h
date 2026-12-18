// pcb.h
#ifndef PCB_H
#define PCB_H

#include <stdbool.h>

void resetSchedulers();
bool runScheduler(int algorithm, char** processes, int* arrivalTimes, int processCount, int cycles);
void loadProgram(char* filename);
void debugMemory();
void printMutexState();

extern int globalClock;
extern int readyQueueSize;
extern int readyQueueSize2;
extern int readyQueueSize3;
extern int readyQueueSize4;
extern int ReaduQueue[20];
extern int ReaduQueue2[20];
extern int ReaduQueue3[20];
extern int ReaduQueue4[20];
extern char* memory[60];

#endif
