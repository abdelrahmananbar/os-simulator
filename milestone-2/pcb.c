#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
bool amrohaith=false;
char Abooz[200] = "Process None";
int pidshaft=-1;

bool tutankhamon=false;
// Forward declarations
static void print_process_list(void);
static void on_start_clicked(GtkButton *button, gpointer user_data);
static void on_stop_clicked(GtkButton *button, gpointer user_data);
void on_reset_clicked(GtkWidget *widget, gpointer data);
// Global simulation state
bool simulation_running = false;
int selected_scheduler = 0;
// Main window and widgets
// Main window and primary control widgets
GtkWidget *window;
GtkWidget *schedulerCombo;
GtkWidget *quantumEntry;
GtkWidget *startButton, *stopButton, *resetButton, *stepButton, *autoButton;
GtkWidget *addProcessButton, *printProcessesButton;

// Labels and status indicators
GtkWidget *clockLabel;
GtkWidget *runningProcessLabel;

// Text views and buffers
GtkWidget *processList;
GtkTextBuffer *processBuffer;  // Added buffer reference
GtkWidget *readyQueueList;
GtkWidget *blockedQueueList;
GtkWidget *mutexStatusList;
GtkWidget *logTextView;
GtkTextBuffer *logBuffer;      // Added buffer reference
GtkWidget *currentInstructionLabel;
// Memory visualization
GtkWidget *memoryGrid;

// Additional frames and containers
GtkWidget *systemFrame;        // System status frame
GtkWidget *processFrame;       // All processes frame
GtkWidget *readyFrame;         // Ready queue frame
GtkWidget *blockedFrame;       // Blocked queue frame
GtkWidget *mutexFrame;         // Mutex status frame
GtkWidget *memoryFrame;        // Memory map frame
GtkWidget *logFrame;           // System log frame

// Memory cells (if you need to reference them later)
GtkWidget **memoryCellLabels;       // Array to store memory cell labels

GtkTextBuffer *processBuffer;
GtkTextBuffer *logBuffer;

GtkWidget *consoleTextView;
GtkTextBuffer *consoleBuffer;
GtkWidget *consoleEntry;
GtkWidget *consoleFrame;


void reset_fcfs_cycle(void);
void reset_rr_cycle(void);
void reset_mlfq_cycle(void);

char **processNames = NULL;
int *arrivalTimes = NULL;
int processCount = 0;
int maxProcesses = 10; // Initial capacity


int z2 = 0;
int z3 = 0;
int z4 = 0;


int z=0;
bool flag=false;
#define MAX_VARIABLES 100
#define MAX_VAR_NAME 20
#define MAX_VAR_VALUE 100

#define MAX_ENTRY_LENGTH 16
#define MEMORY_SIZE 60
char* memory[MEMORY_SIZE];

int readyQueueSize = 0;  // Tracks current number of processes in queue
int readyQueueSize2 = 0;
int readyQueueSize3= 0;
int readyQueueSize4= 0;

int readyQueueTIME = 0;  // Tracks current number of processes in queue
int readyQueueTIME2 = 0;
int readyQueueTIME3= 0;
int readyQueueTIME4= 0;

int ReaduQueueTIME[20]={0};
int ReaduQueueTIME2[20]={0};
int ReaduQueueTIME3[20]={0};
int ReaduQueueTIME4[20]={0};

int blockedQueueSize=0;

int globalClock=0;
int ReaduQueue[20];
int ReaduQueue2[20];
int ReaduQueue3[20];
int ReaduQueue4[20];

int BlockedGenral[20];

int quantum=0;

int pcperpid[MEMORY_SIZE];
int endperpid[MEMORY_SIZE];
int firstVar[MEMORY_SIZE];
int State[MEMORY_SIZE];
int Priority[MEMORY_SIZE];

typedef struct {
    int pid;
    char state[10]; 
    int priority;
    int pc;
    int lower_bound;
    int upper_bound;
} PCB;

int memoryIndex = 0;
int nextPid = 1;  // Global PID counter starting from 1

// Check if there's enough space in memory to add n more elements
int hasEnoughSpace(int n) {
    return (memoryIndex + n <= MEMORY_SIZE);
}
typedef struct {
    bool locked;                         // true if the resource is currently in use
    int ownerID;                         // the process ID that currently holds the lock
    int blockedQueue[MEMORY_SIZE];    // queue of processes waiting for the resource
    int blockedCount;                   // how many processes are blocked
} Mutex;

Mutex userInput = { false, -1, {0}, 0 };
Mutex userOutput = { false, -1, {0}, 0 };
Mutex fileAccess = { false, -1, {0}, 0 };


void debugMemory() {
    printf("\n--- Memory Dump ---\n");
    for (int i = 0; i < memoryIndex; i++) {
        if (memory[i] != NULL)
            printf("[%02d] %s\n", i, memory[i]);
    }
    printf("-------------------\n");
}
// Add element to memory safely
int addToMemory(char* content) {
    if (memoryIndex >= MEMORY_SIZE) {
        printf("Memory is full. Cannot add: %s\n", content);
        return 0;  // Failed to add
    }
    
    memory[memoryIndex++] = strdup(content);
    return 1;  // Successfully added
}

void printQueueStatus() {
    printf("Ready Queue (%d processes): [", readyQueueSize);
    for (int i = 0; i < readyQueueSize; i++) {
        printf("%d%s", ReaduQueue[i], (i < readyQueueSize-1) ? ", " : "");
    }
    printf("]\n");
}
void printQueueStatus2() {
    printf("Ready Queue (%d processes): [", readyQueueSize2);
    for (int i = 0; i < readyQueueSize2; i++) {
        printf("%d%s", ReaduQueue2[i], (i < readyQueueSize2-1) ? ", " : "");
    }
    printf("]\n");
}
void printQueueStatus3() {
    printf("Ready Queue (%d processes): [", readyQueueSize3);
    for (int i = 0; i < readyQueueSize3; i++) {
        printf("%d%s", ReaduQueue3[i], (i < readyQueueSize3-1) ? ", " : "");
    }
    printf("]\n");
}
void printQueueStatus4() {
    printf("Ready Queue (%d processes): [", readyQueueSize4);
    for (int i = 0; i < readyQueueSize4; i++) {
        printf("%d%s", ReaduQueue4[i], (i < readyQueueSize4-1) ? ", " : "");
    }
    printf("]\n");
}

// Variable structure and storage
typedef struct {
    char name[MAX_VAR_NAME];
    char value[MAX_VAR_VALUE];
} Variable;

Variable variables[MAX_VARIABLES];
int varCount = 0;

// Function prototypes
void executePrint(char* var, int pid);
void executeAssign(char* var, char* value, int pid);
void executeWriteFile(char* filename, char* dataVar,int pid);
void executeReadFile(char* filename,int pid );
void executePrintFromTo(char* fromStr, char* toStr,int pid);
bool semWait(Mutex* mutex,int pid);
void semSignal(Mutex* mutex,int pid);
void interpretInstruction(int pid,char* instructionLine);
//first edit
void log_to_gui(const char* format, ...) {
    char buffer[512];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    GtkTextIter end;
    gtk_text_buffer_get_end_iter(logBuffer, &end);
    gtk_text_buffer_insert(logBuffer, &end, buffer, -1);

    // Optionally scroll to end
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
}

//end of edit
// ========== Variable Management ==========
char* getVariableValue(char* name) {
    for (int i = 0; i < varCount; i++) {
        if (strcmp(variables[i].name, name) == 0)
            return variables[i].value;
    }
    return NULL;
}

