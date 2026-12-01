function buildRingSchedule(n) {

    const parent = Array(n).fill(-1);
    const receiveRound = Array(n).fill(-1);

    receiveRound[0] = 0;

    // Forward branch
    for (let v = 1; v <= Math.floor(n / 2); ++v) {
        parent[v] = v - 1;
        receiveRound[v] = v;
    }

    // Backward branch
    for (let v = n - 1; v > Math.floor(n / 2); --v) {
        parent[v] = (v + 1) % n;
        receiveRound[v] = n - v + 1;
    }

    const numRounds = Math.ceil(n / 2);

    return { parent, receiveRound, numRounds };
}


function buildTorus2DSchedule(nx, ny) {

    const xSchedule = buildRingSchedule(nx);
    const ySchedule = buildRingSchedule(ny);

    const parent = Array(nx * ny).fill(-1);
    const receiveRound = Array(nx * ny).fill(-1);

    receiveRound[0] = 0;

    // Phase I: Vertical propagation
    for (let x = 1; x < nx; ++x) {

        const v = x * ny;

        parent[v] = xSchedule.parent[x] * ny;
        receiveRound[v] = xSchedule.receiveRound[x];
    }

    // Phase II: Horizontal propagation
    for (let x = 0; x < nx; ++x) {
        for (let y = 1; y < ny; ++y) {

            const v = x * ny + y;

            parent[v] = x * ny + ySchedule.parent[y];

            receiveRound[v] =
                xSchedule.numRounds +
                ySchedule.receiveRound[y];
        }
    }

    const numRounds =
        xSchedule.numRounds + ySchedule.numRounds;

    return { parent, receiveRound, numRounds };
}

function createBroadcastAnimation(containerId, schedule, drawFrame) {

    const container = document.getElementById(containerId);

    let round = 0;
    let timer = null;

    container.innerHTML = `
        <div class="broadcast-status">
            <span class="broadcast-round"></span>
            <span class="broadcast-informed"></span>
        </div>

        <div class="broadcast-network"></div>

        <div class="broadcast-controls">
            <button data-action="play">Play</button>
            <button data-action="pause">Pause</button>
            <button data-action="previous">Previous</button>
            <button data-action="next">Next</button>
            <button data-action="reset">Reset</button>

            <select class="broadcast-speed">
                <option value="1500">0.5x</option>
                <option value="750" selected>1x</option>
                <option value="375">2x</option>
            </select>
        </div>
    `;

    const network = container.querySelector(".broadcast-network");
    const speed = container.querySelector(".broadcast-speed");

    function render() {

        const informed = schedule.receiveRound.filter(
            t => t >= 0 && t <= round
        ).length;

        container.querySelector(".broadcast-round").textContent =
            `Round: ${round} / ${schedule.numRounds}`;

        container.querySelector(".broadcast-informed").textContent =
            `Informed: ${informed} / ${schedule.parent.length}`;

        drawFrame(network, schedule, round);
    }

    function pause() {
        clearInterval(timer);
        timer = null;
    }

    function next() {

        if (round < schedule.numRounds) {
            ++round;
            render();
        }

        if (round === schedule.numRounds) {
            pause();
        }
    }

    function play() {

        if (timer !== null) return;

        if (round === schedule.numRounds) {
            round = 0;
            render();
        }

        timer = setInterval(next, Number(speed.value));
    }

    function previous() {
        pause();
        round = Math.max(0, round - 1);
        render();
    }

    function reset() {
        pause();
        round = 0;
        render();
    }

    const actions = {
        play,
        pause,
        previous,
        next: () => {
            pause();
            next();
        },
        reset
    };

    container.querySelectorAll("[data-action]").forEach(button => {
        button.addEventListener("click", actions[button.dataset.action]);
    });

    speed.addEventListener("change", () => {
        if (timer !== null) {
            pause();
            play();
        }
    });

    render();

    return { play, pause, reset };
}

