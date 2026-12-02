
const rows = document.getElementById("processRows");
const message = document.getElementById("message");
const runButton = document.getElementById("runButton");
const playButton = document.getElementById("playButton");

let processCount = 0;
let lastResult = null;
let animationTimer = null;

function addProcess(arrival = 0, burst = 5) {
    processCount++;

    const tr = document.createElement("tr");

    tr.innerHTML = `
        <td>P${processCount}</td>
        <td><input type="number" min="0" step="1"
            class="arrival" value="${arrival}"></td>
        <td><input type="number" min="1" step="1"
            class="burst" value="${burst}"></td>
        <td><button class="remove" type="button">Remove</button></td>
    `;

    tr.querySelector(".remove").addEventListener("click", () => {
        tr.remove();
        renumberProcesses();
    });

    rows.appendChild(tr);
}

function renumberProcesses() {
    processCount = 0;

    [...rows.children].forEach(row => {
        processCount++;
        row.cells[0].textContent = `P${processCount}`;
    });
}

function resetDashboard() {
    clearInterval(animationTimer);
    animationTimer = null;
    lastResult = null;

    const ids = [
        "utilization", "busy", "idle", "elapsed",
        "avgWaiting", "avgTurnaround", "avgResponse"
    ];

    ids.forEach(id => {
        document.getElementById(id).textContent = "—";
    });

    document.getElementById("resultsRows").innerHTML =
        '<tr><td colspan="8">No results yet.</td></tr>';

    document.getElementById("gantt").textContent =
        "Run the scheduler to generate the Gantt chart.";

    document.getElementById("timeline").innerHTML = "";

    document.getElementById("events").textContent =
        "Events will appear after scheduling.";

    document.getElementById("playStatus").textContent = "";

    for (let i = 0; i < 3; i++) {
        document.getElementById(`queue${i}`).textContent =
            "No execution data";
    }

    playButton.disabled = true;
    playButton.textContent = "▶ Play Animation";
}

function showMetrics(stats, processes) {
    document.getElementById("utilization").textContent =
        `${Number(stats.utilization).toFixed(2)}%`;

    document.getElementById("busy").textContent =
        `${stats.busy} ms`;

    document.getElementById("idle").textContent =
        `${stats.idle} ms`;

    document.getElementById("elapsed").textContent =
        `${stats.elapsed} ms`;

    const count = processes.length;

    if (count === 0)
        return;

    const avgWaiting = processes.reduce(
        (sum, p) => sum + p.waiting, 0
    ) / count;

    const avgTurnaround = processes.reduce(
        (sum, p) => sum + p.turnaround, 0
    ) / count;

    const avgResponse = processes.reduce(
        (sum, p) => sum + p.response, 0
    ) / count;

    document.getElementById("avgWaiting").textContent =
        `${avgWaiting.toFixed(2)} ms`;

    document.getElementById("avgTurnaround").textContent =
        `${avgTurnaround.toFixed(2)} ms`;

    document.getElementById("avgResponse").textContent =
        `${avgResponse.toFixed(2)} ms`;
}

function showProcesses(processes) {
    const tbody = document.getElementById("resultsRows");
    tbody.innerHTML = "";

    processes.forEach(p => {
        const tr = document.createElement("tr");
        tr.dataset.pid = p.pid;

        tr.innerHTML = `
            <td>P${p.pid}</td>
            <td>${p.arrival}</td>
            <td>${p.burst}</td>
            <td>${p.completion}</td>
            <td>${p.turnaround}</td>
            <td>${p.waiting}</td>
            <td>${p.response}</td>
            <td><span class="tag">Not Started</span></td>
        `;

        tbody.appendChild(tr);
    });

    updateProcessStatuses(0, 0);
}

function updateProcessStatuses(currentTime, runningPid) {
    if (!lastResult)
        return;

    const processRows = document.querySelectorAll(
        "#resultsRows tr[data-pid]"
    );

    processRows.forEach(row => {
        const pid = Number(row.dataset.pid);

        const process = lastResult.processes.find(
            p => p.pid === pid
        );

        if (!process)
            return;

        let status;

        if (process.completion <= currentTime) {
            status = "Completed";
        } else if (process.arrival > currentTime) {
            status = "Not Arrived";
        } else if (pid === runningPid) {
            status = "Running";
        } else {
            status = "Ready";
        }

        const statusCell = row.cells[7];
        statusCell.innerHTML = "";

        const tag = document.createElement("span");
        tag.className = "tag";
        tag.textContent = status;

        statusCell.appendChild(tag);
    });
}

function showQueues(segments) {
    const seen = [new Set(), new Set(), new Set()];

    segments.forEach(segment => {
        if (segment.pid > 0 &&
            segment.queue >= 0 &&
            segment.queue <= 2) {
            seen[segment.queue].add(segment.pid);
        }
    });

    for (let level = 0; level < 3; level++) {
        const target = document.getElementById(`queue${level}`);
        target.innerHTML = "";

        if (seen[level].size === 0) {
            target.textContent = "No process executed";
            continue;
        }

        [...seen[level]].forEach(pid => {
            const chip = document.createElement("span");
            chip.className = "process-chip";
            chip.textContent = `P${pid}`;
            target.appendChild(chip);
        });
    }
}

