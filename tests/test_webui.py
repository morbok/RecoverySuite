"""Tests for webui/recoverysuite_web.py using a stub RecoverySuite_CLI.

Optional end-to-end case: set RS_WEBUI_CLI to a built RecoverySuite_CLI and
RS_WEBUI_IMAGE to a FAT disk image to scan and recover through the server.
"""
import http.client
import json
import os
import stat
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "webui"))
import recoverysuite_web as web  # noqa: E402

STUB = r'''#!/usr/bin/env python3
import json, os, sys, time
log = os.environ.get("RS_STUB_LOG")
if log:
    with open(log, "a") as f: f.write(json.dumps(sys.argv[1:]) + "\n")
args = sys.argv[1:]
print("[INFO] RecoveryService initialized")
if args[0] == "scan":
    if os.environ.get("RS_STUB_SLOW"): time.sleep(5)
    print("FAT32_0/Existing/KEEP.BIN\t300000 bytes\tReconstructed from checked allocated FAT chains; contents unproven")
    print("FAT32_0/Deleted/<img src=x onerror=alert(1)>.BIN\t500000 bytes\tLow confidence: contiguous free-cluster assumption")
    print("Scan candidates: 2")
    print("Filesystem volumes found: 1")
    sys.exit(0)
if args[:2] == ["device", "recover"]:
    n = args.count("--select")
    print(f"Recovered files: {n}")
    sys.exit(0)
print("[ERROR] unknown", file=sys.stderr); sys.exit(2)
'''


class WebUiTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = Path(self.tmp.name)
        self.cli = root / "RecoverySuite_CLI"
        self.cli.write_text(STUB)
        self.cli.chmod(self.cli.stat().st_mode | stat.S_IXUSR)
        self.log = root / "argv.log"
        os.environ["RS_STUB_LOG"] = str(self.log)
        self.image = root / "disk.img"
        self.image.write_bytes(b"\0" * 4096)
        self.out = root / "out"
        self.out.mkdir()
        self.server, self.token = web.make_server(str(self.cli), 0, "test-token")
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        os.environ.pop("RS_STUB_LOG", None)
        os.environ.pop("RS_STUB_SLOW", None)
        self.tmp.cleanup()

    def request(self, method, path, body=None, token="test-token", host=None):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        headers = {"Host": host or f"127.0.0.1:{self.port}"}
        if token:
            headers["X-RS-Token"] = token
        data = None
        if body is not None:
            data = json.dumps(body).encode()
            headers["Content-Type"] = "application/json"
        conn.request(method, path, body=data, headers=headers)
        res = conn.getresponse()
        raw = res.read()
        conn.close()
        try:
            return res.status, json.loads(raw)
        except ValueError:
            return res.status, raw

    def wait(self, job_id):
        for _ in range(100):
            status, job = self.request("GET", f"/api/jobs/{job_id}")
            self.assertEqual(status, 200)
            if job["state"] != "running":
                return job
            time.sleep(0.05)
        self.fail("job did not finish")

    def argv_log(self):
        return [json.loads(line) for line in self.log.read_text().splitlines()]

    # ---- security
    def test_index_served_without_token_but_api_requires_it(self):
        status, body = self.request("GET", "/", token=None)
        self.assertEqual(status, 200)
        self.assertIn(b"RecoverySuite", body)
        self.assertEqual(self.request("GET", "/api/drives", token=None)[0], 403)
        self.assertEqual(self.request("GET", "/api/drives", token="wrong")[0], 403)
        self.assertEqual(self.request("POST", "/api/scan", {"source": str(self.image), "image": True}, token=None)[0], 403)
        self.assertEqual(self.request("GET", "/api/drives")[0], 200)

    def test_foreign_host_header_rejected(self):
        self.assertEqual(self.request("GET", "/", host="evil.example:80")[0], 421)
        self.assertEqual(self.request("GET", "/api/drives", host=f"evil.example:{self.port}")[0], 421)

    def test_security_headers(self):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        conn.request("GET", "/", headers={"Host": f"127.0.0.1:{self.port}"})
        res = conn.getresponse(); res.read(); conn.close()
        self.assertIn("frame-ancestors 'none'", res.getheader("Content-Security-Policy"))
        self.assertEqual(res.getheader("X-Frame-Options"), "DENY")

    def test_server_binds_loopback_only(self):
        self.assertEqual(self.server.server_address[0], "127.0.0.1")

    # ---- validation
    def test_scan_validation(self):
        self.assertEqual(self.request("POST", "/api/scan", {"source": "relative.img", "image": True})[0], 400)
        self.assertEqual(self.request("POST", "/api/scan", {"source": "/no/such/file.img", "image": True})[0], 400)
        self.assertEqual(self.request("POST", "/api/scan", {"source": str(self.out), "image": True})[0], 400)
        self.assertEqual(self.request("POST", "/api/scan", {})[0], 400)

    def test_recover_validation(self):
        base = {"source": str(self.image), "image": True, "select": ["a"]}
        self.assertEqual(self.request("POST", "/api/recover", {**base, "output": "/no/such/dir"})[0], 400)
        self.assertEqual(self.request("POST", "/api/recover", {**base, "output": "relative"})[0], 400)
        self.assertEqual(self.request("POST", "/api/recover", {**base, "output": str(self.out), "select": []})[0], 400)
        self.assertEqual(self.request("POST", "/api/recover", {**base, "output": str(self.out), "select": [1]})[0], 400)

    # ---- flows
    def test_scan_parses_candidates_and_details(self):
        status, job = self.request("POST", "/api/scan", {"source": str(self.image), "image": True, "deep": False})
        self.assertEqual(status, 202)
        job = self.wait(job["id"])
        self.assertEqual(job["state"], "done")
        self.assertEqual(len(job["candidates"]), 2)
        self.assertEqual(job["candidates"][0], {"path": "FAT32_0/Existing/KEEP.BIN", "size": 300000,
                                                "confidence": "Reconstructed from checked allocated FAT chains; contents unproven"})
        self.assertEqual(job["details"]["Filesystem volumes found"], "1")
        self.assertEqual(self.argv_log()[-1], ["scan", str(self.image), "--image", "--quick"])

    def test_recover_passes_selection_without_shell(self):
        tricky = "FAT32_0/Deleted/$(touch pwned); rm -rf x.BIN"
        status, job = self.request("POST", "/api/recover", {"source": str(self.image), "image": True,
                                                              "output": str(self.out), "select": ["A", tricky]})
        self.assertEqual(status, 202)
        job = self.wait(job["id"])
        self.assertEqual(job["state"], "done")
        self.assertEqual(job["details"]["Recovered files"], "2")
        self.assertEqual(self.argv_log()[-1], ["device", "recover", str(self.image), "--output", str(self.out),
                                               "--image", "--select", "A", "--select", tricky])
        self.assertFalse(Path("pwned").exists())

    def test_only_one_job_at_a_time_and_cancel(self):
        os.environ["RS_STUB_SLOW"] = "1"
        status, job = self.request("POST", "/api/scan", {"source": str(self.image), "image": True})
        self.assertEqual(status, 202)
        self.assertEqual(self.request("POST", "/api/scan", {"source": str(self.image), "image": True})[0], 400)
        self.assertEqual(self.request("POST", f"/api/jobs/{job['id']}/cancel", {})[0], 202)
        self.assertEqual(self.wait(job["id"])["state"], "cancelled")

    def test_parse_ignores_logger_lines(self):
        parsed = web.parse_cli_output("[INFO] x\nA\t12 bytes\tok\nKey: value\n\n")
        self.assertEqual(parsed, {"candidates": [{"path": "A", "size": 12, "confidence": "ok"}], "details": {"Key": "value"}})