void setVariableValue(char* name, char* value) {
    for (int i = 0; i < varCount; i++) {
        if (strcmp(variables[i].name, name) == 0) {
            strcpy(variables[i].value, value);
            return;
        }
    }
    strcpy(variables[varCount].name, name);
    strcpy(variables[varCount].value, value);
    varCount++;
}
void changeToRunning(int pid){
    memory[State[pid]]="State: Running";
}
void changeToReady(int pid){
    memory[State[pid]]="State: Ready";
}
void updatePriority(int pid){
    int shahd= Priority[pid];
    
    sprintf(memory[State[pid]+1], "Priority: %d", Priority[pid]);
}
void shiftQueueLeft() {
    if (readyQueueSize == 0) return;
    
    printf("BEFORESHIFTFUNC");
    printQueueStatus();
    // Shift all elements left
    for (int i = 0; i < readyQueueSize - 1; i++) {
        ReaduQueue[i] = ReaduQueue[i + 1];
    }
    printf("AFTERFUNCSHIFT");
    printQueueStatus();
    // Clear last position and decrement size
    ReaduQueue[readyQueueSize - 1] = 0;
    readyQueueSize--;
    printf("code");
    printQueueStatus();
}
void shiftQueueLeft2() {
    if (readyQueueSize2 == 0) return;
    
    printf("BEFORESHIFTFUNC");
    printQueueStatus2();
    // Shift all elements left
    for (int i = 0; i < readyQueueSize2 - 1; i++) {
        ReaduQueue2[i] = ReaduQueue2[i + 1];
    }
    printf("AFTERFUNCSHIFT");
    printQueueStatus2();
    // Clear last position and decrement size
    ReaduQueue2[readyQueueSize2 - 1] = 0;
    readyQueueSize2--;
    printf("code");
    printQueueStatus2();
}
void shiftQueueLeft3() {
    if (readyQueueSize3 == 0) return;
    
    printf("BEFORESHIFTFUNC");
    printQueueStatus3();
    // Shift all elements left
    for (int i = 0; i < readyQueueSize3 - 1; i++) {
        ReaduQueue3[i] = ReaduQueue3[i + 1];
    }
    printf("AFTERFUNCSHIFT");
    printQueueStatus3();
    // Clear last position and decrement size
    ReaduQueue3[readyQueueSize3 - 1] = 0;
    readyQueueSize3--;
    printf("code");
    printQueueStatus3();
}
void shiftQueueLeft4() {
    if (readyQueueSize4 == 0) return;
    
    printf("BEFORESHIFTFUNC");
    printQueueStatus4();
    // Shift all elements left
    for (int i = 0; i < readyQueueSize4 - 1; i++) {
        ReaduQueue4[i] = ReaduQueue4[i + 1];
    }
    printf("AFTERFUNCSHIFT");
    printQueueStatus4();
    // Clear last position and decrement size
    ReaduQueue4[readyQueueSize4 - 1] = 0;
    readyQueueSize4--;
    printf("code");
    printQueueStatus4();
}
bool checker(int pid){
    if(memory[pcperpid[ReaduQueue[0]]]==memory[firstVar[ReaduQueue[0]]]){
        memory[State[pid]]="State: Terminated";
        shiftQueueLeft();
        return true;
    }
    return false;
}
bool checker2(int pid){
    if(memory[pcperpid[ReaduQueue2[0]]]==memory[firstVar[ReaduQueue2[0]]]){
        memory[State[pid]]="State: Terminated";
        shiftQueueLeft2();
        return true;
    }
    return false;
}
bool checker3(int pid){
    if(memory[pcperpid[ReaduQueue3[0]]]==memory[firstVar[ReaduQueue3[0]]]){
        memory[State[pid]]="State: Terminated";
        shiftQueueLeft3();
        return true;
    }
    return false;
}
bool checker4(int pid){
    if(memory[pcperpid[ReaduQueue4[0]]]==memory[firstVar[ReaduQueue4[0]]]){
        memory[State[pid]]="State: Terminated";
        shiftQueueLeft4();
        return true;
    }
    return false;
}
void addToReadyQueue(int pid) {
    if (readyQueueSize >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    ReaduQueue[readyQueueSize] = pid;
    readyQueueSize++;
    printf("Added PID %d to ready queue (size now %d)\n", pid, readyQueueSize);
}
void addToReadyQueue2(int pid) {
    if (readyQueueSize2 >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    ReaduQueue2[readyQueueSize2] = pid;
    readyQueueSize2++;
    printf("Added PID %d to ready queue (size now %d)\n", pid, readyQueueSize2);
}
void addToReadyQueue3(int pid) {
    if (readyQueueSize3 >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    ReaduQueue3[readyQueueSize3] = pid;
    readyQueueSize3++;
    printf("Added PID %d to ready queue (size now %d)\n", pid, readyQueueSize3);
}
void addToReadyQueue4(int pid) {
    if (readyQueueSize4 >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    ReaduQueue4[readyQueueSize4] = pid;
    readyQueueSize4++;
    printf("Added PID %d to ready queue (size now %d)\n", pid, readyQueueSize4);
}

void addToGenralBlockedQueue(int pid) {
    if (blockedQueueSize >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    BlockedGenral[blockedQueueSize] = pid;
    blockedQueueSize++;
    printf("Added PID %d to Blocked queue (size now %d)\n", pid, blockedQueueSize);
}
void addToInputBlockedQueue(int pid) {
    if (userInput.blockedCount >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    userInput.blockedQueue[userInput.blockedCount] = pid;
    userInput.blockedCount++;
    printf("Added PID %d to Blocked queue (size now %d)\n", pid, userInput.blockedCount);
}
void addToOutputBlockedQueue(int pid) {
    if (userOutput.blockedCount >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    userOutput.blockedQueue[userOutput.blockedCount] = pid;
    userOutput.blockedCount++;
    printf("Added PID %d to Blocked queue (size now %d)\n", pid, userOutput.blockedCount);
}
void addToFileBlockedQueue(int pid) {
    if (fileAccess.blockedCount >= 20) {
        printf("Error: Ready queue full! Cannot add PID %d\n", pid);
        return;
    }
    fileAccess.blockedQueue[fileAccess.blockedCount] = pid;
    fileAccess.blockedCount++;
    printf("Added PID %d to Blocked queue (size now %d)\n", pid, fileAccess.blockedCount);
}
bool switchblocked(int pid) {
    bool found = false;
    printf("BEFORE SWITCH\n");
    printQueueStatus();
    // Remove from BlockedGenral queue
    for (int i = 0; i < blockedQueueSize; i++) {
        if (BlockedGenral[i] == pid) {
            found = true;
            for (int j = i; j < blockedQueueSize - 1; j++) {
                BlockedGenral[j] = BlockedGenral[j + 1];
            }
            BlockedGenral[blockedQueueSize - 1] = 0;
            if (blockedQueueSize > 0) blockedQueueSize--;
            break;
        }
    }

  
}
// ========== Execution Functions ==========


void executePrint(char* var, int pid) {
    int x = firstVar[pid];
    int y = endperpid[pid];

    for (int i = x; i <= y; i++) {
        if (memory[i] != NULL) {
            // Make a copy of the string to safely tokenize
            char* entry = strdup(memory[i]);
            char* name = strtok(entry, "=");
            char* value = strtok(NULL, "=");
            printf("\n--- Debug executeAssign ---\n");
            log_to_gui("PID: %d, %s \nprinting '%s' to variable '%s'\n", pid,processNames[pid-1], value ? value : "NULL", var);
            printf("Memory range: x=%d, y=%d\n", x, y);
            if (name && value && strcmp(name, var) == 0) {
                // Print to both log buffer and process buffer
                GtkTextIter end;
                
                // Print to log buffer
                gtk_text_buffer_get_end_iter(logBuffer, &end);
                gchar *output = g_strdup_printf("PID %d: %s = %s\n", pid, var, value);
                gtk_text_buffer_insert(logBuffer, &end, output, -1);
                gchar *output2 = g_strdup_printf( "%s\n",value);
                gtk_text_buffer_set_text(processBuffer, "", -1);
                // Print to process buffer
                gtk_text_buffer_get_end_iter(processBuffer, &end);
                gtk_text_buffer_insert(processBuffer, &end, output2, -1);
                
                g_free(output);
                g_free(output2);
                free(entry);
                
                // Scroll both text views to show the new content
                gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
                gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(processList), &end, 0.0, FALSE, 0.0, 0.0);
                return;
            }

            free(entry);
        }
    }

    // Variable not found - print error to both buffers
    GtkTextIter end;
    
    // Print to log buffer
    gtk_text_buffer_get_end_iter(logBuffer, &end);
    gchar *not_found = g_strdup_printf("PID %d: Variable '%s' not found.\n", pid, var);
    gtk_text_buffer_insert(logBuffer, &end, not_found, -1);
    
    // Print to process buffer
    gtk_text_buffer_get_end_iter(processBuffer, &end);
    gtk_text_buffer_insert(processBuffer, &end, not_found, -1);
    
    g_free(not_found);
    
    // Scroll both text views to show the new content
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(processList), &end, 0.0, FALSE, 0.0, 0.0);
}


void executeAssign(char* var, char* value, int pid) {
    char finalValue[MAX_VAR_VALUE];
    int x = firstVar[pid];
    int y = endperpid[pid];

    log_to_gui("\n--- Debug executeAssign of PID %d \n ---\n",pid,processNames[pid-1]);
    printf("PID: %d, Assigning '%s' to variable '%s'\n", pid, value ? value : "NULL", var);
    printf("Memory range: x=%d, y=%d\n", x, y);

    // Step 1: Check if this is a readFile operation
    if (value != NULL && strncmp(value, "readFile ", 9) == 0) {
        // This is a file read operation
        char* fileVarName = value + 9;  // Skip "readFile " prefix
        log_to_gui("File read operation detected: looking for variable '%s'\n", fileVarName);
        
        // First, resolve the variable that contains the filename
        char filename[MAX_VAR_VALUE] = "";
        int fileVarFound = 0;
        
        for (int i = x; i <= y; i++) {
            if (memory[i] != NULL) {
                char* equals = strchr(memory[i], '=');
                if (equals) {
                    // Get variable name (part before '=')
                    int nameLen = equals - memory[i];
                    char* name = malloc(nameLen + 1);
                    if (!name) {
                        printf("Error: Memory allocation failed\n");
                        continue;
                    }
                    strncpy(name, memory[i], nameLen);
                    name[nameLen] = '\0';
                    
                    // Check if this is the variable we're looking for
                    if (strcmp(name, fileVarName) == 0) {
                        // Get the filename (value of the variable)
                        strncpy(filename, equals + 1, MAX_VAR_VALUE - 1);
                        filename[MAX_VAR_VALUE - 1] = '\0';
                        fileVarFound = 1;
                        log_to_gui("Found filename variable '%s' with value '%s'\n", fileVarName, filename);
                        free(name);
                        break;
                    }
                    free(name);
                }
            }
        }
        
        if (!fileVarFound) {
            log_to_gui("Error: File variable '%s' not found\n", fileVarName);
            strcpy(finalValue, "ERROR: File variable not found");
        } else {
            // Try to read the file
            FILE *file = fopen(filename, "r");
            if (file == NULL) {
                log_to_gui("Error: Could not open file '%s'\n", filename);
                strcpy(finalValue, "ERROR: Could not open file");
            } else {
                // Read file content into finalValue
                size_t bytesRead = fread(finalValue, 1, MAX_VAR_VALUE - 1, file);
                if (bytesRead >= 0) {
                    finalValue[bytesRead] = '\0';  // Ensure null termination
                    log_to_gui("Successfully read %zu bytes from file '%s'\n", bytesRead, filename);
                } else {
                    log_to_gui("Error reading from file '%s'\n", filename);
                    strcpy(finalValue, "ERROR: Could not read file");
                }
                fclose(file);
            }
        }
    } else if (value == NULL || strcmp(value, "input") == 0) {
        // Create a GTK dialog instead of using stdin
        GtkWidget *dialog = gtk_dialog_new_with_buttons("Input Required",
                                                     GTK_WINDOW(window),
                                                     GTK_DIALOG_MODAL,
                                                     "_OK",
                                                     GTK_RESPONSE_OK,
                                                     "_Cancel",
                                                     GTK_RESPONSE_CANCEL,
                                                     NULL);
        
        GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
        
        // Create a label and entry field
        GtkWidget *label = gtk_label_new(g_strdup_printf("Please enter a value for variable '%s':", var));
        GtkWidget *entry = gtk_entry_new();
        
        // Pack the widgets
        gtk_box_pack_start(GTK_BOX(content_area), label, FALSE, FALSE, 5);
        gtk_box_pack_start(GTK_BOX(content_area), entry, FALSE, FALSE, 5);
        
        // Show all widgets in the dialog
        gtk_widget_show_all(dialog);
        
        // Run the dialog and get the response
        gint result = gtk_dialog_run(GTK_DIALOG(dialog));
        
        if (result == GTK_RESPONSE_OK) {
            const gchar *text = gtk_entry_get_text(GTK_ENTRY(entry));
            strncpy(finalValue, text, MAX_VAR_VALUE - 1);
            finalValue[MAX_VAR_VALUE - 1] = '\0';  // Ensure null termination
            
            // Log the input to the system log
            GtkTextIter end;
            gtk_text_buffer_get_end_iter(logBuffer, &end);
            gchar *message = g_strdup_printf("User input received for variable '%s': %s\n", var, finalValue);
            gtk_text_buffer_insert(logBuffer, &end, message, -1);
            g_free(message);
            
            // Scroll the log to show the new entry
            gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
        } else {
            // User cancelled - provide a default value
            strncpy(finalValue, "", MAX_VAR_VALUE - 1);
            
            // Log the cancellation
            GtkTextIter end;
            gtk_text_buffer_get_end_iter(logBuffer, &end);
            gchar *message = g_strdup_printf("User cancelled input for variable '%s'\n", var);
            gtk_text_buffer_insert(logBuffer, &end, message, -1);
            g_free(message);
            
            // Scroll the log to show the new entry
            gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
        }
        
        // Destroy the dialog
        gtk_widget_destroy(dialog);
        
    } else {
        // Try to resolve it as a variable name
        printf("Trying to resolve '%s' as a variable\n", value);
        int resolved = 0;
        for (int i = x; i <= y; i++) {
            if (memory[i] != NULL) {
                char* equals = strchr(memory[i], '=');
                if (equals) {
                    // Get variable name (part before '=')
                    int nameLen = equals - memory[i];
                    char* name = malloc(nameLen + 1);
                    if (!name) {
                        printf("Error: Memory allocation failed\n");
                        continue;
                    }
                    strncpy(name, memory[i], nameLen);
                    name[nameLen] = '\0';
                    
                    // Get variable value (part after '=')
                    char* val = strdup(equals + 1);
                    if (!val) {
                        printf("Error: strdup failed\n");
                        free(name);
                        continue;
                    }
                    
                    printf("Checking memory[%d]: name='%s', val='%s'\n", 
                           i, name, val);

                    if (strcmp(name, value) == 0) {
                        strncpy(finalValue, val, MAX_VAR_VALUE - 1);
                        finalValue[MAX_VAR_VALUE - 1] = '\0';  // Ensure null termination
                        resolved = 1;
                        log_to_gui("Resolved '%s' to '%s'\n", value, finalValue);
                        free(name);
                        free(val);
                        break;
                    }
                    free(name);
                    free(val);
                }
            }
        }
        if (!resolved) {
            strncpy(finalValue, value, MAX_VAR_VALUE - 1);
            finalValue[MAX_VAR_VALUE - 1] = '\0';  // Ensure null termination
            printf("Using literal value: '%s'\n", finalValue);
        }
    }

    // Step 2: check if var exists and update or insert
    printf("Checking if variable '%s' already exists\n", var);
    int updated = 0;
    for (int i = x; i <= y; i++) {
        if (memory[i] != NULL) {
            char* equals = strchr(memory[i], '=');
            if (equals) {
                // Get variable name (part before '=')
                int nameLen = equals - memory[i];
                char* name = malloc(nameLen + 1);
                if (!name) {
                    printf("Error: Memory allocation failed\n");
                    continue;
                }
                strncpy(name, memory[i], nameLen);
                name[nameLen] = '\0';

                printf("Comparing memory[%d] '%s' with var '%s'\n", 
                       i, name, var);

                if (strcmp(name, var) == 0) {
                    // Variable exists, update it
                    printf("Found existing variable at memory[%d]\n", i);
                    free(memory[i]);
                    char* newEntry = malloc(strlen(var) + strlen(finalValue) + 2);
                    if (!newEntry) {
                        printf("Error: malloc failed for new entry\n");
                        free(name);
                        return;
                    }
                    sprintf(newEntry, "%s=%s", var, finalValue);
                    memory[i] = newEntry;
                    updated = 1;
                    log_to_gui("Updated memory[%d] to '%s'\n", i, memory[i]);
                    
                    // Log the variable update
                    GtkTextIter end;
                    gtk_text_buffer_get_end_iter(logBuffer, &end);
                    gchar *message = g_strdup_printf("Variable '%s' updated to '%s'\n", var, finalValue);
                    gtk_text_buffer_insert(logBuffer, &end, message, -1);
                    g_free(message);
                    
                    free(name);
                    break;
                }
                free(name);
            }
        }
    }

    // Step 3: If not updated, insert new variable at the first empty slot
    if (!updated) {
        printf("Variable '%s' not found, looking for VAR: slot\n", var);
        int inserted = 0;
        for (int i = x; i <= y; i++) {
            if (memory[i] != NULL && strcmp(memory[i], "VAR:") == 0) {
                printf("Found VAR: slot at memory[%d]\n", i);
                free(memory[i]); // Free the "VAR:" placeholder
                char* newEntry = malloc(strlen(var) + strlen(finalValue) + 2);
                if (!newEntry) {
                    printf("Error: malloc failed for new entry\n");
                    return;
                }
                sprintf(newEntry, "%s=%s", var, finalValue);
                memory[i] = newEntry;
                inserted = 1;
                log_to_gui("Inserted new variable at memory[%d]: '%s'\n", i, memory[i]);
                
                // Log the variable creation
                GtkTextIter end;
                gtk_text_buffer_get_end_iter(logBuffer, &end);
                gchar *message = g_strdup_printf("New variable '%s' created with value '%s'\n", var, finalValue);
                gtk_text_buffer_insert(logBuffer, &end, message, -1);
                g_free(message);
                
                break;
            }
        }
        if (!inserted) {
            printf("Error: No empty slots found for variable '%s'\n", var);
            
            // Log the error
            GtkTextIter end;
            gtk_text_buffer_get_end_iter(logBuffer, &end);
            gchar *message = g_strdup_printf("Error: No memory slots available for variable '%s'\n", var);
            gtk_text_buffer_insert(logBuffer, &end, message, -1);
            g_free(message);
        }
    }
    
    printf("--- End Debug executeAssign ---\n");
}
void executeWriteFile(char* filenameVar, char* dataVar, int pid) {
    int x = firstVar[pid];
    int y = endperpid[pid];
    
    char* resolvedFilename = NULL;
    char* resolvedData = NULL;
    
    log_to_gui("\n--- Debug executeWriteFile for PID %d ---\n  %s",pid,processNames[pid-1]);
    printf("PID: %d, Looking for variables '%s' and '%s'\n", pid, filenameVar, dataVar);
    printf("Memory range: x=%d, y=%d\n", x, y);
    
    // Print current memory contents in the range
    printf("Current memory contents in range:\n");
    for (int i = x; i <= y; i++) {
        printf("[%02d] %s\n", i, memory[i] ? memory[i] : "(null)");
    }

    // Search memory for values of filenameVar and dataVar
    for (int i = x; i <= y; i++) {
        if (memory[i] != NULL) {
            // Make a copy of the string to safely tokenize
            char* entry = strdup(memory[i]);
            if (!entry) continue;
            
            // Split at the first equals sign only
            char* equals = strchr(entry, '=');
            if (equals) {
                *equals = '\0';  // Split the string
                char* name = entry;
                char* value = equals + 1;  // Everything after the equals sign
                
                printf("Checking memory[%d]: name='%s', value='%s'\n", i, name, value);
                
                // Check if this is one of our target variables
                if (strcmp(name, filenameVar) == 0) {
                    resolvedFilename = strdup(value);
                    printf("Found filename: '%s'\n", resolvedFilename);
                }
                if (strcmp(name, dataVar) == 0) {
                    resolvedData = strdup(value);
                    printf("Found data: '%s'\n", resolvedData);
                }
            }
            free(entry);
        }
    }

    // Check if values were found for both filenameVar and dataVar
    if (!resolvedFilename) {
        printf("Error: Filename variable '%s' not found in memory.\n", filenameVar);
    }
    if (!resolvedData) {
        printf("Error: Data variable '%s' not found in memory.\n", dataVar);
    }

    // Abort if either is missing
    if (!resolvedFilename || !resolvedData) {
        if (resolvedFilename) free(resolvedFilename);
        if (resolvedData) free(resolvedData);
        return;
    }

    // Open file and write
    FILE* file = fopen(resolvedFilename, "w");
    if (!file) {
        printf("Error: Could not open file '%s'\n", resolvedFilename);
        free(resolvedFilename);
        free(resolvedData);
        return;
    }

    // Write the resolved data to the file, including any spaces
    fprintf(file, "%s", resolvedData);
    fclose(file);

    log_to_gui("PID %d:Successfully wrote to file '%s': '%s' of the variables file name '%s' : data name'%s' \n", pid,resolvedFilename, resolvedData,filenameVar,dataVar);

    // Free memory for resolved variables
    free(resolvedFilename);
    free(resolvedData);
    
    printf("--- End Debug executeWriteFile ---\n");
}

void executeReadFile(char* var, int pid) {
    int x = firstVar[pid];  // Memory start index for the process
    int y = endperpid[pid]; // Memory end index for the process

    for (int i = x; i <= y; i++) {
        if (memory[i] != NULL) {
            char* entry = strdup(memory[i]);
            char* name = strtok(entry, "=");
            char* value = strtok(NULL, "=");

            if (name && value && strcmp(name, var) == 0) {
                gtk_text_buffer_set_text(processBuffer, "", -1);
                FILE* file = fopen(value, "r");
                if (!file) {
                    GtkTextIter logEnd;
                    gtk_text_buffer_get_end_iter(logBuffer, &logEnd);
                    gchar *error_msg = g_strdup_printf("PID %d: Error reading file '%s'\n", pid, value);
                    gtk_text_buffer_insert(logBuffer, &logEnd, error_msg, -1);

                    GtkTextIter procEnd;
                    gtk_text_buffer_get_end_iter(processBuffer, &procEnd);
                    gtk_text_buffer_insert(processBuffer, &procEnd, error_msg, -1);

                    g_free(error_msg);
                    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &logEnd, 0.0, FALSE, 0.0, 0.0);
                    free(entry);
                    return;
                }

                // Log header
                gchar *header = g_strdup_printf("PID %d: %s \nReading from file '%s':\n", pid,processNames[pid-1] ,value);
                
                GtkTextIter logEnd, procEnd;
                gtk_text_buffer_get_end_iter(logBuffer, &logEnd);
                gtk_text_buffer_insert(logBuffer, &logEnd, header, -1);
                
                gtk_text_buffer_get_end_iter(processBuffer, &procEnd);
                
                
                g_free(header);

                // Read and log file contents
                char ch;
                while ((ch = fgetc(file)) != EOF) {
                    char str[2] = {ch, '\0'};

                    gtk_text_buffer_insert(logBuffer, &logEnd, str, -1);
                    gtk_text_buffer_insert(processBuffer, &procEnd, str, -1);
                }

                gtk_text_buffer_insert(logBuffer, &logEnd, "\n", -1);
                gtk_text_buffer_insert(processBuffer, &procEnd, "\n", -1);

                gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &logEnd, 0.0, FALSE, 0.0, 0.0);
                fclose(file);
                free(entry);
                return;
            }

            free(entry);
        }
    }
}


void pcupdater (int pid){
    pcperpid[pid]++;
     // Free the old memory if it exists
     if (memory[State[pid]+2] != NULL) {
        free(memory[State[pid]+2]);
    }
    // Allocate new memory for the PC string
    char pc_str[20];
    snprintf(pc_str, sizeof(pc_str), "PC: %d", pcperpid[pid]);
    memory[State[pid]+2] = strdup(pc_str);
}

void executePrintFromTo(char* fromStr, char* toStr, int pid) {
    int x = firstVar[pid];
    int y = endperpid[pid];
    
    int from = -1;
    int to = -1;
    
    GtkTextIter end;
    if (logBuffer != NULL) {
        gtk_text_buffer_get_end_iter(logBuffer, &end);
        gchar *debug_msg = g_strdup_printf("[Process %d] Looking for variables '%s' and '%s'\n", pid, fromStr, toStr);
        gtk_text_buffer_insert(logBuffer, &end, debug_msg, -1);
        g_free(debug_msg);
    }
    
    for (int i = x; i <= y; i++) {
        if (memory[i] != NULL) {
            char* entry = strdup(memory[i]);
            if (!entry) continue;
            
            char* equals = strchr(entry, '=');
            if (equals) {
                *equals = '\0';
                char* name = entry;
                char* value = equals + 1;
                
                if (strcmp(name, fromStr) == 0) {
                    from = atoi(value);
                    if (logBuffer != NULL) {
                        gtk_text_buffer_get_end_iter(logBuffer, &end);
                        gchar *debug_msg = g_strdup_printf("[Process %d] Found 'from' variable '%s' with value %d\n", pid, fromStr, from);
                        gtk_text_buffer_insert(logBuffer, &end, debug_msg, -1);
                        g_free(debug_msg);
                    }
                }
                
                if (strcmp(name, toStr) == 0) {
                    to = atoi(value);
                    if (logBuffer != NULL) {
                        gtk_text_buffer_get_end_iter(logBuffer, &end);
                        gchar *debug_msg = g_strdup_printf("[Process %d] Found 'to' variable '%s' with value %d\n", pid, toStr, to);
                        gtk_text_buffer_insert(logBuffer, &end, debug_msg, -1);
                        g_free(debug_msg);
                    }
                }
            }
            free(entry);
        }
    }
    
    if (from == -1) {
        from = atoi(fromStr);
        if (logBuffer != NULL) {
            gtk_text_buffer_get_end_iter(logBuffer, &end);
            gchar *debug_msg = g_strdup_printf("[Process %d] Using literal value for 'from': %d\n", pid, from);
            gtk_text_buffer_insert(logBuffer, &end, debug_msg, -1);
            g_free(debug_msg);
        }
    }
    
    if (to == -1) {
        to = atoi(toStr);
        if (logBuffer != NULL) {
            gtk_text_buffer_get_end_iter(logBuffer, &end);
            gchar *debug_msg = g_strdup_printf("[Process %d] Using literal value for 'to': %d\n", pid, to);
            gtk_text_buffer_insert(logBuffer, &end, debug_msg, -1);
            g_free(debug_msg);
        }
    }
    
    // Create sequences
    GString *sequence = g_string_new("");
    g_string_append_printf(sequence, "Process %d %s \nprinting numbers from %d to %d: ", pid,processNames[pid-1], from, to);
    for (int i = from; i <= to; i++) {
        g_string_append_printf(sequence, "%d ", i);
    }
    g_string_append(sequence, "\n");
    
    GString *sequence2 = g_string_new("");
    for (int i = from; i <= to; i++) {
        g_string_append_printf(sequence2, "%d ", i);
    }
    g_string_append(sequence2, "\n");
    
    // Insert into logBuffer
    if (logBuffer != NULL) {
        gtk_text_buffer_get_end_iter(logBuffer, &end);
        gtk_text_buffer_insert(logBuffer, &end, sequence->str, -1);
    }
    
    // Insert into processBuffer
    if (processBuffer != NULL) {
        gtk_text_buffer_set_text(processBuffer, "", -1);
        gtk_text_buffer_get_end_iter(processBuffer, &end);
        gtk_text_buffer_insert(processBuffer, &end, sequence2->str, -1);
    }
    
    // Scroll to end
    if (logTextView != NULL) {
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
    }
    if (processList != NULL) {
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(processList), &end, 0.0, FALSE, 0.0, 0.0);
    }
    
    // Clean up
    g_string_free(sequence, TRUE);
    g_string_free(sequence2, TRUE);
}


// ========== Mutex Integration (Interface only) ==========
void requestResource(char* resource) {
    printf(">> Requesting resource: %s\n", resource);
    // Actual blocking/priority logic will be implemented by OS team
}

void releaseResource(char* resource) {
    printf(">> Releasing resource: %s\n", resource);
    // Actual unblocking logic will be implemented by OS team
}

bool semWait(Mutex* mutex, int pid) {
    char* ahmed="";
    if(mutex==&userInput){
      ahmed="userInput";
    }
    else{
        if(mutex==&userOutput){
            ahmed="userOuput";
        }
        else{
            ahmed="fileAcess";
        }
    }
    log_to_gui("\n--- semWait %s PID %d ---\n %s \n",ahmed, pid,processNames[pid-1]);
    printf("Before semWait: locked=%d, owner=%d, blockedCount=%d\n",
           mutex->locked, mutex->ownerID, mutex->blockedCount);
    
    if (!mutex->locked) {
        mutex->locked = true;
        mutex->ownerID = pid;
        printf("PID %d acquired the lock.\n", pid);
        return true;
    } else {
        // Add to blocked queue
        if (mutex->blockedCount < MEMORY_SIZE) {
            printf("Before blocking PID %d\n", pid);
            printQueueStatus();
            
            // Remove from ready queue
            int found = 0;
            int found1=0;
            int found2=0;
            int found3=0;
            int found4=0;
            if(selected_scheduler==1||selected_scheduler==2){
            for (int i = 0; i < readyQueueSize; i++) {
                if (ReaduQueue[i] == pid) {
                    // Shift remaining processes left
                    for (int j = i; j < readyQueueSize - 1; j++) {
                        ReaduQueue[j] = ReaduQueue[j+1];
                    }
                    readyQueueSize--;
                    found = 1;
                    break;
                }
            }
        }
        else{
            for (int i = 0; i < readyQueueSize; i++) {
                if (ReaduQueue[i] == pid) {
                    // Shift remaining processes left
                    for (int j = i; j < readyQueueSize - 1; j++) {
                        ReaduQueue[j] = ReaduQueue[j+1];
                    }
                    readyQueueSize--;
                    found1 = 1;
                    break;
                }
            }
            for (int i = 0; i < readyQueueSize2; i++) {
                if (ReaduQueue2[i] == pid) {
                    // Shift remaining processes left
                    for (int j = i; j < readyQueueSize2 - 1; j++) {
                        ReaduQueue2[j] = ReaduQueue2[j+1];
                    }
                    readyQueueSize2--;
                    found2 = 1;
                    break;
                }
            }
            for (int i = 0; i < readyQueueSize3; i++) {
                if (ReaduQueue3[i] == pid) {
                    // Shift remaining processes left
                    for (int j = i; j < readyQueueSize3 - 1; j++) {
                        ReaduQueue3[j] = ReaduQueue3[j+1];
                    }
                    readyQueueSize3--;
                    found3 = 1;
                    break;
                }
            }
            for (int i = 0; i < readyQueueSize4; i++) {
                if (ReaduQueue4[i] == pid) {
                    // Shift remaining processes left
                    for (int j = i; j < readyQueueSize4 - 1; j++) {
                        ReaduQueue4[j] = ReaduQueue4[j+1];
                    }
                    readyQueueSize4--;
                    found4 = 1;
                    break;
                }
            }
            if(found1){
                Priority[pid]++;
                updatePriority(pid);
            }
            else{
                if(found2){
                    if(z2+1==2){
                        Priority[pid]++; 
                        updatePriority(pid);
                    }
                }
                else{
                    if(found3){
                        if(z3+1==4){
                            Priority[pid]++; 
                            updatePriority(pid);
                        }
                    }
                }
            }
            found=found1 || found2 || found3 || found4;
        }

            if (!found) {
                printf("Error: PID %d not found in ready queue!\n", pid);
                return false;
            }
            
            printf("After removing from ready queue:\n");
            printQueueStatus();
            
            // Add to blocked queue
            mutex->blockedQueue[mutex->blockedCount++] = pid;
            addToGenralBlockedQueue(pid);
            memory[State[pid]] = "State: Blocked";
            
            log_to_gui("Added PID %d to blocked queue (now %d)\n", 
                   pid, mutex->blockedCount);
            
            printf("Final queues:\n");
            printQueueStatus();
            printf("Blocked queue count: %d\n", mutex->blockedCount);
            
            return false;
        } else {
            printf("Error: Blocked queue full!\n");
            return false;
        }
    }
}


    void semSignal(Mutex* mutex,int pid) {

        // Basic validation
        if (mutex == NULL) {
            fprintf(stderr, "Error: NULL mutex in semSignal\n");
            return;
        }
        char* ahmed="";
        if(mutex==&userInput){
            ahmed="userInput";
          }
          else{
              if(mutex==&userOutput){
                  ahmed="userOuput";
              }
              else{
                  ahmed="fileAcess";
              }
          }
    
        log_to_gui("\n--- semSignal %s PID %d ---\n%s \n",ahmed,pid,processNames[pid-1]);
        printf("Before: locked=%d, owner=%d, blockedCount=%d\n",
              mutex->locked, mutex->ownerID, mutex->blockedCount);
    
        // If mutex isn't locked, nothing to do
        if (!mutex->locked) {
            printf("Mutex already unlocked\n");
            return;
        }
    
        // Release the mutex first
        mutex->locked = false;
        int previousOwner = mutex->ownerID;
        mutex->ownerID = -1;
    
        // If no processes waiting, we're done
        if (mutex->blockedCount <= 0) {
            printf("No blocked processes\n");
            return;
        }
    
        // Find highest priority blocked process
        int highestPri = -1;
        int selectedIdx = -1;
        
        for (int i = 0; i < mutex->blockedCount; i++) {
            int pid = mutex->blockedQueue[i];
            
            // Validate PID range before accessing Priority array
            if (pid <= 0 || pid >= MEMORY_SIZE) {
                fprintf(stderr, "Warning: Invalid PID %d in blocked queue\n", pid);
                continue;
            }
            
            if (Priority[pid] > highestPri) {
                highestPri = Priority[pid];
                selectedIdx = i;
            }
        }
    
        if (selectedIdx == -1) {
            printf("No valid processes to unblock\n");
            return;
        }
    
        int unblockedPID = mutex->blockedQueue[selectedIdx];
        
        // Validate PID again before using
        if (unblockedPID <= 0 || unblockedPID >= MEMORY_SIZE) {
            fprintf(stderr, "Error: Invalid PID %d selected for unblocking\n", unblockedPID);
            return;
        }
    
        // Remove from blocked queue
        for (int i = selectedIdx; i < mutex->blockedCount-1; i++) {
            mutex->blockedQueue[i] = mutex->blockedQueue[i+1];
        }
        mutex->blockedCount--;
    
        // Re-acquire mutex for this process
        mutex->locked = true;
        mutex->ownerID = unblockedPID;
        switchblocked(unblockedPID);
        // Update state - EXTRA SAFE VERSION
        memory[State[unblockedPID]]="State:Ready";
        // Add to ready queue
        if(Priority[unblockedPID]==1){
            addToReadyQueue(unblockedPID);
        }
        else{
        if(Priority[unblockedPID]==2){
            addToReadyQueue2(unblockedPID);
        }
        else{
            if(Priority[unblockedPID]==3){
                addToReadyQueue3(unblockedPID);
            }
            else{
                addToReadyQueue4(unblockedPID);
            }
        }
    }
        log_to_gui("Unblocked PID %d (priority %d)\n", unblockedPID, Priority[unblockedPID]);
    
        printf("After: locked=%d, owner=%d, blockedCount=%d\n",
              mutex->locked, mutex->ownerID, mutex->blockedCount);
    }
// ========== Interpreter ==========
void interpretInstruction(int pid, char* instructionLine) {
    char instruction[256];
    strcpy(instruction, instructionLine);
    
    // Parse the instruction type (first word)
    char* token = strtok(instruction, " \n");
    if (!token) return;
    
    if (strcmp(token, "print") == 0) {
        char* var = strtok(NULL, " \n");
        executePrint(var, pid);
        pcupdater(pid);
    } 
    else if (strcmp(token, "assign") == 0) {
        // Get variable name
        char* var = strtok(NULL, " \n");
        if (!var) {
            printf("Error: Missing variable name in assign instruction\n");
            return;
        }
        
        // Get the remaining part of the instruction as the value
        char* value = NULL;
        char* remaining = strtok(NULL, "");  // Get everything else
        
        if (remaining) {
            // Skip leading spaces
            while (*remaining == ' ') remaining++;
            
            // If there's any content left, use it as the value
            if (*remaining) {
                value = remaining;
                
                // Remove trailing whitespace
                int len = strlen(value);
                while (len > 0 && (value[len-1] == ' ' || value[len-1] == '\n')) {
                    value[--len] = '\0';
                }
            }
        }
        
        executeAssign(var, value, pid);
        pcupdater(pid);
    } 
    else if (strcmp(token, "writeFile") == 0) {
        // Get filename variable
        char* filename = strtok(NULL, " \n");
        if (!filename) {
            printf("Error: Missing filename in writeFile instruction\n");
            return;
        }
        
        // Get data variable name
        char* data = strtok(NULL, " \n");
        if (!data) {
            printf("Error: Missing data variable in writeFile instruction\n");
            return;
        }
        
        executeWriteFile(filename, data, pid);
        pcupdater(pid);
    } 
    else if (strcmp(token, "readFile") == 0) {
        char* filename = strtok(NULL, " \n");
        executeReadFile(filename,pid);
        pcupdater(pid);
    } 
    else if (strcmp(token, "printFromTo") == 0) {
        char* from = strtok(NULL, " \n");
        char* to = strtok(NULL, " \n");
        executePrintFromTo(from, to,pid);
        pcupdater(pid);
    } 
    else if (strcmp(token, "semWait") == 0) {
        char* resource = strtok(NULL, " \n");
        if (!resource) {
            printf("Error: Missing resource name for semWait\n");
            pcupdater(pid);  // Still update PC to avoid infinite loops
            return;
        }
        
        // Print the exact string for debugging
        printf("Debug - Resource string: '%s'\n", resource);
        
        Mutex* targetMutex = NULL;
        
        // Simple string comparison without character cleaning
        if (strstr(resource, "userInput") != NULL) {
            targetMutex = &userInput;
        } else if (strstr(resource, "userOutput") != NULL) {
            targetMutex = &userOutput;
        } else if (strstr(resource, "file") != NULL) {
            targetMutex = &fileAccess;
        } else {
            printf("Unknown resource for semWait: %s\n", resource);
            pcupdater(pid);  // Still update PC to avoid infinite loops
            return;
        }
        
        semWait(targetMutex, pid);
        pcupdater(pid);
    }
    else if (strcmp(token, "semSignal") == 0) {
        char* resource = strtok(NULL, " \n");
        Mutex* targetMutex = NULL;

    if (strcmp(resource, "userInput") == 0) {
        targetMutex = &userInput;
    } else if (strcmp(resource, "userOutput") == 0) {
        targetMutex = &userOutput;
    } else if (strcmp(resource, "file") == 0) {
        targetMutex = &fileAccess;
    } else {
        printf("Unknown resource for semWait: %s\n", resource);
        return;
    }
        semSignal(targetMutex,pid);
        pcupdater(pid);
    } 
    else {
        printf("Unknown instruction: %s\n", token);
    }
}


void loadProgram(char* filename) {
    // Assign current PID value and increment for next program
    int pid = nextPid++;
    
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Failed to open program file %s.\n", filename);
        return;
    }
    
    char buffer[50];
    
    // Count lines in file to determine space needed
    int lineCount = 0;
    while (fgets(buffer, sizeof(buffer), file)) {
        lineCount++;
    }
    rewind(file);  // Reset file pointer to beginning
    
    // Calculate total space needed (PCB fields + instructions + variables)
    int totalSpaceNeeded = 6 + lineCount + 3;  // 6 PCB fields, program lines, 3 variables
    
    // Check if we have enough space
    if (!hasEnoughSpace(totalSpaceNeeded)) {
        printf("Not enough memory to load program %s (PID: %d). Needed: %d, Available: %d\n", 
               filename, pid, totalSpaceNeeded, MEMORY_SIZE - memoryIndex);
        fclose(file);
        return;
    }
    
    int firstMemoryIndex = memoryIndex;  // Store the starting memory index for this process
    
    // Calculate where the program instructions will start (PCB size = 6 entries)
    int programInstructionsStart = memoryIndex + 6;
    
    // Load PCB into memory with 6 fields
    sprintf(buffer, "State: Ready");
    addToMemory(strdup(buffer));
    
    sprintf(buffer, "Priority: 1");
    addToMemory(strdup(buffer));
    
    // Set PC to point to the first instruction
    sprintf(buffer, "PC: %d", programInstructionsStart);
    addToMemory(strdup(buffer));
    
    sprintf(buffer, "PID: %d", pid);
    addToMemory(strdup(buffer));
    pcperpid[pid]=programInstructionsStart;
    
    // Add fields for first and last memory index
    sprintf(buffer, "FirstMemIndex: %d", firstMemoryIndex);
    addToMemory(strdup(buffer));
    
    // Placeholder for last memory index (will update later)
    int lastMemIndexPos = memoryIndex;
    sprintf(buffer, "LastMemIndex: 0");
    addToMemory(strdup(buffer));
   
    
    // Now start loading the instructions from the file
    while (fgets(buffer, sizeof(buffer), file)) {
        buffer[strcspn(buffer, "\n")] = 0; // Remove newline
        addToMemory(strdup(buffer));
    }
    
    // Add 3 variable slots
    for (int i = 0; i < 3; i++) {
        addToMemory(strdup("VAR:"));
    }
    
    // Now update the last memory index field
    int lastMemoryIndex = memoryIndex - 1;
    sprintf(buffer, "LastMemIndex: %d", lastMemoryIndex);
    free(memory[lastMemIndexPos]);  // Free the placeholder
    memory[lastMemIndexPos] = strdup(buffer);
    endperpid[pid]=lastMemoryIndex;
    firstVar[pid]=lastMemoryIndex-2;
    State[pid]=firstMemoryIndex;
    Priority[pid]=1;
    printf("Program %s loaded with PID: %d\n", filename, pid);
    fclose(file);
}

void printMutexState() {
    printf("userInput mutex: locked=%d, owner=%d, blockedCount=%d\n",
           userInput.locked, userInput.ownerID, userInput.blockedCount);
    printf("Process states:\n");
    for (int pid = 1; pid < nextPid; pid++) {
        printf("  PID %d: %s\n", pid, memory[State[pid]]);
    }
}



void fcfs(char** processes, int* arrivalTimes, int processCount) {
   int i=0;
   int s=0;
   bool flag=false;
   debugMemory();
for(int j=0;j<35;j++){
    for(int k=i;k<processCount;k++){
        if(globalClock==arrivalTimes[i]){
           loadProgram(processes[i]);
           i++;
           addToReadyQueue(i);
        }
        else{
            break;
        }
    }
    if(readyQueueSize!=0){
        changeToRunning(ReaduQueue[0]);
        interpretInstruction(ReaduQueue[0],memory[pcperpid[ReaduQueue[0]]]);
        checker(ReaduQueue[0]);
    }
    debugMemory();
    globalClock++;
}
}


void RoundRobin(char** processes, int* arrivalTimes, int processCount){
    int i=0;
   int s=0;
  
   int z=0;
   debugMemory();
for(int j=0;j<36;j++){
    for(int k=i;k<processCount;k++){
        if(globalClock==arrivalTimes[i]){
           loadProgram(processes[i]);
           i++;
           addToReadyQueue(i);
        }
        else{
            break;
        }
    }
    if(readyQueueSize!=0&&z<quantum){
        int anbar1=ReaduQueue[0];
        interpretInstruction(ReaduQueue[0],memory[pcperpid[ReaduQueue[0]]]);
        int anbar2=ReaduQueue[0];
        printQueueStatus();
        if(anbar1==anbar2){
        if(flag==true){
            z=0;
        }
        if(checker(ReaduQueue[0])){
          z=0;
        }else{
        z++;
        changeToRunning(ReaduQueue[0]);
        if(z==quantum){
            changeToReady(anbar1);
        }
        }
    }
    else{
        z=0;
    }
    }
    else{
        if(z==quantum){
            z=0;
            int sabona=ReaduQueue[0];
            changeToReady(sabona);
            shiftQueueLeft();
            addToReadyQueue(sabona);
            
            int anbar1=ReaduQueue[0];
            interpretInstruction(ReaduQueue[0],memory[pcperpid[ReaduQueue[0]]]);
            int anbar2=ReaduQueue[0];
            if(anbar1==anbar2){
            printQueueStatus();
            if(flag==true){
                z=0;
            }
            if(checker(ReaduQueue[0])){
                z=0;
              }else{
              z++;
              changeToRunning(ReaduQueue[0]);
              }
        }
        else{
            z=0;
        }
    }
    
    }
    debugMemory();
    flag=false;
    globalClock++;
}
}



void MLFQ(char** processes, int* arrivalTimes, int processCount){
    int i=0;
   int s=0;
  bool flag=false;
  bool flag2=false;
  bool flag3=false;
  bool flag4=false;
   int z=0;
   int z2=0;
   int z3=0;
   int z4=0;
   debugMemory();
for(int j=0;j<35;j++){
    for(int k=i;k<processCount;k++){
        if(globalClock==arrivalTimes[i]){
           loadProgram(processes[i]);
           i++;
           addToReadyQueue(i);
        }
        else{
            break;
        }
    }
  
 if(readyQueueSize!=0&&(!flag2)&&(!flag3)&&(!flag4)){
    int zwaiba=ReaduQueue[0];
    interpretInstruction(ReaduQueue[0],memory[pcperpid[ReaduQueue[0]]]);
    int hekma=ReaduQueue[0];
    if(zwaiba==hekma){
    if(!checker(ReaduQueue[0])){
       addToReadyQueue2(ReaduQueue[0]);
       Priority[ReaduQueue[0]]++;
       updatePriority(ReaduQueue[0]);
       shiftQueueLeft();
    }
   }
   else{
    Priority[zwaiba]++;
   }
 }
 else{
   if(readyQueueSize2!=0&&(flag2==true||(!flag3)&&(!flag4))){
    if(readyQueueSize2!=0&&z2<2){
        int zwaiba=ReaduQueue2[0];
        interpretInstruction(ReaduQueue2[0],memory[pcperpid[ReaduQueue2[0]]]);
        int hekma=ReaduQueue2[0];
        printQueueStatus2();
        if(zwaiba==hekma){
        
        if(checker2(ReaduQueue2[0])){
          z2=0;
          flag2=false;

        }else{
        z2++;
        flag2=true;
        }
        if(z2==2){
          z2=0;
          int sabona=ReaduQueue2[0];
          addToReadyQueue3(sabona);
          Priority[sabona]++;
          updatePriority(sabona);
          shiftQueueLeft2();
          flag2=false;
        }
    }
    else{
        flag2=false;
        z2=0;
    }
    
}
   }
   else{
    if(readyQueueSize3!=0){
        if(readyQueueSize3!=0&&z3<4&&(flag3==true||(!flag2)&&(!flag4))){
            int lulu=ReaduQueue3[0];
            interpretInstruction(ReaduQueue3[0],memory[pcperpid[ReaduQueue3[0]]]);
            printQueueStatus3();
            int aymanoski=ReaduQueue3[0];
            if(aymanoski==lulu){
            if(checker3(ReaduQueue3[0])){
              z3=0;
              flag3=false;
            }else{
            z3++;
            flag3=true;
            }
            if(z3==4){
              z3=0;
              int sabona=ReaduQueue3[0];
              addToReadyQueue4(sabona);
              Priority[sabona]++;
              updatePriority(sabona);
              shiftQueueLeft3();
              flag3=false;
            }
        }
        else{
            z3=0;
            flag3=false;
        }
    }
    }
    else{
        if(readyQueueSize4!=0&&z4<8&&(flag4==true||(!flag2)&&(!flag3))){
            int anbar1=ReaduQueue4[0];
            interpretInstruction(ReaduQueue4[0],memory[pcperpid[ReaduQueue4[0]]]);
            int anbar2=ReaduQueue4[0];
            printQueueStatus4();
            if(anbar1==anbar2){
            if(flag==true){
                z4=0;
            }
            if(checker4(ReaduQueue4[0])){
              z4=0;
              flag4=false;
            }else{
            z4++;
            flag4=true;
            if(z4==8){
                flag4=false;
                int amrhaitham=ReaduQueue4[0];
                shiftQueueLeft4();
                addToReadyQueue4(amrhaitham);
                z4=0;
            }
            }
        }
        else{
            z4=0;
            flag4=false;
        }

        }
        
}
}
 }
 debugMemory();
 flag=false;
 globalClock++;
}    
       
}
void update_running_process_label() {
    if (pidshaft == -1 || amrohaith) {
        gtk_label_set_text(GTK_LABEL(runningProcessLabel), "Running Process: None");
    } else {
        gchar *label_text = g_strdup_printf("Running Process: PID %d%s", pidshaft, Abooz);
        gtk_label_set_text(GTK_LABEL(runningProcessLabel), label_text);
        g_free(label_text);
    }
}
void update_current_instruction_label() {
    if (amrohaith || pidshaft == -1) {
        gtk_label_set_text(GTK_LABEL(currentInstructionLabel), "Current Instruction: None");
    } else {
        gchar *instruction_text = g_strdup_printf("Current Instruction: %s", Abooz);
        gtk_label_set_text(GTK_LABEL(currentInstructionLabel), instruction_text);
        g_free(instruction_text);
    }
}
// Function to run a single cycle of the FCFS scheduler
// Returns true if there are still processes to run, false if all processes completed
bool fcfsCycle(char** processes, int* arrivalTimes, int processCount) {
    static int i = 0;          // Tracks which process to load next
    static bool initialized = false;
    
    // Initialize if first call
    if (!initialized) {
        i = 0;
        initialized = true;
    }
    if (processes == NULL || arrivalTimes == NULL || processCount == 0) {
        i = 0;
        initialized = false;
        return false;
    }
    // Load any processes that arrive at current clock time
    for (int k = i; k < processCount; k++) {
        if (globalClock == arrivalTimes[k]) {
            loadProgram(processes[k]);
            addToReadyQueue(k + 1);  // Adding PID to ready queue
            i++;
        } else {
            break;
        }
    }
    
    // Execute one instruction for the current process
    if (readyQueueSize != 0) {
        changeToRunning(ReaduQueue[0]);
        sprintf(Abooz, " %s", memory[pcperpid[ReaduQueue[0]]]);
        amrohaith=false;
        pidshaft=ReaduQueue[0];
         update_running_process_label();
         update_current_instruction_label();
        interpretInstruction(ReaduQueue[0], memory[pcperpid[ReaduQueue[0]]]);
        checker(ReaduQueue[0]);  // Checks if process is done and removes if needed
    }
    else{   //edit 2 the else
        pidshaft=-1;
        amrohaith=true;
        update_running_process_label();
        update_current_instruction_label();
    }
    // Increment global clock
    globalClock++;
    if (i == processCount) {
        tutankhamon = true;
        for (int pid = 1; pid <= processCount; pid++) {
            if (strcmp(memory[State[pid]], "State: Terminated") != 0) {
                tutankhamon = false;
                break;
            }
        }
    } else {
        tutankhamon = false;
    }
    printf("this is tutankhamon%s\n",tutankhamon?"true":"false");
    return tutankhamon;
}

// Function to run a single cycle of the Round Robin scheduler
// Returns true if there are still processes to run, false if all processes completed
bool roundRobinCycle(char** processes, int* arrivalTimes, int processCount) {
    static int i = 0;          // Tracks which process to load next
    static int z = 0;          // Tracks current quantum usage
    static bool initialized = false;
    
    // Initialize if first call
    if (!initialized) {
        i = 0;
        z = 0;
        initialized = true;
    }
    if (processes == NULL || arrivalTimes == NULL || processCount == 0) {
        i = 0;
        z = 0;
        initialized = false;
        return false;
    }
    
    // Load any processes that arrive at current clock time
    for (int k = i; k < processCount; k++) {
        if (globalClock == arrivalTimes[k]) {
            loadProgram(processes[k]);
            addToReadyQueue(k + 1);
            i++;
        } else {
            break;
        }
    }
    
    // Execute one instruction for current process if there's any in the queue
    if (readyQueueSize != 0) {
        int currentPid = ReaduQueue[0];
        sprintf(Abooz, " %s", memory[pcperpid[ReaduQueue[0]]]);
        amrohaith=false;
        pidshaft=ReaduQueue[0];
         update_running_process_label();
         update_current_instruction_label();

        // Execute the instruction
        interpretInstruction(currentPid, memory[pcperpid[currentPid]]);
        
        // Check if the process is still in the queue (might have been terminated by checker)
        int stillInQueue = 0;
        for (int q = 0; q < readyQueueSize; q++) {
            if (ReaduQueue[q] == currentPid) {
                stillInQueue = 1;
                break;
            }
        }
        
        if (stillInQueue) {
            if (checker(currentPid)) {
                // Process terminated, reset quantum counter
                z = 0;
            } else {
                // Process still running
                z++;
                changeToRunning(currentPid);
                
                // Check if quantum expired
                if (z == quantum) {
                    z = 0;
                    changeToReady(currentPid);
                    shiftQueueLeft();
                    addToReadyQueue(currentPid);
                }
            }
        } else {
            // Process was removed from queue, reset quantum counter
            z = 0;
        }
    }
    else{
        pidshaft=-1;
        amrohaith=true;
        update_running_process_label();
        update_current_instruction_label();
    }
    
    // Increment global clock
    globalClock++;
    
    // Return true if there are still processes in the queue or processes that haven't arrived yet
    if (i == processCount) {
        tutankhamon = true;
        for (int pid = 1; pid <= processCount; pid++) {
            if (strcmp(memory[State[pid]], "State: Terminated") != 0) {
                tutankhamon = false;
                break;
            }
        }
    } else {
        tutankhamon = false;
    }
    printf("this is tutankhamon%s\n",tutankhamon?"true":"false");
    return tutankhamon;
}

// Function to run a single cycle of the MLFQ scheduler
// Returns true if there are still processes to run, false if all processes completed
bool mlfqCycle(char** processes, int* arrivalTimes, int processCount) {
    static int i = 0;              // Tracks which process to load next
    // static int z2 = 0, z3 = 0, z4 = 0;  // Quantum counters for each queue
    static bool flag2 = false, flag3 = false, flag4 = false;  // Execution flags
    static bool initialized = false;
    
    // Initialize if first call
    // if (!initialized) {
    //     i = 0;
    //     z2 = z3 = z4 = 0;
    //     flag2 = flag3 = flag4 = false;
    //     initialized = true;
    // }
    if (processes == NULL || arrivalTimes == NULL || processCount == 0) {
        i = 0;
        z2 = z3 = z4 = 0;
        flag2 = flag3 = flag4 = false;
        initialized = false;
        return false;
    }
    // Load any processes that arrive at current clock time
    for (int k = i; k < processCount; k++) {
        if (globalClock == arrivalTimes[k]) {
            loadProgram(processes[k]);
            addToReadyQueue(k + 1);
            i++;
        } else {
            break;
        }
    }
    
    // First priority queue execution
    if (readyQueueSize != 0 && (!flag2) && (!flag3) && (!flag4)) {
        int currentPid = ReaduQueue[0];
        sprintf(Abooz, " %s", memory[pcperpid[ReaduQueue[0]]]);
        amrohaith=false;
        pidshaft=ReaduQueue[0];
         update_running_process_label();
         update_current_instruction_label();
        interpretInstruction(currentPid, memory[pcperpid[currentPid]]);
        
        // Check if the process is still in the queue
        int stillInQueue = 0;
        for (int q = 0; q < readyQueueSize; q++) {
            if (ReaduQueue[q] == currentPid) {
                stillInQueue = 1;
                break;
            }
        }
        
        if (stillInQueue && !checker(currentPid)) {
            // Move to second queue
            addToReadyQueue2(currentPid);
            Priority[currentPid]++;
            updatePriority(currentPid);
            shiftQueueLeft();
        }
    }
    // Second priority queue execution
    else if (readyQueueSize2 != 0 && (flag2 == true || (!flag3) && (!flag4))) {
        int currentPid = ReaduQueue2[0];
        sprintf(Abooz, " %s", memory[pcperpid[ReaduQueue2[0]]]);
        amrohaith=false;
        pidshaft=ReaduQueue2[0];
         update_running_process_label();
         update_current_instruction_label();
        interpretInstruction(currentPid, memory[pcperpid[currentPid]]);
        
        // Check if the process is still in the queue
        int stillInQueue = 0;
        for (int q = 0; q < readyQueueSize2; q++) {
            if (ReaduQueue2[q] == currentPid) {
                stillInQueue = 1;
                break;
            }
        }
        
        if (stillInQueue) {
            if (checker2(currentPid)) {
                z2 = 0;
                flag2 = false;
            } else {
                z2++;
                flag2 = true;
                
                if (z2 == 2) {  // Quantum for queue 2 is 2
                    z2 = 0;
                    addToReadyQueue3(currentPid);
                    Priority[currentPid]++;
                    updatePriority(currentPid);
                    shiftQueueLeft2();
                    flag2 = false;
                }
            }
        } else {
            flag2 = false;
            z2 = 0;
        }
    }
    // Third priority queue execution
    else if (readyQueueSize3 != 0 && (flag3 == true || (!flag2) && (!flag4))) {
        int currentPid = ReaduQueue3[0];
        sprintf(Abooz, " %s", memory[pcperpid[ReaduQueue3[0]]]);
        amrohaith=false;
        pidshaft=ReaduQueue3[0];
         update_running_process_label();
         update_current_instruction_label();
        interpretInstruction(currentPid, memory[pcperpid[currentPid]]);
        
        // Check if the process is still in the queue
        int stillInQueue = 0;
        for (int q = 0; q < readyQueueSize3; q++) {
            if (ReaduQueue3[q] == currentPid) {
                stillInQueue = 1;
                break;
            }
        }
        
        if (stillInQueue) {
            if (checker3(currentPid)) {
                z3 = 0;
                flag3 = false;
            } else {
                z3++;
                flag3 = true;
                
                if (z3 == 4) {  // Quantum for queue 3 is 4
                    z3 = 0;
                    addToReadyQueue4(currentPid);
                    Priority[currentPid]++;
                    updatePriority(currentPid);
                    shiftQueueLeft3();
                    flag3 = false;
                }
            }
        } else {
            z3 = 0;
            flag3 = false;
        }
    }
    // Fourth priority queue execution
    else if (readyQueueSize4 != 0 && (flag4 == true || (!flag2) && (!flag3))) {
        int currentPid = ReaduQueue4[0];
        interpretInstruction(currentPid, memory[pcperpid[currentPid]]);
        
        // Check if the process is still in the queue
        int stillInQueue = 0;
        for (int q = 0; q < readyQueueSize4; q++) {
            if (ReaduQueue4[q] == currentPid) {
                stillInQueue = 1;
                break;
            }
        }
        
        if (stillInQueue) {
            if (checker4(currentPid)) {
                z4 = 0;
                flag4 = false;
            } else {
                z4++;
                flag4 = true;
                
                if (z4 == 8) {  // Quantum for queue 4 is 8
                    flag4 = false;
                    int rotatedPid = ReaduQueue4[0];
                    shiftQueueLeft4();
                    addToReadyQueue4(rotatedPid);
                    z4 = 0;
                }
            }
        } else {
            z4 = 0;
            flag4 = false;
        }
    }
    else{
        pidshaft=-1;
        amrohaith=true;
        update_running_process_label();
        update_current_instruction_label();
    }
    
    // Increment global clock
    globalClock++;
    
    if (i == processCount) {
        tutankhamon = true;
        for (int pid = 1; pid <= processCount; pid++) {
            if (strcmp(memory[State[pid]], "State: Terminated") != 0) {
                tutankhamon = false;
                break;
            }
        }
    } else {
        tutankhamon = false;
    }
    printf("this is tutankhamon%s\n",tutankhamon?"true":"false");
    return tutankhamon;
}

// UNIVERSAL SCHEDULER RUNNER
// Runs the specified scheduler for a given number of cycles
// Algorithm: 1 = FCFS, 2 = Round Robin, 3 = MLFQ
// Returns true if there are still processes to run, false if all processes completed
bool runScheduler(int algorithm, char** processes, int* arrivalTimes, int processCount, int cycles) {
    bool stillRunning = true;
    
    for (int c = 0; c < cycles && stillRunning; c++) {
        switch (algorithm) {
            case 1:
                stillRunning = fcfsCycle(processes, arrivalTimes, processCount);
                break;
            case 2:
                stillRunning = roundRobinCycle(processes, arrivalTimes, processCount);
                break;
            case 3:
                stillRunning = mlfqCycle(processes, arrivalTimes, processCount);
                break;
            default:
                printf("Unknown scheduling algorithm: %d\n", algorithm);
                return false;
        }
        
        // Print debug info after each cycle
        printf("\n--- Clock: %d, Algorithm: %d ---\n", globalClock, algorithm);
        debugMemory();
    }
    
    return stillRunning;
}

// Reset all scheduler state variables
void resetSchedulers() {
    // Reset static variables by calling each scheduler with a special flag
    globalClock = 0;
    
    // Clear all queues
    readyQueueSize = 0;
    readyQueueSize2 = 0;
    readyQueueSize3 = 0;
    readyQueueSize4 = 0;
    blockedQueueSize = 0;
    
    // Reset mutex data
    userInput.locked = false;
    userInput.ownerID = -1;
    userInput.blockedCount = 0;
    
    userOutput.locked = false;
    userOutput.ownerID = -1;
    userOutput.blockedCount = 0;
    
    fileAccess.locked = false;
    fileAccess.ownerID = -1;
    fileAccess.blockedCount = 0;
    
    // Reset memory index and PID counter
    memoryIndex = 0;
    nextPid = 1;
    
    // Reset variables array
    varCount = 0;
    
    // You might need to clear memory array
    for (int i = 0; i < MEMORY_SIZE; i++) {
        if (memory[i] != NULL) {
            memory[i] = NULL;
        }
        pcperpid[i] = 0;
        endperpid[i] = 0;
        firstVar[i] = 0;
        State[i] = 0;
        Priority[i] = 0;
    }
}

// Example modified main function to demonstrate usage



// Function to append text to a text buffer
void append_to_buffer(GtkTextBuffer *buffer, const gchar *text) {
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, text, -1);
}

