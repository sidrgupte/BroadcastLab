const raceConfigurations = {
    torus_2d: [9, 64],
    torus_3d: [27, 64],
    hypercube: [8, 64]
};

const raceBufferLimit = 512 * 1024 ** 2;

const raceTopology = document.getElementById("race-topology");
const raceProcesses = document.getElementById("race-processes");
const raceCount = document.getElementById("race-count");
const raceChunk = document.getElementById("race-chunk");
const raceRun = document.getElementById("race-run");
const raceStatus = document.getElementById("race-status");

function getRaceParameters() {
    return {
        topology: raceTopology.value,
        processes: Number(raceProcesses.value),
        count: Number(raceCount.value),
        chunk_size: Number(raceChunk.value)
    };
}

function updateRaceProcesses() {
    const configurations = raceConfigurations[raceTopology.value];

    raceProcesses.replaceChildren();

    for (const processes of configurations) {
        raceProcesses.add(new Option(processes, processes));
    }

    validateRaceConfiguration();
}

function validateRaceConfiguration() {
    const params = getRaceParameters();

    const bufferBytes = params.processes * params.count * 8;
    const bufferMiB = bufferBytes / 1024 ** 2;

    if (bufferBytes > raceBufferLimit) {
        raceStatus.textContent =
            "Configuration exceeds the 512 MiB buffer limit";

        raceStatus.style.color = "#f87171";
        raceRun.disabled = true;
        return false;
    }

    if (params.chunk_size > params.count) {
        raceStatus.textContent =
            "Chunk size cannot exceed message size";

        raceStatus.style.color = "#f87171";
        raceRun.disabled = true;
        return false;
    }

    raceStatus.textContent =
        `Ready to benchmark · Total buffer: ${bufferMiB.toFixed(1)} MiB`;

    raceStatus.style.color = "var(--cyan)";
    raceRun.disabled = false;

    return true;
}

raceTopology.addEventListener("change", updateRaceProcesses);

raceProcesses.addEventListener("change", validateRaceConfiguration);
raceCount.addEventListener("change", validateRaceConfiguration);
raceChunk.addEventListener("change", validateRaceConfiguration);

updateRaceProcesses();

let raceResults = null;
let raceRunning = false;

async function runRaceBenchmark() {
    if (raceRunning || !validateRaceConfiguration()) return;

    const params = getRaceParameters();
    const controls = [
        raceTopology, raceProcesses,
        raceCount, raceChunk, raceRun
    ];

    raceRunning = true;
    clearRaceResults();

    controls.forEach(control => control.disabled = true);

    raceRun.textContent = "RUNNING...";
    raceStatus.style.color = "var(--cyan)";

    try {
        const response = await fetch("/api/benchmark", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({
                ...params,
                cache_only: true
            })
        });

        const data = await response.json();

        if (!response.ok || data.status !== "completed") {
            throw new Error(data.error || "Benchmark failed");
        }

        raceResults = data;
        displayRaceMetrics();

        raceStatus.textContent = data.source === "cache"
                            ? "Cached benchmark loaded"
                            : "Fresh benchmark completed";

        racePlay.disabled = false;
        racePause.disabled = false;
        raceReset.disabled = false;

        resetRace();

        raceStatus.textContent =
            "Benchmark completed successfully";

        raceStatus.style.color = "var(--pipelined)";

        console.log("Benchmark results:", raceResults);

    } catch (error) {
        raceStatus.textContent = error.message;
        raceStatus.style.color = "#f87171";

        console.error("Benchmark error:", error);

    } finally {
        raceRunning = false;

        controls.forEach(control => control.disabled = false);

        raceRun.textContent = "START RACE";

        if (raceResults !== null) {
            playRace();
        }
    }
}

raceRun.addEventListener("click", runRaceBenchmark);

function getRaceSchedule(params) {
    const n = params.processes;

    switch (params.topology) {
        case "torus_2d": {
            const d = Math.sqrt(n);
            return buildTorus2DSchedule(d, d);
        }

        case "torus_3d": {
            const d = Math.round(Math.cbrt(n));
            return buildTorus3DSchedule(d, d, d);
        }

        case "hypercube":
            return buildHypercubeSchedule(Math.log2(n));

        default:
            throw new Error("Unknown topology");
    }
}

