#include "persistence/JsonLoader.h"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// Owner: Trần Gia Huy (HUY-04)

namespace dsa {
    namespace {

        namespace fs = std::filesystem;

        constexpr const char* kCurriculaFile = "ctdt.json";
        constexpr const char* kClassesFile = "lop_hoc_phan.json";
        constexpr const char* kStudentsFile = "ho_so_sv.json";
        constexpr const char* kEquivalencesFile = "quy_dinh_tuong_duong.json";
        constexpr int kMaxJsonDepth = 64;

        struct JsonValue {
            enum class Type { Null, Bool, Number, String, Array, Object };

            Type type = Type::Null;
            bool boolVal = false;
            bool isInt = false;
            std::int64_t intVal = 0;
            double doubleVal = 0.0;
            std::string stringVal;
            std::vector<JsonValue> arrayVal;
            std::vector<std::pair<std::string, JsonValue>> objectVal;

            const JsonValue* find(const char* key) const {
                if (type != Type::Object) {
                    return nullptr;
                }
                for (const auto& entry : objectVal) {
                    if (entry.first == key) {
                        return &entry.second;
                    }
                }
                return nullptr;
            }
        };

        class JsonParser {
        public:
            explicit JsonParser(const std::string& text) : text_(text) {}

            bool parse(JsonValue& outRoot, std::string& outError) {
                pos_ = 0;
                line_ = 1;
                col_ = 1;
                depth_ = 0;
                error_.clear();

                // Bỏ qua UTF-8 BOM nếu tệp được lưu từ trình soạn thảo Windows.
                if (text_.size() >= 3 &&
                    static_cast<unsigned char>(text_[0]) == 0xEF &&
                    static_cast<unsigned char>(text_[1]) == 0xBB &&
                    static_cast<unsigned char>(text_[2]) == 0xBF) {
                    pos_ = 3;
                }

                skipWhitespace();
                if (pos_ >= text_.size()) {
                    outError = makeError("Empty JSON content");
                    return false;
                }

                if (!parseValue(outRoot)) {
                    outError = error_;
                    return false;
                }

                skipWhitespace();
                if (pos_ != text_.size()) {
                    outError = makeError("Unexpected trailing content after root JSON value");
                    return false;
                }
                return true;
            }

        private:
            static bool isDigit(char c) {
                return c >= '0' && c <= '9';
            }

            static int hexValue(char c) {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
                if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
                return -1;
            }

            static void appendUtf8(std::uint32_t cp, std::string& out) {
                if (cp <= 0x7F) {
                    out.push_back(static_cast<char>(cp));
                }
                else if (cp <= 0x7FF) {
                    out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                }
                else if (cp <= 0xFFFF) {
                    out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                }
                else {
                    out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                }
            }

            std::string makeError(const std::string& msg) const {
                return "JSON syntax error at line " + std::to_string(line_) +
                    ", col " + std::to_string(col_) + ": " + msg;
            }

            bool fail(const std::string& msg) {
                error_ = makeError(msg);
                return false;
            }

            char peek() const {
                return (pos_ < text_.size()) ? text_[pos_] : '\0';
            }

            char advance() {
                const char c = text_[pos_++];
                if (c == '\n') {
                    ++line_;
                    col_ = 1;
                }
                else {
                    ++col_;
                }
                return c;
            }

            void skipWhitespace() {
                while (pos_ < text_.size()) {
                    const char c = text_[pos_];
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                        advance();
                    }
                    else {
                        break;
                    }
                }
            }

            bool consumeLiteral(const char* literal) {
                for (std::size_t i = 0; literal[i] != '\0'; ++i) {
                    if (pos_ >= text_.size() || text_[pos_] != literal[i]) {
                        return fail(std::string("Expected literal '") + literal + "'");
                    }
                    advance();
                }
                return true;
            }

            bool readHex4(std::uint32_t& outVal) {
                if (pos_ + 4 > text_.size()) {
                    return fail("Incomplete \\uXXXX escape sequence");
                }
                std::uint32_t val = 0;
                for (int i = 0; i < 4; ++i) {
                    const int h = hexValue(advance());
                    if (h < 0) {
                        return fail("Invalid hex digit in \\uXXXX escape sequence");
                    }
                    val = (val << 4) | static_cast<std::uint32_t>(h);
                }
                outVal = val;
                return true;
            }

