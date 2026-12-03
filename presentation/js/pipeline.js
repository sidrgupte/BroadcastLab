function createPipelineAnimation(containerId) {

    const container = document.getElementById(containerId);

    let step = 0;
    let chunks = 4;
    let timer = null;

    const depth = 3;

    const colors = [
        "#3b82f6", "#22c55e", "#f59e0b", "#a78bfa",
        "#ec4899", "#22d3ee", "#ef4444", "#84cc16"
    ];

    container.innerHTML = `
        <div class="broadcast-status">
            <span class="pipeline-step"></span>
            <span>
                Chunks:
                <select class="pipeline-chunks">
                    <option value="1">1</option>
                    <option value="2">2</option>
                    <option value="4" selected>4</option>
                    <option value="8">8</option>
                </select>
            </span>
        </div>

        <div class="pipeline-network"></div>

        <div class="broadcast-controls">
            <button data-action="play">Play</button>
            <button data-action="pause">Pause</button>
            <button data-action="previous">Previous</button>
            <button data-action="next">Next</button>
            <button data-action="reset">Reset</button>
        </div>
    `;

    const network = container.querySelector(".pipeline-network");

    function received(rank, chunk, pipelined) {

        if (rank === 0) return true;

        if (pipelined)
            return step >= rank + chunk;

        return step >= rank * chunks;
    }

    function drawChain(pipelined, y) {

        const completion = pipelined
            ? depth + chunks - 1
            : depth * chunks;

        const methodColor = pipelined ? "#22c55e" : "#3b82f6";

        let svg = `
            <text x="30" y="${y + 25}"
                  font-size="24" font-weight="600"
                  fill="${methodColor}">
                ${pipelined ? "Pipelined" : "Unchunked"}
            </text>
        `;

        for (let rank = 0; rank <= depth; ++rank) {

            const x = 30 + rank * 220;

            svg += `
                <text x="${x + 80}" y="${y + 65}"
                      text-anchor="middle"
                      font-size="18" fill="#f1f5f9">
                    Rank ${rank}
                </text>

                <rect x="${x}" y="${y + 80}"
                      width="160" height="65" rx="6"
                      fill="#111c2e" stroke="#64748b"/>
            `;

            const chunkWidth = 144 / chunks;

            // let count = 0;

            // for (let c = 0; c < chunks; ++c) {

            //     const available = received(rank, c, pipelined);

            //     if (available) ++count;

            //     svg += `
            //         <rect
            //             x="${x + 8 + c * chunkWidth}"
            //             y="${y + 88}"
            //             width="${chunkWidth - 3}"
            //             height="49" rx="3"
            //             fill="${available ? colors[c] : "#243247"}"
            //         />
            //     `;
            // }

            // svg += `
            //     <text x="${x + 80}" y="${y + 170}"
            //           text-anchor="middle"
            //           font-size="16" fill="#94a3b8">
            //         ${count} / ${chunks} chunks
            //     </text>
            // `;

            let progressLabel;

            if (pipelined) {

                const chunkWidth = 144 / chunks;
                let count = 0;

                for (let c = 0; c < chunks; ++c) {

                    const available = received(rank, c, true);

                    if (available) ++count;

                    svg += `
                        <rect
                            x="${x + 8 + c * chunkWidth}"
                            y="${y + 88}"
                            width="${chunkWidth - 3}"
                            height="49" rx="3"
                            fill="${available ? colors[c] : "#243247"}"
                        />
                    `;
                }

                progressLabel = `${count} / ${chunks} chunks`;

            } else {

                const progress = rank === 0
                    ? 1
                    : Math.max(0, Math.min(
                        1, (step - (rank - 1) * chunks) / chunks
                    ));

                svg += `
                    <rect
                        x="${x + 8}"
                        y="${y + 88}"
                        width="144"
                        height="49" rx="3"
                        fill="#243247"
                    />

                    <rect
                        x="${x + 8}"
                        y="${y + 88}"
                        width="${144 * progress}"
                        height="49" rx="3"
                        fill="#3b82f6"
                    />
                `;

                progressLabel = `${Math.round(progress * 100)}% received`;
            }

            svg += `
                <text x="${x + 80}" y="${y + 170}"
                    text-anchor="middle"
                    font-size="16" fill="#94a3b8">
                    ${progressLabel}
                </text>
            `;

            if (rank < depth) {

                svg += `
                    <path
                        d="M ${x + 170} ${y + 112}
                           H ${x + 210}
                           l -8 -6
                           m 8 6
                           l -8 6"
                        fill="none"
                        stroke="#64748b"
                        stroke-width="2"
                    />
                `;
            }
        }

        svg += `
            <text x="30" y="${y + 210}"
                  font-size="18"
                  fill="${step >= completion ? "#22c55e" : "#94a3b8"}">
                ${step >= completion
                    ? `Completed in ${completion} steps`
                    : `In progress | Required steps: ${completion}`}
            </text>
        `;

        return svg;
    }

    function render() {

        container.querySelector(".pipeline-step").textContent =
            `Step: ${step} / ${depth * chunks}`;

        network.innerHTML = `
            <svg viewBox="0 0 900 460"
                 xmlns="http://www.w3.org/2000/svg">

                ${drawChain(false, 0)}

                <line x1="30" y1="230" x2="850" y2="230"
                      stroke="#243247"/>

                ${drawChain(true, 235)}

            </svg>
        `;
    }

    function pause() {
        clearInterval(timer);
        timer = null;
    }

    function next() {

        if (step < depth * chunks) {
            ++step;
            render();
        }

        if (step === depth * chunks)
            pause();
    }

    function play() {

        if (timer !== null) return;

        if (step === depth * chunks) {
            step = 0;
            render();
        }

        timer = setInterval(next, 650);
    }

    function reset() {
        pause();
        step = 0;
        render();
    }

    function previous() {
        pause();
        step = Math.max(0, step - 1);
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
        button.addEventListener(
            "click",
            actions[button.dataset.action]
        );
    });

    container.querySelector(".pipeline-chunks")
        .addEventListener("change", event => {

            chunks = Number(event.target.value);
            reset();
        });

    render();

    return { play, pause, reset };
}