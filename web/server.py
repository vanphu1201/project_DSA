import json
import mimetypes
import os
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse


SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(SCRIPT_DIR)
WEB_ROOT = os.path.realpath(SCRIPT_DIR)


def escape_field(value):
    text = "" if value is None else str(value)
    return (
        text.replace("\\", "\\\\")
        .replace("\t", "\\t")
        .replace("\n", "\\n")
        .replace("\r", "\\r")
    )


class CoreBridge:
    def __init__(self, exe_path, input_dir, output_dir):
        self.lock = threading.Lock()
        self.proc = subprocess.Popen(
            [exe_path, input_dir, output_dir],
            cwd=PROJECT_ROOT,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            errors="replace",
            bufsize=1,
        )

    def send(self, *fields):
        line = "\t".join(escape_field(f) for f in fields) + "\n"
        with self.lock:
            if self.proc.poll() is not None:
                return json.dumps(
                    {
                        "ok": False,
                        "code": "BRIDGE_STOPPED",
                        "message": "Tien trinh web_bridge.exe da dung dot ngot.",
                        "data": None,
                    },
                    ensure_ascii=False,
                )
            self.proc.stdin.write(line)
            self.proc.stdin.flush()

            while True:
                out_line = self.proc.stdout.readline()
                if out_line == "":
                    return json.dumps(
                        {
                            "ok": False,
                            "code": "BRIDGE_EOF",
                            "message": "Khong nhan duoc phan hoi tu web_bridge.exe.",
                            "data": None,
                        },
                        ensure_ascii=False,
                    )
                if out_line.startswith("__JSON__:"):
                    return out_line[len("__JSON__:") :].strip()

    def close(self):
        try:
            if self.proc.poll() is None:
                self.send("QUIT")
                self.proc.wait(timeout=3)
        except Exception:
            try:
                self.proc.terminate()
            except Exception:
                pass


