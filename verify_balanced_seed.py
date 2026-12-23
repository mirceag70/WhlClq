"""Verify the finite column and incidence tables for the balanced seed."""

import json
from itertools import combinations, permutations, product

from verify_tables import count_signatures, local_signatures, require


LABELS = tuple(range(1, 7))
INDICES = tuple(range(4))
ORDERS = tuple(permutations(INDICES))
TRIPLE_COLORS = ((0, 1, 2, 3), (4, 0, 3, 5), (5, 6, 0, 1), (6, 2, 4, 0))
PART_COLUMNS = (
    ("2541", "1425", "4152"),
    ("4152", "5214", "2541"),
    ("6413", "4361", "1634"),
    ("1634", "3146", "6413"),
    ("3265", "2653", "5326"),
    ("5326", "6532", "3265"),
)


def quartet_columns(part, kind):
    alpha, beta, gamma = (tuple(map(int, column)) for column in PART_COLUMNS[part])
    return tuple(gamma if kind == 0 else beta if kind == axis else alpha
                 for axis in (1, 2, 3))


def quartet_rows(columns):
    return [(a + 1, *middle) for a, middle in enumerate(zip(*columns))]


def blind_points(columns):
    b, c, d = columns
    return {(a + 1, b[i], c[j], d[k]) for a, i, j, k in ORDERS}


def triple_rows():
    return [[(a + 1, color, color, color) for a, color in enumerate(colors) if color]
            for colors in TRIPLE_COLORS]


def involutions():
    result = []
    for a in INDICES:
        partners = {}
        for omitted, colors in enumerate(TRIPLE_COLORS):
            if a != omitted:
                first, second = [color for i, color in enumerate(colors) if i != a and color]
                partners[first] = second
                partners[second] = first
        require(len(partners) == 6, "Incomplete pairing after fixing A")
        result.append(partners)
    return result


def verify_column_table():
    partners = involutions()
    stars = [set(colors) - {0} for colors in TRIPLE_COLORS]
    orders = tuple(permutations(LABELS, 4))

    def allows(first, second):
        return all(second[j] != partners[a][first[i]] for a, i, j, _ in ORDERS)

    checked = {}
    for missing in ((1, 2), (3, 6)):
        found = set()
        for b in permutations(tuple(label for label in LABELS if label not in missing)):
            candidates = [c for c in orders if allows(b, c)]
            for c, d in product(candidates, repeat=2):
                if allows(c, d) and all({b[i], c[j], d[k]} != stars[a]
                                        for a, i, j, k in ORDERS):
                    found.add((b, c, d))
        expected = set() if missing == (1, 2) else {
            quartet_columns(part, kind) for part in (0, 1) for kind in range(4)}
        require(found == expected, f"Reduced column table differs for {missing}")
        checked[",".join(map(str, missing))] = len(found)
    return checked


def verify_compatibility():
    domain = tuple(product(range(1, 5), LABELS, LABELS, LABELS))
    core_blind = [{point for point in domain
                   if all(any(a == b for a, b in zip(point, row)) for row in group)}
                  for group in triple_rows()]
    require(all(not a & b for a, b in combinations(core_blind, 2)),
            "The normalized triples are incompatible")
    core_union = set.union(*core_blind)
    parts = []
    for part in range(6):
        footprints = []
        for kind in range(4):
            columns = quartet_columns(part, kind)
            rows = quartet_rows(columns)
            blind = blind_points(columns)
            literal = {point for point in domain
                       if all(any(a == b for a, b in zip(point, row)) for row in rows)}
            require(len(blind) == 24 and blind == literal and not blind & core_union,
                    "Wrong quartet footprint")
            footprints.append(blind)
        require(all(len(a & b) == 8 for a, b in combinations(footprints, 2)),
                "The four quartets in a part have incorrect intersections")
        parts.append(set.union(*footprints))
    require(all(len(part) == 48 for part in parts) and
            all(not a & b for a, b in combinations(parts, 2)),
            "The six parts are not disjoint")
    return [len(part) for part in parts]


def distinguishing_types(first, second):
    result = []
    for part in range(6):
        distinguishing = []
        for kind in range(4):
            rows = quartet_rows(quartet_columns(part, kind))
            signatures = [tuple(all(a != b for a, b in zip(point, row)) for row in rows)
                          for point in (first, second)]
            if signatures[0] != signatures[1]:
                distinguishing.append(kind)
        result.append(distinguishing)
    return result


def verify_types():
    swap = distinguishing_types((4, 3, 6, 5), (4, 6, 3, 5))
    require(swap == [[], [], [1, 2], [1, 2], [1, 2], [1, 2]],
            "Wrong transposition test")
    repeat = distinguishing_types((2, 1, 3, 1), (2, 3, 3, 1))
    require(repeat == [[1, 3], [1], [2, 3], [2, 3], [1, 2], [1]],
            "Wrong multiplicity test")
    final = distinguishing_types((1, 1, 6, 1), (1, 6, 6, 1))
    representatives = ((1, 2, 2, 3, 3, 1), (2, 1, 2, 3, 3, 1))
    require([sum(kind in allowed for kind, allowed in zip(rep, final))
             for rep in representatives] == [0, 1], "Wrong final type exclusions")
    return {"transposition": swap, "multiplicity": repeat,
            "final_representatives": [0, 1]}


def family_rows(kinds, part_order=range(6)):
    classes = triple_rows() + [quartet_rows(quartet_columns(part, kinds[part]))
                               for part in part_order]
    return [row + (e,) for e, group in enumerate(classes, 1) for row in group]


def verify_families():
    total = 0
    for pair in combinations((1, 2, 3), 2):
        for orientations in product((False, True), repeat=3):
            kinds = [kind for reverse in orientations
                     for kind in (pair[::-1] if reverse else pair)]
            rows = family_rows(kinds)
            require(len(rows) == 36 and count_signatures(rows, (4, 6, 6, 6, 10)) == 8640,
                    "A classified six-clique fails to separate")
            total += 1
    require(total == 24, "Incorrect number of classified families")
    printed = family_rows((1, 3, 1, 3, 1, 3), (0, 3, 4, 1, 2, 5))
    full, partial, equal_pairs = local_signatures(printed, (4, 6, 6, 6, 10))
    require((full, partial) == (8640, 15092), "Wrong witness counts")
    return {"separating_families": total, "signatures_checked": total * full,
            "printed_partial_vertices": partial, "printed_collision_pairs": equal_pairs}


def verify():
    return {"status": "PASS", "column_table": verify_column_table(),
            "part_footprints": verify_compatibility(),
            "distinguishing_types": verify_types(), "families": verify_families()}


if __name__ == "__main__":
    print(json.dumps(verify(), indent=2))
