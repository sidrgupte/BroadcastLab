async function drawAdjacencyMatrix(containerId, topology) {

    const A = await loadMatrix(`adjacency_${topology}.csv`);

    const trace = {
        z: A,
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
        paper_bgcolor: "#111c2e",
        plot_bgcolor: "#111c2e",

        font: {
            color: "#94a3b8",
            size: 12
        },

        margin: {
            l: 45, r: 15,
            t: 15, b: 45
        },

        xaxis: {
            title: { text: "Vertex j" },
            constrain: "domain"
        },

        yaxis: {
            title: { text: "Vertex i" },
            autorange: "reversed",
            scaleanchor: "x",
            scaleratio: 1
        }
    };

    await Plotly.newPlot(
        containerId,
        [trace],
        layout,
        {
            responsive: true,
            displayModeBar: false
        }
    );
}

async function drawDistanceMatrix(containerId, topology) {

    const D = await loadMatrix(`distance_${topology}.csv`);

    const trace = {
        z: D,
        type: "heatmap",

        zmin: 0,
        zmax: 8,

        colorscale: "Viridis",

        colorbar: {
            title: { text: "Hops" },
            dtick: 1
        },

        hovertemplate:
            "D[%{y}, %{x}] = %{z} hops<extra></extra>"
    };

    const layout = {
        paper_bgcolor: "#111c2e",
        plot_bgcolor: "#111c2e",

        font: {
            color: "#94a3b8",
            size: 12
        },

        margin: {
            l: 45, r: 15,
            t: 15, b: 45
        },

        xaxis: {
            title: { text: "Vertex j" },
            constrain: "domain"
        },

        yaxis: {
            title: { text: "Vertex i" },
            autorange: "reversed",
            scaleanchor: "x",
            scaleratio: 1
        }
    };

    await Plotly.newPlot(
        containerId,
        [trace],
        layout,
        {
            responsive: true,
            displayModeBar: false
        }
    );
}