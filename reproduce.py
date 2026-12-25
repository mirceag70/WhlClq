"""Replay the numerical and finite certificates for the static wheels paper."""

import argparse
import csv
from datetime import datetime, timezone
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess

from check_pdf_tables import EDITIONS, check as compare_pdf
from verify_adaptive_w7 import verify_adaptive_w7
from verify_balanced_seed import verify as verify_balanced_seed
from verify_hn import verify as verify_hn
from verify_h70 import verify as verify_h70
from verify_quintet_shapes import verify_quintet_shapes
from verify_tables import DATA, ROOT, blind_sets, require, rows_from, verify
from verify_varied_seeds import verify as verify_varied_seeds
from verify_w8_cell_weights import verify_cell_weights


NATIVE = ROOT / "native"
LIMIT = 300


def verify_manifest():
    manifest = json.loads((ROOT / "MANIFEST.json").read_text(encoding="utf-8"))
    for file, digest in manifest["sha256"].items():
        path = (ROOT / file).resolve()
        require(path.is_relative_to(ROOT) and path.is_file(), f"Missing file: {file}")
        require(sha256(path.read_bytes()).hexdigest() == digest, f"Hash mismatch: {file}")


def command(args, directory, log_name):
    log = directory / log_name
    with log.open("wb") as stream:
        process = subprocess.Popen([str(arg) for arg in args], cwd=directory,
                                   stdout=stream, stderr=subprocess.STDOUT,
                                   start_new_session=os.name != "nt")
        try:
            exit_code = process.wait(timeout=LIMIT)
        except subprocess.TimeoutExpired:
            if os.name == "nt":
                subprocess.run(["taskkill", "/PID", str(process.pid), "/T", "/F"],
                               capture_output=True, timeout=15, check=False)
            else:
                os.killpg(process.pid, signal.SIGKILL)
            process.wait()
            raise RuntimeError(f"Native deadline exceeded. See {log}") from None
    if exit_code:
        raise RuntimeError(f"Command exited with {exit_code}. See {log}")
    return log.read_text(encoding="utf-8", errors="replace")


def compiler(value, names):
    candidates = (value,) if value else names
    for candidate in candidates:
        path = shutil.which(candidate)
        if path:
            return path
    raise RuntimeError(f"Compiler unavailable, tried {', '.join(candidates)}")


def build(source, directory, cc, cxx):
    c_code = source.suffix == ".c"
    executable = directory / (source.stem + (".exe" if os.name == "nt" else ""))
    selected = cc if c_code else cxx
    if Path(selected).name.lower() in ("cl", "cl.exe", "clang-cl", "clang-cl.exe"):
        standard = ["/std:c11", "/TC"] if c_code else ["/std:c++20", "/EHsc"]
        args = [selected, "/nologo", "/O2", "/D_CRT_SECURE_NO_WARNINGS",
                *standard, source, f"/Fe{executable}"]
    else:
        args = [selected, "-O3", "-std=c11" if c_code else "-std=c++20",
                source, "-o", executable]
    command(args, directory, "build.log")
    return executable


def save_blind(path, vertices):
    path.write_text("".join("1" if j in vertices else "0" for j in range(2880)),
                    encoding="ascii")


def check_terminality(work, cc, cxx):
    rows = sum((rows_from(name) for name in
                ("q16.csv", "q17_to_q20.csv", "q21_to_q50.csv")), [])
    groups, blind = blind_sets(rows)
    work.mkdir()
    quartet = build(NATIVE / "terminality/extension_count.c", work, cc, cxx)
    observed = {}
    for n, expected in ((20, 341227), (21, 248336), (30, 12820), (40, 198),
                        (45, 23), (49, 2), (50, 0)):
        target = work / f"blind_{n}.txt"
        save_blind(target, set.union(*(blind[e] for e in range(1, n + 1))))
        text = command([quartet, target], work, f"quartet_{n}.log")
        result = json.loads(text)
        require(result["bc_pairs"] == 3600000 and result["extensions"] == expected,
                f"Unexpected extension count for Q{n}")
        observed[str(n)] = result["extensions"]
    triple = build(NATIVE / "terminality/triple_extension_count.c", work, cc, cxx)
    triple_classes = [e for e, group in groups.items() if len(group) == 3]
    require(triple_classes == [1, 10, 11, 16], "Unexpected triple classes")
    for e in triple_classes:
        target = work / f"omit_{e}.txt"
        save_blind(target, set.union(*(points for f, points in blind.items() if f != e)))
        seed = work / f"triple_{e}.txt"
        seed.write_text("".join(" ".join(map(str, row)) + "\n" for row in groups[e]),
                        encoding="ascii")
        text = command([triple, target, seed], work, f"triple_{e}.log")
        require("positive control (original e0 rows pass condition 1): PASS" in text
                and "R passing (1): 1; (R,x) passing (1)+(2): 0" in text,
                f"Unexpected triple extension count for class {e}")
    empty = work / "empty_target.txt"
    save_blind(empty, set())
    text = command([triple, empty, work / "triple_1.txt", "only1"], work, "control.log")
    require("R passing (1): 1728000;" in text, "Empty-target control failed")
    return {"quartet_extensions": observed, "unique_triples": triple_classes,
            "triple_extensions": 0, "empty_target_control": 1728000}


def csv_contents(path):
    with path.open(newline="", encoding="utf-8") as file:
        return list(csv.reader(file))