            bool parseValue(JsonValue& out) {
                skipWhitespace();
                if (pos_ >= text_.size()) {
                    return fail("Unexpected end of input while expecting a value");
                }
                const char c = peek();
                if (c == '{') return parseObject(out);
                if (c == '[') return parseArray(out);
                if (c == '"') {
                    out.type = JsonValue::Type::String;
                    return parseString(out.stringVal);
                }
                if (c == 't') {
                    if (!consumeLiteral("true")) return false;
                    out.type = JsonValue::Type::Bool;
                    out.boolVal = true;
                    return true;
                }
                if (c == 'f') {
                    if (!consumeLiteral("false")) return false;
                    out.type = JsonValue::Type::Bool;
                    out.boolVal = false;
                    return true;
                }
                if (c == 'n') {
                    if (!consumeLiteral("null")) return false;
                    out.type = JsonValue::Type::Null;
                    return true;
                }
                if (c == '-' || isDigit(c)) {
                    return parseNumber(out);
                }
                return fail(std::string("Unexpected character '") + c + "'");
            }

            bool parseString(std::string& out) {
                out.clear();
                if (peek() != '"') {
                    return fail("Expected '\"' to start string");
                }
                advance();

                while (pos_ < text_.size()) {
                    const char raw = advance();
                    if (raw == '"') {
                        return true;
                    }
                    if (raw == '\\') {
                        if (pos_ >= text_.size()) {
                            return fail("Unterminated escape sequence in string");
                        }
                        const char esc = advance();
                        switch (esc) {
                        case '"':  out.push_back('"'); break;
                        case '\\': out.push_back('\\'); break;
                        case '/':  out.push_back('/'); break;
                        case 'b':  out.push_back('\b'); break;
                        case 'f':  out.push_back('\f'); break;
                        case 'n':  out.push_back('\n'); break;
                        case 'r':  out.push_back('\r'); break;
                        case 't':  out.push_back('\t'); break;
                        case 'u': {
                            std::uint32_t cp = 0;
                            if (!readHex4(cp)) return false;
                            if (cp >= 0xD800 && cp <= 0xDBFF) {
                                if (pos_ + 2 > text_.size() || text_[pos_] != '\\' || text_[pos_ + 1] != 'u') {
                                    return fail("Missing low surrogate pair in unicode escape");
                                }
                                advance();
                                advance();
                                std::uint32_t low = 0;
                                if (!readHex4(low)) return false;
                                if (low < 0xDC00 || low > 0xDFFF) {
                                    return fail("Invalid low surrogate code unit");
                                }
                                cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                            }
                            else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                                return fail("Unexpected lone low surrogate code unit");
                            }
                            appendUtf8(cp, out);
                            break;
                        }
                        default:
                            return fail("Invalid escape sequence in string");
                        }
                    }
                    else if (static_cast<unsigned char>(raw) < 0x20) {
                        return fail("Unescaped control character in string");
                    }
                    else {
                        out.push_back(raw);
                    }
                }
                return fail("Unterminated string literal");
            }

            bool parseNumber(JsonValue& out) {
                const std::size_t startPos = pos_;
                if (peek() == '-') {
                    advance();
                }
                if (pos_ >= text_.size() || !isDigit(peek())) {
                    return fail("Expected digit in number");
                }
                if (peek() == '0') {
                    advance();
                    if (pos_ < text_.size() && isDigit(peek())) {
                        return fail("Leading zeros are not allowed in JSON numbers");
                    }
                }
                else {
                    while (pos_ < text_.size() && isDigit(peek())) {
                        advance();
                    }
                }

                bool hasFractionOrExp = false;
                if (pos_ < text_.size() && peek() == '.') {
                    hasFractionOrExp = true;
                    advance();
                    if (pos_ >= text_.size() || !isDigit(peek())) {
                        return fail("Expected digit after decimal point");
                    }
                    while (pos_ < text_.size() && isDigit(peek())) {
                        advance();
                    }
                }
                if (pos_ < text_.size() && (peek() == 'e' || peek() == 'E')) {
                    hasFractionOrExp = true;
                    advance();
                    if (pos_ < text_.size() && (peek() == '+' || peek() == '-')) {
                        advance();
                    }
                    if (pos_ >= text_.size() || !isDigit(peek())) {
                        return fail("Expected digit in exponent");
                    }
                    while (pos_ < text_.size() && isDigit(peek())) {
                        advance();
                    }
                }

                const std::string token = text_.substr(startPos, pos_ - startPos);
                char* endPtr = nullptr;
                if (!hasFractionOrExp) {
                    errno = 0;
                    const long long parsedInt = std::strtoll(token.c_str(), &endPtr, 10);
                    if (errno == 0 && endPtr == token.c_str() + token.size()) {
                        out.type = JsonValue::Type::Number;
                        out.isInt = true;
                        out.intVal = static_cast<std::int64_t>(parsedInt);
                        out.doubleVal = static_cast<double>(parsedInt);
                        return true;
                    }
                }

                errno = 0;
                endPtr = nullptr;
                const double parsedDouble = std::strtod(token.c_str(), &endPtr);
                if (errno == ERANGE || endPtr != token.c_str() + token.size() || !std::isfinite(parsedDouble)) {
                    return fail("Number is out of valid range");
                }
                out.type = JsonValue::Type::Number;
                out.isInt = false;
                out.doubleVal = parsedDouble;
                return true;
            }

