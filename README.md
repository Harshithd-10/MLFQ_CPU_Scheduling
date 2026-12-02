
# MLFQ CPU Scheduling Simulator

## 1. Project Overview

This project implements a Multilevel Feedback Queue (MLFQ) CPU Scheduling Simulator using the C programming language.

MLFQ is a CPU scheduling algorithm that uses multiple priority queues. Processes can move between queues depending on their CPU usage and waiting time.

The simulator demonstrates process scheduling, priority-based preemption, aging, Gantt chart generation, and CPU performance analysis.

## 2. Queue Configuration

The scheduler contains three priority queues:

| Queue | Scheduling Algorithm | Time Quantum |
|---|---|---|
| Q0 | Round Robin | 4 ms |
| Q1 | Round Robin | 8 ms |
| Q2 | First Come First Serve | No fixed quantum |

- Q0 has the highest priority.
- Q1 has medium priority.
- Q2 has the lowest priority.
- New processes enter Q0.

## 3. Scheduling Features

### Process Admission
Newly arriving processes are inserted into Q0.

### Priority-Based Scheduling
The scheduler always selects a process from the highest-priority non-empty queue.

### Process Demotion
- A process that exhausts its Q0 quantum moves to Q1.
- A process that exhausts its Q1 quantum moves to Q2.
- Q2 uses FCFS scheduling.

### Priority Preemption
A running process in a lower-priority queue can be interrupted when a higher-priority process becomes ready.

An interrupted process retains its unused quantum.

### Priority Aging
To reduce starvation, a process waiting continuously for 20 ms in its current ready queue is promoted by one priority level.

The aging timer resets after promotion.

## 4. Performance Metrics

The simulator calculates:

- Completion Time (CT)
- Turnaround Time (TAT)
- Waiting Time (WT)
- Response Time (RT)
- Average Waiting Time
- Average Turnaround Time
- Average Response Time
- CPU Busy Time
- CPU Idle Time
- CPU Utilization

### Formulas

Turnaround Time:

TAT = CT - AT

Waiting Time:

WT = TAT - BT

Response Time:

RT = First Start Time - AT

CPU Utilization:

CPU Utilization = (Total CPU Busy Time / Total Elapsed Time) * 100

CPU Idle Time:

Idle Time = Total Elapsed Time - Total CPU Busy Time

## 5. Project Structure

MLFQ_CPU_Scheduling/
|
|-- include/
|   |-- process.h
|   |-- queue.h
|   |-- scheduler.h
|
|-- src/
|   |-- main.c
|   |-- process.c
|   |-- queue.c
|   |-- scheduler.c
|
|-- tests/
|   |-- test_scheduler.c
|   |-- test_aging.c
|
|-- Makefile
|-- README.md

## 6. Technologies Used

- Programming Language: C
- Compiler: GCC
- Development Environment: Ubuntu on WSL
- Text Editor: GNU Nano
- Build Automation: GNU Make

## 7. Compilation and Execution

Open the project directory:

```bash
git clone https://github.com/Harshithd-10/MLFQ_CPU_Scheduling.git
cd MLFQ_CPU_Scheduling
```

Compile the project:

```bash
make
```

Run the simulator:

```bash
./mlfq
```

## 8. Running Tests

Compile and execute the automated tests:

```bash
make test
```

The test suite includes:

- Unsorted process arrivals
- Simultaneous process arrivals
- CPU idle handling
- Q1 preemption by Q0
- Q2 preemption by Q0
- Q2-to-Q1 aging promotion
- Repeated aging promotion
- Q1-to-Q0 aging promotion
- Scheduling metric consistency

## 9. Sample CPU Statistics

For a test with three processes:

| Statistic | Result |
|---|---:|
| Total CPU Busy Time | 10 ms |
| Total CPU Idle Time | 2 ms |
| Total Elapsed Time | 12 ms |
| CPU Utilization | 83.33% |

These values correspond to the verified sample execution.

## 10. Cleaning Generated Files

Remove compiled executables and object files:

```bash
make clean
```

## 11. Conclusion

The project demonstrates a Multilevel Feedback Queue CPU Scheduling Simulator with three priority levels, dynamic process demotion, priority preemption, and aging-based promotion.

It also generates a Gantt chart and calculates important CPU scheduling performance metrics, including CPU utilization and idle time.
