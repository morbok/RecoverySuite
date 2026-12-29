#!/usr/bin/env python3
"""RecoverySuite local web interface.

A small, dependency-free HTTP server that drives RecoverySuite_CLI and serves a
single-page interface in the browser. It never reads or writes disks itself:
every scan and recovery is a RecoverySuite_CLI process, so the CLI's read-only
source access, destination guards and no-overwrite export all still apply.

Security model
  * Listens on 127.0.0.1 only (no --host option on purpose).
  * Every API call must carry the per-run token printed at start-up
    (X-RS-Token header), so other web pages open in the same browser cannot
    drive the server (CSRF) and DNS-rebinding requests are refused by the
    Host-header check.
  * No shell: the CLI is started with an argument list.

Usage:
  python3 webui/recoverysuite_web.py --cli build/bin/RecoverySuite_CLI [--port 8765] [--no-browser]
"""
from __future__ import annotations

import argparse
import http.server
import json
import os
import re
import secrets
import signal
import subprocess
import sys
import threading
import time
import uuid
import webbrowser
from pathlib import Path
from typing import Any
from urllib.parse import urlparse

STATIC_DIR = Path(__file__).resolve().parent / "static"
MAX_BODY = 64 * 1024
MAX_SELECTION = 10_000
MAX_OUTPUT_LINES = 20_000
JOB_HISTORY = 20


# --------------------------------------------------------------------------- CLI output parsing
def parse_cli_output(stdout: str) -> dict[str, Any]:
    """Split CLI stdout into candidates (tab-separated rows) and key: value details."""
    candidates: list[dict[str, Any]] = []
    details: dict[str, str] = {}
    for raw in stdout.splitlines()[:MAX_OUTPUT_LINES]:
        line = raw.rstrip("\r")
        if not line or line.startswith("["):  # logger lines such as [INFO] ...
            continue
        if "\t" in line:
            parts = line.split("\t")
            if len(parts) >= 3:
                size_text = parts[1].strip()
                size = int(size_text.split()[0]) if size_text.split() and size_text.split()[0].isdigit() else None
                candidates.append({"path": parts[0], "size": size, "confidence": parts[2].strip()})
                continue
        if ": " in line:
            key, value = line.split(": ", 1)
            details[key.strip()] = value.strip()
    return {"candidates": candidates, "details": details}


def parse_cli_errors(stderr: str) -> list[str]:
    errors = []
    for line in stderr.splitlines()[:200]:
        line = line.strip()
        if not line or line.startswith("[INFO]") or line.startswith("[DEBUG]"):
            continue
        errors.append(line.removeprefix("[ERROR] ").removeprefix("Error: "))
    return errors


# --------------------------------------------------------------------------- drive discovery
def list_drives() -> list[dict[str, Any]]:
    """Linux block devices from /sys/block, read-only. Empty elsewhere."""
    sys_block = Path("/sys/block")
    if not sys_block.is_dir():
        return []
    mounted: set[str] = set()
    try:
        for line in Path("/proc/mounts").read_text(encoding="utf-8", errors="replace").splitlines():
            device = line.split(" ", 1)[0]
            if device.startswith("/dev/"):
                mounted.add(os.path.realpath(device))
    except OSError:
        pass
    drives = []
    for entry in sorted(sys_block.iterdir()):
        name = entry.name
        if name.startswith(("ram", "zram", "dm-", "md")):
            continue
        try:
            sectors = int((entry / "size").read_text().strip())
        except (OSError, ValueError):
            continue
        if sectors <= 0:
            continue

        def read(rel: str) -> str:
            try:
                return (entry / rel).read_text(encoding="utf-8", errors="replace").strip()
            except OSError:
                return ""

        dev = f"/dev/{name}"
        partitions = [p.name for p in entry.iterdir() if p.name.startswith(name) and (p / "partition").exists()]
        in_use = os.path.realpath(dev) in mounted or any(os.path.realpath(f"/dev/{p}") in mounted for p in partitions)
        drives.append({
            "name": name,
            "path": dev,
            "bytes": sectors * 512,
            "model": _label(read("device/vendor"), read("device/model")) or name,
            "removable": read("removable") == "1",
            "loop": name.startswith("loop"),
            "inUse": in_use,
            "partitions": len(partitions),
        })
    return drives


def _label(*parts: str) -> str:
    """Join vendor/model text, dropping bare numeric IDs such as virtio's "0x1af4"."""
    return " ".join(p for p in parts if p and not re.fullmatch(r"(0x)?[0-9a-fA-F]{4}", p))