            bool parseArray(JsonValue& out) {
                if (++depth_ > kMaxJsonDepth) {
                    return fail("JSON nesting depth exceeds limit");
                }
                advance();  // '['
                out.type = JsonValue::Type::Array;
                out.arrayVal.clear();

                skipWhitespace();
                if (pos_ < text_.size() && peek() == ']') {
                    advance();
                    --depth_;
                    return true;
                }

                while (true) {
                    JsonValue elem;
                    if (!parseValue(elem)) {
                        return false;
                    }
                    out.arrayVal.push_back(std::move(elem));

                    skipWhitespace();
                    if (pos_ >= text_.size()) {
                        return fail("Unterminated array");
                    }
                    const char sep = advance();
                    if (sep == ']') {
                        --depth_;
                        return true;
                    }
                    if (sep != ',') {
                        return fail("Expected ',' or ']' in array");
                    }
                }
            }

            bool parseObject(JsonValue& out) {
                if (++depth_ > kMaxJsonDepth) {
                    return fail("JSON nesting depth exceeds limit");
                }
                advance();  // '{'
                out.type = JsonValue::Type::Object;
                out.objectVal.clear();

                skipWhitespace();
                if (pos_ < text_.size() && peek() == '}') {
                    advance();
                    --depth_;
                    return true;
                }

                while (true) {
                    skipWhitespace();
                    if (pos_ >= text_.size() || peek() != '"') {
                        return fail("Expected string key in object");
                    }
                    std::string key;
                    if (!parseString(key)) {
                        return false;
                    }
                    skipWhitespace();
                    if (pos_ >= text_.size() || advance() != ':') {
                        return fail("Expected ':' after object key");
                    }
                    JsonValue val;
                    if (!parseValue(val)) {
                        return false;
                    }
                    out.objectVal.emplace_back(std::move(key), std::move(val));

                    skipWhitespace();
                    if (pos_ >= text_.size()) {
                        return fail("Unterminated object");
                    }
                    const char sep = advance();
                    if (sep == '}') {
                        --depth_;
                        return true;
                    }
                    if (sep != ',') {
                        return fail("Expected ',' or '}' in object");
                    }
                }
            }