static void on_arrival_time_entered(GtkDialog *dialog, gint response, gpointer user_data) {
    if (response == GTK_RESPONSE_OK) {
        GtkEntry *entry = GTK_ENTRY(user_data);
        const gchar *time_text = gtk_entry_get_text(entry);
        int arrival_time = atoi(time_text);
        
        // Get the filename from the dialog's user data
        gpointer *data = (gpointer *)g_object_get_data(G_OBJECT(dialog), "file_data");
        if (data == NULL) {
            gtk_widget_destroy(GTK_WIDGET(dialog));
            return;
        }
        
        gchar *filename = data[0];
        gchar *basename = data[1];
        
        if (filename == NULL || basename == NULL) {
            g_free(data);
            gtk_widget_destroy(GTK_WIDGET(dialog));
            return;
        }
        
        // Reallocate arrays if needed
        if (processCount >= maxProcesses) {
            maxProcesses *= 2;
            processNames = g_realloc(processNames, maxProcesses * sizeof(char *));
            arrivalTimes = g_realloc(arrivalTimes, maxProcesses * sizeof(int));
        }
        
        // Store the process information
        processNames[processCount] = g_strdup(filename);
        arrivalTimes[processCount] = arrival_time;
        processCount++;
        
        // Try to open and read the file
        FILE *file = fopen(filename, "r");
        if (file) {
            // Clear the process list
            gtk_text_buffer_set_text(processBuffer, "", -1);
            
            char buffer[1024];
            while (fgets(buffer, sizeof(buffer), file)) {
                // Append each line to the process list
                GtkTextIter end;
                gtk_text_buffer_get_end_iter(processBuffer, &end);
                gtk_text_buffer_insert(processBuffer, &end, buffer, -1);
            }
            fclose(file);
            
            // Log the success message
            GtkTextIter end;
            gtk_text_buffer_get_end_iter(logBuffer, &end);
            gchar *message = g_strdup_printf("%s (Arrival: %d) has processed successfully\n", 
                                           basename, arrival_time);
            gtk_text_buffer_insert(logBuffer, &end, message, -1);
            g_free(message);
            
            // Scroll to end of log
            gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
        } else {
            // Show error if file couldn't be opened
            GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                        GTK_DIALOG_DESTROY_WITH_PARENT,
                        GTK_MESSAGE_ERROR,
                        GTK_BUTTONS_CLOSE,
                        "Failed to open file: %s",
                        basename);
            gtk_dialog_run(GTK_DIALOG(error_dialog));
            gtk_widget_destroy(error_dialog);
            
            // Remove the failed process from our arrays
            processCount--;
        }
        
        // Note: Don't free these here as they're now stored in processNames
        // The dialog's destroy handler will free 'data' itself
    }
    gtk_widget_destroy(GTK_WIDGET(dialog));
}
//suppppppppppppppp
void sortProcessesByArrival(char** processes, int* arrivalTimes, int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (arrivalTimes[i] > arrivalTimes[j]) {
                // Swap arrival times
                int tempTime = arrivalTimes[i];
                arrivalTimes[i] = arrivalTimes[j];
                arrivalTimes[j] = tempTime;

                // Swap corresponding process names
                char* tempProcess = processes[i];
                processes[i] = processes[j];
                processes[j] = tempProcess;
            }
        }
    }
}

