"""Compare the five construction tables in the published PDF with the CSVs."""

import argparse
from pathlib import Path
import re
import shutil
import subprocess

from verify_tables import require, rows_from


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


def check(pdf):
    text = extract_layout(pdf)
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
            + rows_from("q21_to_q50.csv"), "Tables 3, 4 or 5 disagree with the CSVs")
    require(projected_table(text, "Table 8:", 6, 89) == rows_from("w8.csv"),
            "Table 8 disagrees with the CSV")
    require(projected_table(text, "Table 9:", 5, 62) == rows_from("projection62.csv"),
            "Table 9 disagrees with the CSV")
    return 5


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paper", type=Path)
    print(f"{check(parser.parse_args().paper)} printed tables match.")
