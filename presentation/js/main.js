const presentation = document.getElementById("presentation");

const CANVAS_WIDTH = 1600;
const CANVAS_HEIGHT = 900;

function resizePresentation() {
    const scaleX = window.innerWidth / CANVAS_WIDTH;
    const scaleY = window.innerHeight / CANVAS_HEIGHT;

    const scale = Math.min(scaleX, scaleY);

    presentation.style.transform = `scale(${scale})`;
}

window.addEventListener("resize", resizePresentation);

resizePresentation();

// Slide navigation

const slides = document.querySelectorAll(".slide");

let currentSlide = 0;

function showSlide(index) {

    if (index < 0 || index >= slides.length) return;

    pauseAllAnimations();

    slides[currentSlide].classList.remove("active");

    currentSlide = index;

    slides[currentSlide].classList.add("active");

    updatePageIndicator();

    initializeVisibleContent(slides[currentSlide]);

}

function updatePageIndicator() {
    const current = String(currentSlide + 1).padStart(2, "0");
    const total = String(slides.length).padStart(2, "0");

    document.getElementById("page-indicator").textContent =
        `${current} / ${total}`;

    document.getElementById("prev-btn").disabled =
        currentSlide === 0;

    document.getElementById("next-btn").disabled =
        currentSlide === slides.length - 1;
}

document.getElementById("prev-btn").addEventListener("click", () => {
    showSlide(currentSlide - 1);
});

document.getElementById("next-btn").addEventListener("click", () => {
    showSlide(currentSlide + 1);
});

document.addEventListener("keydown", (event) => {
    if (event.target.closest("input, select, textarea, button, [contenteditable]")) {
        return;
    }

    switch (event.key) {
        case "ArrowRight":
            showSlide(currentSlide + 1);
            break;

        case "ArrowLeft":
            showSlide(currentSlide - 1);
            break;

        case "Home":
            showSlide(0);
            break;

        case "End":
            showSlide(slides.length - 1);
            break;
    }
});

updatePageIndicator();

// Fullscreen mode

async function toggleFullscreen() {
    try {
        if (!document.fullscreenElement) {
            await document.documentElement.requestFullscreen();
        } else {
            await document.exitFullscreen();
        }
    } catch (error) {
        console.error("Fullscreen error:", error);
    }
}

document.getElementById("fullscreen-btn")
    .addEventListener("click", toggleFullscreen);

document.addEventListener("fullscreenchange", () => {
    resizePresentation();

    const btn = document.getElementById("fullscreen-btn");

    btn.title = document.fullscreenElement
        ? "Exit fullscreen (F)"
        : "Enter fullscreen (F)";
});

let networksInitialized = false;

async function initializeNetworks() {

    if (networksInitialized) return;

    networksInitialized = true;

    try {
        await Promise.all([
            drawTorus2D("network-torus-2d"),
            drawTorus3D("network-torus-3d"),
            drawHypercube("network-hypercube")
        ]);
    } catch (error) {
        networksInitialized = false;
        console.error("Network initialization failed:", error);
    }
}

let adjacencyInitialized = false;

async function initializeAdjacency() {

    if (adjacencyInitialized) return;

    adjacencyInitialized = true;

    try {
        await Promise.all([
            drawAdjacencyMatrix("adjacency-torus-2d", "torus_2d"),
            drawAdjacencyMatrix("adjacency-torus-3d", "torus_3d"),
            drawAdjacencyMatrix("adjacency-hypercube", "hypercube")
        ]);
    } catch (error) {
        adjacencyInitialized = false;
        console.error("Adjacency initialization failed:", error);
    }
}

let distanceInitialized = false;

async function initializeDistance() {

    if (distanceInitialized) return;

    distanceInitialized = true;

    try {
        await Promise.all([
            drawDistanceMatrix("distance-torus-2d", "torus_2d"),
            drawDistanceMatrix("distance-torus-3d", "torus_3d"),
            drawDistanceMatrix("distance-hypercube", "hypercube")
        ]);
    } catch (error) {
        distanceInitialized = false;
        console.error("Distance initialization failed:", error);
    }
}

let propertiesInitialized = false;

async function initializeProperties() {

    if (propertiesInitialized) return;

    propertiesInitialized = true;

    try {
        await drawGraphProperties("graph-properties-table");
    } catch (error) {
        propertiesInitialized = false;
        console.error("Properties initialization failed:", error);
    }
}