function getRacePositions(params) {
    const n = params.processes;

    return Array.from({ length: n }, (_, rank) => {

        if (params.topology === "torus_2d") {
            const d = Math.sqrt(n);
            const spacing = 210 / (d - 1);

            return {
                x: 95 + (rank % d) * spacing,
                y: 25 + Math.floor(rank / d) * spacing
            };
        }

        if (params.topology === "torus_3d") {
            const d = Math.round(Math.cbrt(n));

            const x = Math.floor(rank / (d * d));
            const y = Math.floor(rank / d) % d;
            const z = rank % d;

            const s = 1 / (d - 1);

            return {
                x: 65 + s * (180 * x + 90 * z),
                y: 185 - s * (130 * y + 30 * z)
            };
        }

        const angle = 2 * Math.PI * rank / n - Math.PI / 2;

        return {
            x: 200 + 105 * Math.cos(angle),
            y: 130 + 105 * Math.sin(angle)
        };
    });
}

function getRaceEdges(params) {
    const edges = [];
    const n = params.processes;

    for (let u = 0; u < n; ++u) {

        if (params.topology === "torus_2d") {
            const d = Math.sqrt(n);
            const x = Math.floor(u / d);
            const y = u % d;

            edges.push([u, x * d + (y + 1) % d]);
            edges.push([u, ((x + 1) % d) * d + y]);
        }

        else if (params.topology === "torus_3d") {
            const d = Math.round(Math.cbrt(n));

            const x = Math.floor(u / (d * d));
            const y = Math.floor(u / d) % d;
            const z = u % d;

            edges.push([
                u, ((x + 1) % d) * d * d + y * d + z
            ]);

            edges.push([
                u, x * d * d + ((y + 1) % d) * d + z
            ]);

            edges.push([
                u, x * d * d + y * d + (z + 1) % d
            ]);
        }

        else {
            const dims = Math.log2(n);

            for (let bit = 0; bit < dims; ++bit) {
                const v = u ^ (1 << bit);

                if (u < v) edges.push([u, v]);
            }
        }
    }

    return edges;
}

function drawRaceNetwork(containerId, params, color) {
    const container = document.getElementById(containerId);

    const positions = getRacePositions(params);
    const edges = getRaceEdges(params);
    const schedule = getRaceSchedule(params);

    const radius = params.processes === 64 ? 4 : 8;

    let svg = `
        <svg viewBox="0 0 400 260"
             xmlns="http://www.w3.org/2000/svg">
    `;

    // Network edges
    for (const [u, v] of edges) {
        const a = positions[u];
        const b = positions[v];

        svg += `
            <line x1="${a.x}" y1="${a.y}"
                  x2="${b.x}" y2="${b.y}"
                  stroke="#64748b"
                  stroke-width="1.5"
                  opacity="0.65"/>
        `;
    }

    // Broadcast tree overlays
    for (let v = 1; v < params.processes; ++v) {
        const u = schedule.parent[v];

        const a = positions[u];
        const b = positions[v];

        svg += `
            <line data-tree-edge="${v}"
                  x1="${a.x}" y1="${a.y}"
                  x2="${b.x}" y2="${b.y}"
                  stroke="${color}"
                  stroke-width="2.5"
                  opacity="0"/>
        `;
    }

    // Network vertices
    positions.forEach((p, rank) => {
        svg += `
            <circle data-rank="${rank}"
                    cx="${p.x}" cy="${p.y}"
                    r="${radius}"
                    fill="${rank === 0 ? color : "#334155"}"
                    stroke="#64748b"
                    stroke-width="1">
                <title>Rank ${rank}</title>
            </circle>
        `;
    });

    svg += "</svg>";

    container.innerHTML = svg;
}

function initializeRaceNetworks() {
    const params = getRaceParameters();

    drawRaceNetwork(
        "race-unchunked", params, "#3b82f6"
    );

    drawRaceNetwork(
        "race-pipelined", params, "#22c55e"
    );
}

