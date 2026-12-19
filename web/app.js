// Dữ liệu fixture mẫu (5 phần tử) để demo ngay khi chưa nạp file JSON từ C++
const DEFAULT_TRACE = {
    steps: [
        {
            title: "Trạng thái ban đầu",
            type: "INIT",
            description: "Snapshot ban đầu của IndexedMaxHeap (3 lớp OPEN có chờ) và Waitlist lớp CS101-01.",
            heap: [
                { index: 0, maLop: "CS101-01", waitlistSize: 3 },
                { index: 1, maLop: "CS102-01", waitlistSize: 2 },
                { index: 2, maLop: "MA101-01", waitlistSize: 1 }
            ],
            highlightHeap: [],
            waitlistClass: "CS101-01",
            waitlist: [
                { nodeId: "N1", mssv: "SV001", time: "08:00:01" },
                { nodeId: "N2", mssv: "SV002", time: "08:00:05" },
                { nodeId: "N3", mssv: "SV003", time: "08:00:12" }
            ],
            highlightNodes: [],
            removedNodes: []
        },
        {
            title: "FIFO: SV004 vào cuối hàng chờ CS102-01",
            type: "FIFO_ENQUEUE",
            description: "CS102-01 tăng số chờ lên 3, bằng CS101-01; vẫn giữ CS101-01 ở đỉnh do tie-break mã lớp.",
            heap: [
                { index: 0, maLop: "CS101-01", waitlistSize: 3 },
                { index: 1, maLop: "CS102-01", waitlistSize: 3 },
                { index: 2, maLop: "MA101-01", waitlistSize: 1 }
            ],
            highlightHeap: [1],
            waitlistClass: "CS101-01",
            waitlist: [
                { nodeId: "N1", mssv: "SV001", time: "08:00:01" },
                { nodeId: "N2", mssv: "SV002", time: "08:00:05" },
                { nodeId: "N3", mssv: "SV003", time: "08:00:12" }
            ],
            highlightNodes: [],
            removedNodes: []
        },
        {
            title: "Heap sift-up: CS102-01 vượt lên đỉnh",
            type: "HEAP_SIFT",
            description: "CS102-01 tăng lên 4 người chờ → hoán đổi vị trí index 1 và index 0.",
            heap: [
                { index: 0, maLop: "CS102-01", waitlistSize: 4 },
                { index: 1, maLop: "CS101-01", waitlistSize: 3 },
                { index: 2, maLop: "MA101-01", waitlistSize: 1 }
            ],
            highlightHeap: [0, 1],
            waitlistClass: "CS101-01",
            waitlist: [
                { nodeId: "N1", mssv: "SV001", time: "08:00:01" },
                { nodeId: "N2", mssv: "SV002", time: "08:00:05" },
                { nodeId: "N3", mssv: "SV003", time: "08:00:12" }
            ],
            highlightNodes: [],
            removedNodes: []
        },
        {
            title: "Xóa dây chuyền: SV002 có suất chính thức ở lớp khác cùng môn",
            type: "CASCADE_REMOVE",
            description: "Gỡ nút N2 (SV002) khỏi Waitlist lớp CS101-01, giữ nguyên thứ tự FIFO của N1 và N3.",
            heap: [
                { index: 0, maLop: "CS102-01", waitlistSize: 4 },
                { index: 1, maLop: "CS101-01", waitlistSize: 2 },
                { index: 2, maLop: "MA101-01", waitlistSize: 1 }
            ],
            highlightHeap: [1],
            waitlistClass: "CS101-01",
            waitlist: [
                { nodeId: "N1", mssv: "SV001", time: "08:00:01" },
                { nodeId: "N2", mssv: "SV002", time: "08:00:05" },
                { nodeId: "N3", mssv: "SV003", time: "08:00:12" }
            ],
            highlightNodes: [],
            removedNodes: ["N2"]
        },
        {
            title: "Hoàn tất sau khi xóa nút N2",
            type: "DONE",
            description: "Danh sách liên kết đôi chỉ còn N1 ⇄ N3.",
            heap: [
                { index: 0, maLop: "CS102-01", waitlistSize: 4 },
                { index: 1, maLop: "CS101-01", waitlistSize: 2 },
                { index: 2, maLop: "MA101-01", waitlistSize: 1 }
            ],
            highlightHeap: [],
            waitlistClass: "CS101-01",
            waitlist: [
                { nodeId: "N1", mssv: "SV001", time: "08:00:01" },
                { nodeId: "N3", mssv: "SV003", time: "08:00:12" }
            ],
            highlightNodes: ["N1", "N3"],
            removedNodes: []
        }
    ]
};

