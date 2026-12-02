
#include <stdio.h>
#include <stdlib.h>
#include "scheduler.h"
#include "queue.h"

#define Q0_QUANTUM 4
#define Q1_QUANTUM 8
#define AGING_LIMIT 20

static int add_segment(SchedulerResult *r, int pid, int level,
                       int start, int end) {
    if (start >= end)
        return 1;

    if (r->count > 0) {
        ScheduleSegment *last = &r->segments[r->count - 1];

        if (last->pid == pid &&
            last->queue_level == level &&
            last->end_time == start) {
            last->end_time = end;
            return 1;
        }
    }

    if (r->count == r->capacity) {
        int new_capacity = r->capacity == 0 ? 16 : r->capacity * 2;

        ScheduleSegment *temp = realloc(
            r->segments,
            (size_t)new_capacity * sizeof(ScheduleSegment)
        );

        if (temp == NULL)
            return 0;

        r->segments = temp;
        r->capacity = new_capacity;
    }

    r->segments[r->count].pid = pid;
    r->segments[r->count].queue_level = level;
    r->segments[r->count].start_time = start;
    r->segments[r->count].end_time = end;
    r->count++;

    return 1;
}

static int add_event(SchedulerResult *r, int pid, int type,
                     int from, int to, int time) {
    if (r->event_count == r->event_capacity) {
        int new_capacity =
            r->event_capacity == 0 ? 16 : r->event_capacity * 2;

        SchedulingEvent *temp = realloc(
            r->events,
            (size_t)new_capacity * sizeof(SchedulingEvent)
        );

        if (temp == NULL)
            return 0;

        r->events = temp;
        r->event_capacity = new_capacity;
    }

    SchedulingEvent *event = &r->events[r->event_count++];

    event->pid = pid;
    event->event_type = type;
    event->from_queue = from;
    event->to_queue = to;
    event->timestamp = time;

    return 1;
}

static int next_arrival(Process p[], int n, int admitted[]) {
    int next = -1;

    for (int i = 0; i < n; i++) {
        if (!admitted[i] &&
            (next == -1 ||
             p[i].arrival_time < p[next].arrival_time)) {
            next = i;
        }
    }

    return next;
}

static int admit_arrivals(Process p[], int n, int time,
                          int admitted[], int ready_since[],
                          Queue queues[]) {
    for (;;) {
        int selected = -1;

        for (int i = 0; i < n; i++) {
            if (!admitted[i] && p[i].arrival_time <= time) {
                if (selected == -1 ||
                    p[i].arrival_time < p[selected].arrival_time) {
                    selected = i;
                }
            }
        }

        if (selected == -1)
            break;

        admitted[selected] = 1;
        p[selected].queue_level = 0;
        p[selected].quantum_remaining = Q0_QUANTUM;
        ready_since[selected] = time;

        if (!enqueue(&queues[0], selected))
            return 0;
    }

    return 1;
}

static int apply_aging(Process p[], Queue queues[],
                       int ready_since[], int time,
                       SchedulerResult *result) {
    for (int level = 2; level >= 1; level--) {
        Queue old_queue;
        initialize_queue(&old_queue);

        while (!is_queue_empty(&queues[level])) {
            int index = dequeue(&queues[level]);

            if (time - ready_since[index] >= AGING_LIMIT) {
                int new_level = level - 1;

                if (!add_event(result, p[index].pid,
                               EVENT_AGING_PROMOTION,
                               level, new_level, time)) {
                    return 0;
                }

                p[index].queue_level = new_level;
                p[index].quantum_remaining = 0;
                ready_since[index] = time;

                if (!enqueue(&queues[new_level], index))
                    return 0;
            } else {
                if (!enqueue(&old_queue, index))
                    return 0;
            }
        }

        queues[level] = old_queue;
    }

    return 1;
}

static int select_queue(Queue queues[]) {
    for (int i = 0; i < 3; i++) {
        if (!is_queue_empty(&queues[i]))
            return i;
    }

    return -1;
}

static int all_completed(Process p[], int n) {
    for (int i = 0; i < n; i++) {
        if (!p[i].completed)
            return 0;
    }

    return 1;
}