raceTopology.addEventListener("change", initializeRaceNetworks);
raceProcesses.addEventListener("change", initializeRaceNetworks);

initializeRaceNetworks();

function updateRaceUnchunked(progress, schedule) {
    const container = document.getElementById("race-unchunked");

    const round = Math.floor(progress * schedule.numRounds);

    container.querySelectorAll("[data-rank]").forEach(node => {
        const rank = Number(node.dataset.rank);
        const informed = schedule.receiveRound[rank] <= round;

        node.setAttribute(
            "fill", informed ? "#3b82f6" : "#334155"
        );
    });

    container.querySelectorAll("[data-tree-edge]").forEach(edge => {
        const rank = Number(edge.dataset.treeEdge);
        const received = schedule.receiveRound[rank] <= round;

        edge.setAttribute("opacity", received ? 1 : 0);
    });
}

function getRacePipelineInterval(schedule) {
    const children = Array(schedule.parent.length).fill(0);

    for (let v = 1; v < schedule.parent.length; ++v) {
        ++children[schedule.parent[v]];
    }

    return Math.max(
        children[0],
        ...children.slice(1).map(n => n + 1)
    );
}

function updateRacePipelined(progress, schedule, params) {
    const container = document.getElementById("race-pipelined");

    const chunks = Math.ceil(params.count / params.chunk_size);
    const interval = getRacePipelineInterval(schedule);

    const totalRounds =
        schedule.numRounds + (chunks - 1) * interval;

    const round = Math.floor(progress * totalRounds);

    function receivedFraction(rank) {
        if (rank === 0) return 1;

        const received = Math.max(0, Math.min(
            chunks,
            1 + Math.floor(
                (round - schedule.receiveRound[rank]) / interval
            )
        ));

        return received / chunks;
    }

    // Update vertices
    container.querySelectorAll("[data-rank]").forEach(node => {
        const rank = Number(node.dataset.rank);
        const fraction = receivedFraction(rank);

        const r = Math.round(51 + (34 - 51) * fraction);
        const g = Math.round(65 + (197 - 65) * fraction);
        const b = Math.round(85 + (94 - 85) * fraction);

        node.setAttribute("fill", `rgb(${r}, ${g}, ${b})`);
        node.setAttribute("fill-opacity", 1);
    });

    // Update broadcast tree edges
    container.querySelectorAll("[data-tree-edge]").forEach(edge => {
        const rank = Number(edge.dataset.treeEdge);
        const fraction = receivedFraction(rank);

        edge.setAttribute("opacity", fraction);
    });
}

function initializeRaceMPI() {
    const container = document.getElementById("race-mpi");

    container.innerHTML = `
        <svg viewBox="0 0 400 260">
            <circle cx="200" cy="130" r="85"
                    fill="none"
                    stroke="#334155"
                    stroke-width="12"/>

            <circle id="race-mpi-ring"
                    cx="200" cy="130" r="85"
                    fill="none"
                    stroke="#f59e0b"
                    stroke-width="12"
                    stroke-linecap="round"
                    stroke-dasharray="${2 * Math.PI * 85}"
                    stroke-dashoffset="${2 * Math.PI * 85}"
                    transform="rotate(-90 200 130)"/>

            <text id="race-mpi-percent"
                  x="200" y="128"
                  text-anchor="middle"
                  font-size="36"
                  font-weight="600"
                  fill="#f59e0b">0%</text>

            <text x="200" y="158"
                  text-anchor="middle"
                  font-size="16"
                  fill="#94a3b8">MPI Collective</text>
        </svg>
    `;
}

function updateRaceMPI(progress) {
    const circumference = 2 * Math.PI * 85;

    document.getElementById("race-mpi-ring").setAttribute(
        "stroke-dashoffset",
        circumference * (1 - progress)
    );

    document.getElementById("race-mpi-percent").textContent =
        `${Math.round(progress * 100)}%`;
}

initializeRaceMPI();

const racePlay = document.getElementById("race-play");
const racePause = document.getElementById("race-pause");
const raceReset = document.getElementById("race-reset");

