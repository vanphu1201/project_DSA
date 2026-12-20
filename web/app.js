"use strict";

const state = {
    currentMssv: "",
    selectedHeapClass: "",
    lastStudentClasses: [],
    lastAdminClasses: [],
};

// --- Helpers DOM an toàn (chỉ dùng createElement + textContent) ---

function clearNode(el) {
    while (el.firstChild) {
        el.removeChild(el.firstChild);
    }
}

function el(tag, text, className) {
    const node = document.createElement(tag);
    if (className) node.className = className;
    if (text !== undefined && text !== null) node.textContent = String(text);
    return node;
}

function emptyRow(tbody, colSpan, message) {
    clearNode(tbody);
    const tr = document.createElement("tr");
    const td = el("td", message, "empty-cell");
    td.colSpan = colSpan;
    tr.appendChild(td);
    tbody.appendChild(tr);
}

function showNotice(ok, code, message) {
    const box = document.getElementById("globalNotice");
    box.hidden = false;
    box.className = ok ? "notice ok" : "notice err";
    const prefix = ok ? "OK" : "LỖI";
    box.textContent = `[${prefix}] ${code || ""}: ${message || ""}`;
}

function formatSchedule(lichHoc) {
    if (!Array.isArray(lichHoc) || lichHoc.length === 0) return "-";
    return lichHoc
        .map((slot) => {
            const day = slot.thu === 8 ? "CN" : `T${slot.thu}`;
            return `${day} (${slot.tietBatDau}-${slot.tietKetThuc})`;
        })
        .join(", ");
}