# --------------------------------------------------------------------------- jobs
class Job:
    def __init__(self, kind: str, argv: list[str], params: dict[str, Any]):
        self.id = uuid.uuid4().hex[:12]
        self.kind = kind
        self.argv = argv
        self.params = params
        self.state = "running"
        self.started = time.time()
        self.finished: float | None = None
        self.exit_code: int | None = None
        self.result: dict[str, Any] = {"candidates": [], "details": {}}
        self.errors: list[str] = []
        self.process: subprocess.Popen[str] | None = None
        self.cancel_requested = False
        self.lock = threading.Lock()

    def run(self) -> None:
        try:
            with self.lock:
                # Start under the lock so a cancel cannot slip in between.
                if self.cancel_requested:
                    self.state = "cancelled"
                    return
                self.process = subprocess.Popen(
                    self.argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                    encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL)
            stdout, stderr = self.process.communicate()
            code = self.process.returncode
            with self.lock:
                self.exit_code = code
                self.result = parse_cli_output(stdout)
                self.errors = parse_cli_errors(stderr)
                if code == 0:
                    self.state = "done"
                elif code == 130 or self.cancel_requested:
                    self.state = "cancelled"
                else:
                    self.state = "failed"
                    if not self.errors:
                        self.errors = [f"RecoverySuite_CLI exited with code {code}"]
        except OSError as failure:
            with self.lock:
                self.state, self.errors = "failed", [f"Cannot start RecoverySuite_CLI: {failure}"]
        finally:
            self.finished = time.time()

    def cancel(self) -> None:
        with self.lock:
            self.cancel_requested = True
            process = self.process
        if process and process.poll() is None:
            # The CLI treats SIGINT like Ctrl+C: it stops and keeps completed output files.
            if os.name == "nt":
                process.terminate()
            else:
                process.send_signal(signal.SIGINT)

    def snapshot(self) -> dict[str, Any]:
        with self.lock:
            end = self.finished or time.time()
            return {
                "id": self.id, "kind": self.kind, "state": self.state, "exitCode": self.exit_code,
                "elapsed": round(end - self.started, 1), "params": self.params,
                "candidates": self.result["candidates"], "details": self.result["details"], "errors": self.errors,
            }


class JobStore:
    def __init__(self) -> None:
        self.jobs: dict[str, Job] = {}
        self.lock = threading.Lock()

    def running(self) -> Job | None:
        with self.lock:
            return next((j for j in self.jobs.values() if j.state == "running"), None)

    def start(self, job: Job) -> Job:
        with self.lock:
            if any(j.state == "running" for j in self.jobs.values()):
                raise ValueError("Another scan or recovery is already running. Cancel it or wait for it to finish.")
            self.jobs[job.id] = job
            for old in sorted(self.jobs.values(), key=lambda j: j.started)[:-JOB_HISTORY]:
                if old.state != "running":
                    self.jobs.pop(old.id, None)
        threading.Thread(target=job.run, daemon=True).start()
        return job

    def get(self, job_id: str) -> Job | None:
        with self.lock:
            return self.jobs.get(job_id)


# --------------------------------------------------------------------------- request validation
def validate_source(params: dict[str, Any]) -> tuple[str, bool]:
    source = params.get("source")
    if not isinstance(source, str) or not source or "\x00" in source or len(source) > 4096:
        raise ValueError("Choose a source drive or disk image.")
    image = bool(params.get("image"))
    path = Path(source)
    if not path.is_absolute():
        raise ValueError("Use an absolute path for the source.")
    if not path.exists():
        raise ValueError("The source does not exist. Reconnect the drive or check the image path.")
    if image and not path.is_file():
        raise ValueError("The disk image path is not a regular file.")
    return source, image


def validate_output(params: dict[str, Any]) -> str:
    output = params.get("output")
    if not isinstance(output, str) or not output or "\x00" in output or len(output) > 4096:
        raise ValueError("Choose a destination folder.")
    path = Path(output)
    if not path.is_absolute() or not path.is_dir():
        raise ValueError("The destination must be an existing folder (absolute path) on a different drive.")
    return output


def validate_selection(params: dict[str, Any]) -> list[str]:
    selection = params.get("select")
    if not isinstance(selection, list) or not selection:
        raise ValueError("Choose at least one file to recover.")
    if len(selection) > MAX_SELECTION or not all(isinstance(s, str) and s and "\x00" not in s and len(s) < 4096 for s in selection):
        raise ValueError("Invalid file selection.")
    return selection


