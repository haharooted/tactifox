#!/usr/bin/env python3
"""
GPS telemetry logger **with a live web dashboard**.

Fixes the mixed‑line bug: if a JSON telemetry frame is stuck onto the tail of a
raw NMEA sentence, we now extract from the first "{" onward before running
``json.loads``. This prevents silent drops and the `404 /api/latest` you saw.

Dependencies (pure‑Python wheels):
    pip install pyserial-asyncio pynmea2 rich fastapi "uvicorn[standard]"

Example usage:
    python3 telemetry_dashboard.py -p /dev/cu.usbmodem1201 \
        --dash-port 9000 --log-file gps.log --verbose
"""

from __future__ import annotations

import argparse
import asyncio
import json
import logging
import sqlite3
import sys
import threading
from pathlib import Path
from typing import Any

import serial.tools.list_ports as list_ports
import serial_asyncio
import uvicorn
from fastapi import FastAPI, HTTPException
from fastapi.responses import HTMLResponse, JSONResponse, PlainTextResponse
from fastapi.middleware.cors import CORSMiddleware   # <- add

from rich.console import Console

console = Console(highlight=False)

###############################################################################
# Logging helpers
###############################################################################

def setup_logging(verbose: bool, log_file: str | None) -> None:
    level = logging.DEBUG if verbose else logging.INFO
    handlers: list[logging.Handler] = [logging.StreamHandler(sys.stdout)]
    if log_file:
        handlers.append(logging.FileHandler(log_file))
    logging.basicConfig(
        level=level,
        format="%(asctime)s | %(levelname)-8s | %(name)s:%(lineno)d | %(message)s",
        handlers=handlers,
        datefmt="%Y-%m-%d %H:%M:%S",
    )
    if not verbose:
        logging.getLogger("uvicorn").setLevel(logging.WARNING)
        logging.getLogger("asyncio").setLevel(logging.WARNING)

log = logging.getLogger("telemetry")

###############################################################################
# CLI
###############################################################################

def parse_args() -> argparse.Namespace:
    p = argparse.ArgumentParser(
        description="Log Arduino GPS telemetry to SQLite and serve a web dashboard"
    )
    p.add_argument("-p", "--port", metavar="SERIAL", help="Serial device (auto‑detect if omitted)")
    p.add_argument("-b", "--baud", type=int, default=115200, help="Baud rate [115200]")
    p.add_argument("-d", "--db", default="telemetry.db", help="SQLite file [telemetry.db]")
    p.add_argument("--no-nmea", action="store_true", help="Skip logging raw NMEA sentences")
    p.add_argument("--host", default="127.0.0.1", help="Dashboard host [127.0.0.1]")
    p.add_argument("--dash-port", type=int, default=8000, help="Dashboard port [8000]")
    p.add_argument("--log-file", help="Write full debug log to this file as well as stdout")
    p.add_argument("-v", "--verbose", action="store_true", help="Chatty debug logging")
    return p.parse_args()

###############################################################################
# Serial helpers
###############################################################################

def guess_port() -> str | None:
    patterns = ("usbmodem", "ttyACM", "ttyUSB", "COM")
    for p in list_ports.comports():
        if any(tok in p.device for tok in patterns):
            return p.device
    return None

###############################################################################
# SQLite helpers
###############################################################################

def init_db(path: Path) -> sqlite3.Connection:
    db = sqlite3.connect(path, check_same_thread=False)
    db.row_factory = sqlite3.Row
    db.execute("PRAGMA journal_mode=WAL")

    db.execute(
        """CREATE TABLE IF NOT EXISTS gps_fix (
                ts_ms        INTEGER,
                lat          REAL,
                lon          REAL,
                alt_m        REAL,
                speed_kmh    REAL,
                sats_used    INTEGER,
                sats_in_view INTEGER,
                temp_c       REAL
            )"""
    )
    db.execute(
        """CREATE TABLE IF NOT EXISTS nmea_raw (
                ts       TEXT DEFAULT (datetime('now')),
                sentence TEXT
            )"""
    )
    db.execute(
        """CREATE TABLE IF NOT EXISTS debug (
                ts   TEXT DEFAULT (datetime('now')),
                line TEXT
            )"""
    )
    return db


def insert(db: sqlite3.Connection, table: str, **kw: Any) -> None:
    cols = ", ".join(kw)
    placeholders = ",".join("?" * len(kw))
    db.execute(f"INSERT INTO {table} ({cols}) VALUES ({placeholders})", tuple(kw.values()))
    db.commit()

###############################################################################
# Serial reader coroutine – tolerant of mixed lines
###############################################################################

