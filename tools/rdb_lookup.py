#!/usr/bin/env python3
"""
rdb_lookup.py - Resolve Enfusion ResourceNames ("{GUID}path") from resourceDatabase.rdb files.

Why: Enforce Script and .conf/.et files reference resources as "{GUID}Path/To/File.et".
Vanilla GUIDs are not visible outside Workbench. Every addon (vanilla included) ships a
resourceDatabase.rdb that maps path -> GUID. This script reads those files.

Usage (run from the repository root, with Windows Python):
    python tools/rdb_lookup.py AIWaypoint_Move.et
    python tools/rdb_lookup.py "Prefabs/Groups/" --limit 200
    python tools/rdb_lookup.py --regex "Group_.*Rifle.*\\.et$"
    python tools/rdb_lookup.py --guid 750A8D1695BD6998
    python tools/rdb_lookup.py AIWaypoint_Move.et --all-addons   # also searches Workshop mods

Output: one line per match: {GUID}path   [addon]

Record layout observed (Arma Reforger 1.x, RDBC v7):
    u32 length (including the trailing NUL) | path bytes | NUL | 6 bytes | 8 bytes GUID (little endian) | ...
If a future game version changes the layout, the script reports "layout check FAILED" for the
self-test entry and must not be trusted.
"""
import argparse
import glob
import os
import re
import struct
import sys

GAME_DATA_RDB = r"C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger\addons\data\resourceDatabase.rdb"
WORKSHOP_DIR = os.path.join(os.path.expanduser("~"), "Documents", "My Games", "ArmaReforger", "addons")
WORKBENCH_DIR = os.path.join(os.path.expanduser("~"), "Documents", "My Games", "ArmaReforgerWorkbench", "addons")

# Self-test: known vanilla resource (verified against working code in CLD_RIS).
SELF_TEST_PATH = "Prefabs/AI/Waypoints/AIWaypoint_Move.et"
SELF_TEST_GUID = "750A8D1695BD6998"

PATH_RE = re.compile(rb"[A-Za-z0-9_\-]+(?:/[A-Za-z0-9_\-\. ]+)+\.[A-Za-z0-9]{1,8}\x00")


def parse_rdb(file_path):
    """Return dict path -> GUID (uppercase hex) for one .rdb file."""
    with open(file_path, "rb") as f:
        data = f.read()
    result = {}
    for m in PATH_RE.finditer(data):
        start = m.start()
        end = m.end()  # position right after the NUL
        if start < 4:
            continue
        (length,) = struct.unpack_from("<I", data, start - 4)
        path_bytes = m.group(0)
        if length != len(path_bytes):
            # The regex may have started mid-string; realign using the length prefix.
            continue
        guid_off = end + 6
        if guid_off + 8 > len(data):
            continue
        guid = data[guid_off:guid_off + 8][::-1].hex().upper()
        try:
            path = path_bytes[:-1].decode("utf-8")
        except UnicodeDecodeError:
            continue
        result[path] = guid
    return result


def collect_rdb_files(all_addons):
    files = []
    if os.path.isfile(GAME_DATA_RDB):
        files.append(("ArmaReforger", GAME_DATA_RDB))
    if all_addons:
        for base in (WORKSHOP_DIR, WORKBENCH_DIR):
            for rdb in glob.glob(os.path.join(base, "*", "resourceDatabase.rdb")):
                files.append((os.path.basename(os.path.dirname(rdb)), rdb))
    return files


def main():
    ap = argparse.ArgumentParser(description="Resolve Enfusion ResourceNames from resourceDatabase.rdb")
    ap.add_argument("query", nargs="?", help="case-insensitive substring of the path")
    ap.add_argument("--regex", help="Python regex matched against the path (case-insensitive)")
    ap.add_argument("--guid", help="find the path for a GUID (16 hex chars)")
    ap.add_argument("--all-addons", action="store_true", help="also search Workshop and Workbench addons")
    ap.add_argument("--limit", type=int, default=50, help="max lines printed (default 50)")
    args = ap.parse_args()

    if not (args.query or args.regex or args.guid):
        ap.print_help()
        return 2

    files = collect_rdb_files(args.all_addons)
    if not files:
        print("ERROR: no resourceDatabase.rdb found. Check GAME_DATA_RDB in this script.", file=sys.stderr)
        return 1

    printed = 0
    for addon, rdb in files:
        db = parse_rdb(rdb)
        if addon == "ArmaReforger":
            got = db.get(SELF_TEST_PATH)
            if got != SELF_TEST_GUID:
                print(f"WARNING: layout check FAILED for {rdb} (got {got}). Results are unreliable.", file=sys.stderr)
        rx = re.compile(args.regex, re.IGNORECASE) if args.regex else None
        q = args.query.lower() if args.query else None
        g = args.guid.upper().strip("{}") if args.guid else None
        for path in sorted(db):
            guid = db[path]
            if g and guid != g:
                continue
            if q and q not in path.lower():
                continue
            if rx and not rx.search(path):
                continue
            print(f"{{{guid}}}{path}   [{addon}]")
            printed += 1
            if printed >= args.limit:
                print(f"... (limit {args.limit} reached; use --limit)")
                return 0
    if printed == 0:
        print("no match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