function currentIsoTimestamp() {
    const d = new Date();
    const pad = (n) => String(n).padStart(2, "0");
    return `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}T${pad(
        d.getHours()
    )}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
}

async function apiGet(url) {
    const resp = await fetch(url);
    return resp.json();
}

async function apiPost(url, payload) {
    const resp = await fetch(url, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(payload || {}),
    });
    return resp.json();
}

// --- Điều hướng Tab ---

document.querySelectorAll(".tab-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
        const target = btn.dataset.tab;
        document.querySelectorAll(".tab-btn").forEach((b) => b.classList.remove("active"));
        document.querySelectorAll(".tab-panel").forEach((p) => p.classList.remove("active"));
        btn.classList.add("active");
        document.getElementById(`tab-${target}`).classList.add("active");

        if (target === "admin") {
            refreshAdminView();
        } else if (target === "logs") {
            refreshLogs();
        }
    });
});

// --- Meta & Khởi tạo ---

async function refreshMeta() {
    const res = await apiGet("/api/meta");
    const summary = document.getElementById("metaSummary");
    if (!res.ok || !res.data) {
        summary.textContent = "Không tải được thông tin hệ thống.";
        return;
    }
    const d = res.data;
    summary.textContent =
        `Nguồn: ${d.sourceDir} | Xuất: ${d.outputDir} | ` +
        `${d.classCount} lớp học phần | ${d.studentCount} sinh viên | ` +
        `${d.equivGroupCount} nhóm tương đương`;
    if (!d.loadOk) {
        showNotice(false, d.loadCode, `Bulk Load cảnh báo/lỗi: ${d.loadMessage}`);
    }
}

async function loadStudentDropdown(preserveSelection) {
    const res = await apiGet("/api/students");
    const select = document.getElementById("studentSelect");
    clearNode(select);
    if (!res.ok || !Array.isArray(res.data) || res.data.length === 0) {
        const opt = el("option", "(Chưa có sinh viên)", "");
        opt.value = "";
        select.appendChild(opt);
        state.currentMssv = "";
        return;
    }

    res.data.forEach((sv) => {
        const opt = document.createElement("option");
        opt.value = sv.mssv;
        opt.textContent = `${sv.mssv} - ${sv.hoTen} (${sv.maNganh})`;
        select.appendChild(opt);
    });

    if (preserveSelection && state.currentMssv) {
        select.value = state.currentMssv;
    }
    if (!select.value && res.data.length > 0) {
        select.value = res.data[0].mssv;
    }
    state.currentMssv = select.value;
}

// --- TAB 1: SINH VIÊN ---

function renderTimetable(enrolledClasses) {
    const table = document.getElementById("timetableGrid");
    clearNode(table);

    const days = [
        { thu: 2, label: "Thứ 2" },
        { thu: 3, label: "Thứ 3" },
        { thu: 4, label: "Thứ 4" },
        { thu: 5, label: "Thứ 5" },
        { thu: 6, label: "Thứ 6" },
        { thu: 7, label: "Thứ 7" },
        { thu: 8, label: "CN" },
    ];

    const cellMap = new Map();
    (enrolledClasses || []).forEach((cls) => {
        (cls.lichHoc || []).forEach((slot) => {
            for (let t = slot.tietBatDau; t <= slot.tietKetThuc; t += 1) {
                const key = `${slot.thu}:${t}`;
                const prev = cellMap.get(key);
                cellMap.set(key, prev ? `${prev}, ${cls.maLop}` : cls.maLop);
            }
        });
    });

    const thead = document.createElement("thead");
    const htr = document.createElement("tr");
    htr.appendChild(el("th", "Tiết"));
    days.forEach((d) => htr.appendChild(el("th", d.label)));
    thead.appendChild(htr);
    table.appendChild(thead);

    const tbody = document.createElement("tbody");
    for (let tiet = 1; tiet <= 16; tiet += 1) {
        const tr = document.createElement("tr");
        tr.appendChild(el("td", `Tiết ${tiet}`, "mono"));
        days.forEach((d) => {
            const label = cellMap.get(`${d.thu}:${tiet}`) || "";
            tr.appendChild(el("td", label, label ? "busy mono" : ""));
        });
        tbody.appendChild(tr);
    }
    table.appendChild(tbody);
}

async function loadStudentProfile() {
    const mssv = document.getElementById("studentSelect").value;
    state.currentMssv = mssv;
    const box = document.getElementById("studentProfileBox");
    const creditsEl = document.getElementById("studentCreditsSummary");
    const enrolledBody = document.getElementById("enrolledTableBody");
    const wlBody = document.getElementById("studentWaitlistTableBody");
    document.getElementById("studentAltBox").hidden = true;

    if (!mssv) {
        clearNode(box);
        creditsEl.textContent = "";
        emptyRow(enrolledBody, 5, "Chưa chọn sinh viên.");
        emptyRow(wlBody, 4, "Chưa chọn sinh viên.");
        renderTimetable([]);
        return;
    }

    const res = await apiGet(`/api/student?mssv=${encodeURIComponent(mssv)}`);
    if (!res.ok || !res.data) {
        showNotice(false, res.code, res.message);
        return;
    }

    const sv = res.data;
    const limitLabel = sv.gioiHanTinChi > 0 ? sv.gioiHanTinChi : "28 (mặc định)";
    creditsEl.textContent = `Tín chỉ: ${sv.tongTinChi} / ${limitLabel}`;

    clearNode(box);
    const items = [
        ["MSSV", sv.mssv],
        ["Họ tên", sv.hoTen],
        ["Ngành", sv.maNganh],
        ["Tín chỉ", `${sv.tongTinChi} / ${limitLabel}`],
        ["Môn đã đạt", (sv.monDaDat || []).length ? sv.monDaDat.join(", ") : "(Chưa có)"],
        ["Môn thuộc CTĐT", (sv.ctdtMonList || []).length ? sv.ctdtMonList.join(", ") : "(Chưa nạp CTĐT)"],
    ];
    items.forEach(([label, val]) => {
        const card = document.createElement("div");
        card.className = "profile-item";
        card.appendChild(el("strong", label));
        card.appendChild(el("span", val, "mono"));
        box.appendChild(card);
    });

    // Bảng lớp chính thức
    const enrolled = sv.lopChinhThuc || [];
    if (enrolled.length === 0) {
        emptyRow(enrolledBody, 5, "Chưa đăng ký lớp chính thức nào.");
    } else {
        clearNode(enrolledBody);
        enrolled.forEach((cls) => {
            const tr = document.createElement("tr");
            tr.appendChild(el("td", cls.maLop, "mono"));
            tr.appendChild(el("td", cls.maMon, "mono"));
            tr.appendChild(el("td", cls.tinChi, "mono"));
            tr.appendChild(el("td", formatSchedule(cls.lichHoc), "mono"));

            const tdAct = document.createElement("td");
            const btnCancel = el("button", "Hủy", "btn btn-sm btn-danger");
            btnCancel.type = "button";
            btnCancel.addEventListener("click", async () => {
                const r = await apiPost("/api/cancel-reg", { mssv: sv.mssv, maLop: cls.maLop });
                showNotice(r.ok, r.code, r.message);
                await refreshAfterMutation();
            });
            tdAct.appendChild(btnCancel);
            tr.appendChild(tdAct);
            enrolledBody.appendChild(tr);
        });
    }

    // Bảng danh sách chờ
    const waitlists = sv.lopDangCho || [];
    if (waitlists.length === 0) {
        emptyRow(wlBody, 4, "Không có lớp đang chờ.");
    } else {
        clearNode(wlBody);
        waitlists.forEach((w) => {
            const tr = document.createElement("tr");
            tr.appendChild(el("td", w.maLop, "mono"));
            tr.appendChild(el("td", w.fifoPosition > 0 ? `#${w.fifoPosition}` : "-", "mono"));
            tr.appendChild(el("td", w.thoiDiemGhiDanh || "-", "mono"));

            const tdAct = document.createElement("td");
            tdAct.className = "actions-cell";

            const btnLeave = el("button", "Rút chờ", "btn btn-sm btn-danger");
            btnLeave.type = "button";
            btnLeave.addEventListener("click", async () => {
                const r = await apiPost("/api/waitlist/leave", { mssv: sv.mssv, maLop: w.maLop });
                showNotice(r.ok, r.code, r.message);
                await refreshAfterMutation();
            });
            tdAct.appendChild(btnLeave);

            const btnAlt = el("button", "Tìm lớp thay thế (YC4)", "btn btn-sm");
            btnAlt.type = "button";
            btnAlt.addEventListener("click", () => loadStudentAlternatives(sv.mssv, w.maLop));
            tdAct.appendChild(btnAlt);

            tr.appendChild(tdAct);
            wlBody.appendChild(tr);
        });
    }

    renderTimetable(enrolled);
}

