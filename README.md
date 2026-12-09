# Operating Systems – Project 2: Simulated System Clock and Process Management

## Project Information

| Attribute | Details |
|---|---|
| Author | Nicklaus Bertich |
| Date Started | September 22, 2026 |
| Course | CMP SCI 4760 – Operating Systems |
| Development Environment | CLion |
| Target Environment | Linux |
| Programming Language | C++ |
| Build System | Makefile |
| Version Control | Git |

## Project Overview

This project extends the process management system developed in Project 1 by introducing a simulated system clock, shared memory, Process Control Blocks (PCBs), and non-blocking process monitoring.

The system consists of a parent process (`oss`) responsible for maintaining a simulated operating system environment and multiple child processes (`worker`) that independently monitor the shared system clock to determine their execution lifetimes.

Unlike the previous project, child process execution is governed by simulated time rather than real system time. This allows OSS to manage process creation, execution, and termination within a controlled simulation environment.

## Project Purpose

The purpose of this project is to expand upon fundamental process management concepts by implementing a simulated system clock and a process table consisting of Process Control Blocks (PCBs).

The project utilizes shared memory as a mechanism for interprocess communication (IPC), allowing child processes to access a centralized clock and manage their execution lifetimes independently of real system time.

Additionally, the project demonstrates non-blocking process monitoring using `waitpid()`, configurable process launch intervals, concurrent execution limits, and process table management.

Signal handling is incorporated to facilitate graceful termination, child process cleanup, and shared memory deallocation. These mechanisms establish the infrastructure necessary for more advanced operating system simulations.

## Key Features

- Centralized simulated system clock maintained in shared memory.
- Interprocess communication through shared memory.
- Process management using Process Control Blocks (PCBs).
- Dynamic child process creation using `fork()` and `exec()`.
- Non-blocking process monitoring using `waitpid()` and `WNOHANG`.
- Configurable concurrent process execution limits.
- Configurable process launch intervals.
- Simulated process execution lifetimes.
- Reusable process table entries.
- Periodic process table reporting.
- Buffered output to reduce interleaved console messages.
- Signal handling using `SIGALRM` and `SIGINT`.
- Child process termination and shared memory cleanup.
- Automated compilation of multiple executables using a Makefile.

## System Architecture

The project consists of two primary executables and a shared memory segment.

### OSS – Parent Process

The `oss` executable acts as the central operating system simulator and is responsible for:

- Parsing command-line arguments.
- Allocating and initializing shared memory.
- Maintaining and incrementing the simulated system clock.
- Creating and launching worker processes.
- Enforcing concurrent process limits and minimum launch intervals.
- Maintaining the process table.
- Monitoring child process termination without blocking execution.
- Reclaiming process table entries.
- Periodically displaying system information.
- Handling termination signals and releasing allocated resources.
- Reporting final execution statistics.

### Worker – Child Process

The `worker` executable represents an individual process operating within the simulated environment.

Each worker process is responsible for:

- Receiving its execution duration from OSS.
- Attaching to the shared memory segment.
- Reading the simulated system clock.
- Calculating its target termination time.
- Continuously monitoring simulated time.
- Reporting execution progress as simulated seconds elapse.
- Terminating when its assigned execution lifetime expires.

Worker processes do not modify the shared system clock. Their execution lifetimes are determined by simulated time rather than sleep-based delays.

### Shared Memory – Simulated System Clock

The simulated system clock provides a centralized time reference accessible to OSS and all active worker processes.

The clock consists of two integer components:

| Component | Description |
|---|---|
| Seconds | Number of elapsed simulated seconds |
| Nanoseconds | Fractional component of simulated time |

OSS is responsible for incrementing the clock and managing nanosecond rollover. Worker processes read the clock to determine their execution progress and termination conditions.

The clock is incremented by 10,000 nanoseconds (10 microseconds) per OSS loop iteration.

### Process Control Blocks (PCBs)

OSS maintains a process table containing up to 20 Process Control Blocks.

Each PCB represents a process within the simulated operating system and tracks information such as:

| Field | Description |
|---|---|
| Occupied | Indicates whether the process table entry is in use |
| PID | Process identifier |
| Start Seconds | Simulated seconds at process creation |
| Start Nanoseconds | Simulated nanoseconds at process creation |
| Ending Time Seconds | Estimated termination time in seconds |
| Ending Time Nanoseconds | Estimated termination time in nanoseconds |

When a child process terminates, its corresponding process table entry becomes available for reuse.

## Operating System Concepts

| Concept | Application |
|---|---|
| Process Creation | Creating child processes using `fork()` |
| Process Execution | Launching worker executables using `exec()` |
| Interprocess Communication | Sharing a centralized system clock through shared memory |
| Process Control Blocks | Maintaining process metadata and execution information |
| Non-Blocking Synchronization | Monitoring child termination using `waitpid()` and `WNOHANG` |
| Concurrency | Managing multiple simultaneously executing processes |
| Simulated Time | Managing execution independently of real system time |
| Signal Handling | Responding to interrupts and execution timeouts |
| Resource Management | Allocating and deallocating shared memory |
| Process Lifecycle | Managing process creation, execution, and termination |
| Buffered I/O | Reducing interleaved output from concurrent processes |

## Compilation

Compile the project by executing the following command from the project directory:

    make

The Makefile generates the following executables:

- `oss` – Central operating system simulator.
- `worker` – Child process executable.

