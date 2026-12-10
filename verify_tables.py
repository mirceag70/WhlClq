"""Verify the numeric constructions and their finite local hypotheses."""

import csv
from itertools import product
from math import gcd
from pathlib import Path


ROOT = Path(__file__).resolve().parent
DATA = ROOT / "data"
W7 = (4, 6, 10, 12, 16)
W8 = (4, 6, 10, 12, 16, 18)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def rows_from(file):
    with (DATA / file).open(newline="", encoding="utf-8") as stream:
        reader = csv.reader(stream)
        next(reader)
        return [tuple(map(int, row)) for row in reader]


def validate_rows(rows, sizes):
    require(len(rows) == len(set(rows)), "Repeated probe row")
    require(all(len(row) == len(sizes) and
                all(1 <= value <= size for value, size in zip(row, sizes))
                for row in rows), "Probe coordinates outside the product")


def masks_for(rows, sizes):
    return [[sum(1 << i for i, row in enumerate(rows) if row[axis] != value)
             for value in range(size + 1)] for axis, size in enumerate(sizes)]


def count_signatures(rows, sizes):
    validate_rows(rows, sizes)
    seen = set()
    for maps in product(*(axis[1:] for axis in masks_for(rows, sizes))):
        result = maps[0]
        for mask in maps[1:]:
            result &= mask
        if not result or result in seen:
            raise ValueError(f"Zero or repeated signature in product {sizes}")
        seen.add(result)
    return len(seen)


def local_signatures(rows, sizes):
    """Audit the local hypothesis of amalgamation, including partial secrets."""
    validate_rows(rows, sizes)
    a_mask, b_mask, c_mask, d_mask, e_mask = masks_for(rows, sizes)
    buckets = {}
    full = set()
    pairs = 0
    for a, b, c, d, e in product(range(1, sizes[0] + 1),
                                 *(range(size + 1) for size in sizes[1:])):
        code = a_mask[a] & b_mask[b] & c_mask[c] & d_mask[d] & e_mask[e]
        if not code:
            raise ValueError("Empty partial signature")
        tail = (b, c, d, e)
        support = sum(1 << j for j, value in enumerate(tail) if value)
        if support == 15:
            if code in full:
                raise ValueError("Repeated full signature")
            full.add(code)
        bucket = buckets.setdefault(code, [])
        for first, other, other_support in bucket:
            require(a == first and support != other_support and
                    all(not u or not v or u == v for u, v in zip(tail, other)),
                    "Partial collision incompatible with a shared completion")
            low, high = sorted((support.bit_count(), other_support.bit_count()))
            require(low >= 2 and (high != 2 or support & other_support & 1),
                    "Amalgamation support condition failed")
            pairs += 1
        bucket.append((a, tail, support))
    return len(full), sum(map(len, buckets.values())), pairs


def unit_responses(rows, check_positions=None):
    primes = (2, 3, 5, 7, 11, 13, 17)
    modulus = 510510
    lifts = [(modulus // q) * pow(modulus // q, -1, q) for q in primes]
    positions = sorted(sum(c * factor for c, factor in zip((1, u, *row), lifts))
                       % modulus for row in rows for u in (1, 2))
    require(len(positions) == len(set(positions)) == 120, "Incorrect CRT lift")
    require(all(gcd(i, modulus) == 1 for i in positions), "Nonunit CRT probe")
    if check_positions is not None:
        require(positions == [i for i, *_ in check_positions], "Different CRT probes")
        require(all(tuple(i % q for q in primes[1:]) == tuple(residues)
                    for i, *residues in check_positions), "Different CRT residues")
    seen = set()
    weights = [0] * len(positions)
    for step in range(1, modulus):
        if gcd(step, modulus) != 1:
            continue
        code = 0
        for j, probe in enumerate(positions):
            if gcd(probe + 2 * step, modulus) == 1:
                code |= 1 << j
                weights[j] += 1
        if not code or code in seen:
            raise ValueError(f"Zero or repeated CRT signature at {step}")
        seen.add(code)
    require(len(seen) == 92160 and set(weights) == {22275}, "CRT count mismatch")
    return len(seen)


def blind_sets(rows):
    vertices = list(product(*(range(1, size + 1) for size in W7[:4])))
    groups = {i: [row[:-1] for row in rows if row[-1] == i] for i in range(1, 51)}
    blind = {i: {j for j, vertex in enumerate(vertices)
                 if all(any(a == b for a, b in zip(row, vertex)) for row in group)}
             for i, group in groups.items()}
    return groups, blind


def verify_t17(tetra):
    quartet = rows_from("t17_quartet.csv")
    require(len(quartet) == 4 and all(row[-1] == 17 for row in quartet),
            "Incorrect T17 extension class")
    require(all(len({row[axis] for row in quartet}) == 4 for axis in range(4)),
            "T17 extension class repeats a coordinate")
    full, partial, equal_pairs = local_signatures(tetra + quartet, (*W7[:-1], 17))
    require((full, partial, equal_pairs) == (48960, 72072, 1665),
            "Incorrect T17 signatures")
    return {"signatures": full, "partial_assignments": partial, "equal_pairs": equal_pairs}


def verify():
    initial = rows_from("q16.csv")
    extensions = rows_from("q17_to_q20.csv")
    later = rows_from("q21_to_q50.csv")
    require(tuple(map(len, (initial, extensions, later))) == (60, 16, 120),
            "W(7) table size mismatch")
    all_q = initial + extensions + later
    _, blind = blind_sets(all_q)
    union = set()
    signatures = partial = 0
    for n in range(1, 51):
        require(not union & blind[n], f"Overlapping blind sets in Q{n}")
        union |= blind[n]
        if n < 16:
            continue
        rows = [r for r in all_q if r[-1] <= n]
        require(len(rows) == 4 * n - 4 and len(union) == 24 * n + 528,
                f"Incorrect seed or blind-set size for Q{n}")
        full_count, partial_count, _ = local_signatures(rows, (*W7[:-1], n))
        require(full_count == 2880 * n, f"Incorrect number of signatures for Q{n}")
        signatures += full_count
        partial += partial_count
    tetra = rows_from("t16.csv")
    require(len(tetra) == 60 and local_signatures(tetra, W7)[:2] == (46080, 68068),
            "Incorrect tetrahedral seed")
    return {
        "Q16_to_Q50_signatures": signatures,
        "Q16_to_Q50_partial_assignments": partial,
        "Q16_CRT": unit_responses(initial, rows_from("w7_crt_positions.csv")),
        "T16_CRT": unit_responses(tetra),
        "T17": verify_t17(tetra),
        "W8_signatures": count_signatures(rows_from("w8.csv"), W8),
        "projection_signatures": count_signatures(rows_from("projection62.csv"), W8[1:]),
    }