function drawTorus2DBroadcast(container, schedule, round) {

    const nx = 8;
    const ny = 8;

    const spacing = 60;
    const margin = 65;
    const width = 550;
    const height = 550;

    function position(rank) {
        return {
            x: margin + (rank % ny) * spacing,
            y: margin + Math.floor(rank / ny) * spacing
        };
    }

    function edgePath(u, v) {

        const a = position(u);
        const b = position(v);

        // Horizontal periodic edge
        if (a.y === b.y && Math.abs(a.x - b.x) > spacing) {
            return `M ${a.x} ${a.y}
                    Q ${(a.x + b.x) / 2} ${a.y - 45}
                      ${b.x} ${b.y}`;
        }

        // Vertical periodic edge
        if (a.x === b.x && Math.abs(a.y - b.y) > spacing) {
            return `M ${a.x} ${a.y}
                    Q ${a.x - 45} ${(a.y + b.y) / 2}
                      ${b.x} ${b.y}`;
        }

        return `M ${a.x} ${a.y} L ${b.x} ${b.y}`;
    }

    let svg = `
        <svg viewBox="0 0 ${width} ${height}"
             xmlns="http://www.w3.org/2000/svg">
    `;

    // Draw all network edges
    for (let x = 0; x < nx; ++x) {
        for (let y = 0; y < ny; ++y) {

            const u = x * ny + y;

            const right = x * ny + (y + 1) % ny;
            const down = ((x + 1) % nx) * ny + y;

            for (const v of [right, down]) {

                const periodic =
                    Math.abs(u - v) === ny - 1 ||
                    Math.abs(u - v) === (nx - 1) * ny;

                svg += `
                    <path d="${edgePath(u, v)}"
                          fill="none"
                          stroke="${periodic ? "#22d3ee" : "#334155"}"
                          stroke-width="1.5"
                          stroke-dasharray="${periodic ? "5 5" : "none"}"
                          opacity="${periodic ? 0.25 : 0.8}"/>
                `;
            }
        }
    }

    // Highlight broadcast tree edges
    for (let v = 1; v < nx * ny; ++v) {

        const t = schedule.receiveRound[v];

        if (t < 0 || t > round) continue;

        const u = schedule.parent[v];
        const active = t === round;

        svg += `
            <path d="${edgePath(u, v)}"
                  fill="none"
                  stroke="${active ? "#22d3ee" : "#3b82f6"}"
                  stroke-width="${active ? 4 : 2.5}"
                  opacity="${active ? 1 : 0.65}"/>
        `;
    }

    // Draw vertices
    for (let v = 0; v < nx * ny; ++v) {

        const p = position(v);
        const t = schedule.receiveRound[v];

        const informed = t >= 0 && t <= round;
        const active = v !== 0 && t === round;

        const color = v === 0
            ? "#22c55e"
            : informed ? "#2563eb" : "#334155";

        svg += `
            <circle cx="${p.x}" cy="${p.y}" r="17"
                    fill="${color}"
                    stroke="${active ? "#22d3ee" : "#64748b"}"
                    stroke-width="${active ? 3 : 1}">
                <title>Rank ${v} | Receive round: ${t}</title>
            </circle>

            <text x="${p.x}" y="${p.y + 5}"
                  text-anchor="middle"
                  font-size="14"
                  fill="#f1f5f9">${v}</text>
        `;
    }

    svg += "</svg>";

    container.innerHTML = svg;
}

function buildTorus3DSchedule(nx, ny, nz) {

    const xSchedule = buildRingSchedule(nx);
    const ySchedule = buildRingSchedule(ny);
    const zSchedule = buildRingSchedule(nz);

    const n = nx * ny * nz;

    const parent = Array(n).fill(-1);
    const receiveRound = Array(n).fill(-1);

    receiveRound[0] = 0;

    // Phase I: Broadcast along x
    for (let x = 1; x < nx; ++x) {

        const v = x * ny * nz;

        parent[v] = xSchedule.parent[x] * ny * nz;
        receiveRound[v] = xSchedule.receiveRound[x];
    }

    // Phase II: Broadcast along y
    for (let x = 0; x < nx; ++x) {
        for (let y = 1; y < ny; ++y) {

            const v = x * ny * nz + y * nz;

            parent[v] =
                x * ny * nz + ySchedule.parent[y] * nz;

            receiveRound[v] =
                xSchedule.numRounds +
                ySchedule.receiveRound[y];
        }
    }

    // Phase III: Broadcast along z
    for (let x = 0; x < nx; ++x) {
        for (let y = 0; y < ny; ++y) {
            for (let z = 1; z < nz; ++z) {

                const v = x * ny * nz + y * nz + z;

                parent[v] =
                    x * ny * nz + y * nz +
                    zSchedule.parent[z];

                receiveRound[v] =
                    xSchedule.numRounds +
                    ySchedule.numRounds +
                    zSchedule.receiveRound[z];
            }
        }
    }

    const numRounds =
        xSchedule.numRounds +
        ySchedule.numRounds +
        zSchedule.numRounds;

    return { parent, receiveRound, numRounds };
}

