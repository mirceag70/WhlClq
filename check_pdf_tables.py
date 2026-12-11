"""Compare the construction tables in a WhlClq paper with the CSVs."""

import argparse
from pathlib import Path
import re
import shutil
import subprocess

from verify_tables import require, rows_from


EDITIONS = ("combined", "ejc", "w8")
READOUT_SEED_HEADING = r"Four-tuples\s+\(a,\s*b,\s*c,\s*d\)\s+in the e-class"


def projected_table(text, caption, width, row_count):
    offset = text.index(caption) + len(caption)
    columns = [[], [], []]
    for line in text[offset:].splitlines():
        if not re.fullmatch(r"\s*(?:\d+\s+)*\d+\s*", line):
            continue
        digits = list(map(int, line.split()))
        if len(digits) not in (width, 2 * width, 3 * width):
            continue
        for j, index in enumerate(range(0, len(digits), width)):
            columns[j].append(tuple(digits[index:index + width]))
        if sum(map(len, columns)) == row_count:
            return [row for column in columns for row in column]
    raise ValueError(f"Did not find all {row_count} rows after {caption}")


def extract_layout(pdf):
    pdftotext = shutil.which("pdftotext")
    if pdftotext:
        data = subprocess.run([pdftotext, "-layout", str(pdf.resolve()), "-"],
                              capture_output=True, check=True, timeout=300)
        return data.stdout.decode("utf-8")
    try:
        import fitz
    except ImportError as error:
        raise RuntimeError("PDF comparison requires Poppler pdftotext or PyMuPDF") from error
    lines = []
    with fitz.open(pdf) as paper:
        for page in paper:
            row = []
            baseline = 0
            words = sorted(page.get_text("words"), key=lambda w: ((w[1] + w[3]) / 2, w[0]))
            for x0, y0, _, y1, word, *_ in words:
                middle = (y0 + y1) / 2
                if row and middle - baseline > 2.5:
                    lines.append(" ".join(w for _, w in sorted(row)))
                    row = []
                if not row:
                    baseline = middle
                row.append((x0, word))
            if row:
                lines.append(" ".join(w for _, w in sorted(row)))
    return "\n".join(lines)


def check_seed_tables(text):
    row_pattern = r"\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)"
    w7 = []
    for line in text.splitlines():
        match = re.match(r"\s*(\d+)\s+(\(\s*\d+[^)]*\).*)$", line)
        if match:
            group = int(match[1])
            rows = re.findall(row_pattern, match[2])
            if len(rows) in (3, 4):
                w7.extend((*map(int, row), group) for row in rows)
    require(w7 == rows_from("q16.csv") + rows_from("q17_to_q20.csv")
            + rows_from("q21_to_q50.csv"), "The three seed tables disagree with the CSVs")


def check_readout_tables(text, seed_heading):
    four_tuple = r"\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)"
    five_tuple = r"\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)"
    seed_caption = re.search(r"Table\s+\d+:\s+The 60-row seed", text[seed_heading.end():])
    require(seed_caption is not None, "Missing readout seed table caption")
    seed_block = text[seed_heading.end():seed_heading.end() + seed_caption.start()]
    seed = []
    for line in seed_block.splitlines():
        if not line.strip():
            continue
        match = re.fullmatch(r"\s*(\d+)\s+(\(.*)", line)
        require(match is not None, "Missing readout seed class label")
        rows = re.findall(four_tuple, match[2])
        require(len(rows) in (3, 4), "Unexpected readout seed class size")
        seed.extend((*map(int, row), int(match[1])) for row in rows)
    require(sorted(seed) == sorted(rows_from("varied/seed_c8_d8_n16.csv")),
            "The 60-row readout seed differs from the CSV")

    start = seed_heading.end() + seed_caption.end()
    table = re.search(
        r"Additional tests\s+\(a,\s*b,\s*c,\s*d,\s*e\)(.*?)"
        r"Table\s+\d+:\s+Tests appended to the seed", text[start:], re.S,
    )
    require(table is not None, "Missing readout augmentation table")
    additions = []
    group = None
    for line in table[1].splitlines():
        if not line.strip():
            continue
        label = line.partition("(")[0].strip()
        if label:
            require(label in ("2", "3"), "Unknown augmentation group")
            group = int(label)
        rows = re.findall(five_tuple, line)
        require(group is not None and len(rows) == 3, "Unexpected augmentation row")
        additions.extend((group, *map(int, row)) for row in rows)
    require(additions == rows_from("robust_readouts_augmentations.csv"),
            "The readout augmentation groups differ from the CSV")


def check(pdf, edition="combined"):
    require(edition in EDITIONS, f"Unknown paper edition: {edition}")
    text = extract_layout(pdf)
    if edition == "ejc":
        seed_heading = re.search(READOUT_SEED_HEADING, text)
        if seed_heading:
            check_seed_tables(text[:seed_heading.start()])
            check_readout_tables(text, seed_heading)
            return 5
    if edition != "w8":
        check_seed_tables(text)
    if edition == "ejc":
        return 3

    tables = ((1, 2) if edition == "w8" else (8, 9))
    for number, name, width, count in zip(
        tables, ("w8.csv", "projection62.csv"), (6, 5), (89, 62)
    ):
        caption = f"Table {number}:"
        expected = rows_from(name)
        if edition == "w8":
            expected.sort(key=lambda row: (row[-1], row[:-1]))
        require(projected_table(text, caption, width, count) == expected,
                f"{caption} disagrees with {name}")
    return 2 if edition == "w8" else 5


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pdf", type=Path)
    parser.add_argument("--paper", choices=EDITIONS, default="combined",
                        help="PDF layout, default: earlier combined preprint")
    args = parser.parse_args()
    print(f"{check(args.pdf, args.paper)} printed tables match.")
