#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 1000

typedef struct {
    int pid;
    int arrival_time;
    int burst_time;
    int remaining_time;

    int completion_time;
    int turnaround_time;
    int waiting_time;
    int response_time;

    int first_start_time;
    int queue_level;
    int quantum_remaining;
    int completed;
} Process;

void initialize_process(Process *p, int pid,
                        int arrival_time, int burst_time);

#endif