            const std::string& text_;
            std::size_t pos_ = 0;
            std::size_t line_ = 1;
            std::size_t col_ = 1;
            int depth_ = 0;
            std::string error_;
        };

        OperationResult loadAndParseFile(const fs::path& filePath, JsonValue& outRoot) {
            std::error_code ec;
            if (!fs::exists(filePath, ec) || !fs::is_regular_file(filePath, ec)) {
                return { false, "FILE_NOT_FOUND", "Missing required JSON file: " + filePath.string() };
            }

            std::ifstream in(filePath, std::ios::binary);
            if (!in.is_open()) {
                return { false, "IO_ERROR", "Cannot open JSON file: " + filePath.string() };
            }
            std::ostringstream ss;
            ss << in.rdbuf();
            if (in.bad()) {
                return { false, "IO_ERROR", "I/O error while reading file: " + filePath.string() };
            }

            const std::string content = ss.str();
            JsonParser parser(content);
            std::string parseError;
            if (!parser.parse(outRoot, parseError)) {
                return { false, "PARSE_ERROR", filePath.filename().string() + ": " + parseError };
            }
            if (outRoot.type != JsonValue::Type::Object) {
                return { false, "SCHEMA_ERROR", filePath.filename().string() + ": root JSON must be an object" };
            }
            return { true, "OK", "" };
        }

        OperationResult schemaError(const std::string& msg) {
            return { false, "SCHEMA_ERROR", msg };
        }

        bool requireArray(const JsonValue& obj,
            const char* key,
            const JsonValue*& outArr,
            const std::string& ctx,
            OperationResult& outErr) {
            const JsonValue* v = obj.find(key);
            if (v == nullptr || v->type != JsonValue::Type::Array) {
                outErr = schemaError(ctx + ": missing or invalid array field '" + key + "'");
                return false;
            }
            outArr = v;
            return true;
        }

        bool requireString(const JsonValue& obj,
            const char* key,
            std::string& outVal,
            bool allowEmpty,
            const std::string& ctx,
            OperationResult& outErr) {
            const JsonValue* v = obj.find(key);
            if (v == nullptr || v->type != JsonValue::Type::String) {
                outErr = schemaError(ctx + ": missing or invalid string field '" + key + "'");
                return false;
            }
            if (!allowEmpty && v->stringVal.empty()) {
                outErr = schemaError(ctx + ": field '" + key + "' must not be empty");
                return false;
            }
            outVal = v->stringVal;
            return true;
        }

        bool requireInt(const JsonValue& obj,
            const char* key,
            int& outVal,
            int minVal,
            int maxVal,
            const std::string& ctx,
            OperationResult& outErr) {
            const JsonValue* v = obj.find(key);
            if (v == nullptr || v->type != JsonValue::Type::Number || !v->isInt) {
                outErr = schemaError(ctx + ": missing or invalid integer field '" + key + "'");
                return false;
            }
            if (v->intVal < static_cast<std::int64_t>(minVal) ||
                v->intVal > static_cast<std::int64_t>(maxVal)) {
                outErr = schemaError(ctx + ": field '" + key + "' out of range [" +
                    std::to_string(minVal) + ", " + std::to_string(maxVal) + "]");
                return false;
            }
            outVal = static_cast<int>(v->intVal);
            return true;
        }

        bool requireStringArray(const JsonValue& obj,
            const char* key,
            std::vector<std::string>& outList,
            const std::string& ctx,
            OperationResult& outErr) {
            const JsonValue* arr = nullptr;
            if (!requireArray(obj, key, arr, ctx, outErr)) {
                return false;
            }
            outList.clear();
            outList.reserve(arr->arrayVal.size());
            for (std::size_t i = 0; i < arr->arrayVal.size(); ++i) {
                const JsonValue& item = arr->arrayVal[i];
                if (item.type != JsonValue::Type::String || item.stringVal.empty()) {
                    outErr = schemaError(ctx + ": element " + std::to_string(i) + " in '" + key +
                        "' must be a non-empty string");
                    return false;
                }
                outList.push_back(item.stringVal);
            }
            return true;
        }

        OperationResult loadCurricula(const fs::path& filePath, std::vector<CurriculumRecord>& outList) {
            JsonValue root;
            OperationResult res = loadAndParseFile(filePath, root);
            if (!res.ok) return res;

            const JsonValue* arr = nullptr;
            if (!requireArray(root, "curricula", arr, kCurriculaFile, res)) return res;

            outList.clear();
            outList.reserve(arr->arrayVal.size());
            for (std::size_t i = 0; i < arr->arrayVal.size(); ++i) {
                const std::string ctx = std::string(kCurriculaFile) + " curricula[" + std::to_string(i) + "]";
                const JsonValue& item = arr->arrayVal[i];
                if (item.type != JsonValue::Type::Object) {
                    return schemaError(ctx + ": entry must be an object");
                }
                CurriculumRecord rec;
                if (!requireString(item, "maNganh", rec.maNganh, false, ctx, res)) return res;
                if (!requireStringArray(item, "maMonList", rec.maMonList, ctx, res)) return res;
                outList.push_back(std::move(rec));
            }
            return { true, "OK", "" };
        }

        OperationResult loadClasses(const fs::path& filePath, std::vector<LopHocPhan>& outList) {
            JsonValue root;
            OperationResult res = loadAndParseFile(filePath, root);
            if (!res.ok) return res;

            const JsonValue* arr = nullptr;
            if (!requireArray(root, "classes", arr, kClassesFile, res)) return res;

            constexpr int kMaxInt = std::numeric_limits<int>::max();
            outList.clear();
            outList.reserve(arr->arrayVal.size());
            for (std::size_t i = 0; i < arr->arrayVal.size(); ++i) {
                const std::string ctx = std::string(kClassesFile) + " classes[" + std::to_string(i) + "]";
                const JsonValue& item = arr->arrayVal[i];
                if (item.type != JsonValue::Type::Object) {
                    return schemaError(ctx + ": entry must be an object");
                }

                LopHocPhan lop;
                std::string statusStr;
                if (!requireString(item, "maLop", lop.maLop, false, ctx, res)) return res;
                if (!requireString(item, "maMon", lop.maMon, false, ctx, res)) return res;
                if (!requireString(item, "tenMon", lop.tenMon, true, ctx, res)) return res;
                if (!requireString(item, "giangVien", lop.giangVien, true, ctx, res)) return res;
                if (!requireString(item, "maKhoa", lop.maKhoa, true, ctx, res)) return res;
                if (!requireInt(item, "tinChi", lop.tinChi, 1, kMaxInt, ctx, res)) return res;
                if (!requireInt(item, "siSo", lop.siSo, 0, kMaxInt, ctx, res)) return res;
                if (!requireInt(item, "chiTieu", lop.chiTieu, 0, kMaxInt, ctx, res)) return res;
                if (!requireString(item, "trangThai", statusStr, false, ctx, res)) return res;

                if (statusStr == "OPEN") {
                    lop.trangThai = ClassStatus::OPEN;
                }
                else if (statusStr == "CLOSED") {
                    lop.trangThai = ClassStatus::CLOSED;
                }
                else {
                    return schemaError(ctx + ": 'trangThai' must be 'OPEN' or 'CLOSED'");
                }

                const JsonValue* scheduleArr = nullptr;
                if (!requireArray(item, "lichHoc", scheduleArr, ctx, res)) return res;
                lop.lichHoc.reserve(scheduleArr->arrayVal.size());
                for (std::size_t j = 0; j < scheduleArr->arrayVal.size(); ++j) {
                    const std::string slotCtx = ctx + " lichHoc[" + std::to_string(j) + "]";
                    const JsonValue& slotObj = scheduleArr->arrayVal[j];
                    if (slotObj.type != JsonValue::Type::Object) {
                        return schemaError(slotCtx + ": entry must be an object");
                    }
                    KhungGioHoc slot;
                    if (!requireInt(slotObj, "thu", slot.thu, 1, 8, slotCtx, res)) return res;
                    if (!requireInt(slotObj, "tietBatDau", slot.tietBatDau, 1, kMaxInt, slotCtx, res)) return res;
                    if (!requireInt(slotObj, "tietKetThuc", slot.tietKetThuc, slot.tietBatDau, kMaxInt, slotCtx, res)) {
                        return res;
                    }
                    lop.lichHoc.push_back(slot);
                }

                lop.waitlistSize = 0;
                lop.waitlist = nullptr;
                outList.push_back(std::move(lop));
            }
            return { true, "OK", "" };
        }

        OperationResult loadStudents(const fs::path& filePath, std::vector<HoSoSinhVien>& outList) {
            JsonValue root;
            OperationResult res = loadAndParseFile(filePath, root);
            if (!res.ok) return res;

            const JsonValue* arr = nullptr;
            if (!requireArray(root, "students", arr, kStudentsFile, res)) return res;

            constexpr int kMaxInt = std::numeric_limits<int>::max();
            outList.clear();
            outList.reserve(arr->arrayVal.size());
            for (std::size_t i = 0; i < arr->arrayVal.size(); ++i) {
                const std::string ctx = std::string(kStudentsFile) + " students[" + std::to_string(i) + "]";
                const JsonValue& item = arr->arrayVal[i];
                if (item.type != JsonValue::Type::Object) {
                    return schemaError(ctx + ": entry must be an object");
                }

                HoSoSinhVien sv;
                if (!requireString(item, "mssv", sv.mssv, false, ctx, res)) return res;
                if (!requireString(item, "hoTen", sv.hoTen, true, ctx, res)) return res;
                if (!requireString(item, "maNganh", sv.maNganh, false, ctx, res)) return res;
                if (!requireStringArray(item, "monDaDat", sv.monDaDat, ctx, res)) return res;
                if (!requireStringArray(item, "lopChinhThuc", sv.lopChinhThuc, ctx, res)) return res;
                if (!requireInt(item, "gioiHanTinChi", sv.gioiHanTinChi, 0, kMaxInt, ctx, res)) return res;

                // tongTinChi là trường tùy chọn ở đầu vào (thường do BulkLoader tính lại).
                if (item.find("tongTinChi") != nullptr) {
                    if (!requireInt(item, "tongTinChi", sv.tongTinChi, 0, kMaxInt, ctx, res)) return res;
                }

                const JsonValue* waitArr = nullptr;
                if (!requireArray(item, "lopDangCho", waitArr, ctx, res)) return res;
                sv.lopDangCho.reserve(waitArr->arrayVal.size());
                for (std::size_t j = 0; j < waitArr->arrayVal.size(); ++j) {
                    const std::string waitCtx = ctx + " lopDangCho[" + std::to_string(j) + "]";
                    const JsonValue& wObj = waitArr->arrayVal[j];
                    if (wObj.type != JsonValue::Type::Object) {
                        return schemaError(waitCtx + ": entry must be an object");
                    }
                    WaitlistRegistration wr;
                    if (!requireString(wObj, "maLop", wr.maLop, false, waitCtx, res)) return res;
                    if (!requireString(wObj, "thoiDiemGhiDanh", wr.thoiDiemGhiDanh, false, waitCtx, res)) {
                        return res;
                    }
                    sv.lopDangCho.push_back(std::move(wr));
                }

                outList.push_back(std::move(sv));
            }
            return { true, "OK", "" };
        }

        OperationResult loadEquivalences(const fs::path& filePath, std::vector<QuyDinhTuongDuong>& outList) {
            JsonValue root;
            OperationResult res = loadAndParseFile(filePath, root);
            if (!res.ok) return res;

            const JsonValue* arr = nullptr;
            if (!requireArray(root, "equivalences", arr, kEquivalencesFile, res)) return res;

            outList.clear();
            outList.reserve(arr->arrayVal.size());
            for (std::size_t i = 0; i < arr->arrayVal.size(); ++i) {
                const std::string ctx = std::string(kEquivalencesFile) + " equivalences[" + std::to_string(i) + "]";
                const JsonValue& item = arr->arrayVal[i];
                if (item.type != JsonValue::Type::Object) {
                    return schemaError(ctx + ": entry must be an object");
                }
                QuyDinhTuongDuong rule;
                if (!requireString(item, "maMonA", rule.maMonA, false, ctx, res)) return res;
                if (!requireString(item, "maMonB", rule.maMonB, false, ctx, res)) return res;
                outList.push_back(std::move(rule));
            }
            return { true, "OK", "" };
        }

    }  // namespace

    OperationResult JsonLoader::validateInputDirectory(const std::string& inputDir) const {
        LoadedDataset temp;
        return loadInputDirectory(inputDir, temp);
    }

    OperationResult JsonLoader::loadInputDirectory(const std::string& inputDir,
        LoadedDataset& outDataset) const {
        outDataset.clear();
        if (inputDir.empty()) {
            return { false, "INVALID_PATH", "Input directory path must not be empty." };
        }

        std::error_code ec;
        const fs::path dirPath(inputDir);
        if (!fs::exists(dirPath, ec) || !fs::is_directory(dirPath, ec)) {
            return { false, "DIR_NOT_FOUND", "Input directory does not exist: " + inputDir };
        }

        // Đọc từng tệp một để cây JsonValue của tệp trước được giải phóng ngay sau khi chuyển sang struct.
        OperationResult res = loadCurricula(dirPath / kCurriculaFile, outDataset.curricula);
        if (!res.ok) {
            outDataset.clear();
            return res;
        }

        res = loadClasses(dirPath / kClassesFile, outDataset.classes);
        if (!res.ok) {
            outDataset.clear();
            return res;
        }

        res = loadStudents(dirPath / kStudentsFile, outDataset.students);
        if (!res.ok) {
            outDataset.clear();
            return res;
        }

        res = loadEquivalences(dirPath / kEquivalencesFile, outDataset.equivalences);
        if (!res.ok) {
            outDataset.clear();
            return res;
        }

        return { true, "OK", "Loaded and validated all 4 JSON input files." };
    }

}  // namespace dsa