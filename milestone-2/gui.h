// gui.h
#ifndef GUI_H
#define GUI_H

#include <gtk/gtk.h>

extern GtkWidget *window;
extern GtkWidget *schedulerCombo;
extern GtkWidget *startButton, *stopButton, *resetButton;
extern GtkWidget *quantumEntry;
extern GtkWidget *clockLabel;
extern GtkWidget *processList;
extern GtkWidget *readyQueueList;
extern GtkWidget *blockedQueueList;
extern GtkWidget *runningProcessLabel;
extern GtkWidget *mutexStatusList;
extern GtkWidget *memoryGrid;
extern GtkWidget *logTextView;
extern GtkWidget *stepButton;
extern GtkWidget *autoButton;
extern GtkWidget *addProcessButton;

void build_gui();
void update_dashboard();
void append_log(const char *message);
void update_memory_display();
void update_queues_display();
void show_input_dialog(const char* prompt, void (*callback)(const char*));
void clear_log();


void gui_printf(const char *format, ...);



#endif