async function loadStudentAlternatives(mssv, waitingClass) {
    const res = await apiGet(
        `/api/alternatives?mssv=${encodeURIComponent(mssv)}&maLop=${encodeURIComponent(waitingClass)}`
    );
    showNotice(res.ok, res.code, res.message);

    const altBox = document.getElementById("studentAltBox");
    const altTitle = document.getElementById("studentAltTitle");
    const altBody = document.getElementById("studentAltTableBody");
    altBox.hidden = false;
    altTitle.textContent = `Gợi ý lớp thay thế (YC4) cho ${mssv} đang chờ ${waitingClass}`;

    const alts = Array.isArray(res.data) ? res.data : [];
    if (alts.length === 0) {
        emptyRow(altBody, 4, "Không có lớp thay thế phù hợp (cùng mã môn, OPEN, còn chỗ, đạt YC2).");
        return;
    }

    clearNode(altBody);
    alts.forEach((cls) => {
        const tr = document.createElement("tr");
        tr.appendChild(el("td", cls.maLop, "mono"));
        tr.appendChild(el("td", formatSchedule(cls.lichHoc), "mono"));
        tr.appendChild(el("td", `${cls.siSo} / ${cls.chiTieu}`, "mono"));

        const tdAct = document.createElement("td");
        const btnConfirm = el("button", "Xác nhận đổi lớp", "btn btn-sm btn-primary");
        btnConfirm.type = "button";
        btnConfirm.addEventListener("click", async () => {
            const r = await apiPost("/api/alternatives/confirm", {
                mssv,
                maLopThayThe: cls.maLop,
            });
            showNotice(r.ok, r.code, r.message);
            await refreshAfterMutation();
        });
        tdAct.appendChild(btnConfirm);
        tr.appendChild(tdAct);
        altBody.appendChild(tr);
    });
}

function renderStudentClasses(classes) {
    state.lastStudentClasses = classes || [];
    const tbody = document.getElementById("studentClassTableBody");
    if (!classes || classes.length === 0) {
        emptyRow(tbody, 9, "Không có lớp học phần nào khớp điều kiện.");
        return;
    }

    clearNode(tbody);
    classes.forEach((cls) => {
        const tr = document.createElement("tr");
        tr.appendChild(el("td", cls.maLop, "mono"));
        tr.appendChild(el("td", cls.maMon, "mono"));
        tr.appendChild(el("td", cls.tenMon));
        tr.appendChild(el("td", cls.tinChi, "mono"));
        tr.appendChild(el("td", formatSchedule(cls.lichHoc), "mono"));
        tr.appendChild(el("td", `${cls.siSo} / ${cls.chiTieu}`, "mono"));
        tr.appendChild(el("td", cls.waitlistSize, "mono"));

        const tdStatus = document.createElement("td");
        const isOpen = cls.trangThai === "OPEN";
        tdStatus.appendChild(el("span", cls.trangThai, isOpen ? "badge badge-open" : "badge badge-closed"));
        tr.appendChild(tdStatus);

        const tdAct = document.createElement("td");
        tdAct.className = "actions-cell";

        const btnCheck = el("button", "Kiểm tra", "btn btn-sm");
        btnCheck.type = "button";
        btnCheck.addEventListener("click", async () => {
            if (!state.currentMssv) {
                showNotice(false, "NO_STUDENT", "Vui lòng chọn sinh viên trước.");
                return;
            }
            const r = await apiGet(
                `/api/check-eligibility?mssv=${encodeURIComponent(state.currentMssv)}&maLop=${encodeURIComponent(cls.maLop)}`
            );
            showNotice(r.ok, r.code, `${cls.maLop}: ${r.message}`);
        });
        tdAct.appendChild(btnCheck);

        if (!isOpen) {
            const btnClosed = el("button", "Đã đóng", "btn btn-sm");
            btnClosed.type = "button";
            btnClosed.disabled = true;
            tdAct.appendChild(btnClosed);
        } else if (cls.siSo < cls.chiTieu) {
            const btnReg = el("button", "Đăng ký", "btn btn-sm btn-primary");
            btnReg.type = "button";
            btnReg.addEventListener("click", async () => {
                if (!state.currentMssv) {
                    showNotice(false, "NO_STUDENT", "Vui lòng chọn sinh viên trước.");
                    return;
                }
                const r = await apiPost("/api/register", { mssv: state.currentMssv, maLop: cls.maLop });
                showNotice(r.ok, r.code, r.message);
                await refreshAfterMutation();
            });
            tdAct.appendChild(btnReg);
        } else {
            const btnWait = el("button", "Vào chờ", "btn btn-sm");
            btnWait.type = "button";
            btnWait.addEventListener("click", async () => {
                if (!state.currentMssv) {
                    showNotice(false, "NO_STUDENT", "Vui lòng chọn sinh viên trước.");
                    return;
                }
                const r = await apiPost("/api/waitlist/join", {
                    mssv: state.currentMssv,
                    maLop: cls.maLop,
                    timestamp: currentIsoTimestamp(),
                });
                showNotice(r.ok, r.code, r.message);
                await refreshAfterMutation();
            });
            tdAct.appendChild(btnWait);
        }

        tr.appendChild(tdAct);
        tbody.appendChild(tr);
    });
}

async function loadAllStudentClasses() {
    const res = await apiGet("/api/classes");
    if (res.ok && Array.isArray(res.data)) {
        renderStudentClasses(res.data);
    }
}

// --- TAB 2: PHÒNG ĐÀO TẠO ---