To remove generated executables and object files:

    make clean

## Execution

### Command-Line Syntax

    ./oss [-h] [-n proc] [-s simul] [-t timelimit] [-i interval]

### Command-Line Arguments

| Argument | Description |
|---|---|
| `-h` | Displays the help message |
| `-n` | Total number of worker processes to launch |
| `-s` | Maximum number of simultaneously executing worker processes |
| `-t` | Maximum simulated execution duration for worker processes, in seconds |
| `-i` | Minimum simulated time between process launches, in seconds |

### Example Execution

    ./oss -n 3 -s 2 -t 4 -i 0.6

This configuration instructs OSS to:

- Launch a total of three worker processes.
- Allow no more than two worker processes to execute simultaneously.
- Use a maximum simulated worker execution duration of four seconds.
- Enforce a minimum simulated interval of 0.6 seconds between process launches.
- Continue execution until all worker processes have terminated.

## Project Challenges and Solutions

### Concurrent Process Output

**Challenge**

Multiple processes writing to standard output simultaneously resulted in interleaved and malformed console messages. Combining multiple `cout` statements into a single statement did not resolve the issue.

**Solution**

Output messages were constructed in buffers and transmitted using a single `write()` system call. This reduced output interleaving and improved the readability of execution logs.

### Simulated Clock and Timing Logic

**Challenge**

Managing simulated time introduced several complexities, including process launch intervals, termination time calculations, nanosecond conversion, and clock rollover.

Continuous reporting from worker processes also generated excessive console output.

**Solution**

Worker progress reporting was moved into a conditional block that executes when a simulated second has elapsed. Current time and termination time were represented as single numerical values for comparison, simplifying execution lifetime calculations.

### Simulated Clock Increment Optimization

**Challenge**

The initial clock increment of 10 milliseconds caused simulated time to advance excessively quickly. This produced significant discrepancies between the process creation time recorded in the PCB and the clock value observed by newly launched worker processes.

Because the actual execution of child processes is controlled by the host operating system scheduler, OSS could continue advancing the simulated clock before a newly created child process began executing.

**Solution**

The simulated clock increment was reduced from 10 milliseconds to 10,000 nanoseconds.

| Configuration | Clock Increment |
|---|---|
| Initial | 10,000,000 ns (10 ms) |
| Revised | 10,000 ns (10 µs) |
| Reduction Factor | 1,000× |

This adjustment significantly reduced the observed timing discrepancy and produced more reasonable simulation behavior.

### Process Termination and Resource Cleanup

**Challenge**

During development, a runaway execution scenario occurred in which neither the alarm signal nor a keyboard interrupt successfully terminated the application.

This highlighted the importance of reliable signal handling, child process termination, and shared memory cleanup.

**Solution**

The termination handler was revised to provide access to the process table and shared memory clock, allowing the application to coordinate child process termination and resource cleanup.

During this implementation, a naming conflict was also discovered between the global clock variable and the standard library function `clock()`. The global variable was renamed to `CLOCK` to resolve the conflict.

## Testing and Validation

The following areas provide the basis for validating system functionality:

- Correct parsing of command-line arguments.
- Successful allocation and initialization of shared memory.
- Worker access to the simulated system clock.
- Accurate simulated time calculations and nanosecond rollover.
- Enforcement of concurrent process limits.
- Enforcement of minimum process launch intervals.
- Non-blocking detection of child process termination.
- Proper allocation and reuse of process table entries.
- Periodic process table and worker status reporting.
- Improved console output readability.
- Signal-based process termination.
- Shared memory deallocation and resource cleanup.

### Shared Memory Inspection

Linux provides utilities for inspecting and managing System V IPC resources.

To inspect existing shared memory segments:

    ipcs -m

To manually remove a shared memory segment if necessary:

    ipcrm -m <shmid>

These utilities are particularly useful when troubleshooting abnormal program termination or residual shared memory allocations.

## Generative AI Disclosure

**Generative AI Used:** ChatGPT

Generative AI was utilized during the original development of this project as a troubleshooting and technical reference tool.

### Discussion Topics and Assistance

| Topic | Assistance Provided |
|---|---|
| Concurrent Process Output | Recommended constructing output in buffers and using a single `write()` call to reduce interleaving |
| Simulated Time Calculations | Suggested representing simulated time as a single numerical value to simplify comparisons |
| Compiler Naming Conflict | Identified the conflict between the global clock variable and the standard library function `clock()` |
| Signal Handling | Assisted with troubleshooting the termination handler following a runaway execution scenario |

### Summary

ChatGPT was primarily used to investigate specific technical problems encountered during implementation.

The most beneficial recommendation involved resolving interleaved console output by constructing complete messages in buffers before transmitting them through a single `write()` call.

Additional assistance was provided regarding simulated time representation, compiler naming conflicts, and signal handling.

These recommendations were evaluated and incorporated where appropriate. Implementation decisions, testing, debugging, and adjustments to simulation behavior were performed throughout the development process.

## Academic Context

This project was developed as part of CMP SCI 4760 – Operating Systems.

It is the second project in a progressive series of operating system implementations designed to establish practical experience with Linux system calls, process management, interprocess communication, scheduling, and resource management.

Building upon the process creation and concurrency concepts introduced in Project 1, this project establishes the simulated clock, process table, and shared memory infrastructure necessary for subsequent operating system simulations.
