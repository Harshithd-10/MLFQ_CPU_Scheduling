
#include <stdio.h>
#include <stdlib.h>

#include "../include/process.h"
#include "../include/scheduler.h"

static int check_metrics(Process p[], int n) {
    for (int i = 0; i < n; i++) {
        int tat = p[i].completion_time - p[i].arrival_time;
        int wt = tat - p[i].burst_time;
        int rt = p[i].first_start_time - p[i].arrival_time;

        if (p[i].turnaround_time != tat ||
            p[i].waiting_time != wt ||
            p[i].response_time != rt ||
            p[i].remaining_time != 0) {
            return 0;
        }
    }

    return 1;
}

static int has_aging_event(
    const SchedulerResult *result,
    int pid,
    int from,
    int to
) {
    for (int i = 0; i < result->event_count; i++) {
        const SchedulingEvent *e = &result->events[i];

        if (e->pid == pid &&
            e->event_type == EVENT_AGING_PROMOTION &&
            e->from_queue == from &&
            e->to_queue == to) {
            return 1;
        }
    }

    return 0;
}

static int test_q2_to_q1(void) {
    Process p[2];
    SchedulerResult result = {0};

    initialize_process(&p[0], 1, 0, 60);
    initialize_process(&p[1], 2, 0, 60);

    printf("\nTEST: Q2 TO Q1 AGING AND REPEATED PROMOTION\n");

    if (!run_mlfq(p, 2, &result)) {
        printf("FAIL: Scheduler execution\n");
        free_scheduler_result(&result);
        return 0;
    }

    int promotion_count = 0;

    for (int i = 0; i < result.event_count; i++) {
        SchedulingEvent *e = &result.events[i];

        if (e->pid == 2 &&
            e->event_type == EVENT_AGING_PROMOTION &&
            e->from_queue == 2 &&
            e->to_queue == 1) {
            promotion_count++;
        }
    }

    int metrics_ok = check_metrics(p, 2);
    int passed = promotion_count >= 2 && metrics_ok;

    printf("Q2-to-Q1 aging promotions for P2: %d\n",
           promotion_count);

    printf("Metrics: %s\n",
           metrics_ok ? "PASS" : "FAIL");

    printf("%s: Q2 aging and repeated promotion\n",
           passed ? "PASS" : "FAIL");

    free_scheduler_result(&result);
    return passed;
}

static int test_q1_to_q0(void) {
    Process p[7];
    SchedulerResult result = {0};

    initialize_process(&p[0], 1, 0, 4);
    initialize_process(&p[1], 2, 0, 60);

    initialize_process(&p[2], 3, 12, 4);
    initialize_process(&p[3], 4, 16, 4);
    initialize_process(&p[4], 5, 20, 4);
    initialize_process(&p[5], 6, 24, 4);
    initialize_process(&p[6], 7, 28, 4);

    printf("\nTEST: Q1 TO Q0 AGING PROMOTION\n");

    if (!run_mlfq(p, 7, &result)) {
        printf("FAIL: Scheduler execution\n");
        free_scheduler_result(&result);
        return 0;
    }

    int promoted = has_aging_event(
        &result, 2, 1, 0
    );

    int metrics_ok = check_metrics(p, 7);

    printf("Q1-to-Q0 aging event: %s\n",
           promoted ? "FOUND" : "NOT FOUND");

    printf("Metrics: %s\n",
           metrics_ok ? "PASS" : "FAIL");

    printf("%s: Q1-to-Q0 aging promotion\n",
           promoted && metrics_ok ? "PASS" : "FAIL");

    free_scheduler_result(&result);
    return promoted && metrics_ok;
}

int main(void) {
    int passed = 0;
    int total = 2;

    if (test_q2_to_q1())
        passed++;

    if (test_q1_to_q0())
        passed++;

    printf("\nAGING TEST SUMMARY: %d/%d PASSED\n",
           passed, total);

    return passed == total ? 0 : 1;
}