function createSlotRow(slot) {
    const row = document.createElement("div");
    row.className = "slot-row";

    const selDay = document.createElement("select");
    selDay.className = "input mono slot-day";
    for (let thu = 2; thu <= 8; thu += 1) {
        const opt = document.createElement("option");
        opt.value = String(thu);
        opt.textContent = thu === 8 ? "Chủ nhật (8)" : `Thứ ${thu}`;
        selDay.appendChild(opt);
    }
    selDay.value = String(slot ? slot.thu : 2);

    const inpStart = document.createElement("input");
    inpStart.type = "number";
    inpStart.min = "1";
    inpStart.max = "16";
    inpStart.className = "input input-xs mono slot-start";
    inpStart.value = String(slot ? slot.tietBatDau : 1);

    const inpEnd = document.createElement("input");
    inpEnd.type = "number";
    inpEnd.min = "1";
    inpEnd.max = "16";
    inpEnd.className = "input input-xs mono slot-end";
    inpEnd.value = String(slot ? slot.tietKetThuc : 3);

    const btnDel = el("button", "Xóa", "btn btn-sm btn-danger");
    btnDel.type = "button";
    btnDel.addEventListener("click", () => row.remove());

    row.appendChild(el("span", "Ngày:", "meta-text"));
    row.appendChild(selDay);
    row.appendChild(el("span", "Tiết bắt đầu:", "meta-text"));
    row.appendChild(inpStart);
    row.appendChild(el("span", "Tiết kết thúc:", "meta-text"));
    row.appendChild(inpEnd);
    row.appendChild(btnDel);
    return row;
}

function resetClassForm() {
    document.getElementById("frmMaLop").value = "";
    document.getElementById("frmMaMon").value = "";
    document.getElementById("frmTenMon").value = "";
    document.getElementById("frmGiangVien").value = "";
    document.getElementById("frmMaKhoa").value = "";
    document.getElementById("frmTinChi").value = "3";
    document.getElementById("frmChiTieu").value = "30";
    const rows = document.getElementById("scheduleRows");
    clearNode(rows);
    rows.appendChild(createSlotRow({ thu: 2, tietBatDau: 1, tietKetThuc: 3 }));
}

function fillClassForm(cls) {
    document.getElementById("frmMaLop").value = cls.maLop || "";
    document.getElementById("frmMaMon").value = cls.maMon || "";
    document.getElementById("frmTenMon").value = cls.tenMon || "";
    document.getElementById("frmGiangVien").value = cls.giangVien || "";
    document.getElementById("frmMaKhoa").value = cls.maKhoa || "";
    document.getElementById("frmTinChi").value = String(cls.tinChi ?? 0);
    document.getElementById("frmChiTieu").value = String(cls.chiTieu ?? 1);
    const rows = document.getElementById("scheduleRows");
    clearNode(rows);
    if (Array.isArray(cls.lichHoc) && cls.lichHoc.length > 0) {
        cls.lichHoc.forEach((slot) => rows.appendChild(createSlotRow(slot)));
    } else {
        rows.appendChild(createSlotRow({ thu: 2, tietBatDau: 1, tietKetThuc: 3 }));
    }
    document.getElementById("frmMaLop").focus();
}

function collectClassFormPayload() {
    const slotNodes = document.querySelectorAll("#scheduleRows .slot-row");
    const encodedParts = [];
    slotNodes.forEach((row) => {
        const thu = row.querySelector(".slot-day").value;
        const bd = row.querySelector(".slot-start").value;
        const kt = row.querySelector(".slot-end").value;
        encodedParts.push(`${thu}:${bd}:${kt}`);
    });
    return {
        maLop: document.getElementById("frmMaLop").value,
        maMon: document.getElementById("frmMaMon").value,
        tenMon: document.getElementById("frmTenMon").value,
        giangVien: document.getElementById("frmGiangVien").value,
        maKhoa: document.getElementById("frmMaKhoa").value,
        tinChi: document.getElementById("frmTinChi").value,
        chiTieu: document.getElementById("frmChiTieu").value,
        trangThai: "OPEN",
        lichHocEncoded: encodedParts.join(";"),
    };
}

async function loadAdminWaitlist(maLop) {
    state.selectedHeapClass = maLop || "";
    document.getElementById("adminWaitlistClass").textContent = maLop || "-";
    const btnPromote = document.getElementById("btnPromoteSelected");
    const wlBody = document.getElementById("adminWaitlistBody");
    const mapBody = document.getElementById("adminWaitlistMapBody");

    if (!maLop) {
        btnPromote.disabled = true;
        emptyRow(wlBody, 3, "Chọn 1 lớp trong mảng Heap để xem danh sách chờ.");
        emptyRow(mapBody, 2, "Không có dữ liệu.");
        return;
    }

    const res = await apiGet(`/api/waitlist?maLop=${encodeURIComponent(maLop)}`);
    if (!res.ok || !res.data) {
        btnPromote.disabled = true;
        emptyRow(wlBody, 3, res.message || "Không tải được Waitlist.");
        emptyRow(mapBody, 2, "Không có dữ liệu.");
        return;
    }

    btnPromote.disabled = res.data.trangThai !== "OPEN";
    const list = res.data.waitlist || [];
    const map = res.data.waitlistMap || [];

    if (list.length === 0) {
        emptyRow(wlBody, 3, "Danh sách chờ rỗng.");
    } else {
        clearNode(wlBody);
        list.forEach((item) => {
            const tr = document.createElement("tr");
            tr.appendChild(el("td", item.nodeId, "mono"));
            tr.appendChild(el("td", item.mssv, "mono"));
            tr.appendChild(el("td", item.time || "-", "mono"));
            wlBody.appendChild(tr);
        });
    }

    if (map.length === 0) {
        emptyRow(mapBody, 2, "Không có ánh xạ.");
    } else {
        clearNode(mapBody);
        map.forEach((entry) => {
            const tr = document.createElement("tr");
            tr.appendChild(el("td", entry.mssv, "mono"));
            tr.appendChild(el("td", entry.nodeId, "mono"));
            mapBody.appendChild(tr);
        });
    }
}

