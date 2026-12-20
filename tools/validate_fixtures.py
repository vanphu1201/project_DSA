#!/usr/bin/env python3
"""Cross-file validator for data/fixtures/ (matches C++ JsonLoader camelCase schema).

Checks:
1. Schema & required fields for ctdt.json, lop_hoc_phan.json, ho_so_sv.json, quy_dinh_tuong_duong.json
2. Field domain constraints (MaLop format & length <= 12, thu [2..8], tiet [1..16], status OPEN/CLOSED)
3. Cross-file integrity:
   - siSo == count of students enrolled in dang ky chinh thuc (lopChinhThuc)
   - 0 <= siSo <= chiTieu
   - OPEN class with waitlist must be full (siSo == chiTieu)
   - CLOSED class allowed to retain waitlist (flagged info for MC2b exclusion)
   - No duplicate MSSV in same class waitlist
   - No schedule overlap within a class or within a student's official classes
   - Student enrolled count <= 12 and total credits <= gioiHanTinChi (<= 28)
   - Every maMon in equivalence rules exists in ctdt.json (flags invalid rules)
   - Every maLop in ho_so_sv.json exists in lop_hoc_phan.json
   - Every maNganh in ho_so_sv.json exists in ctdt.json
4. Edge-case checklist report (MC1/YC1, MC2a/YC2, MC2b/YC4, YC3, YC5).
"""

import json
import os
import re
import sys
from collections import defaultdict


MA_LOP_PATTERN = re.compile(r"^[A-Z0-9]+_[0-9]{2}$")


def slots_overlap(a, b):
    return (
        a["thu"] == b["thu"]
        and max(a["tietBatDau"], b["tietBatDau"]) <= min(a["tietKetThuc"], b["tietKetThuc"])
    )


def load_json(path):
    with open(path, "r", encoding="utf-8-sig") as f:
        return json.load(f)


class UnionFind:
    def __init__(self):
        self.parent = {}

    def find(self, x):
        if x not in self.parent:
            self.parent[x] = x
        while self.parent[x] != x:
            self.parent[x] = self.parent[self.parent[x]]
            x = self.parent[x]
        return x

    def union(self, a, b):
        ra, rb = self.find(a), self.find(b)
        if ra != rb:
            self.parent[rb] = ra