def check_eight(work, cc, cxx):
    work.mkdir()
    three = work / "CompleteCatalogue" / "complete_models.csv"
    two = work / "DoubleOwners" / "owner_models.csv"
    plan = (
        ("three_marks/CompleteCatalogue.cpp", ()),
        ("three_marks/VerifiedExtensions.cpp", (three,)),
        ("two_doubles/DoubleOwners.cpp", ()),
        ("two_doubles/CatalogueAudit.cpp", (two,)),
        ("two_doubles/OwnerCores.cpp", (two,)),
        ("two_doubles/IndependentCores_v2.cpp", (two,)),
        ("one_double/NormalizationAudit.cpp", ()),
        ("one_double/SingleCover.cpp", ()),
        ("one_double/IndependentColour.cpp", ()),
        ("construction/VerifyTailCRT.cpp", (DATA / "w8.csv", "1")),
        ("construction/VerifyAuxiliaryJ62.cpp", (DATA / "projection62.csv",)),
    )
    expected = json.loads((DATA / "expected_native.json").read_text(encoding="utf-8"))
    actual = {}
    for relative, arguments in plan:
        source = NATIVE / relative
        directory = work / source.stem
        directory.mkdir()
        exe = build(source, directory, cc, cxx)
        text = command([exe, *arguments], directory, "result.log")
        record = re.findall(r"^\w+_RESULT (\{.*\})$", text, flags=re.M)
        require(len(record) == 1, f"Missing result from {source.stem}")
        result = json.loads(record[0])
        require(all(result.get(key) == value for key, value in expected[source.stem].items()),
                f"Certificate counters differ for {source.stem}")
        actual[source.stem] = {key: result[key] for key in expected[source.stem]}
        print(f"{source.stem}: PASS", flush=True)
    require(csv_contents(three) == csv_contents(DATA / "three_mark_catalogue.csv"),
            "The 1,336-key catalogue differs")
    require(csv_contents(two) == csv_contents(DATA / "two_double_catalogue.csv"),
            "The 139-key catalogue differs")
    return actual


def check_w8_followups(work, cxx):
    work.mkdir()
    expected = json.loads((DATA / "expected_w8_followups.json").read_text(encoding="utf-8"))
    roots = DATA / "w8_a4_witness_roots.csv"
    plan = (
        ("tetrahedral/verify_a4.cpp", ()),
        ("tetrahedral/verify_witness.cpp", (roots,)),
        ("construction/check_reduced_w8.cpp", (DATA / "w8.csv",)),
    )
    observed = {}
    for relative, arguments in plan:
        source = NATIVE / relative
        directory = work / source.stem
        directory.mkdir()
        executable = build(source, directory, None, cxx)
        text = command([executable, *arguments], directory, "result.log")
        start = text.find("{")
        require(start >= 0, f"Missing JSON result from {source.stem}")
        report = json.loads(text[start:])
        require(report == expected[source.stem], f"Certificate counters differ for {source.stem}")
        observed[source.stem] = report
        print(f"{source.stem}: PASS", flush=True)
    require(csv_contents(work / "verify_a4/witness_roots.csv") == csv_contents(roots),
            "The seven tetrahedral witness roots differ")
    return observed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, help="New directory for all run output")
    parser.add_argument("--cc", default=os.environ.get("CC"), help="C compiler executable")
    parser.add_argument("--cxx", default=os.environ.get("CXX"), help="C++ compiler executable")
    parser.add_argument("--pdf", type=Path, help="Also compare the tables in this PDF")
    parser.add_argument("--paper", choices=EDITIONS,
                        help="PDF layout, default: earlier combined preprint")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--tables-only", action="store_true", help="Run the Python checks only")
    mode.add_argument("--w8-followups-only", action="store_true",
                      help="Replay the W(8) follow-ups, including the cell-weight certificates")
    args = parser.parse_args()
    if args.paper and not args.pdf:
        parser.error("--paper requires --pdf")
    verify_manifest()
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    out = (args.out or ROOT / "reproduction_runs" / stamp).resolve()
    out.mkdir(parents=True, exist_ok=False)
    report = {} if args.w8_followups_only else {
        "tables": verify(), "quintet_shapes": verify_quintet_shapes(),
        "adaptive_W7": verify_adaptive_w7(),
        "varied_alphabets": verify_varied_seeds(),
        "balanced_seed": verify_balanced_seed(),
        "H_n_profile": verify_hn(),
        "H65_through_H70": verify_h70(),
    }
    if args.pdf:
        edition = args.paper or "combined"
        report["printed_tables_checked"] = compare_pdf(args.pdf, edition)
        report["pdf_edition"] = edition
    print(json.dumps(report, indent=2), flush=True)
    if not args.tables_only:
        cpp_names = ("cl", "c++", "g++", "clang++") if os.name == "nt" else ("c++", "g++", "clang++")
        c_names = ("cl", "cc", "gcc", "clang") if os.name == "nt" else ("cc", "gcc", "clang")
        cxx = compiler(args.cxx, cpp_names)
        if not args.w8_followups_only:
            cc = compiler(args.cc, c_names)
            report["terminality"] = check_terminality(out / "terminality", cc, cxx)
            print("W(7) terminality: PASS", flush=True)
            report["finite_W8"] = check_eight(out / "w8", cc, cxx)
        report["W8_followups"] = check_w8_followups(out / "w8_followups", cxx)
        report["W8_cell_weights"] = verify_cell_weights()
        print("W(8) cell weights: PASS", flush=True)
    report["status"] = "PASS"
    (out / "result.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"PASS. Results in {out / 'result.json'}")


if __name__ == "__main__":
    main()