async function refreshOverloadPanel() {
    const res = await apiGet("/api/overload");
    const mostText = document.getElementById("mostOverloadedText");
    const heapBody = document.getElementById("adminHeapTableBody");

    if (!res.ok || !res.data) {
        mostText.textContent = "Không đọc được dữ liệu IndexedMaxHeap.";
        emptyRow(heapBody, 4, "Lỗi dữ liệu Heap.");
        return;
    }

    const most = res.data.mostOverloaded || "";
    const heap = res.data.heap || [];
    mostText.textContent = most
        ? `Lớp quá tải nhất hiện tại: ${most} (tổng ${heap.length} lớp OPEN có người chờ)`
        : "Hiện không có lớp OPEN nào có người chờ trong Heap.";

    if (heap.length === 0) {
        emptyRow(heapBody, 4, "Heap rỗng.");
        await loadAdminWaitlist("");
        return;
    }

    if (!state.selectedHeapClass || !heap.some((h) => h.maLop === state.selectedHeapClass)) {
        state.selectedHeapClass = heap[0].maLop;
    }

    clearNode(heapBody);
    heap.forEach((item) => {
        const tr = document.createElement("tr");
        tr.className = "clickable-row" + (item.maLop === state.selectedHeapClass ? " selected" : "");
        tr.appendChild(el("td", item.index, "mono"));
        tr.appendChild(el("td", item.maLop, "mono"));
        tr.appendChild(el("td", item.waitlistSize, "mono"));
        tr.appendChild(el("td", item.mappedIndex, "mono"));
        tr.addEventListener("click", async () => {
            state.selectedHeapClass = item.maLop;
            await refreshOverloadPanel();
        });
        heapBody.appendChild(tr);
    });

    await loadAdminWaitlist(state.selectedHeapClass);
}

function renderAdminClasses(classes) {
    state.lastAdminClasses = classes || [];
    const tbody = document.getElementById("adminClassTableBody");
    if (!classes || classes.length === 0) {
        emptyRow(tbody, 9, "Không có lớp học phần nào.");
        return;
    }

    clearNode(tbody);
    classes.forEach((cls) => {
        const tr = document.createElement("tr");
        tr.appendChild(el("td", cls.maLop, "mono"));
        tr.appendChild(el("td", cls.maMon, "mono"));
        tr.appendChild(el("td", cls.tenMon));
        tr.appendChild(el("td", cls.tinChi, "mono"));
        tr.appendChild(el("td", formatSchedule(cls.lichHoc), "mono"));
        tr.appendChild(el("td", `${cls.siSo} / ${cls.chiTieu}`, "mono"));
        tr.appendChild(el("td", cls.waitlistSize, "mono"));

        const tdStatus = document.createElement("td");
        const isOpen = cls.trangThai === "OPEN";
        tdStatus.appendChild(el("span", cls.trangThai, isOpen ? "badge badge-open" : "badge badge-closed"));
        tr.appendChild(tdStatus);

        const tdAct = document.createElement("td");
        tdAct.className = "actions-cell";

        const btnEdit = el("button", "Sửa", "btn btn-sm");
        btnEdit.type = "button";
        btnEdit.addEventListener("click", () => fillClassForm(cls));
        tdAct.appendChild(btnEdit);

        const btnClose = el("button", "Đóng lớp", "btn btn-sm");
        btnClose.type = "button";
        btnClose.disabled = !isOpen;
        btnClose.addEventListener("click", async () => {
            const r = await apiPost("/api/class/close", { maLop: cls.maLop });
            showNotice(r.ok, r.code, r.message);
            await refreshAfterMutation();
        });
        tdAct.appendChild(btnClose);

        const btnCancel = el("button", "Hủy lớp", "btn btn-sm btn-danger");
        btnCancel.type = "button";
        btnCancel.addEventListener("click", async () => {
            const r = await apiPost("/api/class/cancel", { maLop: cls.maLop });
            showNotice(r.ok, r.code, r.message);
            await refreshAfterMutation();
        });
        tdAct.appendChild(btnCancel);

        const inpCap = document.createElement("input");
        inpCap.type = "number";
        inpCap.min = String(cls.chiTieu + 1);
        inpCap.value = String(cls.chiTieu + 1);
        inpCap.className = "input input-xs mono";

        const btnCap = el("button", "Tăng CT", "btn btn-sm");
        btnCap.type = "button";
        btnCap.addEventListener("click", async () => {
            const r = await apiPost("/api/class/increase-capacity", {
                maLop: cls.maLop,
                newCap: inpCap.value,
            });
            showNotice(r.ok, r.code, r.message);
            await refreshAfterMutation();
        });
        tdAct.appendChild(inpCap);
        tdAct.appendChild(btnCap);

        const btnPromote = el("button", "Xét đôn", "btn btn-sm");
        btnPromote.type = "button";
        btnPromote.disabled = !isOpen;
        btnPromote.addEventListener("click", async () => {
            const r = await apiPost("/api/waitlist/promote", { maLop: cls.maLop });
            showNotice(r.ok, r.code, r.message);
            await refreshAfterMutation();
        });
        tdAct.appendChild(btnPromote);

        tr.appendChild(tdAct);
        tbody.appendChild(tr);
    });
}

