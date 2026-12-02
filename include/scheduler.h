
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

#define EVENT_PREEMPTION 1
#define EVENT_DEMOTION 2
#define EVENT_AGING_PROMOTION 3

typedef struct {
    int pid;
    int queue_level;
    int start_time;
    int end_time;
} ScheduleSegment;

typedef struct {
    int pid;
    int event_type;
    int from_queue;
    int to_queue;
    int timestamp;
} SchedulingEvent;

typedef struct {
    ScheduleSegment *segments;
    int count;
    int capacity;

    SchedulingEvent *events;
    int event_count;
    int event_capacity;
} SchedulerResult;

int run_mlfq(Process processes[], int n, SchedulerResult *result);

void free_scheduler_result(SchedulerResult *result);

void display_gantt_chart(const SchedulerResult *result);

#endif
