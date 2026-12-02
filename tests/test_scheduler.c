
#include <stdio.h>
#include <stdlib.h>

#include "../include/process.h"
#include "../include/scheduler.h"

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        printf("FAIL: %s\n", message); \
        free_scheduler_result(&result); \
        return 0; \
    } \
} while (0)

static int validate_case(
    const char *name,
    Process p[],
    int n,
    const int expected_ct[],
    const int expected_wt[],
    const int expected_rt[]
) {
    SchedulerResult result = {0};

    printf("\nTesting: %s\n", name);

    CHECK(run_mlfq(p, n, &result),
          "Scheduler execution failed");

    int execution[MAX_PROCESSES] = {0};
    int last_end[MAX_PROCESSES] = {0};
    int first_start[MAX_PROCESSES];

    for (int i = 0; i < MAX_PROCESSES; i++)
        first_start[i] = -1;

    int previous_end = 0;

    for (int i = 0; i < result.count; i++) {
        ScheduleSegment *s = &result.segments[i];

        CHECK(s->start_time == previous_end,
              "Timeline gap or overlap");

        CHECK(s->end_time > s->start_time,
              "Invalid execution interval");

        if (s->pid != 0) {
            int index = s->pid - 1;

            CHECK(index >= 0 && index < n,
                  "Invalid process ID");

            execution[index] +=
                s->end_time - s->start_time;

            last_end[index] = s->end_time;

            if (first_start[index] == -1)
                first_start[index] = s->start_time;
        }

        previous_end = s->end_time;
    }

    for (int i = 0; i < n; i++) {
        CHECK(p[i].remaining_time == 0,
              "Process did not complete");

        CHECK(execution[i] == p[i].burst_time,
              "Incorrect CPU execution time");

        CHECK(p[i].completion_time == expected_ct[i],
              "Incorrect completion time");

        CHECK(p[i].waiting_time == expected_wt[i],
              "Incorrect waiting time");

        CHECK(p[i].response_time == expected_rt[i],
              "Incorrect response time");

        CHECK(p[i].turnaround_time ==
              p[i].completion_time - p[i].arrival_time,
              "Incorrect turnaround time");

        CHECK(p[i].waiting_time ==
              p[i].turnaround_time - p[i].burst_time,
              "Incorrect waiting time formula");

        CHECK(first_start[i] == p[i].first_start_time,
              "Incorrect first execution time");

        CHECK(last_end[i] == p[i].completion_time,
              "Completion time mismatch");
    }

    printf("PASS: %s\n", name);

    free_scheduler_result(&result);
    return 1;
}

/* Verify Q2 FCFS ordering. */
static int test_q2_fcfs(void) {
    SchedulerResult result = {0};

    Process p[3];

    initialize_process(&p[0], 1, 0, 13);
    initialize_process(&p[1], 2, 0, 13);
    initialize_process(&p[2], 3, 0, 13);

    printf("\nTesting: Q2 FCFS ordering\n");

    if (!run_mlfq(p, 3, &result)) {
        free_scheduler_result(&result);
        return 0;
    }

    int q2_pids[3] = {0};
    int count = 0;

    for (int i = 0; i < result.count; i++) {
        ScheduleSegment *s = &result.segments[i];

        if (s->queue_level == 2 && s->pid != 0) {
            if (count < 3)
                q2_pids[count] = s->pid;
            count++;
        }
    }

    int passed =
        count == 3 &&
        q2_pids[0] == 1 &&
        q2_pids[1] == 2 &&
        q2_pids[2] == 3;

    free_scheduler_result(&result);

    if (passed)
        printf("PASS: Q2 FCFS ordering\n");
    else
        printf("FAIL: Q2 FCFS ordering\n");

    return passed;
}

/* Verify unused Q1 quantum is preserved after preemption. */
static int test_quantum_preservation(void) {
    SchedulerResult result = {0};

    Process p[2];

    initialize_process(&p[0], 1, 0, 30);
    initialize_process(&p[1], 2, 6, 2);

    printf("\nTesting: Quantum preservation after preemption\n");

    if (!run_mlfq(p, 2, &result)) {
        free_scheduler_result(&result);
        return 0;
    }

    int first_q1 = 0;
    int resumed_q1 = 0;
    int demotion_at_14 = 0;
    int preemption_at_6 = 0;

    for (int i = 0; i < result.count; i++) {
        ScheduleSegment *s = &result.segments[i];

        if (s->pid == 1 && s->queue_level == 1 &&
            s->start_time == 4 && s->end_time == 6)
            first_q1 = 1;

        if (s->pid == 1 && s->queue_level == 1 &&
            s->start_time == 8 && s->end_time == 14)
            resumed_q1 = 1;
    }

    for (int i = 0; i < result.event_count; i++) {
        SchedulingEvent *e = &result.events[i];

        if (e->pid == 1 &&
            e->event_type == EVENT_PREEMPTION &&
            e->timestamp == 6)
            preemption_at_6 = 1;

        if (e->pid == 1 &&
            e->event_type == EVENT_DEMOTION &&
            e->timestamp == 14)
            demotion_at_14 = 1;
    }

    int passed =
        first_q1 &&
        resumed_q1 &&
        preemption_at_6 &&
        demotion_at_14;

    free_scheduler_result(&result);

    if (passed)
        printf("PASS: Unused Q1 quantum preserved\n");
    else
        printf("FAIL: Quantum preservation verification\n");

    return passed;
}

int main(void) {
    int passed = 0;
    int total = 7;

    Process p1[3];

    initialize_process(&p1[0], 1, 4, 5);
    initialize_process(&p1[1], 2, 0, 10);
    initialize_process(&p1[2], 3, 2, 8);

    int ct1[] = {23, 18, 22};
    int wt1[] = {14, 8, 12};
    int rt1[] = {4, 0, 2};

    passed += validate_case(
        "Unsorted arrivals", p1, 3, ct1, wt1, rt1
    );

    Process p2[3];

    initialize_process(&p2[0], 1, 0, 3);
    initialize_process(&p2[1], 2, 0, 6);
    initialize_process(&p2[2], 3, 0, 2);

    int ct2[] = {3, 11, 9};
    int wt2[] = {0, 5, 7};
    int rt2[] = {0, 3, 7};

    passed += validate_case(
        "Simultaneous arrivals", p2, 3, ct2, wt2, rt2
    );

    Process p3[1];

    initialize_process(&p3[0], 1, 5, 2);

    int ct3[] = {7};
    int wt3[] = {0};
    int rt3[] = {0};

    passed += validate_case(
        "CPU idle handling", p3, 1, ct3, wt3, rt3
    );

    Process p4[2];

    initialize_process(&p4[0], 1, 0, 20);
    initialize_process(&p4[1], 2, 6, 1);

    int ct4[] = {21, 7};
    int wt4[] = {1, 0};
    int rt4[] = {0, 0};

    passed += validate_case(
        "Q1 preemption by Q0", p4, 2, ct4, wt4, rt4
    );

    Process p5[2];

    initialize_process(&p5[0], 1, 0, 30);
    initialize_process(&p5[1], 2, 14, 2);

    int ct5[] = {32, 16};
    int wt5[] = {2, 0};
    int rt5[] = {0, 0};

    passed += validate_case(
        "Q2 preemption by Q0", p5, 2, ct5, wt5, rt5
    );

    passed += test_q2_fcfs();
    passed += test_quantum_preservation();

    printf("\n====================================\n");
    printf("TEST SUMMARY: %d/%d PASSED\n", passed, total);
    printf("====================================\n");

    return passed == total ? 0 : 1;
}