async function refreshAdminView() {
    await refreshOverloadPanel();
    const res = await apiGet("/api/classes");
    if (res.ok && Array.isArray(res.data)) {
        renderAdminClasses(res.data);
    }
}

// --- TAB 3: NHẬT KÝ THAO TÁC ---

async function refreshLogs() {
    const kw = document.getElementById("inpLogKeyword").value.trim();
    const res = await apiGet(`/api/logs?keyword=${encodeURIComponent(kw)}`);
    const tbody = document.getElementById("logsTableBody");
    if (!res.ok || !Array.isArray(res.data) || res.data.length === 0) {
        emptyRow(tbody, 4, "Không có bản ghi nhật ký nào.");
        return;
    }

    clearNode(tbody);
    res.data.forEach((entry) => {
        const tr = document.createElement("tr");
        tr.appendChild(el("td", entry.actionType, "mono"));
        tr.appendChild(el("td", entry.relatedId || "-", "mono"));

        const tdStatus = document.createElement("td");
        const stUpper = String(entry.status || "").toUpperCase();
        let cls = "badge";
        if (stUpper === "OK") cls = "badge badge-ok";
        else if (stUpper.includes("FAIL")) cls = "badge badge-fail";
        else if (stUpper.includes("WARN") || stUpper.includes("SKIP")) cls = "badge badge-warn";
        tdStatus.appendChild(el("span", entry.status || "-", cls));
        tr.appendChild(tdStatus);

        tr.appendChild(el("td", entry.detail || ""));
        tbody.appendChild(tr);
    });
}

// --- Đồng bộ lại toàn bộ UI sau thao tác thay đổi dữ liệu ---

async function refreshAfterMutation() {
    await refreshMeta();
    await loadStudentDropdown(true);
    await loadStudentProfile();
    await loadAllStudentClasses();
    await refreshAdminView();
    await refreshLogs();
}

// --- Gắn sự kiện Tab Sinh viên ---

document.getElementById("btnLoadStudent").addEventListener("click", loadStudentProfile);
document.getElementById("studentSelect").addEventListener("change", loadStudentProfile);
document.getElementById("btnCloseAltBox").addEventListener("click", () => {
    document.getElementById("studentAltBox").hidden = true;
});

document.getElementById("btnFindClass").addEventListener("click", async () => {
    const code = document.getElementById("inpFindClass").value.trim();
    const res = await apiGet(`/api/class?maLop=${encodeURIComponent(code)}`);
    showNotice(res.ok, res.code, res.message);
    renderStudentClasses(res.ok && res.data ? [res.data] : []);
});

document.getElementById("btnPrefixSearch").addEventListener("click", async () => {
    const prefix = document.getElementById("inpPrefix").value.trim();
    const limit = document.getElementById("inpPrefixLimit").value.trim() || "10";
    const res = await apiGet(
        `/api/prefix?prefix=${encodeURIComponent(prefix)}&limit=${encodeURIComponent(limit)}`
    );
    showNotice(res.ok, res.code, res.message);
    renderStudentClasses(res.ok && Array.isArray(res.data) ? res.data : []);
});

document.getElementById("btnRangeQuery").addEventListener("click", async () => {
    const start = document.getElementById("inpRangeStart").value.trim();
    const end = document.getElementById("inpRangeEnd").value.trim();
    const res = await apiGet(
        `/api/range?start=${encodeURIComponent(start)}&end=${encodeURIComponent(end)}`
    );
    showNotice(res.ok, res.code, res.message);
    renderStudentClasses(res.ok && Array.isArray(res.data) ? res.data : []);
});

document.getElementById("btnFilterEligible").addEventListener("click", async () => {
    if (!state.currentMssv) {
        showNotice(false, "NO_STUDENT", "Vui lòng chọn sinh viên trước.");
        return;
    }
    const res = await apiGet(`/api/eligible?mssv=${encodeURIComponent(state.currentMssv)}`);
    showNotice(res.ok, res.code, res.message);
    renderStudentClasses(res.ok && Array.isArray(res.data) ? res.data : []);
});

document.getElementById("btnShowAllClasses").addEventListener("click", async () => {
    await loadAllStudentClasses();
    showNotice(true, "OK", "Đang hiển thị toàn bộ lớp học phần.");
});

document.getElementById("btnEquivGroup").addEventListener("click", async () => {
    const mon = document.getElementById("inpEquivLookup").value.trim();
    const res = await apiGet(`/api/equiv/group?maMon=${encodeURIComponent(mon)}`);
    const box = document.getElementById("equivResultBox");
    box.hidden = false;
    if (res.ok && res.data) {
        const grp = (res.data.group || []).join(", ") || "(không có)";
        box.textContent = `Mã môn: ${res.data.maMon} | Đại diện (root): ${res.data.root || "-"} | Nhóm: ${grp}`;
    } else {
        box.textContent = `${res.code}: ${res.message}`;
    }
});

document.getElementById("btnCheckEquiv").addEventListener("click", async () => {
    const a = document.getElementById("inpEquivA").value.trim();
    const b = document.getElementById("inpEquivB").value.trim();
    const res = await apiGet(`/api/equiv/check?a=${encodeURIComponent(a)}&b=${encodeURIComponent(b)}`);
    const box = document.getElementById("equivResultBox");
    box.hidden = false;
    box.textContent = res.message || "";
});

