const grayCode = ["00", "01", "11", "10"];

function torusToHypercube(rank) {

    const i = Math.floor(rank / 16);
    const j = Math.floor(rank / 4) % 4;
    const k = rank % 4;

    const binary = grayCode[i] + grayCode[j] + grayCode[k];

    return parseInt(binary, 2);
}

async function verifyIsomorphism() {

    const A = await loadMatrix("adjacency_torus_3d.csv");
    const B = await loadMatrix("adjacency_hypercube.csv");

    const mapped = new Set();

    for (let u = 0; u < 64; ++u) {
        mapped.add(torusToHypercube(u));
    }

    let mismatches = 0;

    for (let u = 0; u < 64; ++u) {
        for (let v = 0; v < 64; ++v) {

            const p = torusToHypercube(u);
            const q = torusToHypercube(v);

            if (A[u][v] !== B[p][q]) {
                ++mismatches;
            }
        }
    }

    return {
        uniqueVertices: mapped.size,
        bijective: mapped.size === 64,
        pairsChecked: 64 * 64,
        adjacencyMismatches: mismatches,
        adjacencyPreserved: mismatches === 0
    };
}

function drawIsomorphism(containerId) {

    const container = document.getElementById(containerId);

    container.innerHTML = `
        <div class="iso-coordinates">
            ${["i", "j", "k"].map(c => `
                <div class="iso-coordinate">
                    <label>Coordinate ${c}</label>

                    <select id="iso-${c}">
                        <option value="0">0</option>
                        <option value="1">1</option>
                        <option value="2">2</option>
                        <option value="3">3</option>
                    </select>

                    <div class="iso-arrow">↓</div>

                    <div class="iso-bits" id="gray-${c}">
                        00
                    </div>
                </div>
            `).join("")}
        </div>

        <div class="iso-arrow">↓</div>

        <div class="iso-binary" id="iso-binary">
            000000
        </div>

        <div class="two-column">
            <div class="panel">
                <div class="panel-title">3D Torus Rank</div>
                <div class="iso-rank" id="iso-torus-rank">0</div>
            </div>

            <div class="panel">
                <div class="panel-title">Hypercube Rank</div>
                <div class="iso-rank" id="iso-cube-rank">0</div>
            </div>
        </div>
    `;

    function update() {

        const i = Number(document.getElementById("iso-i").value);
        const j = Number(document.getElementById("iso-j").value);
        const k = Number(document.getElementById("iso-k").value);

        const coordinates = [i, j, k];
        const names = ["i", "j", "k"];

        for (let n = 0; n < 3; ++n) {
            document.getElementById(`gray-${names[n]}`)
                .textContent = grayCode[coordinates[n]];
        }

        const binary = coordinates.map(c => grayCode[c]).join("");

        const torusRank = 16 * i + 4 * j + k;
        const cubeRank = torusToHypercube(torusRank);

        document.getElementById("iso-binary").textContent = binary;
        document.getElementById("iso-torus-rank").textContent = torusRank;
        document.getElementById("iso-cube-rank").textContent = cubeRank;
    }

    container.querySelectorAll("select").forEach(select => {
        select.addEventListener("change", update);
    });

    update();
}

function relabelHypercubeMatrix(matrix) {

    const n = matrix.length;

    const result = Array.from(
        { length: n },
        () => Array(n).fill(0)
    );

    for (let i = 0; i < n; ++i) {
        for (let j = 0; j < n; ++j) {

            const p = torusToHypercube(i);
            const q = torusToHypercube(j);

            result[i][j] = matrix[p][q];
        }
    }

    return result;
}

async function verifyDistancePreservation() {

    const DT = await loadMatrix("distance_torus_3d.csv");
    const DH = await loadMatrix("distance_hypercube.csv");

    const relabeled = relabelHypercubeMatrix(DH);

    let mismatches = 0;

    for (let i = 0; i < 64; ++i) {
        for (let j = 0; j < 64; ++j) {

            if (DT[i][j] !== relabeled[i][j]) {
                ++mismatches;
            }
        }
    }

    return {
        pairsChecked: 4096,
        distanceMismatches: mismatches,
        distancePreserved: mismatches === 0
    };
}

async function drawMatrixEquivalence(containerId) {

    const AT = await loadMatrix("adjacency_torus_3d.csv");
    const AH = await loadMatrix("adjacency_hypercube.csv");

    const relabeled = relabelHypercubeMatrix(AH);

    const container = document.getElementById(containerId);

    container.innerHTML = `
        <div class="three-column">
            <div class="panel">
                <div class="panel-title">3D Torus</div>
                <div id="equiv-torus"></div>
            </div>

            <div class="panel">
                <div class="panel-title">6D Hypercube</div>
                <div id="equiv-cube"></div>
            </div>

            <div class="panel">
                <div class="panel-title">Relabeled Hypercube</div>
                <div id="equiv-relabeled"></div>
            </div>
        </div>
    `;

    async function drawMatrix(id, matrix) {

        const trace = {
            z: matrix,
            type: "heatmap",
            zmin: 0,
            zmax: 1,

            colorscale: [
                [0, "#111c2e"],
                [1, "#22d3ee"]
            ],

            showscale: false,

            hovertemplate:
                "A[%{y}, %{x}] = %{z}<extra></extra>"
        };

        const layout = {
            height: 320,

            paper_bgcolor: "#111c2e",
            plot_bgcolor: "#111c2e",

            font: {
                color: "#94a3b8",
                size: 12
            },

            margin: {
                l: 30, r: 10,
                t: 10, b: 30
            },

            xaxis: {
                constrain: "domain"
            },

            yaxis: {
                autorange: "reversed",
                scaleanchor: "x",
                scaleratio: 1
            }
        };

        await Plotly.newPlot(id, [trace], layout, {
            responsive: true,
            displayModeBar: false
        });
    }

    await Promise.all([
        drawMatrix("equiv-torus", AT),
        drawMatrix("equiv-cube", AH),
        drawMatrix("equiv-relabeled", relabeled)
    ]);
}