
#include <stdio.h>
#include <stdlib.h>
#include "process.h"
#include "scheduler.h"

int main(void) {
    Process processes[MAX_PROCESSES];
    SchedulerResult result;

    int n;

    printf("\n====================================\n");
    printf("        MLFQ CPU SCHEDULER\n");
    printf("====================================\n");

    printf("\nQueue Configuration:\n");
    printf("Q0: Round Robin (4 ms)\n");
    printf("Q1: Round Robin (8 ms)\n");
    printf("Q2: FCFS\n");
    printf("Priority Aging: 20 ms\n");

    printf("\nEnter number of processes: ");

    if (scanf("%d", &n) != 1 || n <= 0 ||
        n > MAX_PROCESSES) {
        printf("Invalid number of processes.\n");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        int arrival, burst;

        printf("\nProcess P%d\n", i + 1);

        printf("Arrival Time: ");
        if (scanf("%d", &arrival) != 1 || arrival < 0) {
            printf("Invalid arrival time.\n");
            return 1;
        }

        printf("Burst Time: ");
        if (scanf("%d", &burst) != 1 || burst <= 0) {
            printf("Invalid burst time.\n");
            return 1;
        }

        initialize_process(
            &processes[i], i + 1, arrival, burst
        );
    }

    printf("\nStarting MLFQ Scheduling...\n");

    if (!run_mlfq(processes, n, &result)) {
        printf("Scheduling failed.\n");
        return 1;
    }

    display_gantt_chart(&result);

    int total_burst = 0;
    int total_waiting = 0;
    int total_turnaround = 0;
    int total_response = 0;
    int total_elapsed = 0;

    printf("\n========== PERFORMANCE REPORT ==========\n");

    printf("%-8s %-8s %-8s %-8s %-8s %-8s %-8s\n",
           "PID", "AT", "BT", "CT", "TAT", "WT", "RT");

    for (int i = 0; i < n; i++) {
        Process p = processes[i];

        printf("P%-7d %-8d %-8d %-8d %-8d %-8d %-8d\n",
               p.pid,
               p.arrival_time,
               p.burst_time,
               p.completion_time,
               p.turnaround_time,
               p.waiting_time,
               p.response_time);

        total_burst += p.burst_time;
        total_waiting += p.waiting_time;
        total_turnaround += p.turnaround_time;
        total_response += p.response_time;

        if (p.completion_time > total_elapsed)
            total_elapsed = p.completion_time;
    }

    double avg_waiting = (double)total_waiting / n;
    double avg_turnaround = (double)total_turnaround / n;
    double avg_response = (double)total_response / n;

    int idle_time = total_elapsed - total_burst;

    double cpu_utilization = 0.0;

    if (total_elapsed > 0) {
        cpu_utilization =
            ((double)total_burst / total_elapsed) * 100.0;
    }

    printf("\nAverage Waiting Time: %.2f ms\n", avg_waiting);
    printf("Average Turnaround Time: %.2f ms\n", avg_turnaround);
    printf("Average Response Time: %.2f ms\n", avg_response);

    printf("\n========== CPU STATISTICS ==========\n");
    printf("Total CPU Busy Time: %d ms\n", total_burst);
    printf("Total CPU Idle Time: %d ms\n", idle_time);
    printf("Total Elapsed Time: %d ms\n", total_elapsed);
    printf("CPU Utilization: %.2f%%\n", cpu_utilization);

    printf("\nScheduling completed successfully.\n");

    free_scheduler_result(&result);

    return 0;
}

