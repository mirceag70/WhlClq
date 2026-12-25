"""Verify the orbit extension and the quintet partition for H_n."""

import json
from itertools import combinations, permutations, product

from verify_tables import count_signatures, local_signatures, require, rows_from


SIZES = (4, 6, 10, 12)
DOMAIN = tuple(product(*(range(1, size + 1) for size in SIZES)))
ASSIGNMENTS = tuple(permutations(range(4)))
EDGES = tuple(combinations(range(4), 2))
PAIRS = tuple(permutations(range(4), 2))
EVEN = tuple(p for p in ASSIGNMENTS
             if sum(u > v for u, v in combinations(p, 2)) % 2 == 0)
PROTOTYPES = (
    ((1, 1, 5, 5), (2, 2, 7, 9), (3, 4, 2, 6), (4, 3, 4, 11)),
    ((1, 4, 7, 7), (2, 2, 8, 2), (3, 3, 1, 1), (4, 1, 3, 10)),
    ((1, 1, 1, 11), (2, 3, 10, 6), (3, 2, 4, 7), (4, 4, 9, 3)),
    ((1, 4, 9, 8), (2, 2, 7, 2), (3, 5, 8, 1), (4, 1, 10, 6)),
)


def translate(q, permutation):
    def edge_image(label):
        x, y = EDGES[label - 1]
        return EDGES.index(tuple(sorted((permutation[x], permutation[y])))) + 1

    def row_image(a, b, c, d):
        x, y = PAIRS[d - 1]
        c_image = edge_image(c) if c <= 6 else permutation[c - 7] + 7
        return permutation[a - 1] + 1, edge_image(b), c_image, \
            PAIRS.index((permutation[x], permutation[y])) + 1

    return tuple(sorted(row_image(*row) for row in q))


def blind(group):
    return {point for point in DOMAIN
            if all(any(a == b for a, b in zip(point, row)) for row in group)}


def quartet_blind(q):
    return {tuple(q[i][axis] for axis, i in enumerate(order)) for order in ASSIGNMENTS}


def core_compatible(q, triple):
    omitted = (set(range(1, 5)) - {row[0] for row in triple}).pop()
    matches = [(r[0], axis, t[0]) for r in q for t in triple
               for axis in (1, 2, 3) if r[axis] == t[axis]]
    for (i, x, p), (j, y, s) in combinations(matches, 2):
        if i != j and x != y and p != s and 10 - omitted - p - s not in (i, j):
            return False
    for hits in combinations((m for m in matches if m[0] != omitted), 3):
        if all(len({hit[axis] for hit in hits}) == 3 for axis in range(3)):
            return False
    return True


def verify_orbits():
    rows = rows_from("t64.csv")
    require(len(rows) == len(set(rows)) == 252, "Unexpected T64 rows")
    classes = [tuple(sorted(row[:-1] for row in rows if row[-1] == e))
               for e in range(1, 65)]
    require(sorted(row for row in rows if row[-1] <= 16) == sorted(rows_from("t16.csv")),
            "T64 changes the old classes")
    old_classes, new_classes = classes[:16], classes[16:]
    orbits = [{translate(q, p) for p in EVEN} for q in PROTOTYPES]
    require([len(orbit) for orbit in orbits] == [12] * 4 and
            len(set.union(*orbits)) == 48 and set(new_classes) == set.union(*orbits),
            "Representatives differ from the supplied data")
    footprints = [blind(group) for group in classes]
    union = set.union(*footprints)
    require(sum(map(len, footprints)) == len(union) == 2064, "Overlapping footprints")
    for q, footprint in zip(classes[4:], footprints[4:]):
        require(all(len({r[axis] for r in q}) == 4 for axis in range(4)) and
                quartet_blind(q) == footprint, "Wrong quartet or footprint")
        for triple, core in zip(classes[:4], footprints[:4]):
            require(core_compatible(q, triple) == (not footprint & core),
                    "Core rule mismatch")
    signatures = {n: count_signatures([r for r in rows if r[-1] <= n], (*SIZES, n))
                  for n in range(16, 65)}
    full, partial, equal = local_signatures(rows, (*SIZES, 64))
    swapped = [(a, b + 6, d + 10, c + 12, e + 64) for a, b, c, d, e in rows]
    mixed = count_signatures(rows + swapped, (4, 12, 22, 22, 128))
    return classes, footprints, {"classes": len(classes), "blind_points": len(union),
                                  "prefix_signatures": signatures,
                                  "endpoint_signatures": full, "partial_vertices": partial,
                                  "partial_collision_pairs": equal,
                                  "mixed_n128_signatures": mixed}