function showGantt(segments) {
    const gantt = document.getElementById("gantt");
    const timeline = document.getElementById("timeline");

    gantt.innerHTML = "";
    timeline.innerHTML = "";

    segments.forEach((segment, index) => {
        const block = document.createElement("div");
        block.className = "gantt-segment";

        if (segment.pid === 0)
            block.classList.add("idle");

        block.dataset.index = index;

        const label = segment.pid === 0
            ? "IDLE"
            : `P${segment.pid} · Q${segment.queue}`;

        block.innerHTML = `
            <strong>${label}</strong>
            <small>${segment.start} – ${segment.end} ms</small>
        `;

        gantt.appendChild(block);

        const time = document.createElement("span");
        time.textContent = `${segment.start} → ${segment.end}`;
        timeline.appendChild(time);
    });

    if (segments.length) {
        const finalTime = document.createElement("span");
        finalTime.textContent =
            String(segments[segments.length - 1].end);
        timeline.appendChild(finalTime);
    }

    playButton.disabled = segments.length === 0;
}

function showEvents(events) {
    const container = document.getElementById("events");
    container.innerHTML = "";

    if (!Array.isArray(events) || events.length === 0) {
        container.textContent =
            "No preemption, demotion or aging promotion events recorded.";
        return;
    }

    const descriptions = {
        PREEMPTION: "was preempted",
        DEMOTION: "was demoted",
        AGING_PROMOTION: "was promoted through priority aging"
    };

    events.forEach(event => {
        const item = document.createElement("div");

        let eventClass = "";
        const description =
            descriptions[event.type] || "experienced an event";

        if (event.type === "AGING_PROMOTION")
            eventClass = "promotion";

        if (event.type === "PREEMPTION")
            eventClass = "preemption";

        item.className = `event ${eventClass}`;

        item.textContent =
            `P${event.pid} ${description}: ` +
            `Q${event.fromQueue} → Q${event.toQueue} ` +
            `at ${event.time} ms`;

        container.appendChild(item);
    });
}

async function runScheduler() {
    clearInterval(animationTimer);
    message.textContent = "Running C scheduler...";
    runButton.disabled = true;

    resetDashboard();

    const processInputs = [...rows.children];

    if (processInputs.length === 0) {
        message.textContent = "Add at least one process.";
        runButton.disabled = false;
        return;
    }

    const processes = [];

    for (const row of processInputs) {
        const arrival = Number(
            row.querySelector(".arrival").value
        );

        const burst = Number(
            row.querySelector(".burst").value
        );

        if (!Number.isSafeInteger(arrival) ||
            !Number.isSafeInteger(burst) ||
            arrival < 0 || burst <= 0) {
            message.textContent =
                "Enter valid arrival and burst times.";
            runButton.disabled = false;
            return;
        }

        processes.push({ arrival, burst });
    }

    try {
        const response = await fetch("/api/schedule", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({ processes })
        });

        const result = await response.json();

        if (!response.ok)
            throw new Error(result.error || "Scheduling failed");

        if (!Array.isArray(result.events))
            throw new Error("C backend did not return event data.");

        lastResult = result;

        showMetrics(result.stats, result.processes);
        showProcesses(result.processes);
        showQueues(result.segments);
        showGantt(result.segments);
        showEvents(result.events);

        message.textContent =
            "Scheduling completed successfully. Press Play Animation to view process execution.";

    } catch (error) {
        message.textContent = error.message;

    } finally {
        runButton.disabled = false;
    }
}

function playAnimation() {
    if (!lastResult || !lastResult.segments.length)
        return;

    clearInterval(animationTimer);

    const blocks = [
        ...document.querySelectorAll(".gantt-segment")
    ];

    let index = 0;

    blocks.forEach(block => block.classList.remove("active"));

    playButton.disabled = true;
    playButton.textContent = "Playing...";

    const advance = () => {
        blocks.forEach(block => block.classList.remove("active"));

        if (index >= blocks.length) {
            clearInterval(animationTimer);
            animationTimer = null;

            const finalTime =
                lastResult.stats.elapsed;

            updateProcessStatuses(finalTime, 0);

            playButton.disabled = false;
            playButton.textContent = "↻ Replay Animation";

            document.getElementById("playStatus").textContent =
                "Execution timeline animation completed.";

            return;
        }

        const segment = lastResult.segments[index];

        blocks[index].classList.add("active");

        updateProcessStatuses(segment.start, segment.pid);

        document.getElementById("playStatus").textContent =
            segment.pid === 0
                ? `CPU idle: ${segment.start}–${segment.end} ms`
                : `Executing P${segment.pid} in Q${segment.queue}: ` +
                  `${segment.start}–${segment.end} ms`;

        index++;
    };

    advance();
    animationTimer = setInterval(advance, 900);
}

document.getElementById("addProcess").addEventListener(
    "click", () => addProcess(0, 5)
);

document.getElementById("runButton").addEventListener(
    "click", runScheduler
);

document.getElementById("resetButton").addEventListener("click", () => {
    resetDashboard();

    rows.innerHTML = "";
    processCount = 0;

    addProcess(0, 20);
    addProcess(2, 5);
    addProcess(4, 8);

    message.textContent = "";
});

playButton.addEventListener("click", playAnimation);

addProcess(0, 20);
addProcess(2, 5);
addProcess(4, 8);
