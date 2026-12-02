
import json
import sys
from collections import defaultdict

Q0_QUANTUM = 4
Q1_QUANTUM = 8
AGING_LIMIT = 20


def validate_policy(input_file, result_file):
    with open(input_file) as f:
        source = json.load(f)

    with open(result_file) as f:
        result = json.load(f)

    processes = result["processes"]
    segments = result["segments"]
    events = result["events"]

    failures = []
    passed = []

    def check(condition, message):
        if condition:
            passed.append(message)
        else:
            failures.append(message)

    process_ids = {p["pid"] for p in processes}

    # 1. Queue and quantum checks
    for s in segments:
        pid = s["pid"]
        queue = s["queue"]
        duration = s["end"] - s["start"]

        if pid == 0:
            check(queue == -1, "Idle queue level is valid.")
            continue

        check(
            queue in (0, 1, 2),
            f"P{pid}: valid queue level."
        )

        if queue == 0:
            check(
                duration <= Q0_QUANTUM,
                f"P{pid}: Q0 slice <= 4 ms."
            )

        elif queue == 1:
            check(
                duration <= Q1_QUANTUM,
                f"P{pid}: Q1 slice <= 8 ms."
            )

    # 2. Event transition checks
    allowed = {
        "DEMOTION": {(0, 1), (1, 2)},
        "AGING_PROMOTION": {(1, 0), (2, 1)},
        "PREEMPTION": {(0, 0), (1, 1), (2, 2)}
    }

    elapsed = max(
        (s["end"] for s in segments),
        default=0
    )

    for event in events:
        pid = event["pid"]
        kind = event["type"]
        timestamp = event["time"]
        old = event["fromQueue"]
        new = event["toQueue"]

        check(
            pid in process_ids,
            f"P{pid}: event process exists."
        )

        check(
            kind in allowed,
            f"P{pid}: recognized event type."
        )

        if kind not in allowed:
            continue

        check(
            (old, new) in allowed[kind],
            f"P{pid}: valid {kind} transition."
        )

        if kind == "AGING_PROMOTION":
            # A merged Gantt segment may contain this timestamp
            # internally, not just at its start or end.
            covered = any(
                s["start"] <= timestamp <= s["end"]
                for s in segments
            )

            check(
                0 <= timestamp <= elapsed and covered,
                f"P{pid}: aging occurs within the global timeline."
            )

        else:
            own_boundary = any(
                s["pid"] == pid
                and s["queue"] == old
                and s["end"] == timestamp
                for s in segments
            )

            check(
                own_boundary,
                f"P{pid}: {kind} follows execution in source queue."
            )

    # 3. Execution ordering
    for pid in process_ids:
        own = sorted(
            [s for s in segments if s["pid"] == pid],
            key=lambda s: s["start"]
        )

        for i in range(1, len(own)):
            check(
                own[i]["start"] >= own[i - 1]["end"],
                f"P{pid}: execution segments do not overlap."
            )

    # 4. Aging waiting-time threshold
    history = defaultdict(list)

    for event in events:
        history[event["pid"]].append(event)

    for pid, items in history.items():
        items.sort(key=lambda e: e["time"])

        ready_since = None

        for event in items:
            timestamp = event["time"]

            if event["type"] in ("DEMOTION", "PREEMPTION"):
                ready_since = timestamp

            elif event["type"] == "AGING_PROMOTION":
                if ready_since is not None:
                    waited = timestamp - ready_since

                    check(
                        waited >= AGING_LIMIT,
                        f"P{pid}: aging threshold satisfied."
                    )

                ready_since = timestamp

    # 5. Input-output correspondence
    input_processes = source["processes"]

    check(
        len(processes) == len(input_processes),
        "Input and output process counts match."
    )

    for index, item in enumerate(input_processes):
        pid = index + 1

        output = next(
            (p for p in processes if p["pid"] == pid),
            None
        )

        check(
            output is not None,
            f"P{pid}: output exists."
        )

        if output is not None:
            check(
                output["arrival"] == item["arrival"],
                f"P{pid}: arrival matches input."
            )

            check(
                output["burst"] == item["burst"],
                f"P{pid}: burst matches input."
            )

    # 6. Results
    print("\n========== MLFQ POLICY VALIDATION ==========")
    print("Processes:", len(processes))
    print("Segments:", len(segments))
    print("Events:", len(events))
    print("Passed checks:", len(passed))
    print("Failed checks:", len(failures))

    if failures:
        print("\nVALIDATION FAILURES:")
        for failure in failures:
            print("FAIL:", failure)

        print("\nRESULT: POLICY VALIDATION FAILED")
        return False

    print("\nRESULT: CHECKED POLICY CONDITIONS PASSED")
    print(
        "Note: FCFS ordering and complete queue-selection "
        "correctness still require targeted tests."
    )

    return True


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(
            "Usage: python3 tests/validate_policy.py "
            "input.json result.json"
        )
        sys.exit(1)

    sys.exit(
        0 if validate_policy(sys.argv[1], sys.argv[2]) else 1
    )