// --- Gắn sự kiện Tab Phòng Đào tạo ---

document.getElementById("btnRefreshOverload").addEventListener("click", refreshOverloadPanel);
document.getElementById("btnPromoteSelected").addEventListener("click", async () => {
    if (!state.selectedHeapClass) return;
    const r = await apiPost("/api/waitlist/promote", { maLop: state.selectedHeapClass });
    showNotice(r.ok, r.code, r.message);
    await refreshAfterMutation();
});

document.getElementById("btnSaveAll").addEventListener("click", async () => {
    const r = await apiPost("/api/save", {});
    showNotice(r.ok, r.code, r.message);
    await refreshLogs();
});

document.getElementById("btnAddSlotRow").addEventListener("click", () => {
    document.getElementById("scheduleRows").appendChild(createSlotRow(null));
});
document.getElementById("btnResetClassForm").addEventListener("click", resetClassForm);

document.getElementById("btnOpenClass").addEventListener("click", async () => {
    const r = await apiPost("/api/class/open", collectClassFormPayload());
    showNotice(r.ok, r.code, r.message);
    if (r.ok) await refreshAfterMutation();
});

document.getElementById("btnUpdateClass").addEventListener("click", async () => {
    const r = await apiPost("/api/class/update", collectClassFormPayload());
    showNotice(r.ok, r.code, r.message);
    if (r.ok) await refreshAfterMutation();
});

document.getElementById("btnAdminFind").addEventListener("click", async () => {
    const code = document.getElementById("inpAdminFind").value.trim();
    const res = await apiGet(`/api/class?maLop=${encodeURIComponent(code)}`);
    showNotice(res.ok, res.code, res.message);
    renderAdminClasses(res.ok && res.data ? [res.data] : []);
});

document.getElementById("btnAdminRange").addEventListener("click", async () => {
    const s = document.getElementById("inpAdminRangeStart").value.trim();
    const e = document.getElementById("inpAdminRangeEnd").value.trim();
    const res = await apiGet(`/api/range?start=${encodeURIComponent(s)}&end=${encodeURIComponent(e)}`);
    showNotice(res.ok, res.code, res.message);
    renderAdminClasses(res.ok && Array.isArray(res.data) ? res.data : []);
});

document.getElementById("btnAdminAll").addEventListener("click", refreshAdminView);

document.getElementById("btnAdminAddEq").addEventListener("click", async () => {
    const a = document.getElementById("inpAdminEqA").value.trim();
    const b = document.getElementById("inpAdminEqB").value.trim();
    const res = await apiPost("/api/equiv/add", { maMonA: a, maMonB: b });
    showNotice(res.ok, res.code, res.message);
    const box = document.getElementById("adminEquivResult");
    box.hidden = false;
    const grp = res.data && Array.isArray(res.data.group) ? res.data.group.join(", ") : "";
    box.textContent = `${res.code}: ${res.message}${grp ? ` | Nhóm hiện hành: ${grp}` : ""}`;
    await refreshMeta();
    await refreshLogs();
});

document.getElementById("btnAdminCheckEq").addEventListener("click", async () => {
    const a = document.getElementById("inpAdminEqA").value.trim();
    const b = document.getElementById("inpAdminEqB").value.trim();
    const res = await apiGet(`/api/equiv/check?a=${encodeURIComponent(a)}&b=${encodeURIComponent(b)}`);
    const box = document.getElementById("adminEquivResult");
    box.hidden = false;
    box.textContent = res.message || "";
});

document.getElementById("btnAdminEqGroup").addEventListener("click", async () => {
    const m = document.getElementById("inpAdminEqGroup").value.trim();
    const res = await apiGet(`/api/equiv/group?maMon=${encodeURIComponent(m)}`);
    const box = document.getElementById("adminEquivResult");
    box.hidden = false;
    if (res.ok && res.data) {
        const grp = (res.data.group || []).join(", ") || "(không có)";
        box.textContent = `${res.data.maMon} | Hợp lệ: ${res.data.isValidCourse ? "Có" : "Không"} | Root: ${res.data.root || "-"} | Nhóm: ${grp}`;
    } else {
        box.textContent = `${res.code}: ${res.message}`;
    }
});

document.getElementById("btnReviewAllAlt").addEventListener("click", async () => {
    const res = await apiGet("/api/alternatives/review-all");
    showNotice(res.ok, res.code, res.message);
    const tbody = document.getElementById("adminReviewAltBody");
    const list = Array.isArray(res.data) ? res.data : [];
    if (list.length === 0) {
        emptyRow(tbody, 3, "Không có sinh viên nào đang chờ ở lớp OPEN.");
        return;
    }

    clearNode(tbody);
    list.forEach((item) => {
        const tr = document.createElement("tr");
        tr.appendChild(el("td", `${item.waitingClass} (${item.maMon})`, "mono"));
        tr.appendChild(el("td", item.mssv, "mono"));
        const alts = (item.alternatives || []).map((c) => `${c.maLop} (${c.siSo}/${c.chiTieu})`);
        tr.appendChild(el("td", alts.length ? alts.join(", ") : "(Không có lớp thay thế)", "mono"));
        tbody.appendChild(tr);
    });
});

// --- Gắn sự kiện Tab Nhật ký ---

document.getElementById("btnRefreshLogs").addEventListener("click", refreshLogs);
document.getElementById("inpLogKeyword").addEventListener("keydown", (e) => {
    if (e.key === "Enter") refreshLogs();
});