def distinct_assignments(domains, chosen=(), used=0):
    if not domains:
        yield chosen
        return
    options = domains[0] & ~used
    while options:
        bit = options & -options
        options ^= bit
        yield from distinct_assignments(domains[1:], chosen + (bit.bit_length(),), used | bit)


def quartet_extensions(occupied):
    full = (1 << SIZES[-1]) - 1
    allowed = [[[full for _ in range(11)] for _ in range(7)] for _ in range(4)]
    for a, b, c, d in occupied:
        allowed[a - 1][b][c] &= ~(1 << (d - 1))
    c_orders = tuple(permutations(range(1, 11), 4))
    for b in permutations(range(1, 7), 4):
        for c in c_orders:
            ds = [full] * 4
            for a, i, j, k in ASSIGNMENTS:
                ds[k] &= allowed[a][b[i]][c[j]]
                if ds[k] == 0:
                    break
            else:
                for d in distinct_assignments(ds):
                    yield tuple(zip(range(1, 5), b, c, d))


def replacement_triples(original, occupied):
    ab = [r[:2] for r in original]
    constraints = []
    for a, b, c, d in occupied:
        missed = tuple(i for i, (x, y) in enumerate(ab) if x != a and y != b)
        if len(missed) <= 2:
            constraints.append((missed, c, 1 << (d - 1)))
    full = (1 << SIZES[-1]) - 1
    for c in permutations(range(1, 11), 3):
        ds = [full] * 3
        for missed, value, bit in constraints:
            absent = [i for i in missed if c[i] != value]
            if not absent:
                break
            if len(absent) == 1:
                row = absent[0]
                ds[row] &= ~bit
                if ds[row] == 0:
                    break
        else:
            for d in distinct_assignments(ds):
                yield tuple((*pair, x, y) for pair, x, y in zip(ab, c, d))


def cycles_4_by_6(left, right):
    """Partition K4,6 by assigning each triangle edge to its matching pair."""
    for omitted in left:
        triangle = tuple(x for x in left if x != omitted)
        matching = {}
        for missing in triangle:
            edge = tuple(x for x in triangle if x != missing)
            opposite = tuple(x for x in left if x not in edge)
            matching_index = left.index(edge[1] if edge[0] == left[0] else opposite[1]) - 1
            matching[missing] = right[2 * matching_index + opposite.index(omitted)]
        yield tuple(matching.items())


def cycle_blocks():
    # Each matching pairs the missing C,D edges of a 6-cycle.
    blocks = []
    for d in (tuple(range(1, 7)), tuple(range(7, 13))):
        blocks.append(list(cycles_4_by_6(tuple(range(1, 5)), d)))
    for start in (1, 5, 9):
        transposed = cycles_4_by_6(tuple(range(start, start + 4)), tuple(range(5, 11)))
        blocks.append([tuple(sorted((c, d) for d, c in matching)) for matching in transposed])
    return blocks


def quintet(root, matching, b_labels, shift):
    triple = [((root + i) % 4 + 1, b_labels[(i + shift) % 3], c, d)
              for i, (c, d) in enumerate(matching)]
    spare = [sorted(set(range(1, SIZES[j] + 1)) - {r[j] for r in triple})[:2]
             for j in (1, 2, 3)]
    return tuple(triple) + tuple((root, *r) for r in zip(*spare))


def relabel_block(block, target):
    maps = []
    for axis in (0, 1):
        labels = {edge[axis] for matching in block for edge in matching}
        image = dict(zip((edge[axis] for edge in block[0]),
                         (edge[axis] for edge in target)))
        image.update(zip(sorted(labels - image.keys()), sorted(labels - set(image.values()))))
        maps.append(image)
    return [tuple((maps[0][c], maps[1][d]) for c, d in matching) for matching in block]


