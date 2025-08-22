#!/usr/bin/env python3
"""
Log telemetry frames and raw NMEA from the "Round Dashboard GPS" (MKR FOX 1200 + A9G)
into an SQLite database. Runs cross‑platform and auto‑detects the USB serial port
if none is supplied.

Dependencies (all pure‑Python wheels):
  pip install pyserial-asyncio pynmea2 rich

Example:
  python3 log_telemetry.py                 # auto‑detects first Arduino‑style port
  python3 log_telemetry.py -p /dev/cu.usbmodem1201 -d mytrip.db --no-nmea

The script creates the DB schema if the file is empty and appends one row per
JSON telemetry frame (≈1 Hz) plus an optional NMEA archive.
"""

import argparse
import asyncio
import json
import sqlite3
import sys
from pathlib import Path
from datetime import datetime

import pynmea2
import serial.tools.list_ports as list_ports
import serial_asyncio
from rich.console import Console
from rich.table import Table

console = Console(highlight=False)

# ---------------------------------------------------------------------------
# Command‑line args
# ---------------------------------------------------------------------------

def parse_args():
    parser = argparse.ArgumentParser(description="Log Arduino GPS telemetry to SQLite")
    parser.add_argument("-p", "--port", metavar="SERIAL", help="Serial device (auto‑detect if omitted)")
    parser.add_argument("-b", "--baud", type=int, default=115200, help="Baud rate [115200]")
    parser.add_argument("-d", "--db", default="telemetry.db", help="SQLite file [telemetry.db]")
    parser.add_argument("--no-nmea", dest="no_nmea", action="store_true", help="Skip logging raw NMEA sentences")
    return parser.parse_args()

# ---------------------------------------------------------------------------
# Serial port helpers
# ---------------------------------------------------------------------------

def guess_port() -> str | None:
    """Return the first port that looks like a SAMD USB CDC device."""
    patterns = ("usbmodem", "ttyACM", "ttyUSB", "COM")  # macOS, Linux, Win
    for p in list_ports.comports():
        if any(tok in p.device for tok in patterns):
            return p.device
    return None

# ---------------------------------------------------------------------------
# SQLite helpers
# ---------------------------------------------------------------------------

def init_db(path: Path):
    db = sqlite3.connect(path, check_same_thread=False)
    db.row_factory = sqlite3.Row
    db.execute("PRAGMA journal_mode=WAL")

    db.execute(
        """CREATE TABLE IF NOT EXISTS gps_fix (
                ts_ms         INTEGER,
                lat           REAL,
                lon           REAL,
                alt_m         REAL,
                speed_kmh     REAL,
                sats_used     INTEGER,
                sats_in_view  INTEGER,
                temp_c        REAL
            )"""
    )
    db.execute(
        """CREATE TABLE IF NOT EXISTS nmea_raw (
                ts            TEXT DEFAULT (datetime('now')),
                sentence      TEXT
            )"""
    )
    db.execute(
        """CREATE TABLE IF NOT EXISTS debug (
                ts            TEXT DEFAULT (datetime('now')),
                line          TEXT
            )"""
    )
    return db


def insert(db: sqlite3.Connection, table: str, **kw):
    cols = ", ".join(kw)
    placeholders = ",".join("?" * len(kw))
    db.execute(f"INSERT INTO {table} ({cols}) VALUES ({placeholders})", tuple(kw.values()))
    db.commit()

# ---------------------------------------------------------------------------
# Async reader task
# ---------------------------------------------------------------------------

async def read_serial(port: str, baud: int, db: sqlite3.Connection, log_nmea: bool):
    console.print(f"[bold green]→ opening {port} @ {baud} baud…[/]")
    reader, _ = await serial_asyncio.open_serial_connection(url=port, baudrate=baud)

    while True:
        try:
            line = (await reader.readline()).decode(errors="replace").strip()
        except asyncio.IncompleteReadError:
            console.print("[red]Serial disconnected – exiting.[/]")
            break

        # Telemetry frame (JSON)
        if line.startswith("{"):
            try:
                frame = json.loads(line)
                insert(db, "gps_fix",
                       ts_ms         = frame.get("ts"),
                       lat           = frame.get("lat"),
                       lon           = frame.get("lon"),
                       alt_m         = frame.get("alt"),
                       speed_kmh     = frame.get("spd"),
                       sats_used     = frame.get("sats"),
                       sats_in_view  = frame.get("siv"),
                       temp_c        = frame.get("temp"))
            except json.JSONDecodeError:
                insert(db, "debug", line="Bad JSON: " + line)
            continue

        # Raw NMEA sentence
        if (line.startswith("$GP") or line.startswith("$GN")):
            if not log_nmea:  # skip if user disabled logging
                continue
            insert(db, "nmea_raw", sentence=line)
            continue

        # Anything else → debug log
        insert(db, "debug", line=line)

# ---------------------------------------------------------------------------
# Simple live dashboard (optional eye‑candy)
# ---------------------------------------------------------------------------

async def dashboard(db: sqlite3.Connection):
    """Refresh the console with the latest fix each second."""
    while True:
        await asyncio.sleep(1)
        row = db.execute("SELECT * FROM gps_fix ORDER BY rowid DESC LIMIT 1").fetchone()
        if not row:
            continue
        table = Table(show_header=True, header_style="bold cyan")
        for key in row.keys():
            table.add_column(key)
        table.add_row(*[str(row[k]) if row[k] is not None else "–" for k in row.keys()])
        console.clear()
        console.print(table)

# ---------------------------------------------------------------------------
# Main entry
# ---------------------------------------------------------------------------

def main():
    args = parse_args()
    port = args.port or guess_port()

    if port is None:
        console.print("[red]No suitable serial port found. Use -p to specify one.[/]")
        sys.exit(1)

    db_path = Path(args.db).expanduser()
    first_run = not db_path.exists()
    db = init_db(db_path)

    if first_run:
        console.print(f"[cyan]Created new DB at {db_path}[/]")
    else:
        console.print(f"[cyan]Appending to {db_path}[/]")

    loop = asyncio.get_event_loop()
    loop.create_task(read_serial(port, args.baud, db, not args.no_nmea))
    loop.create_task(dashboard(db))
    loop.run_forever()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        console.print("[yellow]\nInterrupted by user.[/]")
