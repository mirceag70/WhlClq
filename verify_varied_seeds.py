"""Verify the varied-alphabet certificates in the WhlClq archive."""

from collections import Counter
from itertools import product
import json
from math import prod

from verify_tables import count_signatures, local_signatures, require, rows_from


INTERVALS = {(7, 12): 27, (8, 8): 19, (8, 12): 36, (9, 12): 42}


def partitions():
    for pattern in product(range(4), repeat=4):
        if pattern[0] == 0 and all(pattern[i] <= 1 + max(pattern[:i]) for i in range(1, 4)):
            yield pattern


def check_seed(rows, sizes):
    require(len(rows) == 4 * sizes[-1] - 4, f"Wrong size for {sizes}")
    full, partial, collisions = local_signatures(rows, sizes)
    require(full == prod(sizes), f"Not all full vertices were checked for {sizes}")
    return {"orders": sizes, "rows": len(rows), "full_signatures": full,
            "partial_vertices": partial, "partial_collision_pairs": collisions}


def extend_seed(base, c, d, last):
    additions = rows_from(f"varied/extension_c{c}_d{d}.csv")
    require(Counter(row[-1] for row in additions) == {n: 4 for n in range(17, last + 1)},
            f"Wrong added classes for ({c},{d})")
    signatures = {}
    for n in range(17, last + 1):
        added = [row for row in additions if row[-1] == n]
        require(all(len({row[axis] for row in added}) == 4 for axis in range(4)),
                f"The class at ({c},{d},{n}) is not an injective quartet")
        rows = base + [row for row in additions if row[-1] <= n]
        require(len(rows) == 4 * n - 4, "Wrong number of rows in extended set")
        signatures[str(n)] = count_signatures(rows, (4, 6, c, d, n))
    return {"c": c, "d": d, "checked_through": last, "signatures": signatures}, additions


def verify():
    tetrahedral = rows_from("t16.csv")
    coarsenings = []
    bases = {}
    for pattern in partitions():
        c_size = 7 + max(pattern)
        rows = [(a, b, c if c <= 6 else 7 + pattern[c - 7], d, e)
                for a, b, c, d, e in tetrahedral]
        audit = check_seed(rows, (4, 6, c_size, 12, 16))
        audit["mark_partition"] = pattern
        coarsenings.append(audit)
        bases.setdefault((c_size, 12), rows)
    require(len(coarsenings) == 15, "Incomplete marked partition census")
    require(sum(row["full_signatures"] for row in coarsenings) == 585216,
            "Wrong number of full signatures in the coarsenings")
    require(sum(row["partial_vertices"] for row in coarsenings) == 878696,
            "Wrong number of partial vertices in the coarsenings")

    bases[8, 8] = rows_from("varied/seed_c8_d8_n16.csv")
    other_seeds = [check_seed(bases[8, 8], (4, 6, 8, 8, 16)),
                   check_seed(rows_from("varied/seed_c12_d12_n20.csv"), (4, 6, 12, 12, 20))]
    extensions = []
    chains = {}
    for (c, d), last in INTERVALS.items():
        audit, added = extend_seed(bases[c, d], c, d, last)
        extensions.append(audit)
        chains[c, d] = bases[c, d] + [row for row in added if row[-1] <= 27]
    count = sum(sum(chain["signatures"].values()) for chain in extensions)
    require(count == 3780000, "Wrong number of signatures in the extension chains")

    first = chains[7, 12]
    swapped = [(a, b + 6, d + 7, c + 12, e + 27) for a, b, c, d, e in chains[8, 12]]
    mixed = first + swapped
    require(len(mixed) == 208, "Wrong mixed optimum size")
    mixed_count = count_signatures(mixed, (4, 12, 19, 20, 54))
    return {"status": "PASS", "coarsenings": coarsenings, "other_seeds": other_seeds,
            "extensions": extensions, "extension_signatures_checked": count,
            "mixed_example": {"orders": [4, 12, 19, 20, 54], "rows": len(mixed),
                              "full_signatures": mixed_count}}


if __name__ == "__main__":
    print(json.dumps(verify(), indent=2))