// Function to handle start button click
static void on_start_clicked(GtkButton *button, gpointer user_data) {
    sortProcessesByArrival(processNames, arrivalTimes, processCount);
    gtk_widget_set_sensitive(stepButton, TRUE);
gtk_widget_set_sensitive(autoButton, TRUE);
    // Get selected scheduler
    selected_scheduler = gtk_combo_box_get_active(GTK_COMBO_BOX(schedulerCombo)) + 1;
    
    // Validate quantum for Round Robin
    if (selected_scheduler == 2) { // RR is selected
        const gchar *quantum_text = gtk_entry_get_text(GTK_ENTRY(quantumEntry));
        if (quantum_text == NULL || *quantum_text == '\0') {
            // Show error dialog
            GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                        GTK_DIALOG_DESTROY_WITH_PARENT,
                        GTK_MESSAGE_ERROR,
                        GTK_BUTTONS_OK,
                        "Quantum time is required for Round Robin scheduler");
            gtk_dialog_run(GTK_DIALOG(error_dialog));
            gtk_widget_destroy(error_dialog);
            return;
        }
    }
    
    simulation_running = true;
    
    // Update UI state
    gtk_widget_set_sensitive(startButton, FALSE);
    gtk_widget_set_sensitive(stopButton, TRUE);
    gtk_widget_set_sensitive(addProcessButton, FALSE);
    gtk_widget_set_sensitive(printProcessesButton, FALSE);
    gtk_widget_set_sensitive(schedulerCombo, FALSE); // Disable scheduler selection
    gtk_widget_set_sensitive(quantumEntry, FALSE); // Disable quantum entry
    
    // Log the action with scheduler info
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(logBuffer, &end);
    const gchar *scheduler_name = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(schedulerCombo));
    gchar *message = g_strdup_printf("Simulation started with %s scheduler!\n", scheduler_name);
    gtk_text_buffer_insert(logBuffer, &end, message, -1);
    g_free(message);
    //adedd tom
    const gchar *scheduler_name_display = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(schedulerCombo));