let traceData = DEFAULT_TRACE;
let currentIndex = 0;

const elStepCounter = document.getElementById("stepCounter");
const elStepType = document.getElementById("stepType");
const elStepTitle = document.getElementById("stepTitle");
const elStepDesc = document.getElementById("stepDesc");
const elHeapArray = document.getElementById("heapArray");
const elWaitlistClass = document.getElementById("waitlistClass");
const elWaitlistChain = document.getElementById("waitlistChain");
const btnPrev = document.getElementById("btnPrev");
const btnNext = document.getElementById("btnNext");
const btnReset = document.getElementById("btnReset");
const jsonInput = document.getElementById("jsonInput");

function render() {
    const steps = traceData.steps || [];
    if (steps.length === 0) {
        elStepCounter.textContent = "Bước 0 / 0";
        btnPrev.disabled = true;
        btnNext.disabled = true;
        return;
    }

    const step = steps[currentIndex];
    elStepCounter.textContent = `Bước ${currentIndex + 1} / ${steps.length}`;
    elStepType.textContent = step.type || "STEP";
    elStepTitle.textContent = step.title || "";
    elStepDesc.textContent = step.description || "";

    btnPrev.disabled = currentIndex === 0;
    btnNext.disabled = currentIndex === steps.length - 1;

    // Render Heap
    elHeapArray.innerHTML = "";
    const heapHighlight = new Set(step.highlightHeap || []);
    if (!step.heap || step.heap.length === 0) {
        elHeapArray.innerHTML = `<span class="empty-note">Heap rỗng</span>`;
    } else {
        step.heap.forEach((item) => {
            const cell = document.createElement("div");
            cell.className = "heap-cell" + (heapHighlight.has(item.index) ? " active" : "");
            cell.innerHTML = `
                <div class="heap-index">index: ${item.index}</div>
                <div class="heap-code">${item.maLop}</div>
                <div class="heap-wait">waitlist: ${item.waitlistSize}</div>
            `;
            elHeapArray.appendChild(cell);
        });
    }

    // Render Waitlist DLL
    elWaitlistClass.textContent = step.waitlistClass || "-";
    elWaitlistChain.innerHTML = "";
    const hlNodes = new Set(step.highlightNodes || []);
    const rmNodes = new Set(step.removedNodes || []);
    const nodes = step.waitlist || [];

    if (nodes.length === 0) {
        elWaitlistChain.innerHTML = `<span class="empty-note">Danh sách chờ rỗng</span>`;
    } else {
        nodes.forEach((node, idx) => {
            const box = document.createElement("div");
            let cls = "dll-node";
            if (rmNodes.has(node.nodeId)) cls += " removed";
            else if (hlNodes.has(node.nodeId)) cls += " highlight";

            box.className = cls;
            box.innerHTML = `
                <div class="heap-index">nodeId: ${node.nodeId}</div>
                <div class="heap-code">${node.mssv}</div>
                <div class="heap-wait">${node.time || ""}</div>
            `;
            elWaitlistChain.appendChild(box);

            if (idx < nodes.length - 1) {
                const arrow = document.createElement("span");
                arrow.className = "dll-arrow";
                arrow.textContent = "⇄";
                elWaitlistChain.appendChild(arrow);
            }
        });
    }
}

btnPrev.addEventListener("click", () => {
    if (currentIndex > 0) {
        currentIndex--;
        render();
    }
});

btnNext.addEventListener("click", () => {
    if (currentIndex < (traceData.steps || []).length - 1) {
        currentIndex++;
        render();
    }
});

btnReset.addEventListener("click", () => {
    currentIndex = 0;
    render();
});

jsonInput.addEventListener("change", (event) => {
    const file = event.target.files[0];
    if (!file) return;

    const reader = new FileReader();
    reader.onload = () => {
        try {
            const parsed = JSON.parse(reader.result);
            if (!Array.isArray(parsed.steps)) {
                alert("File JSON không hợp lệ (thiếu mảng 'steps').");
                return;
            }
            traceData = parsed;
            currentIndex = 0;
            render();
        } catch (err) {
            alert("Không đọc được file JSON: " + err.message);
        }
    };
    reader.readAsText(file, "utf-8");
});

render();