document.addEventListener("DOMContentLoaded", () => {

    renderMathInElement(document.getElementById("presentation"), {
        delimiters: [
            { left: "\\[", right: "\\]", display: true },
            { left: "\\(", right: "\\)", display: false }
        ],
        throwOnError: false
    });

});

let isomorphismInitialized = false;

function initializeIsomorphism() {

    if (isomorphismInitialized) return;

    drawIsomorphism("isomorphism-demo");

    isomorphismInitialized = true;
}

let equivalenceInitialized = false;

async function initializeEquivalence() {

    if (equivalenceInitialized) return;

    equivalenceInitialized = true;

    try {
        const [adjacency, distance] = await Promise.all([
            verifyIsomorphism(),
            verifyDistancePreservation(),
            drawMatrixEquivalence("matrix-equivalence-demo")
        ]);

        document.getElementById("verified-vertices").textContent =
            `${adjacency.uniqueVertices} / 64`;

        document.getElementById("adjacency-mismatches").textContent =
            `${adjacency.adjacencyMismatches} / ${adjacency.pairsChecked}`;

        document.getElementById("distance-mismatches").textContent =
            `${distance.distanceMismatches} / ${distance.pairsChecked}`;

        const verified =
            adjacency.bijective &&
            adjacency.adjacencyPreserved &&
            distance.distancePreserved;

        document.getElementById("equivalence-conclusion").textContent =
            verified
                ? "Relabeling preserves every adjacency and shortest-path distance."
                : "Numerical verification failed.";

    } catch (error) {
        equivalenceInitialized = false;
        console.error("Equivalence initialization failed:", error);
    }
}

function pauseAllAnimations() {

    torus2DAnimation?.pause();
    torus3DAnimation?.pause();
    hypercubeAnimation?.pause();
    pipelineAnimation?.pause();

    if (typeof pauseRace === "function") {
        pauseRace();
    }

}

// Initialize only the visible panel, especially for Plotly and Three.js.
function initializeVisibleContent(slide) {
    const pane = slide.querySelector('.tab-pane:not([hidden])');
    const key = pane ? pane.dataset.init : slide.id;
    const initializers = {
        'network-properties': initializeNetworks,
        'adjacency-matrices': initializeAdjacency,
        'distance-matrices': initializeDistance,
        'graph-properties': initializeProperties,
        'isomorphism-interactive': initializeIsomorphism,
        'matrix-equivalence': initializeEquivalence,
        'broadcast-torus-2d': initializeTorus2DBroadcast,
        'broadcast-torus-3d': initializeTorus3DBroadcast,
        'broadcast-hypercube': initializeHypercubeBroadcast,
        'broadcast-pipeline': initializePipelineBroadcast
    };
    initializers[key]?.();
    requestAnimationFrame(() => {
        if (!slide.classList.contains('active')) return;
        (pane || slide).querySelectorAll('.js-plotly-plot').forEach(plot => {
            if (plot.clientWidth && plot.clientHeight) Plotly.Plots.resize(plot);
        });
    });
}

function selectTab(button) {
    const slide = button.closest('.slide');
    pauseAllAnimations();
    slide.querySelectorAll('[role="tab"]').forEach(tab => {
        const selected = tab === button;
        tab.setAttribute('aria-selected', String(selected));
        tab.tabIndex = selected ? 0 : -1;
        document.getElementById(tab.getAttribute('aria-controls')).hidden = !selected;
    });
    initializeVisibleContent(slide);
}

document.querySelectorAll('.slide-tabs').forEach(bar => {
    const buttons = Array.from(bar.querySelectorAll('[role="tab"]'));
    buttons.forEach(button => button.addEventListener('click', () => selectTab(button)));
    bar.addEventListener('keydown', event => {
        const index = buttons.indexOf(event.target);
        if (index < 0) return;
        let next;
        if (event.key === 'ArrowRight') next = (index + 1) % buttons.length;
        else if (event.key === 'ArrowLeft') next = (index + buttons.length - 1) % buttons.length;
        else if (event.key === 'Home') next = 0;
        else if (event.key === 'End') next = buttons.length - 1;
        else return;
        event.preventDefault();
        event.stopPropagation();
        buttons[next].focus();
        selectTab(buttons[next]);
    });
});
