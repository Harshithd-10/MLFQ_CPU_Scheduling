
#include <stdio.h>
#include <stdlib.h>
#include "process.h"
#include "scheduler.h"

static const char *event_name(int type) {
    switch (type) {
        case EVENT_PREEMPTION:
            return "PREEMPTION";
        case EVENT_DEMOTION:
            return "DEMOTION";
        case EVENT_AGING_PROMOTION:
            return "AGING_PROMOTION";
        default:
            return "UNKNOWN";
    }
}

int main(void) {
    Process processes[MAX_PROCESSES];
    SchedulerResult result = {0};

    int n;

    if (scanf("%d", &n) != 1 ||
        n <= 0 || n > MAX_PROCESSES) {
        printf("{\"error\":\"Invalid process count\"}\n");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        int arrival, burst;

        if (scanf("%d %d", &arrival, &burst) != 2 ||
            arrival < 0 || burst <= 0) {
            printf("{\"error\":\"Invalid process data\"}\n");
            return 1;
        }

        initialize_process(&processes[i], i + 1,
                           arrival, burst);
    }

    if (!run_mlfq(processes, n, &result)) {
        printf("{\"error\":\"Scheduling failed\"}\n");
        return 1;
    }

    int busy_time = 0;
    int elapsed_time = 0;

    for (int i = 0; i < n; i++) {
        busy_time += processes[i].burst_time;

        if (processes[i].completion_time > elapsed_time)
            elapsed_time = processes[i].completion_time;
    }

    int idle_time = elapsed_time - busy_time;

    double utilization = elapsed_time > 0
        ? (double)busy_time * 100.0 / elapsed_time
        : 0.0;

    printf("{\"processes\":[");

    for (int i = 0; i < n; i++) {
        Process p = processes[i];

        if (i > 0)
            printf(",");

        printf(
            "{\"pid\":%d,\"arrival\":%d,\"burst\":%d,"
            "\"completion\":%d,\"turnaround\":%d,"
            "\"waiting\":%d,\"response\":%d}",
            p.pid, p.arrival_time, p.burst_time,
            p.completion_time, p.turnaround_time,
            p.waiting_time, p.response_time
        );
    }

    printf("],\"segments\":[");

    for (int i = 0; i < result.count; i++) {
        ScheduleSegment s = result.segments[i];

        if (i > 0)
            printf(",");

        printf(
            "{\"pid\":%d,\"queue\":%d,"
            "\"start\":%d,\"end\":%d}",
            s.pid, s.queue_level,
            s.start_time, s.end_time
        );
    }

    printf("],\"events\":[");

    for (int i = 0; i < result.event_count; i++) {
        SchedulingEvent e = result.events[i];

        if (i > 0)
            printf(",");

        printf(
            "{\"pid\":%d,\"type\":\"%s\","
            "\"fromQueue\":%d,\"toQueue\":%d,"
            "\"time\":%d}",
            e.pid, event_name(e.event_type),
            e.from_queue, e.to_queue,
            e.timestamp
        );
    }

    printf(
        "],\"stats\":{"
        "\"busy\":%d,"
        "\"idle\":%d,"
        "\"elapsed\":%d,"
        "\"utilization\":%.2f"
        "}}\n",
        busy_time, idle_time,
        elapsed_time, utilization
    );

    free_scheduler_result(&result);

    return 0;
}