// Create the label text
gchar *running_text = g_strdup_printf("Processes Loaded: %d\nScheduler: %s", processCount, scheduler_name_display);

// Update the runningProcessLabel
gtk_label_set_text(GTK_LABEL(runningProcessLabel), running_text);

// Free allocated memory
g_free(running_text);
//endy
    // For RR, also log the quantum
    if (selected_scheduler == 2) {
        const gchar *quantum_text = gtk_entry_get_text(GTK_ENTRY(quantumEntry));
        message = g_strdup_printf("Quantum time: %s\n", quantum_text);
        gtk_text_buffer_insert(logBuffer, &end, message, -1);
        g_free(message);
    }
    
    // Scroll to end of log
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
}

// Function to handle stop button click
static void on_stop_clicked(GtkButton *button, gpointer user_data) {
    
    gtk_widget_set_sensitive(stepButton, FALSE);
gtk_widget_set_sensitive(autoButton, FALSE);
    simulation_running = false;
    
    // Update UI state
    gtk_widget_set_sensitive(startButton, TRUE);
    gtk_widget_set_sensitive(stopButton, FALSE);
    gtk_widget_set_sensitive(addProcessButton, TRUE);
    gtk_widget_set_sensitive(printProcessesButton, TRUE);
    gtk_widget_set_sensitive(schedulerCombo, TRUE); // Re-enable scheduler selection
    gtk_widget_set_sensitive(quantumEntry, TRUE); // Re-enable quantum entry
    
    // Log the action
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(logBuffer, &end);
    gtk_text_buffer_insert(logBuffer, &end, "Simulation stopped!\n", -1);
    
    // Scroll to end of log
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
}

