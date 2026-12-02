
import json
import sys
import math
from collections import defaultdict


def validate_result(filename):
    with open(filename, "r") as file:
        result = json.load(file)

    processes = result["processes"]
    segments = result["segments"]
    stats = result["stats"]

    errors = []
    checks = []

    def check(condition, success, failure):
        if condition:
            checks.append(success)
        else:
            errors.append(failure)

    if not processes:
        print("ERROR: No processes found.")
        return False

    process_map = {p["pid"]: p for p in processes}

    executed_time = defaultdict(int)
    first_start = {}
    completion = {}

    busy_time = 0
    idle_time = 0
    previous_end = 0

    # Check Gantt chart segments
    for segment in segments:
        pid = segment["pid"]
        start = segment["start"]
        end = segment["end"]

        check(
            isinstance(start, int) and isinstance(end, int)
            and start >= 0 and end > start,
            "Segment time values are valid.",
            f"Invalid segment: {segment}"
        )

        if end <= start:
            continue

        check(
            start == previous_end,
            "Gantt segments are continuous and non-overlapping.",
            f"Timeline gap or overlap before segment: {segment}"
        )

        previous_end = end

        duration = end - start

        if pid == 0:
            idle_time += duration
            continue

        if pid not in process_map:
            errors.append(f"Unknown process ID: {pid}")
            continue

        process = process_map[pid]

        check(
            start >= process["arrival"],
            f"P{pid} does not execute before arrival.",
            f"P{pid} executes before arrival."
        )

        executed_time[pid] += duration

        if pid not in first_start:
            first_start[pid] = start

        completion[pid] = end
        busy_time += duration

    # Verify each process
    for pid, process in process_map.items():
        burst = process["burst"]
        arrival = process["arrival"]

        check(
            executed_time[pid] == burst,
            f"P{pid}: executed burst time is correct.",
            f"P{pid}: expected {burst} ms, "
            f"executed {executed_time[pid]} ms."
        )

        check(
            pid in completion,
            f"P{pid}: completion exists.",
            f"P{pid}: no execution found."
        )

        if pid not in completion:
            continue

        ct = completion[pid]
        tat = ct - arrival
        wt = tat - burst
        rt = first_start[pid] - arrival

        check(
            process["completion"] == ct,
            f"P{pid}: completion time correct.",
            f"P{pid}: completion time mismatch."
        )

        check(
            process["turnaround"] == tat,
            f"P{pid}: turnaround time correct.",
            f"P{pid}: turnaround time mismatch."
        )

        check(
            process["waiting"] == wt and wt >= 0,
            f"P{pid}: waiting time correct.",
            f"P{pid}: waiting time mismatch."
        )

        check(
            process["response"] == rt and rt >= 0,
            f"P{pid}: response time correct.",
            f"P{pid}: response time mismatch."
        )

    # Verify CPU statistics
    elapsed = max((s["end"] for s in segments), default=0)

    utilization = (
        busy_time / elapsed * 100
        if elapsed > 0 else 0
    )

    check(
        stats["busy"] == busy_time,
        "CPU busy time is correct.",
        "CPU busy time mismatch."
    )

    check(
        stats["idle"] == idle_time,
        "CPU idle time is correct.",
        "CPU idle time mismatch."
    )

    check(
        stats["elapsed"] == elapsed,
        "Total elapsed time is correct.",
        "Total elapsed time mismatch."
    )

    check(
        math.isclose(
            float(stats["utilization"]),
            utilization,
            abs_tol=0.01
        ),
        "CPU utilization is correct.",
        "CPU utilization mismatch."
    )

    # Summary
    print("\n========== INDEPENDENT VALIDATION ==========")

    print(f"Processes checked : {len(processes)}")
    print(f"Gantt segments    : {len(segments)}")
    print(f"CPU busy time     : {busy_time} ms")
    print(f"CPU idle time     : {idle_time} ms")
    print(f"Elapsed time      : {elapsed} ms")
    print(f"CPU utilization   : {utilization:.2f}%")

    print("\nPassed checks:", len(checks))
    print("Failed checks:", len(errors))

    if errors:
        print("\nVALIDATION ERRORS:")
        for error in errors:
            print("FAIL:", error)

        print("\nRESULT: VALIDATION FAILED")
        return False

    print("\nRESULT: ALL CHECKS PASSED")
    return True


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(
            "Usage: python3 tests/validate_result.py "
            "result.json"
        )
        sys.exit(1)

    success = validate_result(sys.argv[1])
    sys.exit(0 if success else 1)