def make_handler(bridge):
    class WebHandler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            sys.stdout.write(f"[HTTP] {self.address_string()} - {fmt % args}\n")

        def send_json_raw(self, raw_json, status=200):
            payload = raw_json.encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(payload)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(payload)

        def send_json_error(self, status, code, message):
            self.send_json_raw(
                json.dumps(
                    {"ok": False, "code": code, "message": message, "data": None},
                    ensure_ascii=False,
                ),
                status=status,
            )

        def read_json_body(self):
            length = int(self.headers.get("Content-Length", "0") or "0")
            if length <= 0:
                return {}
            raw = self.rfile.read(length).decode("utf-8", errors="replace")
            return json.loads(raw)

        def serve_static(self, url_path):
            rel = "index.html" if url_path in ("", "/") else url_path.lstrip("/")
            full_path = os.path.realpath(os.path.join(WEB_ROOT, rel))
            if not (full_path == WEB_ROOT or full_path.startswith(WEB_ROOT + os.sep)):
                self.send_error(403, "Forbidden")
                return
            if not os.path.isfile(full_path):
                self.send_error(404, "Not Found")
                return

            mime, _ = mimetypes.guess_type(full_path)
            if not mime:
                mime = "application/octet-stream"
            if mime.startswith("text/") or mime in ("application/javascript", "application/json"):
                mime += "; charset=utf-8"

            with open(full_path, "rb") as f:
                data = f.read()
            self.send_response(200)
            self.send_header("Content-Type", mime)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)

        def do_GET(self):
            parsed = urlparse(self.path)
            path = parsed.path
            qs = parse_qs(parsed.query)

            def q(name, default=""):
                vals = qs.get(name)
                return vals[0] if vals else default

            if not path.startswith("/api/"):
                self.serve_static(path)
                return

            if path == "/api/meta":
                self.send_json_raw(bridge.send("META"))
            elif path == "/api/students":
                self.send_json_raw(bridge.send("LIST_STUDENTS"))
            elif path == "/api/student":
                self.send_json_raw(bridge.send("GET_STUDENT", q("mssv")))
            elif path == "/api/classes":
                self.send_json_raw(bridge.send("LIST_CLASSES"))
            elif path == "/api/class":
                self.send_json_raw(bridge.send("FIND_CLASS", q("maLop")))
            elif path == "/api/range":
                self.send_json_raw(bridge.send("RANGE_QUERY", q("start"), q("end")))
            elif path == "/api/prefix":
                self.send_json_raw(bridge.send("PREFIX_SEARCH", q("prefix"), q("limit", "10")))
            elif path == "/api/eligible":
                self.send_json_raw(bridge.send("FILTER_ELIGIBLE", q("mssv")))
            elif path == "/api/check-eligibility":
                self.send_json_raw(bridge.send("CHECK_ELIGIBILITY", q("mssv"), q("maLop")))
            elif path == "/api/equiv/group":
                self.send_json_raw(bridge.send("EQUIV_GROUP", q("maMon")))
            elif path == "/api/equiv/check":
                self.send_json_raw(bridge.send("IS_EQUIV", q("a"), q("b")))
            elif path == "/api/waitlist":
                self.send_json_raw(bridge.send("CLASS_WAITLIST", q("maLop")))
            elif path == "/api/overload":
                self.send_json_raw(bridge.send("MOST_OVERLOADED"))
            elif path == "/api/alternatives":
                self.send_json_raw(bridge.send("SUGGEST_ALTERNATIVES", q("mssv"), q("maLop")))
            elif path == "/api/alternatives/review-all":
                self.send_json_raw(bridge.send("REVIEW_ALL_ALTERNATIVES"))
            elif path == "/api/logs":
                self.send_json_raw(bridge.send("GET_LOGS", q("keyword")))
            else:
                self.send_json_error(404, "NOT_FOUND", f"Endpoint khong ton tai: {path}")

        def do_POST(self):
            parsed = urlparse(self.path)
            path = parsed.path

            try:
                body = self.read_json_body()
            except Exception as exc:
                self.send_json_error(400, "INVALID_JSON", f"Body JSON khong hop le: {exc}")
                return

            if path == "/api/register":
                self.send_json_raw(bridge.send("REGISTER", body.get("mssv", ""), body.get("maLop", "")))
            elif path == "/api/cancel-reg":
                self.send_json_raw(bridge.send("CANCEL_REG", body.get("mssv", ""), body.get("maLop", "")))
            elif path == "/api/waitlist/join":
                self.send_json_raw(
                    bridge.send(
                        "JOIN_WAITLIST",
                        body.get("mssv", ""),
                        body.get("maLop", ""),
                        body.get("timestamp", ""),
                    )
                )
            elif path == "/api/waitlist/leave":
                self.send_json_raw(
                    bridge.send("LEAVE_WAITLIST", body.get("mssv", ""), body.get("maLop", ""))
                )
            elif path == "/api/waitlist/promote":
                self.send_json_raw(bridge.send("PROMOTE_WAITLIST", body.get("maLop", "")))
            elif path == "/api/equiv/add":
                self.send_json_raw(bridge.send("ADD_EQUIV", body.get("maMonA", ""), body.get("maMonB", "")))
            elif path == "/api/alternatives/confirm":
                self.send_json_raw(
                    bridge.send("CONFIRM_ALT", body.get("mssv", ""), body.get("maLopThayThe", ""))
                )
            elif path in ("/api/class/open", "/api/class/update"):
                cmd = "OPEN_CLASS" if path == "/api/class/open" else "UPDATE_CLASS"
                self.send_json_raw(
                    bridge.send(
                        cmd,
                        body.get("maLop", ""),
                        body.get("maMon", ""),
                        body.get("tenMon", ""),
                        body.get("giangVien", ""),
                        body.get("maKhoa", ""),
                        body.get("tinChi", ""),
                        body.get("chiTieu", ""),
                        body.get("trangThai", "OPEN"),
                        body.get("lichHocEncoded", ""),
                    )
                )
            elif path == "/api/class/close":
                self.send_json_raw(bridge.send("CLOSE_CLASS", body.get("maLop", "")))
            elif path == "/api/class/cancel":
                self.send_json_raw(bridge.send("CANCEL_CLASS", body.get("maLop", "")))
            elif path == "/api/class/increase-capacity":
                self.send_json_raw(
                    bridge.send(
                        "INCREASE_CAPACITY",
                        body.get("maLop", ""),
                        body.get("newCap", ""),
                    )
                )
            elif path == "/api/save":
                self.send_json_raw(bridge.send("SAVE"))
            else:
                self.send_json_error(404, "NOT_FOUND", f"Endpoint khong ton tai: {path}")

    return WebHandler


def main():
    port = int(sys.argv[1]) if len(sys.argv) >= 2 else 8080
    input_dir = sys.argv[2] if len(sys.argv) >= 3 else "data/fixtures"
    output_dir = sys.argv[3] if len(sys.argv) >= 4 else "data/output"

    exe_name = "web_bridge.exe" if os.name == "nt" else "web_bridge"
    exe_path = os.path.join(PROJECT_ROOT, "build", exe_name)
    if not os.path.isfile(exe_path):
        sys.stderr.write(
            f"[ERROR] Khong tim thay '{exe_path}'.\n"
            "Hay bien dich web_bridge truoc (chay tai thu muc project_DSA):\n"
            "  g++ -std=c++17 -Wall -Wextra -Iinclude tools/web_bridge.cpp "
            "src/core/structures/*.cpp src/core/repositories/*.cpp "
            "src/core/modules/*.cpp src/core/coordinator/*.cpp "
            "src/persistence/*.cpp -o build/web_bridge.exe\n"
        )
        sys.exit(1)

    bridge = CoreBridge(exe_path, input_dir, output_dir)
    server = ThreadingHTTPServer(("127.0.0.1", port), make_handler(bridge))
    print(f"[OK] Web DKHP dang chay tai http://127.0.0.1:{port}")
    print(f"     Input:  {input_dir}")
    print(f"     Output: {output_dir}")
    print("     Nhan Ctrl+C de dung server.")

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n[INFO] Dang tat server va web_bridge...")
    finally:
        server.server_close()
        bridge.close()


if __name__ == "__main__":
    main()