// Function to print process names and arrival times
static void print_process_list(void) {
    if (processCount == 0) {
        // No processes to display, add message to log
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(logBuffer, &end);
        gtk_text_buffer_insert(logBuffer, &end, "No processes have been added yet.\n", -1);
        return;
    }
    
    // Clear the process buffer first
    gtk_text_buffer_set_text(processBuffer, "", -1);
    
    // Add header to the process list
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(processBuffer, &end);
    gtk_text_buffer_insert(processBuffer, &end, "Process List:\n", -1);
    gtk_text_buffer_insert(processBuffer, &end, "-----------------------------------\n", -1);
    gtk_text_buffer_insert(processBuffer, &end, "Process Name\t\tArrival Time\n", -1);
    gtk_text_buffer_insert(processBuffer, &end, "-----------------------------------\n", -1);
    
    // Add each process to the list
    for (int i = 0; i < processCount; i++) {
        gchar *basename = g_path_get_basename(processNames[i]);
        gchar *process_info = g_strdup_printf("%s\t\t%d\n", basename, arrivalTimes[i]);
        
        gtk_text_buffer_get_end_iter(processBuffer, &end);
        gtk_text_buffer_insert(processBuffer, &end, process_info, -1);
        
        g_free(basename);
        g_free(process_info);
    }
    
    // Also log that we printed the processes
    gtk_text_buffer_get_end_iter(logBuffer, &end);
    gtk_text_buffer_insert(logBuffer, &end, "Printed process list.\n", -1);
    
    // Scroll to end of log
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
}

static void on_file_selected(GtkFileChooserNative *native, gint response, gpointer user_data) {
    if (response == GTK_RESPONSE_ACCEPT) {
        GtkFileChooser *chooser = GTK_FILE_CHOOSER(native);
        gchar *filename = gtk_file_chooser_get_filename(chooser);
        gchar *basename = g_path_get_basename(filename);
        
        // Create dialog to get arrival time
        GtkWidget *dialog = gtk_dialog_new_with_buttons("Enter Arrival Time",
                                                      GTK_WINDOW(window),
                                                      GTK_DIALOG_MODAL,
                                                      "_OK",
                                                      GTK_RESPONSE_OK,
                                                      "_Cancel",
                                                      GTK_RESPONSE_CANCEL,
                                                      NULL);
        
        GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
        GtkWidget *label = gtk_label_new("Enter arrival time for this process:");
        GtkWidget *entry = gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Arrival time");
        
        gtk_box_pack_start(GTK_BOX(content_area), label, FALSE, FALSE, 5);
        gtk_box_pack_start(GTK_BOX(content_area), entry, FALSE, FALSE, 5);
        
        // Store filename and basename to pass to the response handler
        gpointer *data = g_new(gpointer, 2);
        data[0] = g_strdup(filename);
        data[1] = g_strdup(basename);
        
        // This will automatically free the 'data' array when the dialog is destroyed,
        // but not the strings inside it
        g_object_set_data_full(G_OBJECT(dialog), "file_data", data, NULL);
        
        g_signal_connect(dialog, "response", G_CALLBACK(on_arrival_time_entered), entry);
        
        // Free the original filename and basename
        g_free(filename);
        g_free(basename);
        
        gtk_widget_show_all(dialog);
    }
    g_object_unref(native);
}

// Callback for the "Add Process" button
static void on_add_process_clicked(GtkButton *button, gpointer user_data) {
    // Create a file chooser dialog
    GtkFileChooserNative *native = gtk_file_chooser_native_new(
        "Select Process File",
        GTK_WINDOW(window),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Open",
        "_Cancel");
    
    // Set filters to restrict to specific file types
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Process Files");
    gtk_file_filter_add_pattern(filter, "*.proc");
    gtk_file_filter_add_pattern(filter, "*.txt");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(native), filter);
    
    g_signal_connect(native, "response", G_CALLBACK(on_file_selected), NULL);
    gtk_native_dialog_show(GTK_NATIVE_DIALOG(native));
}
// Function to update the ready queue display in the GUI
// Update the ready queue display (for left pane)
void update_ready_queue_display() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(readyQueueList));
    gtk_text_buffer_set_text(buffer, "", -1);
    
    GtkTextIter iter;
    gtk_text_buffer_get_start_iter(buffer, &iter);
    
    gtk_text_buffer_insert(buffer, &iter, "Ready Queues:\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "----------------------------\n", -1);
    
    // Display High Priority Queue
    gtk_text_buffer_insert(buffer, &iter, "Ready Queue 1: [", -1);
    if (readyQueueSize > 0) {
        for (int i = 0; i < readyQueueSize; i++) {
            char item[50];
            if (i < readyQueueSize - 1) {
                snprintf(item, sizeof(item), "%d, ", ReaduQueue[i]);
            } else {
                snprintf(item, sizeof(item), "%d", ReaduQueue[i]);
            }
            gtk_text_buffer_insert(buffer, &iter, item, -1);
        }
    }
    gtk_text_buffer_insert(buffer, &iter, "]\n", -1);
    
    // Display process details for High Priority Queue
    if (readyQueueSize > 0) {
        gtk_text_buffer_insert(buffer, &iter, "Process Details:\n", -1);
        for (int i = 0; i < readyQueueSize; i++) {
            int pid = ReaduQueue[i];
            char line[100];
            snprintf(line, sizeof(line), "  PID: %d, Priority: %d\n", pid, Priority[pid]);
            gtk_text_buffer_insert(buffer, &iter, line, -1);
        }
    }
    
    // Display Medium-High Priority Queue
    gtk_text_buffer_insert(buffer, &iter, "\nReady Queue 2: [", -1);
    if (readyQueueSize2 > 0) {
        for (int i = 0; i < readyQueueSize2; i++) {
            char item[50];
            if (i < readyQueueSize2 - 1) {
                snprintf(item, sizeof(item), "%d, ", ReaduQueue2[i]);
            } else {
                snprintf(item, sizeof(item), "%d", ReaduQueue2[i]);
            }
            gtk_text_buffer_insert(buffer, &iter, item, -1);
        }
    }
    gtk_text_buffer_insert(buffer, &iter, "]\n", -1);
    
    // Display process details for Medium-High Priority Queue
    if (readyQueueSize2 > 0) {
        gtk_text_buffer_insert(buffer, &iter, "Process Details:\n", -1);
        for (int i = 0; i < readyQueueSize2; i++) {
            int pid = ReaduQueue2[i];
            char line[100];
            snprintf(line, sizeof(line), "  PID: %d, Priority: %d\n", pid, Priority[pid]);
            gtk_text_buffer_insert(buffer, &iter, line, -1);
        }
    }
    
    // Display Medium-Low Priority Queue
    gtk_text_buffer_insert(buffer, &iter, "\nReady Queue 3: [", -1);
    if (readyQueueSize3 > 0) {
        for (int i = 0; i < readyQueueSize3; i++) {
            char item[50];
            if (i < readyQueueSize3 - 1) {
                snprintf(item, sizeof(item), "%d, ", ReaduQueue3[i]);
            } else {
                snprintf(item, sizeof(item), "%d", ReaduQueue3[i]);
            }
            gtk_text_buffer_insert(buffer, &iter, item, -1);
        }
    }
    gtk_text_buffer_insert(buffer, &iter, "]\n", -1);
    
    // Display process details for Medium-Low Priority Queue
    if (readyQueueSize3 > 0) {
        gtk_text_buffer_insert(buffer, &iter, "Process Details:\n", -1);
        for (int i = 0; i < readyQueueSize3; i++) {
            int pid = ReaduQueue3[i];
            char line[100];
            snprintf(line, sizeof(line), "  PID: %d, Priority: %d\n", pid, Priority[pid]);
            gtk_text_buffer_insert(buffer, &iter, line, -1);
        }
    }
    
    // Display Low Priority Queue
    gtk_text_buffer_insert(buffer, &iter, "\nReady Queue 4 : [", -1);
    if (readyQueueSize4 > 0) {
        for (int i = 0; i < readyQueueSize4; i++) {
            char item[50];
            if (i < readyQueueSize4 - 1) {
                snprintf(item, sizeof(item), "%d, ", ReaduQueue4[i]);
            } else {
                snprintf(item, sizeof(item), "%d", ReaduQueue4[i]);
            }
            gtk_text_buffer_insert(buffer, &iter, item, -1);
        }
    }
    gtk_text_buffer_insert(buffer, &iter, "]\n", -1);
    
    // Display process details for Low Priority Queue
    if (readyQueueSize4 > 0) {
        gtk_text_buffer_insert(buffer, &iter, "Process Details:\n", -1);
        for (int i = 0; i < readyQueueSize4; i++) {
            int pid = ReaduQueue4[i];
            char line[100];
            snprintf(line, sizeof(line), "  PID: %d, Priority: %d\n", pid, Priority[pid]);
            gtk_text_buffer_insert(buffer, &iter, line, -1);
        }
    }
    
    // Message if all queues are empty
    if (readyQueueSize == 0 && readyQueueSize2 == 0 && 
        readyQueueSize3 == 0 && readyQueueSize4 == 0) {
        gtk_text_buffer_insert(buffer, &iter, "\nAll queues are empty\n", -1);
    }
}