const raceMethods = ["unchunked", "pipelined", "mpi"];
const raceDuration = 8000;

let raceFrame = null;
let raceElapsed = 0;
let racePreviousTime = null;

function displayRaceMetrics() {
    if (!raceResults) return;

    for (const method of raceMethods) {
        const result = raceResults.results[method];

        const lane = document.querySelector(
            `.race-lane[data-method="${method}"]`
        );

        lane.querySelector(".race-metrics").innerHTML = `
            <span>Speedup: ${result.speedup.toFixed(2)}×</span>
            <span>${result.bandwidth_gbs.toFixed(2)} GB/s</span>
        `;
    }
}

function highlightRaceWinner() {
    if (!raceResults) return;

    const winner = raceMethods.reduce((best, method) =>
        raceResults.results[method].median_ms <
        raceResults.results[best].median_ms
            ? method : best
    );

    document.querySelectorAll(".race-lane").forEach(lane => {
        lane.classList.toggle(
            "winner",
            lane.dataset.method === winner
        );
    });
}

function renderRaceFrame() {
    if (!raceResults) return;

    const params = raceResults.parameters;
    const results = raceResults.results;
    const schedule = getRaceSchedule(params);

    const maxTime = Math.max(
        ...raceMethods.map(m => results[m].median_ms)
    );

    for (const method of raceMethods) {
        const time = results[method].median_ms;
        const duration = raceDuration * time / maxTime;

        const progress = Math.min(1, raceElapsed / duration);

        const lane = document.querySelector(
            `.race-lane[data-method="${method}"]`
        );

        lane.querySelector(".race-progress").style.width =
            `${progress * 100}%`;

        lane.querySelector(".race-time").textContent =
            `${(time * progress).toFixed(3)} ms`;

        if (method === "unchunked") {
            updateRaceUnchunked(progress, schedule);
        }
        else if (method === "pipelined") {
            updateRacePipelined(progress, schedule, params);
        }
        else {
            updateRaceMPI(progress);
        }
    }
}

function animateRace(timestamp) {
    if (racePreviousTime !== null) {
        raceElapsed += timestamp - racePreviousTime;
    }

    racePreviousTime = timestamp;
    raceElapsed = Math.min(raceElapsed, raceDuration);

    renderRaceFrame();

    if (raceElapsed < raceDuration) {
        raceFrame = requestAnimationFrame(animateRace);
    }
    else {
        pauseRace();
        raceStatus.textContent = "Race completed";
        highlightRaceWinner();
    }
}

function playRace() {
    if (!raceResults || raceRunning || raceFrame !== null) return;

    if (raceElapsed >= raceDuration) {
        raceElapsed = 0;
    }

    racePreviousTime = null;
    raceStatus.textContent = "Replaying benchmark results...";

    raceFrame = requestAnimationFrame(animateRace);
}

function pauseRace() {
    if (raceFrame !== null) {
        cancelAnimationFrame(raceFrame);
    }

    raceFrame = null;
    racePreviousTime = null;
}

function resetRace() {
    pauseRace();
    raceElapsed = 0;

    renderRaceFrame();

    document.querySelectorAll(".race-lane").forEach(lane => {
        lane.classList.remove("winner");
    });
}

function clearRaceResults() {
    pauseRace();

    raceResults = null;
    raceElapsed = 0;

    racePlay.disabled = true;
    racePause.disabled = true;
    raceReset.disabled = true;

    document.querySelectorAll(".race-lane").forEach(lane => {
        lane.querySelector(".race-progress").style.width = "0%";
        lane.querySelector(".race-time").textContent = "— ms";
        lane.querySelector(".race-metrics").textContent = "";
        lane.classList.remove("winner");
    });

    initializeRaceNetworks();
    updateRaceMPI(0);
}

racePlay.addEventListener("click", playRace);
racePause.addEventListener("click", pauseRace);
raceReset.addEventListener("click", resetRace);

[raceTopology, raceProcesses, raceCount, raceChunk]
    .forEach(control => {
        control.addEventListener("change", clearRaceResults);
    });