// --- TAB 4: BENCHMARK (CSV) ---

function parseCsvText(text) {
    const lines = text
        .split(/\r?\n/)
        .map((line) => line.trim())
        .filter((line) => line.length > 0);
    if (lines.length < 2) return null;

    const headers = lines[0].split(",").map((h) => h.trim());
    const rows = [];
    for (let i = 1; i < lines.length; i += 1) {
        const cols = lines[i].split(",").map((c) => c.trim());
        if (cols.length !== headers.length) continue;
        const row = {};
        headers.forEach((h, idx) => {
            row[h] = cols[idx];
        });
        rows.push(row);
    }
    return { headers, rows };
}

function renderCsvBlock(fileName, parsed) {
    const block = document.createElement("div");
    block.className = "bench-block";
    block.appendChild(el("h3", fileName, "bench-title mono"));

    if (!parsed || parsed.rows.length === 0) {
        block.appendChild(el("p", "File CSV không có dòng dữ liệu hợp lệ.", "empty-note"));
        return block;
    }

    const wrap = document.createElement("div");
    wrap.className = "table-wrap";
    const table = document.createElement("table");
    table.className = "data-table";

    const thead = document.createElement("thead");
    const headTr = document.createElement("tr");
    parsed.headers.forEach((h) => headTr.appendChild(el("th", h, "mono")));
    thead.appendChild(headTr);
    table.appendChild(thead);

    const tbody = document.createElement("tbody");
    parsed.rows.forEach((row) => {
        const tr = document.createElement("tr");
        parsed.headers.forEach((h) => tr.appendChild(el("td", row[h], "mono")));
        tbody.appendChild(tr);
    });
    table.appendChild(tbody);
    wrap.appendChild(table);
    block.appendChild(wrap);

    const msCols = parsed.headers.filter((h) => h.toLowerCase().endsWith("_ms"));
    if (msCols.length === 0) return block;

    const linearCol = msCols.find((c) => c.toLowerCase().includes("linear"));
    const optCol =
        msCols.find((c) => c !== linearCol && !c.toLowerCase().includes("build")) ||
        msCols.find((c) => c !== linearCol);
    const speedupCol = parsed.headers.find((h) => h.toLowerCase().includes("speedup"));

    const chartList = document.createElement("div");
    chartList.className = "chart-list";

    parsed.rows.forEach((row, idx) => {
        const values = msCols
            .map((col) => ({
                col,
                val: Number.parseFloat(row[col]),
                isBaseline: col === linearCol,
            }))
            .filter((entry) => Number.isFinite(entry.val));
        if (values.length === 0) return;

        const maxVal = Math.max(...values.map((v) => v.val), 0.0001);
        const chartRow = document.createElement("div");
        chartRow.className = "chart-row";

        const head = document.createElement("div");
        head.className = "chart-row-head";
        head.appendChild(el("span", row.N ? `N = ${row.N}` : `Dòng ${idx + 1}`, "mono"));

        if (speedupCol && row[speedupCol]) {
            const sp = Number.parseFloat(row[speedupCol]);
            const spLabel = Number.isFinite(sp) ? `${sp.toFixed(2)}x` : row[speedupCol];
            head.appendChild(el("span", `Tỉ lệ nhanh hơn (speedup): ${spLabel}`, "speedup-tag"));
        } else if (linearCol && optCol) {
            const linVal = Number.parseFloat(row[linearCol]);
            const optVal = Number.parseFloat(row[optCol]);
            if (Number.isFinite(linVal) && Number.isFinite(optVal) && optVal > 0) {
                head.appendChild(
                    el("span", `Nhanh hơn (${linearCol} / ${optCol}): ${(linVal / optVal).toFixed(2)}x`, "speedup-tag")
                );
            }
        }
        chartRow.appendChild(head);

        values.forEach((entry) => {
            const barItem = document.createElement("div");
            barItem.className = "bar-item";
            barItem.appendChild(el("span", entry.col, "mono"));

            const track = document.createElement("div");
            track.className = "bar-track";
            const fill = document.createElement("div");
            fill.className = "bar-fill" + (entry.isBaseline ? " baseline" : "");
            const pct = Math.max((entry.val / maxVal) * 100, entry.val > 0 ? 1 : 0);
            fill.style.width = `${pct.toFixed(2)}%`;
            track.appendChild(fill);
            barItem.appendChild(track);

            barItem.appendChild(el("span", `${entry.val.toFixed(3)} ms`, "bar-value mono"));
            chartRow.appendChild(barItem);
        });

        chartList.appendChild(chartRow);
    });

    block.appendChild(chartList);
    return block;
}

document.getElementById("csvInput").addEventListener("change", (event) => {
    const files = Array.from(event.target.files || []);
    if (files.length === 0) return;

    const container = document.getElementById("benchmarkContainer");
    clearNode(container);
    files.forEach((file) => {
        const reader = new FileReader();
        reader.onload = () => {
            container.appendChild(renderCsvBlock(file.name, parseCsvText(String(reader.result))));
        };
        reader.readAsText(file, "utf-8");
    });
});

// --- Khởi chạy lần đầu ---

async function bootstrap() {
    resetClassForm();
    try {
        await refreshMeta();
        await loadStudentDropdown(false);
        await loadStudentProfile();
        await loadAllStudentClasses();
    } catch (err) {
        showNotice(false, "CONNECTION_ERROR", `Không kết nối được server.py: ${err.message}`);
    }
}

bootstrap();