// Update the blocked queue display (for left pane)
void update_blocked_queue_display() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(blockedQueueList));
    gtk_text_buffer_set_text(buffer, "", -1);
    
    GtkTextIter iter;
    gtk_text_buffer_get_start_iter(buffer, &iter);
    
    gtk_text_buffer_insert(buffer, &iter, "Blocked Processes:\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "----------------------------\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "PID  | Priority\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "----------------------------\n", -1);
    
    if (blockedQueueSize > 0) {
        for (int i = 0; i < blockedQueueSize; i++) {
            int pid = BlockedGenral[i];
            char line[50];
            snprintf(line, sizeof(line), "%-4d | %d\n", pid, Priority[pid]);
            gtk_text_buffer_insert(buffer, &iter, line, -1);
        }
    } else {
        gtk_text_buffer_insert(buffer, &iter, "No blocked processes\n", -1);
    }
}

// Update the mutex status display (for right pane)
void display_mutex(GtkTextBuffer *buffer, GtkTextIter *iter, const char* name, Mutex* mutex) {
    char line[256];
    const char* status = mutex->locked ? "LOCKED" : "UNLOCKED";
    const char* owner = mutex->locked ? g_strdup_printf("%d", mutex->ownerID) : "N/A";
    
    snprintf(line, sizeof(line), "%-10s | %-8s | %-6s\n", 
            name, status, owner);
    gtk_text_buffer_insert(buffer, iter, line, -1);
    
    if (mutex->locked) {
        g_free((gpointer)owner);
    }
}

void display_blocked(GtkTextBuffer *buffer, GtkTextIter *iter, const char* name, Mutex* mutex) {
    if (mutex->blockedCount > 0) {
        char line[256];
        snprintf(line, sizeof(line), "%s: ", name);
        gtk_text_buffer_insert(buffer, iter, line, -1);
        
        for (int i = 0; i < mutex->blockedCount; i++) {
            int pid = mutex->blockedQueue[i];
            snprintf(line, sizeof(line), "%d(P%d) ", pid, Priority[pid]);
            gtk_text_buffer_insert(buffer, iter, line, -1);
        }
        gtk_text_buffer_insert(buffer, iter, "\n", -1);
    }
}

void update_mutex_status_display() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(mutexStatusList));
    gtk_text_buffer_set_text(buffer, "", -1);
    
    GtkTextIter iter;
    gtk_text_buffer_get_start_iter(buffer, &iter);
    
    gtk_text_buffer_insert(buffer, &iter, "Mutex Status:\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "---------------------------------\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "Mutex      | Status   | Owner\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "---------------------------------\n", -1);
    
    // Display each mutex
    display_mutex(buffer, &iter, "userInput", &userInput);
    display_mutex(buffer, &iter, "userOutput", &userOutput);
    display_mutex(buffer, &iter, "fileAccess", &fileAccess);
    
    // Display blocked processes
    gtk_text_buffer_insert(buffer, &iter, "\nBlocked Processes:\n", -1);
    gtk_text_buffer_insert(buffer, &iter, "----------------------------\n", -1);
    
    display_blocked(buffer, &iter, "userInput", &userInput);
    display_blocked(buffer, &iter, "userOutput", &userOutput);
    display_blocked(buffer, &iter, "fileAccess", &fileAccess);
    
    if (userInput.blockedCount == 0 && 
        userOutput.blockedCount == 0 && 
        fileAccess.blockedCount == 0) {
        gtk_text_buffer_insert(buffer, &iter, "No processes blocked on mutexes\n", -1);
    }
}
void update_memory_grid() {
    // Clear existing memory grid children
    GList *children, *iter;
    children = gtk_container_get_children(GTK_CONTAINER(memoryGrid));
    for (iter = children; iter != NULL; iter = g_list_next(iter)) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(children);

    // Configure grid properties
    gtk_grid_set_row_spacing(GTK_GRID(memoryGrid), 2);
    gtk_grid_set_column_spacing(GTK_GRID(memoryGrid), 2);
    
    const int CELL_WIDTH = 150;
    const int CELL_HEIGHT = 30;
    const int TOTAL_ROWS = 60;  // Fixed at 60 rows as requested

    for (int i = 0; i < TOTAL_ROWS; i++) {
        // Create label text - using [01] to [60] format
        char label_text[50];
        if (i < MEMORY_SIZE && memory[i] != NULL) {
            snprintf(label_text, sizeof(label_text), " [ %02d ] %s ", i, memory[i]);
        } else {
            snprintf(label_text, sizeof(label_text), " [ %02d ] Empty ", i);
        }
        
        // Create and configure label (same as original format)
        GtkWidget *label = gtk_label_new(label_text);
        gtk_widget_set_size_request(label, CELL_WIDTH, CELL_HEIGHT);
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        
        // Add border around each cell (same as original)
        GtkWidget *frame = gtk_frame_new(NULL);
        gtk_container_add(GTK_CONTAINER(frame), label);
        
        // Attach to grid - single column (column 0)
        gtk_grid_attach(GTK_GRID(memoryGrid), frame, 0, i, 1, 1);
    }
    
    // Show all new widgets
    gtk_widget_show_all(memoryGrid);
}
void update_clock_display() {
    // Create a formatted string with the current clock cycle
    char clock_text[50];
    snprintf(clock_text, sizeof(clock_text), "Clock Cycle: %d", globalClock);
    
    // Update the label text
    gtk_label_set_text(GTK_LABEL(clockLabel), clock_text);
}
static void on_step_clicked(GtkButton *button, gpointer user_data) {
    
        // Get selected scheduler
        selected_scheduler = gtk_combo_box_get_active(GTK_COMBO_BOX(schedulerCombo)) + 1;
        
        // For Round Robin, validate quantum
        if (selected_scheduler == 2) { // RR is selected
            const gchar *quantum_text = gtk_entry_get_text(GTK_ENTRY(quantumEntry));
            if (quantum_text == NULL || *quantum_text == '\0') {
                GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                            GTK_DIALOG_DESTROY_WITH_PARENT,
                            GTK_MESSAGE_ERROR,
                            GTK_BUTTONS_OK,
                            "Quantum time is required for Round Robin scheduler");
                gtk_dialog_run(GTK_DIALOG(error_dialog));
                gtk_widget_destroy(error_dialog);
                return;
            }
            quantum = atoi(quantum_text);
        }
        
        
        // Log that we're stepping
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(logBuffer, &end);
        const gchar *scheduler_name = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(schedulerCombo));
        gchar *message = g_strdup_printf("Stepping through %s scheduler...\n", scheduler_name);
        gtk_text_buffer_insert(logBuffer, &end, message, -1);
        g_free(message);
        
        // Run one step of the selected scheduler
        bool still_running = runScheduler(selected_scheduler, processNames, arrivalTimes, processCount, 1);
        printf("there is an error");
        // Update all displays
        update_clock_display();
        update_ready_queue_display();
        update_blocked_queue_display();
        update_mutex_status_display();
        update_memory_grid();
        update_running_process_label();
        
        // Find running process
        int running_pid = -1;
        if(!amrohaith){

running_pid=pidshaft;
        }
// Prepare combined text
const gchar *scheduler_name_display = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(schedulerCombo));
gchar *running_text;

if (running_pid != -1) {
    running_text = g_strdup_printf(
        "Processes Loaded: %d\nScheduler: %s\nRunning Process: %d", 
        processCount, scheduler_name_display, running_pid
    );
} else {
    running_text = g_strdup_printf(
        "Processes Loaded: %d\nScheduler: %s\nRunning Process: None", 
        processCount, scheduler_name_display
    );
}

// Update the label
gtk_label_set_text(GTK_LABEL(runningProcessLabel), running_text);
g_free(running_text);

        
        // Scroll log to end
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
    
}
static gboolean auto_step(gpointer user_data) {
    // Check if simulation should stop (either by tutankhamon or stop button)
    if (tutankhamon || !simulation_running) {
        // Log the stop reason
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(logBuffer, &end);
        if (tutankhamon) {
            gtk_text_buffer_insert(logBuffer, &end, "Auto-stepping completed - all processes finished!\n", -1);
            tutankhamon=false;
        } else {
            gtk_text_buffer_insert(logBuffer, &end, "Auto-stepping stopped by user!\n", -1);
        }
        
        // Scroll to end of log
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(logTextView), &end, 0.0, FALSE, 0.0, 0.0);
        
        return G_SOURCE_REMOVE; // Stop the timer
    }
    
    // Run one scheduler step
    bool still_running = runScheduler(selected_scheduler, processNames, arrivalTimes, processCount, 1);
    
    // Update all displays
    update_clock_display();
    update_ready_queue_display();
    update_blocked_queue_display();
    update_mutex_status_display();
    update_memory_grid();
    
    // Update running process label
    int running_pid = -1;
    if(!amrohaith){
        running_pid = pidshaft;
    }
    
    const gchar *scheduler_name_display = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(schedulerCombo));
    gchar *running_text;
    
    if (running_pid != -1) {
        running_text = g_strdup_printf(
            "Processes Loaded: %d\nScheduler: %s\nRunning Process: %d", 
            processCount, scheduler_name_display, running_pid
        );
    } else {
        running_text = g_strdup_printf(
            "Processes Loaded: %d\nScheduler: %s\nRunning Process: None", 
            processCount, scheduler_name_display
        );
    }
    
    gtk_label_set_text(GTK_LABEL(runningProcessLabel), running_text);
    g_free(running_text);
    
    // Force GUI update before next step
    while (gtk_events_pending()) {
        gtk_main_iteration();
    }
    
    return G_SOURCE_CONTINUE; // Keep the timer running
}

static void on_auto_clicked(GtkButton *button, gpointer user_data) {
    // Get selected scheduler and validate quantum
    selected_scheduler = gtk_combo_box_get_active(GTK_COMBO_BOX(schedulerCombo)) + 1;
    
    if (selected_scheduler == 2) { // RR is selected
        const gchar *quantum_text = gtk_entry_get_text(GTK_ENTRY(quantumEntry));
        if (quantum_text == NULL || *quantum_text == '\0') {
            GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                        GTK_DIALOG_DESTROY_WITH_PARENT,
                        GTK_MESSAGE_ERROR,
                        GTK_BUTTONS_OK,
                        "Quantum time is required for Round Robin scheduler");
            gtk_dialog_run(GTK_DIALOG(error_dialog));
            gtk_widget_destroy(error_dialog);
            return;
        }
        quantum = atoi(quantum_text);
    }
    
    // Log the start
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(logBuffer, &end);
    const gchar *scheduler_name = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(schedulerCombo));
    gchar *message = g_strdup_printf("Auto-stepping through %s scheduler...\n", scheduler_name);
    gtk_text_buffer_insert(logBuffer, &end, message, -1);
    g_free(message);
    
    // Start the auto-step process with 100ms interval (adjust as needed)
    g_timeout_add(700, auto_step, NULL);
    
    // Enable the stop button
    gtk_widget_set_sensitive(stopButton, TRUE);
}
void append_to_log(const char *message) {
    GtkTextIter iter;
    char timestamp[64];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    
    strftime(timestamp, sizeof(timestamp), "[%H:%M:%S] ", tm_info);
    
    gtk_text_buffer_get_end_iter(logBuffer, &iter);
    gtk_text_buffer_insert(logBuffer, &iter, timestamp, -1);
    gtk_text_buffer_insert(logBuffer, &iter, message, -1);
    gtk_text_buffer_insert(logBuffer, &iter, "\n", -1);
    
    // Auto-scroll to the end
    GtkTextMark *mark = gtk_text_buffer_create_mark(logBuffer, NULL, &iter, FALSE);
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(logTextView), mark, 0.0, TRUE, 0.0, 1.0);
    gtk_text_buffer_delete_mark(logBuffer, mark);
}
void reset_fcfs_cycle() {
    // This will force the static variables in fcfsCycle to reinitialize
    bool dummy = fcfsCycle(NULL, NULL, 0); // Passing NULL will make it reinitialize
}