# --------------------------------------------------------------------------- HTTP
class Handler(http.server.BaseHTTPRequestHandler):
    server_version = "RecoverySuiteWeb/1"
    cli: str = ""
    token: str = ""
    port: int = 0
    jobs: JobStore

    def log_message(self, fmt: str, *args: Any) -> None:  # quieter default log
        if os.environ.get("RS_WEB_VERBOSE"):
            super().log_message(fmt, *args)

    # -- helpers
    def _host_ok(self) -> bool:
        host = (self.headers.get("Host") or "").lower()
        return host in {f"127.0.0.1:{self.port}", f"localhost:{self.port}"}

    def _send(self, status: int, body: bytes, content_type: str) -> None:
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Frame-Options", "DENY")
        self.send_header("Content-Security-Policy",
                         "default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; "
                         "connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'")
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def _json(self, status: int, payload: Any) -> None:
        self._send(status, json.dumps(payload).encode("utf-8"), "application/json; charset=utf-8")

    def _error(self, status: int, message: str) -> None:
        self._json(status, {"error": message})

    def _authorized(self) -> bool:
        supplied = self.headers.get("X-RS-Token", "")
        return bool(supplied) and secrets.compare_digest(supplied, self.token)

    def _body(self) -> dict[str, Any]:
        length = int(self.headers.get("Content-Length") or 0)
        if length > MAX_BODY:
            raise ValueError("Request too large.")
        if not (self.headers.get("Content-Type") or "").startswith("application/json"):
            raise ValueError("Expected JSON.")
        data = json.loads(self.rfile.read(length) or b"{}")
        if not isinstance(data, dict):
            raise ValueError("Expected a JSON object.")
        return data

    # -- routes
    def do_GET(self) -> None:  # noqa: N802
        if not self._host_ok():
            return self._error(421, "Unexpected Host header")
        path = urlparse(self.path).path
        if path in ("/", "/index.html"):
            return self._static("index.html", "text/html; charset=utf-8")
        if path in ("/app.js", "/app.css"):
            return self._static(path[1:], "text/javascript; charset=utf-8" if path.endswith(".js") else "text/css; charset=utf-8")
        if not path.startswith("/api/"):
            return self._error(404, "Not found")
        if not self._authorized():
            return self._error(403, "Missing or wrong session token. Open the address printed by the server.")
        if path == "/api/drives":
            return self._json(200, {"drives": list_drives()})
        if path == "/api/status":
            job = self.jobs.running()
            return self._json(200, {"running": job.snapshot() if job else None, "cli": os.path.basename(self.cli)})
        if path.startswith("/api/jobs/"):
            job = self.jobs.get(path.rsplit("/", 1)[-1])
            return self._json(200, job.snapshot()) if job else self._error(404, "Unknown job")
        return self._error(404, "Not found")

    do_HEAD = do_GET

    def do_POST(self) -> None:  # noqa: N802
        if not self._host_ok():
            return self._error(421, "Unexpected Host header")
        if not self._authorized():
            return self._error(403, "Missing or wrong session token. Open the address printed by the server.")
        path = urlparse(self.path).path
        try:
            if path.startswith("/api/jobs/") and path.endswith("/cancel"):
                job = self.jobs.get(path.split("/")[3])
                if not job:
                    return self._error(404, "Unknown job")
                job.cancel()
                return self._json(202, job.snapshot())
            params = self._body()
            if path == "/api/scan":
                source, image = validate_source(params)
                argv = [self.cli, "scan", source]
                if image:
                    argv.append("--image")
                if params.get("deep") is False:
                    argv.append("--quick")
                job = self.jobs.start(Job("scan", argv, {"source": source, "image": image, "deep": params.get("deep") is not False}))
                return self._json(202, job.snapshot())
            if path == "/api/recover":
                source, image = validate_source(params)
                output = validate_output(params)
                selection = validate_selection(params)
                if os.path.realpath(output).startswith(os.path.realpath(source) + os.sep):
                    raise ValueError("The destination cannot be inside the source.")
                argv = [self.cli, "device", "recover", source, "--output", output]
                if image:
                    argv.append("--image")
                for item in selection:
                    argv += ["--select", item]
                job = self.jobs.start(Job("recover", argv, {"source": source, "image": image, "output": output, "count": len(selection)}))
                return self._json(202, job.snapshot())
            return self._error(404, "Not found")
        except (ValueError, json.JSONDecodeError) as failure:
            return self._error(400, str(failure))

    def _static(self, name: str, content_type: str) -> None:
        try:
            body = (STATIC_DIR / name).read_bytes()
        except OSError:
            return self._error(404, "Not found")
        self._send(200, body, content_type)


def make_server(cli: str, port: int = 0, token: str | None = None) -> tuple[http.server.ThreadingHTTPServer, str]:
    handler = type("BoundHandler", (Handler,), {})
    handler.cli = cli
    handler.token = token or secrets.token_urlsafe(24)
    handler.jobs = JobStore()
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), handler)
    server.daemon_threads = True
    handler.port = server.server_address[1]
    return server, handler.token


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="RecoverySuite local web interface (127.0.0.1 only)")
    parser.add_argument("--cli", required=True, help="path to RecoverySuite_CLI")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--no-browser", action="store_true", help="do not open a browser window")
    args = parser.parse_args(argv)
    cli = os.path.realpath(args.cli)
    if not os.path.isfile(cli) or not os.access(cli, os.X_OK):
        print(f"RecoverySuite_CLI not found or not executable: {cli}", file=sys.stderr)
        return 2
    server, token = make_server(cli, args.port)
    url = f"http://127.0.0.1:{server.server_address[1]}/#token={token}"
    print("RecoverySuite web interface (this computer only)")
    print(f"  Open: {url}")
    print("  Press Ctrl+C to stop. Scans and recoveries run as RecoverySuite_CLI with your permissions.")
    if not args.no_browser:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        running = server.RequestHandlerClass.jobs.running()  # type: ignore[attr-defined]
        if running:
            running.cancel()
        server.server_close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