def validate(fixture_dir):
    errors = []
    warnings = []

    ctdt_data = load_json(os.path.join(fixture_dir, "ctdt.json"))
    class_data = load_json(os.path.join(fixture_dir, "lop_hoc_phan.json"))
    student_data = load_json(os.path.join(fixture_dir, "ho_so_sv.json"))
    equiv_data = load_json(os.path.join(fixture_dir, "quy_dinh_tuong_duong.json"))

    # 1. Curricula
    curricula = {}
    all_courses = set()
    course_to_majors = defaultdict(set)
    for idx, c in enumerate(ctdt_data.get("curricula", [])):
        nganh = c.get("maNganh", "")
        mon_list = c.get("maMonList", [])
        if not nganh or nganh in curricula:
            errors.append(f"ctdt.json curricula[{idx}]: empty or duplicate maNganh '{nganh}'")
            continue
        curricula[nganh] = set(mon_list)
        for m in mon_list:
            if m != m.upper() or "_" in m:
                errors.append(f"ctdt.json '{nganh}': invalid maMon '{m}'")
            all_courses.add(m)
            course_to_majors[m].add(nganh)

    # 2. Equivalences
    uf = UnionFind()
    seen_pairs = set()
    valid_equiv_count = 0
    for idx, rule in enumerate(equiv_data.get("equivalences", [])):
        a = rule.get("maMonA", "")
        b = rule.get("maMonB", "")
        if not a or not b or a == b:
            errors.append(f"quy_dinh_tuong_duong.json[{idx}]: invalid pair ({a}, {b})")
            continue
        pair_key = tuple(sorted((a, b)))
        if pair_key in seen_pairs:
            warnings.append(f"quy_dinh_tuong_duong.json[{idx}]: duplicate/reversed pair ({a}, {b})")
        seen_pairs.add(pair_key)
        if a not in all_courses or b not in all_courses:
            warnings.append(
                f"quy_dinh_tuong_duong.json[{idx}]: pair ({a}, {b}) references maMon NOT in ctdt.json "
                f"(BulkLoader will skip this rule)"
            )
        else:
            uf.union(a, b)
            valid_equiv_count += 1

    # 3. Classes
    classes = {}
    ma_mon_order = []
    open_courses_with_class = set()
    for idx, lop in enumerate(class_data.get("classes", [])):
        ma_lop = lop.get("maLop", "")
        ma_mon = lop.get("maMon", "")
        if not ma_lop or ma_lop in classes:
            errors.append(f"lop_hoc_phan.json[{idx}]: empty or duplicate maLop '{ma_lop}'")
            continue
        if len(ma_lop) > 12:
            warnings.append(f"lop_hoc_phan.json '{ma_lop}': length {len(ma_lop)} > 12")
        if not MA_LOP_PATTERN.match(ma_lop) or not ma_lop.startswith(ma_mon + "_"):
            warnings.append(f"lop_hoc_phan.json '{ma_lop}': does not match <maMon>_<2 digits>")
        if ma_mon not in all_courses:
            errors.append(f"lop_hoc_phan.json '{ma_lop}': maMon '{ma_mon}' not in ctdt.json")
        if lop.get("trangThai") not in ("OPEN", "CLOSED"):
            errors.append(f"lop_hoc_phan.json '{ma_lop}': invalid trangThai '{lop.get('trangThai')}'")
        si_so = lop.get("siSo", -1)
        chi_tieu = lop.get("chiTieu", -1)
        if chi_tieu <= 0 or not (0 <= si_so <= chi_tieu):
            errors.append(f"lop_hoc_phan.json '{ma_lop}': invalid siSo={si_so} / chiTieu={chi_tieu}")

        slots = lop.get("lichHoc", [])
        for s_idx, s in enumerate(slots):
            if not (2 <= s["thu"] <= 8) or not (1 <= s["tietBatDau"] <= s["tietKetThuc"] <= 16):
                errors.append(f"lop_hoc_phan.json '{ma_lop}' slot[{s_idx}]: out of range {s}")
        for i in range(len(slots)):
            for j in range(i + 1, len(slots)):
                if slots_overlap(slots[i], slots[j]):
                    errors.append(f"lop_hoc_phan.json '{ma_lop}': self-overlapping lichHoc")

        classes[ma_lop] = lop
        ma_mon_order.append(ma_mon)
        open_courses_with_class.add(ma_mon)

    if ma_mon_order == sorted(ma_mon_order) and len(ma_mon_order) > 1:
        warnings.append("lop_hoc_phan.json: classes appear pre-sorted by maMon")

    # 4. Students & cross-file tallies
    seen_mssv = set()
    enrolled_counts = defaultdict(int)
    waitlist_entries = defaultdict(list)  # maLop -> list of (mssv, timestamp)
    unsorted_waitlist_timestamps = False

    for idx, sv in enumerate(student_data.get("students", [])):
        mssv = sv.get("mssv", "")
        if not mssv or not isinstance(mssv, str) or mssv in seen_mssv:
            errors.append(f"ho_so_sv.json[{idx}]: empty, non-string, or duplicate mssv '{mssv}'")
            continue
        seen_mssv.add(mssv)

        nganh = sv.get("maNganh", "")
        if nganh not in curricula:
            errors.append(f"ho_so_sv.json '{mssv}': maNganh '{nganh}' not in ctdt.json")
            continue

        enrolled = sv.get("lopChinhThuc", [])
        if len(enrolled) > 12:
            errors.append(f"ho_so_sv.json '{mssv}': enrolled count {len(enrolled)} > 12")

        limit = sv.get("gioiHanTinChi", 28)
        if limit <= 0 or limit > 28:
            warnings.append(f"ho_so_sv.json '{mssv}': gioiHanTinChi={limit} (expected <= 28)")

        passed = set(sv.get("monDaDat", []))
        passed_roots = {uf.find(m) for m in passed}

        total_credits = 0
        sv_slots = []
        enrolled_roots = set()
        for ma_lop in enrolled:
            if ma_lop not in classes:
                errors.append(f"ho_so_sv.json '{mssv}': enrolled class '{ma_lop}' missing")
                continue
            lop = classes[ma_lop]
            enrolled_counts[ma_lop] += 1
            total_credits += lop["tinChi"]
            if lop["maMon"] not in curricula[nganh]:
                errors.append(
                    f"ho_so_sv.json '{mssv}': class '{ma_lop}' ({lop['maMon']}) not in CTĐT '{nganh}'"
                )
            root = uf.find(lop["maMon"])
            if root in passed_roots:
                errors.append(
                    f"ho_so_sv.json '{mssv}': enrolled '{ma_lop}' conflicts with passed course"
                )
            if root in enrolled_roots:
                errors.append(
                    f"ho_so_sv.json '{mssv}': enrolled duplicate/equivalent course '{ma_lop}'"
                )
            enrolled_roots.add(root)
            for s in lop["lichHoc"]:
                for prev_s, prev_lop in sv_slots:
                    if slots_overlap(s, prev_s):
                        errors.append(
                            f"ho_so_sv.json '{mssv}': schedule overlap between '{prev_lop}' and '{ma_lop}'"
                        )
                sv_slots.append((s, ma_lop))

        if total_credits > limit:
            errors.append(
                f"ho_so_sv.json '{mssv}': total credits {total_credits} > gioiHanTinChi {limit}"
            )

        wait_seen = set()
        for w in sv.get("lopDangCho", []):
            w_lop = w.get("maLop", "")
            ts = w.get("thoiDiemGhiDanh", "")
            if w_lop not in classes:
                errors.append(f"ho_so_sv.json '{mssv}': waitlist class '{w_lop}' missing")
                continue
            if w_lop in wait_seen:
                errors.append(f"ho_so_sv.json '{mssv}': duplicate waitlist entry for '{w_lop}'")
            wait_seen.add(w_lop)
            waitlist_entries[w_lop].append((mssv, str(ts)))

    # 5. Cross-check siSo and waitlist rules
    for ma_lop, lop in classes.items():
        actual = enrolled_counts[ma_lop]
        if actual != lop["siSo"]:
            errors.append(
                f"Cross-check '{ma_lop}': declared siSo={lop['siSo']} != enrolled count={actual}"
            )
        wlist = waitlist_entries[ma_lop]
        if wlist:
            if lop["trangThai"] == "OPEN" and actual < lop["chiTieu"]:
                errors.append(
                    f"Cross-check '{ma_lop}': OPEN class with waitlist ({len(wlist)}) is NOT full "
                    f"({actual}/{lop['chiTieu']})"
                )
            timestamps = [t for _, t in wlist]
            if timestamps != sorted(timestamps):
                unsorted_waitlist_timestamps = True

    # 6. Edge-case checklist summary
    open_wl_sizes = {
        m: len(waitlist_entries[m])
        for m, l in classes.items()
        if l["trangThai"] == "OPEN" and len(waitlist_entries[m]) > 0
    }
    closed_wl_sizes = {
        m: len(waitlist_entries[m])
        for m, l in classes.items()
        if l["trangThai"] == "CLOSED" and len(waitlist_entries[m]) > 0
    }

    print(f"=== Fixture Validation: {fixture_dir} ===")
    print(f"Curricula: {len(curricula)} | Unique courses: {len(all_courses)} | "
          f"Classes: {len(classes)} | Students: {len(seen_mssv)} | "
          f"Valid equiv rules: {valid_equiv_count}")
    print(f"OPEN waitlists: {open_wl_sizes}")
    print(f"CLOSED waitlists: {closed_wl_sizes}")
    print(f"Shared courses across >=2 majors: {sum(1 for m, s in course_to_majors.items() if len(s) >= 2)}")
    print(f"Courses in CTĐT with NO open class: {len(all_courses - open_courses_with_class)}")
    print(f"Unsorted waitlist timestamps present: {unsorted_waitlist_timestamps}")

    if warnings:
        print(f"\nWARNINGS ({len(warnings)}):")
        for w in warnings:
            print(f"  [WARN] {w}")
    if errors:
        print(f"\nERRORS ({len(errors)}):")
        for e in errors:
            print(f"  [ERR]  {e}")
        return 1

    print("\n[PASS] Zero cross-file errors!")
    return 0


if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else "data/fixtures"
    sys.exit(validate(target))