@unittest.skipUnless(os.environ.get("RS_WEBUI_CLI") and os.environ.get("RS_WEBUI_IMAGE"), "real CLI not configured")
class WebUiRealCliTest(unittest.TestCase):
    def test_scan_and_recover_fat_image(self):
        server, _ = web.make_server(os.environ["RS_WEBUI_CLI"], 0, "tok")
        threading.Thread(target=server.serve_forever, daemon=True).start()
        port = server.server_address[1]
        try:
            def call(method, path, body=None):
                conn = http.client.HTTPConnection("127.0.0.1", port, timeout=60)
                headers = {"Host": f"127.0.0.1:{port}", "X-RS-Token": "tok", "Content-Type": "application/json"}
                conn.request(method, path, body=json.dumps(body).encode() if body is not None else None, headers=headers)
                res = conn.getresponse(); data = json.loads(res.read()); conn.close()
                return res.status, data

            def wait(job_id):
                for _ in range(600):
                    job = call("GET", f"/api/jobs/{job_id}")[1]
                    if job["state"] != "running":
                        return job
                    time.sleep(0.1)
                raise AssertionError("timeout")

            image = os.environ["RS_WEBUI_IMAGE"]
            job = wait(call("POST", "/api/scan", {"source": image, "image": True})[1]["id"])
            self.assertEqual(job["state"], "done", job["errors"])
            self.assertTrue(job["candidates"])
            pick = job["candidates"][0]["path"]
            with tempfile.TemporaryDirectory() as out:
                job = wait(call("POST", "/api/recover", {"source": image, "image": True, "output": out, "select": [pick]})[1]["id"])
                self.assertEqual(job["state"], "done", job["errors"])
                self.assertEqual(job["details"]["Recovered files"], "1")
                self.assertTrue(any(Path(out).rglob("*")))
        finally:
            server.shutdown(); server.server_close()


if __name__ == "__main__":
    unittest.main()