async def read_serial(port: str, baud: int, db: sqlite3.Connection, log_nmea: bool) -> None:
    log.info("Opening %s at %d baud", port, baud)
    reader, _ = await serial_asyncio.open_serial_connection(url=port, baudrate=baud)

    while True:
        try:
            raw: bytes = await reader.readline()
        except asyncio.IncompleteReadError:
            log.error("Serial disconnected – exiting reader loop")
            break

        line = raw.decode(errors="replace").strip()
        log.debug("<< %s", line)

        # Extract JSON if present anywhere in the line
        json_start = line.find("{")
        if json_start != -1:
            json_part = line[json_start:]
            try:
                frame = json.loads(json_part)
            except json.JSONDecodeError:
                log.warning("Malformed JSON – saved to debug table")
                insert(db, "debug", line="Bad JSON: " + json_part)
            else:
                insert(
                    db,
                    "gps_fix",
                    ts_ms=frame.get("ts"),
                    lat=frame.get("lat"),
                    lon=frame.get("lon"),
                    alt_m=frame.get("alt"),
                    speed_kmh=frame.get("spd"),
                    sats_used=frame.get("sats"),
                    sats_in_view=frame.get("siv"),
                    temp_c=frame.get("temp"),
                )
            # Even if we parsed JSON, continue to check if line *also* had NMEA at front
            line = line[:json_start]

        # Raw NMEA (maybe the trimmed prefix, maybe full line)
        if line.startswith(("$GP", "$GN")):
            if log_nmea and line:
                insert(db, "nmea_raw", sentence=line)
            continue

        # Anything left over that isn't blank → debug
        if line:
            insert(db, "debug", line=line)

###############################################################################
# FastAPI dashboard (HTML + JSON endpoints)
###############################################################################

DASHBOARD_HTML = """<!DOCTYPE html><html lang=en><head><meta charset=utf-8/>
<title>GPS Telemetry Dashboard</title><style>body{font-family:system-ui,sans-serif;margin:1rem;background:#1e1e1e;color:#eee}table{border-collapse:collapse;width:100%}th,td{border:1px solid #444;padding:0.5rem;text-align:center}th{background:#333}caption{font-size:1.4rem;margin-bottom:0.4rem;font-weight:bold}</style></head><body><h1>GPS Telemetry – Live View</h1><table id=fix><caption>Latest Fix</caption><thead></thead><tbody></tbody></table><script>async function u(){const r=await fetch('/api/latest');if(!r.ok)return;const d=await r.json();const th=document.querySelector('#fix thead');const tb=document.querySelector('#fix tbody');th.innerHTML='<tr>'+Object.keys(d).map(k=>`<th>${k}</th>`).join('')+'</tr>';tb.innerHTML='<tr>'+Object.values(d).map(v=>`<td>${v??'–'}</td>`).join('')+'</tr>';}u();setInterval(u,1000);</script></body></html>"""


def create_app(db_path: Path) -> FastAPI:
    app = FastAPI(title="GPS Telemetry Dashboard")
    # ── CORS: allow everything ────────────────────────────────────────────────
    app.add_middleware(
        CORSMiddleware,
        allow_origins=["*"],       # ← the “*”
        allow_credentials=True,
        allow_methods=["*"],
        allow_headers=["*"],
    )
    _tls = threading.local()

    def conn() -> sqlite3.Connection:
        if not hasattr(_tls, "db"):
            _tls.db = init_db(db_path)  # type: ignore[attr-defined]
        return _tls.db  # type: ignore[attr-defined]

    @app.get("/", response_class=HTMLResponse)
    async def index() -> str:
        return DASHBOARD_HTML

    @app.get("/api/latest", response_class=JSONResponse)
    async def latest():
        row = conn().execute("SELECT * FROM gps_fix ORDER BY rowid DESC LIMIT 1").fetchone()
        if row is None:
            raise HTTPException(404, "No fix yet")
        return {k: row[k] for k in row.keys()}

    @app.get("/api/nmea", response_class=PlainTextResponse)
    async def nmea():
        return "\n".join(r["sentence"] for r in conn().execute("SELECT sentence FROM nmea_raw ORDER BY rowid DESC LIMIT 200"))

    @app.get("/api/debug", response_class=PlainTextResponse)
    async def dbg():
        return "\n".join(r["line"] for r in conn().execute("SELECT line FROM debug ORDER BY rowid DESC LIMIT 200"))

    return app


def start_dashboard(app: FastAPI, host: str, port: int) -> None:
    def _run():
        log.info("Dashboard at http://%s:%d", host, port)
        uvicorn.run(app, host=host, port=port, log_level="info", lifespan="off")

    threading.Thread(target=_run, daemon=True).start()

###############################################################################
# Main
###############################################################################

def main() -> None:
    args = parse_args()
    setup_logging(args.verbose, args.log_file)

    serial_port = args.port or guess_port()
    if serial_port is None:
        console.print("[red]No suitable serial port found. Use -p to specify one.[/]")
        sys.exit(1)

    db_path = Path(args.db).expanduser()
    first_run = not db_path.exists()
    db = init_db(db_path)

    console.print(f"[cyan]{'Created' if first_run else 'Appending to'} DB at {db_path}[/]")

    # Start web dashboard in a daemon thread
    app = create_app(db_path)
    start_dashboard(app, args.host, args.dash_port)

    # Async serial reader task
    loop = asyncio.get_event_loop()
    loop.create_task(read_serial(serial_port, args.baud, db, not args.no_nmea))
    try:
        loop.run_forever()
    finally:
        log.info("Shutting down. Bye!")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        console.print("[yellow]\nInterrupted by user.[/]")