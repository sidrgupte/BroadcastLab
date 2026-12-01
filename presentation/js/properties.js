async function drawGraphProperties(containerId) {

    const response = await fetch(
        "/assets-local/data/topology/graph_properties.csv"
    );

    if (!response.ok) {
        throw new Error("Failed to load graph properties");
    }

    const text = await response.text();

    const rows = text.trim().split(/\r?\n/).slice(1);

    const properties = {};

    for (const row of rows) {

        const [topology, n, d, diameter, avg] = row.split(",");

        properties[topology] = {
            vertices: Number(n),
            edges: Number(n) * Number(d) / 2,
            degree: Number(d),
            diameter: Number(diameter),
            average: Number(avg).toFixed(4)
        };
    }

    const topologies = [
        "torus_2d",
        "torus_3d",
        "hypercube"
    ];

    const metrics = [
        ["Vertices", "vertices"],
        ["Edges", "edges"],
        ["Degree", "degree"],
        ["Diameter", "diameter"],
        ["Average distance", "average"]
    ];

    let html = `
        <table class="scientific-table">
            <thead>
                <tr>
                    <th>Property</th>
                    <th class="numeric">2D Torus</th>
                    <th class="numeric">3D Torus</th>
                    <th class="numeric">6D Hypercube</th>
                </tr>
            </thead>
            <tbody>
    `;

    for (const [label, key] of metrics) {

        html += `<tr><td>${label}</td>`;

        for (const topology of topologies) {
            html += `
                <td class="numeric">
                    ${properties[topology][key]}
                </td>
            `;
        }

        html += "</tr>";
    }

    html += "</tbody></table>";

    document.getElementById(containerId).innerHTML = html;
}