int run_mlfq(Process p[], int n, SchedulerResult *result) {
    if (p == NULL || result == NULL ||
        n <= 0 || n > MAX_PROCESSES) {
        return 0;
    }

    result->segments = NULL;
    result->count = 0;
    result->capacity = 0;
    result->events = NULL;
    result->event_count = 0;
    result->event_capacity = 0;

    Queue queues[3];

    for (int i = 0; i < 3; i++)
        initialize_queue(&queues[i]);

    int admitted[MAX_PROCESSES] = {0};
    int ready_since[MAX_PROCESSES] = {0};

    int time = 0;
    int running = -1;

    for (int i = 0; i < n; i++) {
        if (p[i].arrival_time < 0 || p[i].burst_time <= 0) {
            free_scheduler_result(result);
            return 0;
        }

        p[i].remaining_time = p[i].burst_time;
        p[i].completion_time = 0;
        p[i].turnaround_time = 0;
        p[i].waiting_time = 0;
        p[i].response_time = -1;
        p[i].first_start_time = -1;
        p[i].queue_level = 0;
        p[i].quantum_remaining = 0;
        p[i].completed = 0;
    }

    while (!all_completed(p, n)) {

        if (!admit_arrivals(p, n, time, admitted,
                            ready_since, queues)) {
            free_scheduler_result(result);
            return 0;
        }

        if (!apply_aging(p, queues, ready_since, time, result)) {
            free_scheduler_result(result);
            return 0;
        }

        /* Preemption by a newly ready higher-priority queue. */
        if (running != -1) {
            int highest = select_queue(queues);

            if (highest != -1 &&
                highest < p[running].queue_level) {

                int old_level = p[running].queue_level;

                if (!add_event(result, p[running].pid,
                               EVENT_PREEMPTION,
                               old_level, old_level, time)) {
                    free_scheduler_result(result);
                    return 0;
                }

                ready_since[running] = time;

                if (!enqueue_front(&queues[old_level], running)) {
                    free_scheduler_result(result);
                    return 0;
                }

                running = -1;
            }
        }

        if (running == -1) {
            int level = select_queue(queues);

            if (level == -1) {
                int next = next_arrival(p, n, admitted);

                if (next == -1) {
                    free_scheduler_result(result);
                    return 0;
                }

                int idle_end = p[next].arrival_time;

                if (idle_end > time) {
                    if (!add_segment(result, 0, -1,
                                     time, idle_end)) {
                        free_scheduler_result(result);
                        return 0;
                    }

                    time = idle_end;
                }

                continue;
            }

            running = dequeue(&queues[level]);

            if (running < 0) {
                free_scheduler_result(result);
                return 0;
            }

            if (p[running].quantum_remaining <= 0) {
                if (level == 0)
                    p[running].quantum_remaining = Q0_QUANTUM;
                else if (level == 1)
                    p[running].quantum_remaining = Q1_QUANTUM;
            }

            if (p[running].first_start_time == -1) {
                p[running].first_start_time = time;
                p[running].response_time =
                    time - p[running].arrival_time;
            }
        }

        int current_level = p[running].queue_level;
        int pid = p[running].pid;

        if (!add_segment(result, pid, current_level,
                         time, time + 1)) {
            free_scheduler_result(result);
            return 0;
        }

        p[running].remaining_time--;
        time++;

        if (current_level == 0 || current_level == 1)
            p[running].quantum_remaining--;

        if (p[running].remaining_time == 0) {
            p[running].completed = 1;
            p[running].completion_time = time;
            p[running].turnaround_time =
                time - p[running].arrival_time;
            p[running].waiting_time =
                p[running].turnaround_time - p[running].burst_time;

            running = -1;
            continue;
        }

        if ((current_level == 0 || current_level == 1) &&
            p[running].quantum_remaining == 0) {

            if (current_level < 2) {
                int new_level = current_level + 1;

                if (!add_event(result, pid, EVENT_DEMOTION,
                               current_level, new_level, time)) {
                    free_scheduler_result(result);
                    return 0;
                }

                p[running].queue_level = new_level;
                p[running].quantum_remaining = 0;
            }

            ready_since[running] = time;

            if (!enqueue(&queues[p[running].queue_level], running)) {
                free_scheduler_result(result);
                return 0;
            }

            running = -1;
        }
    }

    return 1;
}

void display_gantt_chart(const SchedulerResult *result) {
    if (result == NULL)
        return;

    printf("\nGANTT CHART\n");

    for (int i = 0; i < result->count; i++) {
        const ScheduleSegment *s = &result->segments[i];

        if (s->pid == 0)
            printf("| IDLE (%d-%d) ",
                   s->start_time, s->end_time);
        else
            printf("| P%d Q%d (%d-%d) ",
                   s->pid, s->queue_level,
                   s->start_time, s->end_time);
    }

    printf("|\n");
}

void free_scheduler_result(SchedulerResult *result) {
    if (result == NULL)
        return;

    free(result->segments);
    free(result->events);

    result->segments = NULL;
    result->count = 0;
    result->capacity = 0;

    result->events = NULL;
    result->event_count = 0;
    result->event_capacity = 0;
}
