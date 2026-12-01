(() => {
    const canvas = document.getElementById("closing-canvas");
    const ctx = canvas.getContext("2d");
    const slide = document.getElementById("closing");

    const W = 1600;
    const H = 900;

    canvas.width = W;
    canvas.height = H;

    const N = 64;
    const duration = 6000;
    const transition = 1800;

    // 2D torus geometry
    const torus2D = Array.from({ length: N }, (_, r) => ({
        x: 310 + (r % 8) * 140,
        y: 100 + Math.floor(r / 8) * 100
    }));

    // Projected 3D torus geometry
    const torus3D = Array.from({ length: N }, (_, r) => {
        const x = Math.floor(r / 16);
        const y = Math.floor(r / 4) % 4;
        const z = r % 4;

        return {
            x: 330 + x * 220 + z * 90,
            y: 710 - y * 170 - z * 65
        };
    });

    // Circular hypercube projection
    const hypercube = Array.from({ length: N }, (_, r) => {
        const angle = 2 * Math.PI * r / N;

        return {
            x: W / 2 + 610 * Math.cos(angle),
            y: H / 2 + 350 * Math.sin(angle)
        };
    });

    function torusEdges(dimensions) {
        const edges = [];

        for (let r = 0; r < N; ++r) {
            let stride = 1;

            for (let d = dimensions.length - 1; d >= 0; --d) {
                const size = dimensions[d];
                const coordinate = Math.floor(r / stride) % size;

                const neighbour = coordinate === size - 1
                    ? r - (size - 1) * stride
                    : r + stride;

                edges.push([r, neighbour]);
                stride *= size;
            }
        }

        return edges;
    }

    function hypercubeEdges() {
        const edges = [];

        for (let r = 0; r < N; ++r) {
            for (let bit = 0; bit < 6; ++bit) {
                const neighbour = r ^ (1 << bit);

                if (r < neighbour) {
                    edges.push([r, neighbour]);
                }
            }
        }

        return edges;
    }

    const networks = [
        {
            positions: torus2D,
            edges: torusEdges([8, 8]),
            color: "#60a5fa"
        },
        {
            positions: torus3D,
            edges: torusEdges([4, 4, 4]),
            color: "#22d3ee"
        },
        {
            positions: hypercube,
            edges: hypercubeEdges(),
            color: "#a78bfa"
        }
    ];

    function smooth(t) {
        return t * t * (3 - 2 * t);
    }

    function interpolate(a, b, t) {
        return a + (b - a) * t;
    }

    function drawEdges(network, positions, opacity, time) {
        ctx.strokeStyle = network.color;
        ctx.lineWidth = 1.2;
        ctx.globalAlpha = opacity * 0.20;

        for (const [u, v] of network.edges) {
            ctx.beginPath();
            ctx.moveTo(positions[u].x, positions[u].y);
            ctx.lineTo(positions[v].x, positions[v].y);
            ctx.stroke();
        }

        // Moving communication particles
        ctx.fillStyle = network.color;
        ctx.globalAlpha = opacity * 0.85;
        ctx.shadowColor = network.color;
        ctx.shadowBlur = 14;

        network.edges.forEach(([u, v], idx) => {
            if (idx % 4 !== 0) return;

            const progress =
                (time / 1800 + idx * 0.137) % 1;

            const x = interpolate(
                positions[u].x, positions[v].x, progress
            );

            const y = interpolate(
                positions[u].y, positions[v].y, progress
            );

            ctx.beginPath();
            ctx.arc(x, y, 2.8, 0, 2 * Math.PI);
            ctx.fill();
        });

        ctx.shadowBlur = 0;
        ctx.globalAlpha = 1;
    }

    function draw(time) {
        ctx.clearRect(0, 0, W, H);

        const index = Math.floor(time / duration) % 3;
        const next = (index + 1) % 3;

        const current = networks[index];
        const upcoming = networks[next];

        const localTime = time % duration;

        const t = smooth(Math.max(
            0,
            (localTime - duration + transition) / transition
        ));

        const positions = current.positions.map((p, i) => ({
            x: interpolate(p.x, upcoming.positions[i].x, t),
            y: interpolate(p.y, upcoming.positions[i].y, t)
        }));

        drawEdges(current, positions, 1 - t, time);

        if (t > 0) {
            drawEdges(upcoming, positions, t, time);
        }

        // Glowing vertices
        ctx.fillStyle = current.color;
        ctx.shadowColor = current.color;
        ctx.shadowBlur = 18;

        positions.forEach((p, i) => {
            ctx.globalAlpha =
                0.65 + 0.25 * Math.sin(time / 700 + i);

            ctx.beginPath();
            ctx.arc(p.x, p.y, 4, 0, 2 * Math.PI);
            ctx.fill();
        });

        ctx.shadowBlur = 0;
        ctx.globalAlpha = 1;

        // Darken the centre to preserve text readability
        const gradient = ctx.createRadialGradient(
            W / 2, H / 2, 100,
            W / 2, H / 2, 450
        );

        gradient.addColorStop(0, "rgba(11,18,32,0.40)");
        gradient.addColorStop(0.5, "rgba(11,18,32,0.20)");
        gradient.addColorStop(1, "rgba(11,18,32,0)");

        ctx.fillStyle = gradient;
        ctx.fillRect(0, 0, W, H);
    }

    let frame = null;
    let startTime = null;

    function animate(timestamp) {
        if (startTime === null) {
            startTime = timestamp;
        }

        draw(timestamp - startTime);
        frame = requestAnimationFrame(animate);
    }

    function start() {
        if (frame !== null) return;

        startTime = null;
        frame = requestAnimationFrame(animate);
    }

    function stop() {
        if (frame !== null) {
            cancelAnimationFrame(frame);
        }

        frame = null;
    }

    // Animate only when the closing slide is visible
    const observer = new MutationObserver(() => {
        if (slide.classList.contains("active")) {
            start();
        } else {
            stop();
        }
    });

    observer.observe(slide, {
        attributes: true,
        attributeFilter: ["class"]
    });

    draw(0);

    if (slide.classList.contains("active")) {
        start();
    }
})();