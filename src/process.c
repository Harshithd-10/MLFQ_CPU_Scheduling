#include "process.h"

void initialize_process(Process *p, int pid,
                        int arrival_time, int burst_time) {
    p->pid = pid;
    p->arrival_time = arrival_time;
    p->burst_time = burst_time;
    p->remaining_time = burst_time;

    p->completion_time = 0;
    p->turnaround_time = 0;
    p->waiting_time = 0;
    p->response_time = -1;

    p->first_start_time = -1;
    p->queue_level = 0;
    p->quantum_remaining = 0;
    p->completed = 0;
}
