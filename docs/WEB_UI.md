# Local web interface

`webui/recoverysuite_web.py` is an optional browser front end for `RecoverySuite_CLI`. It needs only
Python 3.9+ (standard library) and a built CLI.

```
python3 webui/recoverysuite_web.py --cli build/bin/RecoverySuite_CLI
# options: --port 8765 (default)  --no-browser
```

The script prints a `http://127.0.0.1:<port>/#token=…` address and opens it. The page follows the
same steps as the Qt application: choose a drive (or a disk image), search (quick or deep), review the
found files, and recover the selection to a folder on another drive. Language (Türkçe/English) and
theme (light/dark) can be switched from the header.

Raw drives need the same privileges as the CLI (root on Linux, Administrator on Windows). Drives
that are mounted are shown but cannot be selected; unmount them first.

## Security model

- Listens on 127.0.0.1 only; requests with another `Host` header are rejected.
- Every API call must carry the per-run random token (`X-RS-Token`). The token is passed in the URL
  fragment, so it is never sent to the server in a request line or logged.
- Responses carry a strict Content-Security-Policy (no inline script, no external resources),
  `X-Frame-Options: DENY` and `nosniff`. All disk-derived text is inserted as text, never as HTML.
- The CLI is started with an argument list, never through a shell. Sources must be existing absolute
  paths; the output folder must exist, be absolute and not lie inside the source. Existing files are
  never overwritten (the CLI enforces this too).
- One scan or recovery runs at a time; Cancel sends SIGINT (terminate on Windows).

## Tests

```
python3 -m unittest discover -s tests -p test_webui.py
# optional real-CLI run against a disposable image:
RS_WEBUI_CLI=build/bin/RecoverySuite_CLI RS_WEBUI_IMAGE=/path/to/test.img \
  python3 -m unittest discover -s tests -p test_webui.py
```
