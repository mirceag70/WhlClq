"""Verify the varied-alphabet certificates in the WhlClq archive."""

from collections import Counter
from itertools import combinations, permutations, product
import json
from math import prod

from verify_tables import count_signatures, local_signatures, require, rows_from


INTERVALS = {(7, 12): 27, (8, 8): 19, (8, 12): 36, (9, 12): 42,
             (11, 12): 40, (12, 12): 51}


def partitions():
    for pattern in product(range(4), repeat=4):
        if pattern[0] == 0 and all(pattern[i] <= 1 + max(pattern[:i]) for i in range(1, 4)):
            yield pattern


def tetrahedral_seed(ordered_columns=False):
    """Construct the marked-edge seed, or the variant with C,D ordered pairs."""
    vertices = range(4)
    edges = {edge: i for i, edge in enumerate(combinations(vertices, 2), 1)}
    ordered = {pair: i for i, pair in enumerate(permutations(vertices, 2), 1)}

    def edge(a, b):
        return edges[tuple(sorted((a, b)))]

    def pair(a, b):
        return ordered[a, b]

    rows = []
    for vertices_order in permutations(vertices):
        if sum(a > b for a, b in combinations(vertices_order, 2)) % 2:
            continue
        o, a, p, q = vertices_order
        rows.append((a + 1, edge(o, p),
                     pair(o, a) if ordered_columns else edge(o, p),
                     pair(o, a), o + 1))

        o, p, q, t = vertices_order
        end = pair(o, p) + 4
        if ordered_columns:
            c = (pair(p, t), pair(o, p), pair(t, p), pair(o, q))
        else:
            c = (6 + edge(o, t), 6 + edge(o, p), edge(o, p), edge(q, t))
        rows.extend([
            (o + 1, edge(p, q), c[0], pair(q, t), end),
            (p + 1, edge(o, p), c[1], pair(o, p), end),
            (q + 1, edge(q, t), c[2], pair(t, p), end),
            (t + 1, edge(o, q), c[3], pair(p, q), end),
        ])
    return sorted(rows, key=lambda row: (row[-1], row[:-1]))


def merge_marked_edges(rows, bits):
    """One bit per opposite pair (01,23), (02,13), (03,12)."""
    labels = {c: c for c in range(1, 13)}
    for i, (first, second) in enumerate(((7, 12), (8, 11), (9, 10))):
        if bits & (1 << i):
            labels[second] = first
    representatives = sorted(set(labels.values()))
    compact = {key: representatives.index(value) + 1 for key, value in labels.items()}
    return [(a, b, compact[c], d, e) for a, b, c, d, e in rows]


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

    star = tetrahedral_seed()
    require(star == sorted(rows_from("varied/seed_c12_d12_n16.csv"),
                           key=lambda row: (row[-1], row[:-1])),
            "The printed marked-edge recipe differs from the saved seed")
    require({(a, b, d, e) for a, b, _, d, e in star} ==
            {(a, b, d, e) for a, b, _, d, e in tetrahedral},
            "The marked-edge seed changes the common projection")
    star_coarsenings = []
    for bits in range(8):
        c_size = 12 - bits.bit_count()
        rows = merge_marked_edges(star, bits)
        audit = check_seed(rows, (4, 6, c_size, 12, 16))
        audit["opposite_pair_mask"] = bits
        star_coarsenings.append(audit)
        bases.setdefault((c_size, 12), rows)
    require(sum(row["full_signatures"] for row in star_coarsenings) == 387072,
            "Wrong full signature count for the marked-edge seed")
    require(sum(row["partial_vertices"] for row in star_coarsenings) == 569296,
            "Wrong partial vertex count for the marked-edge seed")
    ordered_variant = tetrahedral_seed(ordered_columns=True)
    require(sum(c == d for _, _, c, d, _ in ordered_variant) == 36,
            "Wrong number of equal C,D entries in the ordered-pair seed")
    ordered_audit = check_seed(ordered_variant, (4, 6, 12, 12, 16))

    bases[8, 8] = rows_from("varied/seed_c8_d8_n16.csv")
    other_seeds = [check_seed(bases[8, 8], (4, 6, 8, 8, 16)),
                   check_seed(rows_from("varied/seed_c12_d12_n20.csv"), (4, 6, 12, 12, 20))]
    extensions = []
    chains = {}
    for (c, d), last in INTERVALS.items():
        audit, added = extend_seed(bases[c, d], c, d, last)
        extensions.append(audit)
        chains[c, d] = bases[c, d] + added
        if c in (11, 12):
            audit["endpoint_local"] = check_seed(chains[c, d], (4, 6, c, d, last))
    count = sum(sum(chain["signatures"].values()) for chain in extensions)
    require(count == 10059552, "Wrong number of signatures in the extension chains")

    first = chains[7, 12]
    swapped = [(a, b + 6, d + 7, c + 12, e + 27)
               for a, b, c, d, e in chains[8, 12] if e <= 27]
    mixed = first + swapped
    require(len(mixed) == 208, "Wrong mixed optimum size")
    mixed_count = count_signatures(mixed, (4, 12, 19, 20, 54))

    last = chains[12, 12]
    extended_mixed = last + [(a, b + 6, d + 12, c + 12, e + 51)
                             for a, b, c, d, e in last]
    require(len(extended_mixed) == 400 == 4 * 102 - 8,
            "Wrong enlarged mixed optimum size")
    enlarged_count = count_signatures(extended_mixed, (4, 12, 24, 24, 102))
    return {"status": "PASS", "coarsenings": coarsenings,
            "marked_edge_coarsenings": star_coarsenings,
            "ordered_pair_variant": ordered_audit, "other_seeds": other_seeds,
            "extensions": extensions, "extension_signatures_checked": count,
            "mixed_example": {"orders": [4, 12, 19, 20, 54], "rows": len(mixed),
                              "full_signatures": mixed_count},
            "larger_mixed_example": {"orders": [4, 12, 24, 24, 102],
                                     "rows": len(extended_mixed),
                                     "full_signatures": enlarged_count}}


if __name__ == "__main__":
    print(json.dumps(verify(), indent=2))