void reset_rr_cycle() {
    // This will force the static variables in roundRobinCycle to reinitialize
    bool dummy = roundRobinCycle(NULL, NULL, 0); // Passing NULL will make it reinitialize
}

void reset_mlfq_cycle() {
    // This will force the static variables in mlfqCycle to reinitialize
    bool dummy = mlfqCycle(NULL, NULL, 0); // Passing NULL will make it reinitialize
}
void on_reset_clicked(GtkWidget *widget, gpointer data) {
    // Reset all scheduler state variables
    resetSchedulers();
    reset_fcfs_cycle();
    reset_rr_cycle();
    reset_mlfq_cycle();
    // Clear the memory array
    for (int i = 0; i < MEMORY_SIZE; i++) {
        if (memory[i] != NULL) {
            free(memory[i]);
            memory[i] = NULL;
        }
    }
    
    // Clear process-related arrays
    if (processNames != NULL) {
        for (int i = 0; i < processCount; i++) {
            if (processNames[i] != NULL) {
                g_free(processNames[i]);
                processNames[i] = NULL;
            }
        }
        g_free(processNames);
        processNames = NULL;
    }
    
    if (arrivalTimes != NULL) {
        g_free(arrivalTimes);
        arrivalTimes = NULL;
    }
    
    // Reset all queue arrays
    memset(ReaduQueue, 0, sizeof(ReaduQueue));
    memset(ReaduQueue2, 0, sizeof(ReaduQueue2));
    memset(ReaduQueue3, 0, sizeof(ReaduQueue3));
    memset(ReaduQueue4, 0, sizeof(ReaduQueue4));
    memset(BlockedGenral, 0, sizeof(BlockedGenral));
    
    // Reset PCB arrays
    memset(pcperpid, 0, sizeof(pcperpid));
    memset(endperpid, 0, sizeof(endperpid));
    memset(firstVar, 0, sizeof(firstVar));
    memset(State, 0, sizeof(State));
    memset(Priority, 0, sizeof(Priority));
    
    // Reset global variables
    memoryIndex = 0;
    nextPid = 1;
    processCount = 0;
    globalClock = 0;
    readyQueueSize = 0;
    readyQueueSize2 = 0;
    readyQueueSize3 = 0;
    readyQueueSize4 = 0;
    blockedQueueSize = 0;
    
    // Reinitialize process arrays
    maxProcesses = 10;
    processNames = g_malloc(maxProcesses * sizeof(char *));
    arrivalTimes = g_malloc(maxProcesses * sizeof(int));
    
    // Clear the text buffers
    if (processBuffer != NULL) {
        gtk_text_buffer_set_text(processBuffer, "", -1);
    }
    
    if (logBuffer != NULL) {
        gtk_text_buffer_set_text(logBuffer, "", -1);
    }
    
    // Reset UI elements
    gtk_label_set_text(GTK_LABEL(clockLabel), "Clock Cycle: 0");
    gtk_label_set_text(GTK_LABEL(runningProcessLabel), "Running Process: None");
    
    // Clear text views
    GtkTextBuffer *readyBuffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(readyQueueList));
    gtk_text_buffer_set_text(readyBuffer, "", -1);
    
    GtkTextBuffer *blockedBuffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(blockedQueueList));
    gtk_text_buffer_set_text(blockedBuffer, "", -1);
    
    GtkTextBuffer *mutexBuffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(mutexStatusList));
    gtk_text_buffer_set_text(mutexBuffer, "", -1);
    
    // Reset memory display
    update_memory_grid();
    
    // Log the reset action
    append_to_log("System reset performed. All processes and resources cleared.");
}
\

void build_gui() {
    // Initialize GTK
    gtk_init(NULL, NULL);
    
    // Initialize process arrays
    processNames = g_malloc(maxProcesses * sizeof(char *));
    arrivalTimes = g_malloc(maxProcesses * sizeof(int));
    processCount = 0;
    
    // Create main window
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "OS Scheduler Simulator");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 800);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    // Main vertical container
    GtkWidget *mainBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), mainBox);

    // ==================== CONTROL PANEL SECTION ====================
    GtkWidget *controlFrame = gtk_frame_new("System Control Panel");
    gtk_box_pack_start(GTK_BOX(mainBox), controlFrame, FALSE, FALSE, 5);
    
    GtkWidget *controlBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_container_add(GTK_CONTAINER(controlFrame), controlBox);

    // Scheduler selection dropdown with label
    GtkWidget *schedulerLabel = gtk_label_new("Scheduler Type:");
    gtk_box_pack_start(GTK_BOX(controlBox), schedulerLabel, FALSE, FALSE, 5);
    
    schedulerCombo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(schedulerCombo), "First Come First Serve (FCFS)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(schedulerCombo), "Round Robin (RR)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(schedulerCombo), "Multilevel Feedback Queue (MLFQ)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(schedulerCombo), 0);
    gtk_box_pack_start(GTK_BOX(controlBox), schedulerCombo, FALSE, FALSE, 5);

    // Quantum entry field with label
    GtkWidget *quantumLabel = gtk_label_new("Quantum Value:");
    gtk_box_pack_start(GTK_BOX(controlBox), quantumLabel, FALSE, FALSE, 5);
    
    quantumEntry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(quantumEntry), "Quantum");
    gtk_widget_set_size_request(quantumEntry, 80, -1);
    gtk_box_pack_start(GTK_BOX(controlBox), quantumEntry, FALSE, FALSE, 5);

    // Control buttons
    startButton = gtk_button_new_with_label("Start");
    g_signal_connect(startButton, "clicked", G_CALLBACK(on_start_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(controlBox), startButton, FALSE, FALSE, 5);

    stopButton = gtk_button_new_with_label("Stop");
    g_signal_connect(stopButton, "clicked", G_CALLBACK(on_stop_clicked), NULL);
    gtk_widget_set_sensitive(stopButton, FALSE); // Initially disabled
    gtk_box_pack_start(GTK_BOX(controlBox), stopButton, FALSE, FALSE, 5);

    resetButton = gtk_button_new_with_label("Reset");
    g_signal_connect(resetButton, "clicked", G_CALLBACK(on_reset_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(controlBox), resetButton, FALSE, FALSE, 5);

    stepButton = gtk_button_new_with_label("Step");
    g_signal_connect(stepButton, "clicked", G_CALLBACK(on_step_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(controlBox), stepButton, FALSE, FALSE, 5);
    gtk_widget_set_sensitive(stepButton, FALSE);


    autoButton = gtk_button_new_with_label("Auto");
    g_signal_connect(autoButton, "clicked", G_CALLBACK(on_auto_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(controlBox), autoButton, FALSE, FALSE, 5);
    
gtk_widget_set_sensitive(autoButton, FALSE);

    addProcessButton = gtk_button_new_with_label("Add Process");
    g_signal_connect(addProcessButton, "clicked", G_CALLBACK(on_add_process_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(controlBox), addProcessButton, FALSE, FALSE, 5);
    
    printProcessesButton = gtk_button_new_with_label("Print Processes");
    g_signal_connect(printProcessesButton, "clicked", G_CALLBACK(print_process_list), NULL);
    gtk_box_pack_start(GTK_BOX(controlBox), printProcessesButton, FALSE, FALSE, 5);

    // Info Panel (split into left and right)
    GtkWidget *infoBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(mainBox), infoBox, TRUE, TRUE, 5);

    // ==================== LEFT PANE SECTION ====================
    GtkWidget *leftPane = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(infoBox), leftPane, TRUE, TRUE, 5);

    // Right pane
    GtkWidget *rightPane = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(infoBox), rightPane, TRUE, TRUE, 5);

    // ===== System Status Section =====
    GtkWidget *systemFrame = gtk_frame_new("System Status");
    gtk_box_pack_start(GTK_BOX(leftPane), systemFrame, FALSE, FALSE, 5);
    
    GtkWidget *systemBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(systemFrame), systemBox);
    
    clockLabel = gtk_label_new("Clock Cycle: 0");
    gtk_widget_set_halign(clockLabel, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(systemBox), clockLabel, FALSE, FALSE, 5);
    
    runningProcessLabel = gtk_label_new("Running Process: None");
    gtk_widget_set_halign(runningProcessLabel, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(systemBox), runningProcessLabel, FALSE, FALSE, 5);

    currentInstructionLabel = gtk_label_new("Current Instruction: None");
gtk_container_add(GTK_CONTAINER(systemBox), currentInstructionLabel);

    // ===== Process List Section =====
    GtkWidget *processFrame = gtk_frame_new("Console out");
    gtk_box_pack_start(GTK_BOX(leftPane), processFrame, TRUE, TRUE, 5);
    
    GtkWidget *processScroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(processScroll), 
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    processList = gtk_text_view_new();
    processBuffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(processList));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(processList), FALSE);
    gtk_container_add(GTK_CONTAINER(processScroll), processList);
    gtk_container_add(GTK_CONTAINER(processFrame), processScroll);

    // ===== Ready Queue Section =====
    GtkWidget *readyFrame = gtk_frame_new("Ready Queue");
    gtk_box_pack_start(GTK_BOX(leftPane), readyFrame, TRUE, TRUE, 5);
    
    GtkWidget *readyScroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(readyScroll), 
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    readyQueueList = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(readyQueueList), FALSE);
    gtk_container_add(GTK_CONTAINER(readyScroll), readyQueueList);
    gtk_container_add(GTK_CONTAINER(readyFrame), readyScroll);

    // ===== Blocked Queue Section =====
    GtkWidget *blockedFrame = gtk_frame_new("Blocked Queue");
    gtk_box_pack_start(GTK_BOX(leftPane), blockedFrame, TRUE, TRUE, 5);
    
    GtkWidget *blockedScroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(blockedScroll), 
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    blockedQueueList = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(blockedQueueList), FALSE);
    gtk_container_add(GTK_CONTAINER(blockedScroll), blockedQueueList);
    gtk_container_add(GTK_CONTAINER(blockedFrame), blockedScroll);

    // ==================== RIGHT PANE SECTION ====================
    
    // ===== Mutex Status Section =====
    GtkWidget *mutexFrame = gtk_frame_new("Mutex Status");
    gtk_box_pack_start(GTK_BOX(rightPane), mutexFrame, TRUE, TRUE, 5);
    
    GtkWidget *mutexBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_add(GTK_CONTAINER(mutexFrame), mutexBox);
    
    GtkWidget *mutexHeaderLabel = gtk_label_new("Resource Locks and Wait Queues");
    gtk_widget_set_halign(mutexHeaderLabel, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(mutexBox), mutexHeaderLabel, FALSE, FALSE, 2);
    
    GtkWidget *mutexScroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(mutexScroll), 
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    mutexStatusList = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(mutexStatusList), FALSE);
    gtk_container_add(GTK_CONTAINER(mutexScroll), mutexStatusList);
    gtk_box_pack_start(GTK_BOX(mutexBox), mutexScroll, TRUE, TRUE, 2);

    // ===== Memory Visualization Section =====
    GtkWidget *memoryFrame = gtk_frame_new("Memory Map");
    gtk_box_pack_start(GTK_BOX(rightPane), memoryFrame, TRUE, TRUE, 5);
    
    GtkWidget *memoryBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_add(GTK_CONTAINER(memoryFrame), memoryBox);
    
    GtkWidget *memoryHeaderLabel = gtk_label_new("System Memory Allocation");
    gtk_widget_set_halign(memoryHeaderLabel, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(memoryBox), memoryHeaderLabel, FALSE, FALSE, 2);
    
    // Create a scrolled window for the memory grid
    GtkWidget *memoryScroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(memoryScroll), 
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_ALWAYS);
    gtk_box_pack_start(GTK_BOX(memoryBox), memoryScroll, TRUE, TRUE, 2);
    
    // Create a container for the memory grid
    GtkWidget *memoryContainer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(memoryScroll), memoryContainer);
    
    // Create the memory grid
    memoryGrid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(memoryGrid), 2);
    gtk_grid_set_column_spacing(GTK_GRID(memoryGrid), 2);
    gtk_box_pack_start(GTK_BOX(memoryContainer), memoryGrid, FALSE, FALSE, 0);
    
    // Add memory cells to the grid (can be increased to any number)
    for (int i = 0; i < 60; i++) {
        char label_text[20];
        sprintf(label_text, " [ %d ] Empty ", i + 1);
        GtkWidget *label = gtk_label_new(label_text);
        
        // Set a fixed width for each memory cell
        gtk_widget_set_size_request(label, 150, 30);
        
        // Make label left-aligned
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        
        // Add a border around each cell
        GtkWidget *frame = gtk_frame_new(NULL);
        gtk_container_add(GTK_CONTAINER(frame), label);
        
        // Attach to the grid
        gtk_grid_attach(GTK_GRID(memoryGrid), frame, 0, i, 1, 1);
    }

    // ===== System Log Section =====
    GtkWidget *logFrame = gtk_frame_new("System Log");
    gtk_box_pack_start(GTK_BOX(rightPane), logFrame, TRUE, TRUE, 5);
    
    GtkWidget *logBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_add(GTK_CONTAINER(logFrame), logBox);
    
    GtkWidget *logHeaderLabel = gtk_label_new("Event History and Notifications");
    gtk_widget_set_halign(logHeaderLabel, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(logBox), logHeaderLabel, FALSE, FALSE, 2);
    
    GtkWidget *logScroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(logScroll), 
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    logTextView = gtk_text_view_new();
    logBuffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(logTextView));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(logTextView), FALSE);
    gtk_container_add(GTK_CONTAINER(logScroll), logTextView);
    gtk_box_pack_start(GTK_BOX(logBox), logScroll, TRUE, TRUE, 2);

    // Show all widgets
    gtk_widget_show_all(window);
}

int main(int argc, char *argv[]) {
    build_gui();
    gtk_main();
    
    // Clean up process arrays
    if (processNames != NULL) {
        for (int i = 0; i < processCount; i++) {
            g_free(processNames[i]);
        }
        g_free(processNames);
    }
    
    if (arrivalTimes != NULL) {
        g_free(arrivalTimes);
    }
    
    return 0;
}
