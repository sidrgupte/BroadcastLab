async function loadMatrix(filename) {
    const response = await fetch(
        `/assets-local/data/topology/${filename}`
    );

    if (!response.ok) {
        throw new Error(`Failed to load ${filename}`);
    }

    const text = await response.text();

    return text.trim()
        .split(/\r?\n/)
        .map(row => row.split(",").map(Number));
}

async function drawTorus2D(containerId) {
    const A = await loadMatrix("adjacency_torus_2d.csv");

    const container = document.getElementById(containerId);
    const ns = "http://www.w3.org/2000/svg";

    const svg = document.createElementNS(ns, "svg");
    svg.setAttribute("viewBox", "0 0 400 400");
    svg.setAttribute("width", "100%");
    svg.setAttribute("height", "100%");

    const L = 8;
    const spacing = 36;
    const offset = 74;

    function position(rank) {
        return {
            x: offset + (rank % L) * spacing,
            y: offset + Math.floor(rank / L) * spacing
        };
    }

    // Draw edges
    for (let u = 0; u < A.length; ++u) {
        for (let v = u + 1; v < A.length; ++v) {

            if (A[u][v] !== 1) continue;

            const p = position(u);
            const q = position(v);

            const periodic =
                Math.abs(p.x - q.x) > spacing ||
                Math.abs(p.y - q.y) > spacing;

            const edge = document.createElementNS(ns, "path");

            if (periodic) {
                let cx = (p.x + q.x) / 2;
                let cy = (p.y + q.y) / 2;

                if (p.y === q.y) {
                    cy -= 65;
                } else {
                    cx -= 65;
                }

                edge.setAttribute(
                    "d",
                    `M ${p.x} ${p.y} Q ${cx} ${cy} ${q.x} ${q.y}`
                );

                edge.setAttribute("stroke", "#22d3ee");
                edge.setAttribute("stroke-dasharray", "4 4");
                edge.setAttribute("opacity", "0.4");

            } else {
                edge.setAttribute(
                    "d",
                    `M ${p.x} ${p.y} L ${q.x} ${q.y}`
                );

                edge.setAttribute("stroke", "#47617e");
            }

            edge.setAttribute("fill", "none");
            edge.setAttribute("stroke-width", "1.2");

            svg.appendChild(edge);
        }
    }

    // Draw vertices
    for (let rank = 0; rank < A.length; ++rank) {

        const p = position(rank);

        const node = document.createElementNS(ns, "circle");

        node.setAttribute("cx", p.x);
        node.setAttribute("cy", p.y);
        node.setAttribute("r", "11");

        node.setAttribute(
            "fill", rank === 0 ? "#22c55e" : "#172c46"
        );

        node.setAttribute("stroke", "#60a5fa");

        const tooltip = document.createElementNS(ns, "title");
        tooltip.textContent = `Rank ${rank}`;

        node.appendChild(tooltip);
        svg.appendChild(node);

        const label = document.createElementNS(ns, "text");

        label.setAttribute("x", p.x);
        label.setAttribute("y", p.y + 3);
        label.setAttribute("text-anchor", "middle");
        label.setAttribute("font-size", "9");
        label.setAttribute("fill", "#f1f5f9");
        label.setAttribute("pointer-events", "none");

        label.textContent = rank;

        svg.appendChild(label);
    }

    container.replaceChildren(svg);
}

async function drawHypercube(containerId) {

    const A = await loadMatrix("adjacency_hypercube.csv");
    const container = document.getElementById(containerId);
    const ns = "http://www.w3.org/2000/svg";

    const svg = document.createElementNS(ns, "svg");

    svg.setAttribute("viewBox", "0 0 440 440");
    svg.setAttribute("width", "100%");
    svg.setAttribute("height", "100%");

    const center = 220;
    const radius = 175;

    const colors = [
        "#60a5fa",
        "#22d3ee",
        "#a78bfa",
        "#f59e0b",
        "#f472b6",
        "#94a3b8"
    ];

    function position(rank, r = radius) {

        const angle =
            2 * Math.PI * rank / A.length - Math.PI / 2;

        return {
            x: center + r * Math.cos(angle),
            y: center + r * Math.sin(angle)
        };
    }

    // Draw edges
    for (let u = 0; u < A.length; ++u) {
        for (let v = u + 1; v < A.length; ++v) {

            if (A[u][v] !== 1) continue;

            const p = position(u);
            const q = position(v);

            const bit = Math.log2(u ^ v);

            const edge = document.createElementNS(ns, "line");

            edge.setAttribute("x1", p.x);
            edge.setAttribute("y1", p.y);
            edge.setAttribute("x2", q.x);
            edge.setAttribute("y2", q.y);

            edge.setAttribute("stroke", colors[bit]);
            edge.setAttribute("stroke-width", "1");
            edge.setAttribute("opacity", "0.35");

            svg.appendChild(edge);
        }
    }

    // Draw vertices
    for (let rank = 0; rank < A.length; ++rank) {

        const p = position(rank);

        const node = document.createElementNS(ns, "circle");

        node.setAttribute("cx", p.x);
        node.setAttribute("cy", p.y);
        node.setAttribute("r", "6");

        node.setAttribute(
            "fill", rank === 0 ? "#22c55e" : "#172c46"
        );

        node.setAttribute("stroke", "#60a5fa");

        const tooltip = document.createElementNS(ns, "title");

        const binary = rank.toString(2).padStart(6, "0");

        tooltip.textContent = `Rank ${rank}: ${binary}`;

        node.appendChild(tooltip);
        svg.appendChild(node);

        // Rank labels
        const labelPosition = position(rank, radius + 20);

        const label = document.createElementNS(ns, "text");

        label.setAttribute("x", labelPosition.x);
        label.setAttribute("y", labelPosition.y + 3);
        label.setAttribute("text-anchor", "middle");
        label.setAttribute("font-size", "9");
        label.setAttribute("fill", "#f1f5f9");

        label.textContent = rank;

        svg.appendChild(label);
    }

    container.replaceChildren(svg);
}