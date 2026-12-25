"""Verify the orbit replacement giving optimal schedules from H65 to H70."""

import json

from verify_hn import EVEN, PROTOTYPES, SIZES, blind, core_compatible, quartet_blind, translate
from verify_tables import count_signatures, local_signatures, require, rows_from


NEW_REPRESENTATIVES = (
    ((1, 1, 10, 3), (2, 3, 9, 2), (3, 6, 8, 8), (4, 4, 7, 7)),
    ((1, 1, 2, 6), (2, 4, 10, 10), (3, 6, 9, 1), (4, 2, 4, 11)),
    ((1, 1, 3, 3), (2, 3, 6, 12), (3, 5, 9, 11), (4, 4, 10, 6)),
    ((1, 1, 6, 6), (2, 2, 1, 3), (3, 3, 10, 1), (4, 6, 8, 9)),
)


def build_groups():
    old = rows_from("t64.csv")
    core = [tuple(sorted(row[:-1] for row in old if row[-1] == e)) for e in range(1, 5)]
    retained = {translate(PROTOTYPES[i], p) for i in (0, 2) for p in EVEN}
    old_quartets = {tuple(sorted(row[:-1] for row in old if row[-1] == e))
                    for e in range(5, 65)}
    new_orbits = [{translate(q, p) for p in EVEN} for q in NEW_REPRESENTATIVES]
    new = set.union(*new_orbits)
    require(len(retained) == 24 and retained <= old_quartets,
            "The two retained orbits are lost")
    require([len(orbit) for orbit in new_orbits] == [6, 12, 12, 12] and
            len(new) == 42 and not old_quartets & new, "Wrong replacement orbits")
    return core + sorted(retained) + sorted(new)


def rows_at(groups, n):
    return [row + (e,) for e, group in enumerate(groups[:n], 1) for row in group]


def verify():
    groups = build_groups()
    require(rows_at(groups, 65) == rows_from("s65.csv"), "H65 CSV differs from the printed recipe")
    require(rows_at(groups, 70) == rows_from("s70.csv"), "H70 CSV differs from the printed recipe")
    footprints = [blind(group) for group in groups]
    require(len(set.union(*footprints)) == sum(map(len, footprints)) == 2208,
            "The complete orbits do not pack")
    for q, footprint in zip(groups[4:], footprints[4:]):
        require(all(len({row[i] for row in q}) == 4 for i in range(4)) and
                len(footprint) == 24 and footprint == quartet_blind(q) and
                all(core_compatible(q, triple) for triple in groups[:4]),
                "A quartet fails a core rule or has the wrong footprint")
    results = {}
    for n in range(65, 71):
        rows = rows_at(groups, n)
        full, partial, equal = local_signatures(rows, (*SIZES, n))
        require(len(rows) == 4 * n - 4 and full == 2880 * n,
                "Incorrect size or signature count")
        results[str(n)] = {"rows": len(rows), "full_signatures": full, "partial_vertices": partial,
                           "partial_collision_pairs": equal}
    endpoint = rows_at(groups, 70)
    swapped = [(a, b + 6, d + 10, c + 12, e + 70) for a, b, c, d, e in endpoint]
    mixed = count_signatures(endpoint + swapped, (4, 12, 22, 22, 140))
    require(mixed == 3252480, "Incorrect mixed endpoint")
    return {"status": "PASS", "orders": results, "retained_quartets": 24,
            "new_orbit_sizes": [6, 12, 12, 12], "endpoint_blind_points": 2208,
            "mixed_n140_signatures": mixed}


if __name__ == "__main__":
    print(json.dumps(verify(), indent=2))
