import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";

function torusEdgeGeometry(p, q) {

    const periodic = p.distanceTo(q) > 1.01;

    if (!periodic) {
        return new THREE.BufferGeometry()
            .setFromPoints([p, q]);
    }

    const direction = q.clone().sub(p).normalize();
    const midpoint = p.clone().add(q).multiplyScalar(0.5);

    const outward = midpoint.clone().sub(
        direction.clone().multiplyScalar(
            midpoint.dot(direction)
        )
    ).normalize();

    const control = midpoint.clone().addScaledVector(
        outward, 3.5
    );

    const curve = new THREE.QuadraticBezierCurve3(
        p, control, q
    );

    return new THREE.BufferGeometry()
        .setFromPoints(curve.getPoints(40));
}

async function drawTorus3D(containerId) {

    const A = await loadMatrix("adjacency_torus_3d.csv");
    const container = document.getElementById(containerId);

    const width = container.clientWidth;
    const height = container.clientHeight;

    // Scene and camera
    const scene = new THREE.Scene();
    scene.background = new THREE.Color("#111c2e");

    const camera = new THREE.PerspectiveCamera(
        45, width / height, 0.1, 100
    );

    camera.position.set(9, 7, 10);

    // Renderer
    const renderer = new THREE.WebGLRenderer({
        antialias: true
    });

    renderer.setPixelRatio(window.devicePixelRatio);
    renderer.setSize(width, height);

    container.replaceChildren(renderer.domElement);

    // Interactive camera controls
    const controls = new OrbitControls(
        camera, renderer.domElement
    );

    controls.target.set(0, 0, 0);
    controls.update();

    // Rank coordinates
    function position(rank) {
        const i = Math.floor(rank / 16);
        const j = Math.floor(rank / 4) % 4;
        const k = rank % 4;

        return new THREE.Vector3(
            i - 1.5,
            j - 1.5,
            k - 1.5
        );
    }

    // Node geometry and materials
    const geometry = new THREE.SphereGeometry(0.09, 16, 16);

    const nodeMaterial = new THREE.MeshBasicMaterial({
        color: "#60a5fa"
    });

    const rootMaterial = new THREE.MeshBasicMaterial({
        color: "#22c55e"
    });

    // Draw vertices
    for (let rank = 0; rank < A.length; ++rank) {

        const node = new THREE.Mesh(
            geometry,
            rank === 0 ? rootMaterial : nodeMaterial
        );

        node.position.copy(position(rank));
        scene.add(node);
    }

    // Edge materials
    const regularMaterial = new THREE.LineBasicMaterial({
        color: "#47617e"
    });

    const periodicMaterial = new THREE.LineDashedMaterial({
        color: "#22d3ee",
        dashSize: 0.12,
        gapSize: 0.08,
        transparent: true,
        opacity: 0.65
    });

    // Draw edges from adjacency matrix
    for (let u = 0; u < A.length; ++u) {
        for (let v = u + 1; v < A.length; ++v) {

            if (A[u][v] !== 1) continue;

            const p = position(u);
            const q = position(v);

            const periodic = p.distanceTo(q) > 1.01;

            const edgeGeometry = torusEdgeGeometry(p, q);

            const edge = new THREE.Line(
                edgeGeometry,
                periodic ? periodicMaterial : regularMaterial
            );

            edge.computeLineDistances();
            scene.add(edge);
        }
    }

    // Render whenever the camera moves
    function render() {
        renderer.render(scene, camera);
    }

    controls.addEventListener("change", render);

    render();
}

window.drawTorus3D = drawTorus3D;

