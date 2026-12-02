
const express = require("express");
const { spawn } = require("child_process");
const path = require("path");

const app = express();
const PORT = 3000;

const projectDirectory = path.join(__dirname, "..");
const executable = path.join(projectDirectory, "mlfq_api");

app.use(express.json({ limit: "100kb" }));
app.use(express.static(path.join(projectDirectory, "web")));

app.post("/api/schedule", (req, res) => {
    const processes = req.body?.processes;

    if (!Array.isArray(processes) ||
        processes.length === 0 ||
        processes.length > 1000) {
        return res.status(400).json({
            error: "Provide between 1 and 1000 processes."
        });
    }

    for (const process of processes) {
        if (!Number.isSafeInteger(process.arrival) ||
            !Number.isSafeInteger(process.burst) ||
            process.arrival < 0 ||
            process.burst <= 0) {
            return res.status(400).json({
                error: "Arrival must be a non-negative integer and burst must be a positive integer."
            });
        }
    }

    const input = [
        String(processes.length),
        ...processes.map(p => `${p.arrival} ${p.burst}`)
    ].join("\n") + "\n";

    const child = spawn(executable, [], {
        cwd: projectDirectory,
        stdio: ["pipe", "pipe", "pipe"]
    });

    let stdout = "";
    let stderr = "";
    let responded = false;

    const timeout = setTimeout(() => {
        if (!responded) {
            responded = true;
            child.kill();
            res.status(504).json({
                error: "Scheduling process timed out."
            });
        }
    }, 10000);

    child.stdout.setEncoding("utf8");
    child.stderr.setEncoding("utf8");

    child.stdout.on("data", data => {
        stdout += data;

        if (stdout.length > 2 * 1024 * 1024) {
            child.kill();
        }
    });

    child.stderr.on("data", data => {
        stderr += data;
    });

    child.on("error", error => {
        clearTimeout(timeout);

        if (!responded) {
            responded = true;
            console.error("Backend launch error:", error.message);

            res.status(500).json({
                error: "Could not start the C scheduler. Run make first."
            });
        }
    });

    child.on("close", code => {
        clearTimeout(timeout);

        if (responded)
            return;

        responded = true;

        if (code !== 0) {
            console.error("C scheduler error:", stderr);

            return res.status(500).json({
                error: "The C scheduler failed."
            });
        }

        try {
            const result = JSON.parse(stdout);
            return res.json(result);
        } catch (error) {
            console.error("Invalid scheduler JSON:", error.message);

            return res.status(500).json({
                error: "The C scheduler returned invalid JSON."
            });
        }
    });

    child.stdin.on("error", error => {
        console.error("Scheduler input error:", error.message);
    });

    child.stdin.end(input);
});

app.get("/api/health", (req, res) => {
    res.json({
        status: "online",
        scheduler: "C MLFQ backend"
    });
});

app.listen(PORT, "127.0.0.1", () => {
    console.log(`MLFQ Dashboard running at http://localhost:${PORT}`);
});
