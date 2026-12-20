#include "core/models/Types.h"
#include "core/modules/AlternativeSuggestion.h"
#include "core/modules/OverloadManager.h"

#include <cassert>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <iostream>

namespace {

dsa::LopHocPhan makeClass(const std::string& maLop,
                          const std::string& maMon,
                          int siSo,
                          int chiTieu,
                          dsa::ClassStatus status,
                          std::size_t waitlistSize = 0) {
    dsa::LopHocPhan lop;
    lop.maLop = maLop;
    lop.maMon = maMon;
    lop.tinChi = 3;
    lop.siSo = siSo;
    lop.chiTieu = chiTieu;
    lop.trangThai = status;
    lop.waitlistSize = waitlistSize;
    return lop;
}

dsa::AlternativeSuggestionDeps makeDeps(
    std::unordered_map<std::string, dsa::LopHocPhan*>& lookup,
    std::unordered_map<std::string, std::vector<dsa::LopHocPhan*>>& groups,
    const std::unordered_set<std::string>& ineligible,
    std::vector<std::string>& checkedEligibility) {
    dsa::AlternativeSuggestionDeps deps;
    deps.findClass = [&lookup](const std::string& maLop) -> dsa::LopHocPhan* {
        const auto it = lookup.find(maLop);
        return it == lookup.end() ? nullptr : it->second;
    };
    deps.getClassesByMaMon = [&groups](const std::string& maMon) {
        const auto it = groups.find(maMon);
        return it == groups.end() ? std::vector<dsa::LopHocPhan*>{} : it->second;
    };
    deps.readClassView = [](const dsa::LopHocPhan* cls, dsa::AlternativeClassView& out) {
        if (cls == nullptr) {
            return false;
        }
        out.maLop = cls->maLop;
        out.maMon = cls->maMon;
        out.isOpen = (cls->trangThai == dsa::ClassStatus::OPEN);
        out.hasAvailableSeat = (cls->siSo < cls->chiTieu);
        return true;
    };
    deps.isEligible = [&ineligible, &checkedEligibility](const dsa::HoSoSinhVien&,
                                                         const dsa::LopHocPhan* candidate) {
        checkedEligibility.push_back(candidate->maLop);
        return ineligible.find(candidate->maLop) == ineligible.end();
    };
    return deps;
}

void testMissingDepsAndInvalidInputs() {
    dsa::AlternativeSuggestion sug;
    dsa::HoSoSinhVien sv;
    sv.mssv = "SV01";
    assert(sug.suggestAlternatives(sv, "IT001.L1").empty());

    dsa::LopHocPhan closedSrc = makeClass("IT001.CLOSED", "IT001", 30, 30, dsa::ClassStatus::CLOSED, 2);
    std::unordered_map<std::string, dsa::LopHocPhan*> lookup = {{"IT001.CLOSED", &closedSrc}};
    std::unordered_map<std::string, std::vector<dsa::LopHocPhan*>> groups;
    std::unordered_set<std::string> ineligible;
    std::vector<std::string> checked;

    sug.setDependencies(makeDeps(lookup, groups, ineligible, checked));
    assert(sug.suggestAlternatives(sv, "").empty());
    assert(sug.suggestAlternatives(sv, "NOT_FOUND").empty());
    assert(sug.suggestAlternatives(sv, "IT001.CLOSED").empty());
    assert(checked.empty());
}

void testFilteringDeduplicationAndReadOnly() {
    dsa::LopHocPhan src = makeClass("IT001.L1", "IT001", 30, 30, dsa::ClassStatus::OPEN, 3);
    dsa::LopHocPhan altB = makeClass("IT001.L4", "IT001", 20, 30, dsa::ClassStatus::OPEN, 0);
    dsa::LopHocPhan altA = makeClass("IT001.L2", "IT001", 29, 30, dsa::ClassStatus::OPEN, 0);
    dsa::LopHocPhan closedAlt = makeClass("IT001.L3", "IT001", 10, 30, dsa::ClassStatus::CLOSED, 0);
    dsa::LopHocPhan fullAlt = makeClass("IT001.L5", "IT001", 30, 30, dsa::ClassStatus::OPEN, 1);
    dsa::LopHocPhan failYc2 = makeClass("IT001.L6", "IT001", 10, 30, dsa::ClassStatus::OPEN, 0);
    dsa::LopHocPhan otherMon = makeClass("IT002.L1", "IT002", 0, 30, dsa::ClassStatus::OPEN, 0);

    std::unordered_map<std::string, dsa::LopHocPhan*> lookup = {
        {src.maLop, &src},
        {altB.maLop, &altB},
        {altA.maLop, &altA},
        {closedAlt.maLop, &closedAlt},
        {fullAlt.maLop, &fullAlt},
        {failYc2.maLop, &failYc2},
        {otherMon.maLop, &otherMon},
    };
    std::unordered_map<std::string, std::vector<dsa::LopHocPhan*>> groups = {
        {"IT001", {nullptr, &src, &altB, &altA, &altA, &closedAlt, &fullAlt, &failYc2, &otherMon}},
    };
    std::unordered_set<std::string> ineligible = {"IT001.L6"};
    std::vector<std::string> checked;

    dsa::OverloadManager overload;
    overload.upsertOrUpdate(src.maLop, src.waitlistSize);
    overload.upsertOrUpdate(fullAlt.maLop, fullAlt.waitlistSize);
    const auto beforeSnap = overload.getActiveWaitlistClasses(10);

    dsa::HoSoSinhVien sv;
    sv.mssv = "SV01";
    sv.lopDangCho.push_back({src.maLop, "2026-12-19T10:00:00"});

    dsa::AlternativeSuggestion sug;
    sug.setDependencies(makeDeps(lookup, groups, ineligible, checked));

    const auto results = sug.suggestAlternatives(sv, src.maLop);
    assert(results.size() == 2);
    assert(results[0] == &altA);  // Sap xep tang dan: IT001.L2 truoc IT001.L4
    assert(results[1] == &altB);

    // Khong goi isEligible cho lop trung lap, chinh no, CLOSED, full, khac MaMon
    assert(checked.size() == 3);

    // Dam bao chi doc: khong lam bien dang Heap/lop/ho so
    assert(overload.getActiveWaitlistClasses(10) == beforeSnap);
    assert(src.siSo == 30 && src.waitlistSize == 3);
    assert(altA.siSo == 29 && altB.siSo == 20);
    assert(sv.lopDangCho.size() == 1);

    // Truong hop khong con lop thay the phu hop
    ineligible.insert("IT001.L2");
    ineligible.insert("IT001.L4");
    checked.clear();
    assert(sug.suggestAlternatives(sv, src.maLop).empty());
}

}  // namespace

int main() {
    testMissingDepsAndInvalidInputs();
    testFilteringDeduplicationAndReadOnly();
    std::cout << "[PASS] test_alternative_suggestion\n";
    return 0;
}   