function createTorus3DBroadcastRenderer(container, schedule) {

    const width = container.clientWidth;
    const height = container.clientHeight;

    const scene = new THREE.Scene();
    scene.background = new THREE.Color("#111c2e");

    const camera = new THREE.PerspectiveCamera(
        45, width / height, 0.1, 100
    );

    camera.position.set(9, 7, 10);

    const renderer = new THREE.WebGLRenderer({
        antialias: true
    });

    renderer.setPixelRatio(window.devicePixelRatio);
    renderer.setSize(width, height);

    container.replaceChildren(renderer.domElement);

    const controls = new OrbitControls(
        camera, renderer.domElement
    );

    controls.target.set(0, 0, 0);
    controls.update();

    function position(rank) {

        const i = Math.floor(rank / 16);
        const j = Math.floor(rank / 4) % 4;
        const k = rank % 4;

        return new THREE.Vector3(
            i - 1.5,
            j - 1.5,
            k - 1.5
        );
    }

    // Store nodes and broadcast edges for later updates
    const nodes = [];
    const broadcastEdges = [];

    const geometry = new THREE.SphereGeometry(0.12, 16, 16);

    // Create vertices
    for (let rank = 0; rank < 64; ++rank) {

        const material = new THREE.MeshBasicMaterial({
            color: rank === 0 ? "#22c55e" : "#334155"
        });

        const node = new THREE.Mesh(geometry, material);

        node.position.copy(position(rank));

        nodes.push(node);
        scene.add(node);
    }

    // Generate network edges
    for (let i = 0; i < 4; ++i) {
        for (let j = 0; j < 4; ++j) {
            for (let k = 0; k < 4; ++k) {

                const u = 16 * i + 4 * j + k;

                const neighbors = [
                    16 * ((i + 1) % 4) + 4 * j + k,
                    16 * i + 4 * ((j + 1) % 4) + k,
                    16 * i + 4 * j + (k + 1) % 4
                ];

                for (const v of neighbors) {

                    const p = position(u);
                    const q = position(v);

                    const periodic = p.distanceTo(q) > 1.01;

                    const edgeGeometry =
                        new THREE.BufferGeometry()
                            .setFromPoints([p, q]);

                    const material = periodic
                        ? new THREE.LineDashedMaterial({
                            color: "#22d3ee",
                            dashSize: 0.08,
                            gapSize: 0.06,
                            transparent: true,
                            opacity: 0.2
                        })
                        : new THREE.LineBasicMaterial({
                            color: "#47617e",
                            transparent: true,
                            opacity: 0.5
                        });

                    const edge = new THREE.Line(
                        edgeGeometry, material
                    );

                    edge.computeLineDistances();
                    scene.add(edge);
                }
            }
        }
    }

    // Create broadcast tree edges
    for (let v = 1; v < 64; ++v) {

        const u = schedule.parent[v];

        const edgeGeometry =
            new THREE.BufferGeometry().setFromPoints([
                position(u),
                position(v)
            ]);

        const material = new THREE.LineBasicMaterial({
            color: "#3b82f6"
        });

        const edge = new THREE.Line(edgeGeometry, material);

        edge.visible = false;

        broadcastEdges[v] = edge;

        scene.add(edge);
    }

    function render() {
        renderer.render(scene, camera);
    }

    controls.addEventListener("change", render);

    // Update the existing scene for each round
    function update(round) {

        for (let v = 0; v < 64; ++v) {

            const t = schedule.receiveRound[v];

            const color = v === 0
                ? "#22c55e"
                : t === round
                    ? "#22d3ee"
                    : t < round
                        ? "#2563eb"
                        : "#334155";

            nodes[v].material.color.set(color);

            if (v === 0) continue;

            const edge = broadcastEdges[v];

            edge.visible = t <= round;

            edge.material.color.set(
                t === round ? "#22d3ee" : "#3b82f6"
            );
        }

        render();
    }

    update(0);

    return update;
}

const torus3DBroadcastRenderers = new WeakMap();

function drawTorus3DBroadcast(container, schedule, round) {

    if (!torus3DBroadcastRenderers.has(container)) {

        const update = createTorus3DBroadcastRenderer(
            container, schedule
        );

        torus3DBroadcastRenderers.set(container, update);
    }

    const update = torus3DBroadcastRenderers.get(container);

    update(round);
}

window.drawTorus3DBroadcast = drawTorus3DBroadcast;