function buildHypercubeSchedule(numDims) {

    const n = 1 << numDims;

    const parent = Array(n).fill(-1);
    const receiveRound = Array(n).fill(-1);

    receiveRound[0] = 0;

    const bitOrder = numDims === 6
        ? [4, 5, 2, 3, 0, 1]
        : Array.from({ length: numDims }, (_, k) => k);

    const informed = [0];

    for (let k = 0; k < numDims; ++k) {

        const mask = 1 << bitOrder[k];
        const numInformed = informed.length;

        for (let i = 0; i < numInformed; ++i) {

            const u = informed[i];
            const v = u ^ mask;

            parent[v] = u;
            receiveRound[v] = k + 1;

            informed.push(v);
        }
    }

    return {
        parent,
        receiveRound,
        numRounds: numDims
    };
}

function drawHypercubeBroadcast(container, schedule, round) {

    const n = 64;
    const width = 600;
    const height = 600;
    const center = 300;
    const radius = 245;

    function position(rank) {

        const angle = 2 * Math.PI * rank / n - Math.PI / 2;

        return {
            x: center + radius * Math.cos(angle),
            y: center + radius * Math.sin(angle)
        };
    }

    let svg = `
        <svg viewBox="0 0 ${width} ${height}"
             xmlns="http://www.w3.org/2000/svg">
    `;

    // Draw all hypercube edges
    for (let u = 0; u < n; ++u) {
        for (let bit = 0; bit < 6; ++bit) {

            const v = u ^ (1 << bit);

            if (v <= u) continue;

            const a = position(u);
            const b = position(v);

            svg += `
                <line x1="${a.x}" y1="${a.y}"
                      x2="${b.x}" y2="${b.y}"
                      stroke="#47617e"
                      stroke-width="1"
                      opacity="0.15"/>
            `;
        }
    }

    // Highlight broadcast tree edges
    for (let v = 1; v < n; ++v) {

        const t = schedule.receiveRound[v];

        if (t < 0 || t > round) continue;

        const u = schedule.parent[v];

        const a = position(u);
        const b = position(v);

        const active = t === round;

        svg += `
            <line x1="${a.x}" y1="${a.y}"
                  x2="${b.x}" y2="${b.y}"
                  stroke="${active ? "#22d3ee" : "#3b82f6"}"
                  stroke-width="${active ? 3 : 1.8}"
                  opacity="${active ? 1 : 0.6}"/>
        `;
    }

    // Draw vertices
    for (let v = 0; v < n; ++v) {

        const p = position(v);
        const t = schedule.receiveRound[v];

        const informed = t >= 0 && t <= round;
        const active = v !== 0 && t === round;

        const color = v === 0
            ? "#22c55e"
            : informed ? "#2563eb" : "#334155";

        svg += `
            <circle cx="${p.x}" cy="${p.y}" r="9"
                    fill="${color}"
                    stroke="${active ? "#22d3ee" : "#64748b"}"
                    stroke-width="${active ? 2.5 : 0.8}">

                <title>
                    Rank ${v} |
                    Binary: ${v.toString(2).padStart(6, "0")} |
                    Receive round: ${t}
                </title>

            </circle>
        `;

        const angle = 2 * Math.PI * v / n - Math.PI / 2;

        const labelX = center + (radius + 23) * Math.cos(angle);
        const labelY = center + (radius + 23) * Math.sin(angle);

        svg += `
            <text x="${labelX}" y="${labelY + 4}"
                  text-anchor="middle"
                  font-size="12"
                  fill="#f1f5f9">${v}</text>
        `;
    }

    svg += "</svg>";

    container.innerHTML = svg;
}

let torus2DAnimation = null;

function initializeTorus2DBroadcast() {

    if (torus2DAnimation !== null) return;

    torus2DAnimation = createBroadcastAnimation(
        "torus-2d-animation",
        buildTorus2DSchedule(8, 8),
        drawTorus2DBroadcast
    );
}

let torus3DAnimation = null;

function initializeTorus3DBroadcast() {

    if (torus3DAnimation !== null) return;

    torus3DAnimation = createBroadcastAnimation(
        "torus-3d-animation",
        buildTorus3DSchedule(4, 4, 4),
        window.drawTorus3DBroadcast
    );
}

let hypercubeAnimation = null;

function initializeHypercubeBroadcast() {

    if (hypercubeAnimation !== null) return;

    hypercubeAnimation = createBroadcastAnimation(
        "hypercube-animation",
        buildHypercubeSchedule(6),
        drawHypercubeBroadcast
    );
}

let pipelineAnimation = null;

function initializePipelineBroadcast() {

    if (pipelineAnimation !== null) return;

    pipelineAnimation = createPipelineAnimation(
        "pipeline-animation"
    );
}