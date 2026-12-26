#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# The SD card of the badge, over badgelink's command line tool
# (badgelink/tools/badgelink.sh). For tanmatsu-titus and tanmatsu-prehistorik2.
#   tools/card.py data <MANIFEST-x.txt>     makes the folders, uploads what is
#                                           missing, compares names and sizes
#   tools/card.py check <MANIFEST-x.txt>    compares only
#   tools/card.py test titus|titus-last|moktar|moktar-last|prehistorik2
#                                           puts the test's script on the card
#   tools/card.py fetch titus|moktar|prehistorik2 <folder>
#                                           gets the record, log and pictures
#   tools/card.py clean titus|moktar|prehistorik2
#                                           removes what a test needed and made
# A manifest's table has "size  sha256  file"; the files lie next to it and go
# to /sd/<file>. The badge must be ours, with the launcher in USB mode.

import os
import re
import subprocess
import sys
import tempfile
import time

here = os.path.dirname(os.path.abspath(__file__))
projects = os.path.dirname(os.path.dirname(here))
TOOL = os.environ.get("BADGELINK", os.path.join(here, "../badgelink/tools/badgelink.sh"))
# The test: the app's folder on the card, its script, the line of the game in
# the app's question.
TESTS = {
    "titus": ("/sd/titus", "tanmatsu-titus/tools/autotest/titus.txt", "1"),
    "moktar": ("/sd/titus", "tanmatsu-titus/tools/autotest/moktar.txt", "2"),
    "titus-last": ("/sd/titus", "tanmatsu-titus/tools/autotest/titus-last.txt", "1"),
    "moktar-last": ("/sd/titus", "tanmatsu-titus/tools/autotest/moktar-last.txt", "2"),
    "prehistorik2": ("/sd/prehistorik2", "tanmatsu-prehistorik2/tools/autotest/prehistorik2.txt", None),
}


def link(*args, tries=1):
    for left in reversed(range(tries)):
        r = subprocess.run([TOOL, "fs", *args], capture_output=True, text=True, timeout=300)
        if r.returncode == 0:
            return r.stdout
        if left:
            time.sleep(1)
    return None


def names(folder):
    """The files and folders in it, in capitals, or None when it is not there."""
    out = link("list", folder, tries=2)
    if out is None:
        return None
    return {m[1].strip().upper(): m[1].strip() for m in re.finditer(r"\b(?:file|dir)\b[\s|]+(\S+)", out)}


def size_of(path):
    out = link("stat", path, tries=2)
    m = re.search(r"^Size:\s+(\d+)", out or "", re.M)
    return int(m[1]) if m else None


def manifest(path):
    rows = []
    for line in open(path):
        m = re.fullmatch(r"(\d+)  [0-9a-f]{64}  (\S+)\n?", line)
        if m:
            rows.append((int(m[1]), m[2]))
    count = re.search(r"^Files: (\d+)$", open(path).read(), re.M)
    if not rows or not count or int(count[1]) != len(rows):
        sys.exit(f"{path}: the table does not have the number of files it says")
    return rows


def compare(rows, whole=True):
    """Names and sizes on the card: the rows that are not right."""
    lists, bad = {}, []
    for size, name in rows:
        folder, base = os.path.split("/sd/" + name)
        if folder not in lists:
            lists[folder] = names(folder) or {}
        if base.upper() not in lists[folder]:
            bad.append((size, name, "is not there"))
        else:
            found = size_of("/sd/" + name)
            if found != size:
                bad.append((size, name, f"has {found} bytes, not {size}"))
    for folder, there in lists.items():
        wanted = {os.path.basename(n).upper() for _, n in rows if os.path.dirname("/sd/" + n) == folder}
        extra = sorted(set(there) - wanted)
        if extra and whole:
            print(f"{folder}: also there: {' '.join(extra)}")
    return bad


def make_folders(folders):
    for folder in sorted(folders):
        if names(folder) is None:
            link("mkdir", folder)
            if names(folder) is None:
                sys.exit(f"{folder}: could not be made. Is the badge in USB mode, and the card in?")


def data(path):
    rows, root = manifest(path), os.path.dirname(os.path.abspath(path))
    for size, name in rows:
        if os.path.getsize(os.path.join(root, name)) != size:
            sys.exit(f"{name}: the file here does not have the manifest's size")
    folders = set()
    for _, name in rows:
        d = os.path.dirname(name)
        while d:
            folders.add("/sd/" + d)
            d = os.path.dirname(d)
    make_folders(folders)
    start = time.time()
    todo = compare(rows)
    for turn in range(3):
        for size, name, _ in todo:
            if link("upload", "/sd/" + name, os.path.join(root, name)) is None:
                print(f"{name}: the upload failed, turn {turn + 1}", flush=True)
        # Only what was sent is looked at again.
        todo = compare([(s, n) for s, n, _ in todo], whole=False) if todo else []
        if not todo:
            break
    print(f"{time.time() - start:.0f} s")
    return todo


def report(rows, bad):
    for _, name, why in bad:
        print(f"/sd/{name}: {why}")
    print(f"{len(rows) - len(bad)} of {len(rows)} files are right")
    sys.exit(bool(bad))


def remove(path):
    if size_of(path) is not None and link("delete", path, tries=2) is None:
        print(f"{path}: could not be removed")


def made(there):
    """What a test makes: pictures, the record."""
    return [n for n in there.values() if re.fullmatch(r"shot\d+\.raw|test-record\.txt", n, re.I)]


def test(name):
    folder, script, number = TESTS[name]
    make_folders({folder})
    for old in made(names(folder)):
        remove(f"{folder}/{old}")
    files = [(os.path.join(projects, script), "script.txt")]
    with tempfile.TemporaryDirectory() as tmp:
        if number:
            files.append((os.path.join(tmp, "game.txt"), "game.txt"))
            open(files[-1][0], "w").write(number + "\n")
        for path, base in files:
            if link("upload", f"{folder}/{base}", path, tries=3) is None or size_of(
                f"{folder}/{base}"
            ) != os.path.getsize(path):
                sys.exit(f"{folder}/{base}: the upload failed")
    print(f"{folder}: ready for the test {name}. Start the app; it ends by itself.")


def fetch(name, out):
    folder = TESTS[name][0]
    os.makedirs(out, exist_ok=True)
    there = names(folder) or {}
    bad = 0
    for n in made(there) + [n for n in there.values() if n.lower() in ("log.txt", "log.old.txt")]:
        if link("download", f"{folder}/{n}", os.path.join(out, n), tries=2) is None:
            print(f"{n}: the download failed")
            bad += 1
    print(f"{out}: {len(os.listdir(out))} files")
    sys.exit(bool(bad))


def clean(name):
    folder = TESTS[name][0]
    there = names(folder) or {}
    for n in made(there) + [n for n in there.values() if n.lower() in ("script.txt", "game.txt")]:
        remove(f"{folder}/{n}")
    left = {n for n in names(folder) or {} if n in ("SCRIPT.TXT", "GAME.TXT")}
    print(f"{folder}: " + (f"STILL THERE: {left}" if left else "no script left"))
    sys.exit(bool(left))


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ("data", "check", "test", "fetch", "clean"):
        sys.exit("see the head of this file")
    what, name = sys.argv[1:3]
    if what in ("data", "check"):
        rows = manifest(name)
        report(rows, data(name) if what == "data" else compare(rows))
    if name not in TESTS or (what == "fetch" and len(sys.argv) < 4):
        sys.exit("see the head of this file")
    if what == "fetch":
        fetch(name, sys.argv[3])
    {"test": test, "clean": clean}[what](name)


main()
