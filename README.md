# OS Simulator

A small operating system in C. It loads programs into a 60-word memory, schedules them with first come first served, Round Robin or a multi-level feedback queue, and synchronises them with three mutexes. One instruction runs per clock tick. A GTK 3 dashboard shows the CPU timeline, every word of memory, the queues and who holds which resource as the simulation steps forward.

It started as the Operating Systems project (CSEN 602) at the German University in Cairo, Spring 2025.

![The dashboard part-way through the course programs under the multi-level feedback queue](docs/dashboard.png)

## Build and run

You need Linux (WSL works) with a C compiler and GTK 3:

```sh
sudo apt install build-essential pkg-config libgtk-3-dev
make
build/os-sim --examples
```

`--examples` loads the three course programs with the arrival times from the assignment (0, 1 and 4). Press **Step** to run one clock tick or **Run** to play it out. When a program asks for input, a dialog asks you for the value.

`make cli` builds only the command-line runner, which needs nothing but a C compiler:

```sh
build/os-sim-cli --scheduler rr --quantum 2 --input 1,5,notes.txt,hello,notes.txt \
    programs/program_1.txt@0 programs/program_2.txt@1 programs/program_3.txt@4
```

It prints a trace of every tick, the programs' output, a timeline and per-process statistics:

```
Clock  Process  Instruction            What happened
    0  P1       semWait userInput      P1 (program_1) arrived and was loaded into words 0-15.
                                        P1 took userInput.
    1  P1       assign a input         P2 (program_2) arrived and was loaded into words 16-31.
                                        P1 set a = 1.
    2  P2       semWait userInput      P2 is blocked: userInput is held by P1.
  ...

Timeline
  11211322112213322333333
  |    |    |    |    |
  0    5    10   15   20

Process  Arrival  First run  Finish  Turnaround  Waiting
P1              0          0      13          13        6
P2              1          2      17          16        9
P3              4          5      23          19       10
Average                                   16.00     8.33
```

Both programs accept `--scheduler fcfs|rr|mlfq`, `--quantum N` (Round Robin), `--input a,b,c` (answers for input requests, in order; the CLI asks on stdin and the GUI shows a dialog once they run out) and `--files DIR` (where `writeFile` and `readFile` work). The GUI also takes `--run N` to start N ticks in and `--screenshot out.png`.

## How it works

### Programs

A program is a text file with one instruction per line. Lines starting with `#` are comments.

| Instruction | Effect |
|---|---|
| `assign x 5` | Sets the variable `x`. The value can be a literal or another variable. |
| `assign x input` | Asks the user for a value. |
| `assign x readFile f` | Reads the file named by the variable `f`. |
| `print x` | Prints a variable. |
| `printFromTo a b` | Prints every number from `a` to `b`. |
| `writeFile f x` | Writes `x` to the file named by `f`. |
| `readFile f` | Prints the contents of the file named by `f`. |
| `semWait r` / `semSignal r` | Takes or releases the mutex `userInput`, `userOutput` or `file`. |

Programs are checked when they are loaded, so a typo is reported with its line number instead of stalling the simulation. File names have to be plain names; a program can't write outside the files folder.

### Memory

Memory has 60 words. When a process arrives it gets one contiguous block, found by first fit:

- 6 words of process control block: state, priority, program counter, process id, and the block's lower and upper bounds;
- one word per instruction;
- 3 words for variables.

The PCB words are kept up to date as the process runs, which is what the dashboard's memory map shows. A finished process's block can be reused. A process that arrives when there is no room waits until a block frees up.

### Scheduling

- **First come, first served:** the process at the head of the ready queue runs until it finishes or blocks.
- **Round Robin:** each process runs for at most one quantum (you choose it), then goes to the back of the queue.
- **Multi-level feedback queue:** four levels with quanta 1, 2, 4 and 8. A process that uses its whole quantum moves down a level; the bottom level is Round Robin. The scheduler always picks from the highest non-empty level, but a process that has started a quantum is not interrupted.

A process that arrives at tick T joins the ready queue ahead of one whose quantum runs out during tick T.

### Mutexes and deadlock

`semWait` on a free mutex takes it. On a held mutex the process blocks and joins that mutex's waiting list. `semSignal` hands the mutex straight to the waiting process with the highest priority (lowest MLFQ level), and to the one that has waited longest among equals.

If every unfinished process is blocked, the simulator reports a deadlock and stops. `programs/deadlock_a.txt` and `programs/deadlock_b.txt` take the same two resources in opposite orders, so with Round Robin and a quantum of 1 they deadlock:

![A deadlock: P1 holds file and waits for userOutput, P2 holds userOutput and waits for file](docs/deadlock.png)

## Milestone 1: real-time thread scheduling

`threads/threads.c` is the first part of the course project. It runs three threads pinned to one CPU under Linux's real-time `SCHED_FIFO` or `SCHED_RR` policy, then reports each thread's response, run, waiting and turnaround time:

```sh
echo "a e 1 5" | sudo build/threads rr
echo "a e 1 5" | sudo build/threads fifo
```

Real-time policies need root; without it the program says so and falls back to the normal scheduler.

## Changes from the course version

The original submission is kept in the [first commit](https://github.com/abdelrahmananbar/os-simulator/tree/fd613ed). This version was rewritten so that it can be tested and is easier to follow:

- The engine (`src/os.c`) is plain C with no GTK in it, and reports output, input requests and events through callbacks. The dashboard (`src/gui.c`) and the command-line runner (`src/cli.c`) both use it, and `tests/test_os.c` exercises it directly.
- The dashboard was redesigned around a CPU timeline that shows when each process ran, waited or was blocked.
- `semSignal` used to hand the mutex to the waiting process with the *largest* priority number, which is the *lowest* priority in the MLFQ. It now picks the highest priority.
- Deadlocks are detected and reported instead of the clock ticking forever.
- Milestone 1 set `SCHED_RR` or `SCHED_FIFO` on the thread attributes but not `PTHREAD_EXPLICIT_SCHED`, so Linux ignored the policy and both runs used the normal scheduler. The two near-identical files are now one program that takes the policy as an argument, and inputs are read before the threads start, so time spent typing isn't counted as run time.

## Tests

```sh
make test
```

The tests cover each scheduler's order of execution, late arrivals, MLFQ demotion, mutex hand-over and priority, deadlock detection, files, the memory layout and its reuse, and rejection of bad programs. GitHub Actions builds everything with warnings as errors, runs the tests, runs the course programs under all three schedulers and checks that the deadlock example is reported.

## Layout

```
src/os.h, src/os.c   simulator engine
src/cli.c            command-line runner
src/gui.c, gui.css   GTK 3 dashboard
tests/test_os.c      engine tests
programs/            the course programs and the deadlock example
threads/threads.c    milestone 1
```