def packed_classes(replacements=0):
    blocks = cycle_blocks()
    quartets = {
        0: tuple((a, a, a, a) for a in range(1, 5)),
        4: tuple((a, a, a + 4, a + 8) for a in range(1, 5)),
    }
    selected = dict(list(quartets.items())[:replacements])
    classes = []
    optional = []
    for root, index in product(range(1, 5), range(len(blocks))):
        block = blocks[index]
        b_blocks = ((1, 2, 3), (4, 5, 6))
        if index in selected:
            target_rows = [row for row in selected[index] if row[0] != root]
            block = relabel_block(block, tuple(row[2:] for row in target_rows))
            first = tuple(row[1] for row in target_rows)
            b_blocks = (first, tuple(sorted(set(range(1, 7)) - set(first))))
        for i, matching in enumerate(block):
            for b, shift in product(range(2), range(3)):
                if index in selected and (i, b, shift) == (0, 0, 0):
                    continue
                group = quintet(root, matching, b_blocks[b], shift)
                if index in quartets:
                    optional.append(len(classes))
                classes.append(group)
    classes.extend(selected.values())
    return classes, optional


def verify_tail():
    groups, _ = packed_classes()
    missing_edges = {edge for block in cycle_blocks() for matching in block for edge in matching}
    rows = [r + (e,) for e, group in enumerate(groups, 1) for r in group]
    require(len(rows) == len(set(rows)) == 2400 and len(groups) == 480, "Wrong tail size")
    require(all(sum(c == x for x, _ in missing_edges) >= 2 for c in range(1, 11)) and
            all(sum(d == y for _, y in missing_edges) >= 2 for d in range(1, 13)),
            "A coordinate symbol has degree below two in the missing edges")
    require({(a, b, c, d) for a, b in product(range(1, 5), range(1, 7))
             for c, d in missing_edges} <= {row[:-1] for row in rows},
            "Incomplete missing-edge projection")
    union = set()
    for group in groups:
        footprint = blind(group)
        require(len(footprint) == 6 and not union & footprint, "Wrong quintet footprint")
        union.update(footprint)
    require(len(union) == len(DOMAIN), "Quintets do not partition F")
    return {"classes": len(groups), "rows": len(rows),
            "covered_points": len(union), "missing_edges": len(missing_edges),
            "two_root_signatures": count_signatures(
                [r for r in rows if r[-1] <= 240], (*SIZES, 240)),
            "full_signatures": count_signatures(rows, (*SIZES, 480))}


def verify_before_tail():
    results = {}
    for replacements in range(3):
        groups, optional = packed_classes(replacements)
        used = set()
        for group in groups:
            footprint = blind(group)
            require(len(footprint) == (24 if len(group) == 4 else 6) and
                    not used & footprint, "A local replacement overlaps a different class")
            used.update(footprint)
        require(len(used) == len(DOMAIN), "A replacement loses part of the partition")
        for dropped in range(3):
            if replacements == dropped == 0:
                continue
            kept = [group for i, group in enumerate(groups) if i not in optional[:dropped]]
            n = len(kept)
            rows = [row + (e,) for e, group in enumerate(kept, 1) for row in group]
            require(n == 480 - 3 * replacements - dropped and
                    len(rows) == 5 * n - (480 - n) // 3, "Wrong near-tail size")
            results[str(n)] = {"rows": len(rows),
                               "signatures": count_signatures(rows, (*SIZES, n))}
    return results


def verify():
    classes, footprints, report = verify_orbits()
    require(not any(quartet_extensions(set.union(*footprints))), "T64 has a quartet extension")
    replacements = []
    for i, group in enumerate(classes[:4]):
        surviving = list(replacement_triples(group, set.union(*(footprints[:i] + footprints[i+1:]))))
        require(surviving == [group], f"Unexpected replacement triple at class {i + 1}")
        replacements.append(len(surviving))
    return {"status": "PASS", "orbit_extension": report,
            "fixed_set_terminality": {"quartet_extensions": 0, "replacement_triples": replacements},
            "exact_tail": verify_tail(), "before_tail": verify_before_tail()}


if __name__ == "__main__":
    print(json.dumps(verify(), indent=2))
