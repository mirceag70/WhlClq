"""Audit the C.1 catalogue and the cell-weight test of section 4.1.
Python 3.10+ standard library. All certificate comparisons use integers.
"""
from collections import Counter
from itertools import permutations, product, combinations
import csv
import json
from pathlib import Path

DATA = Path(__file__).resolve().parent / "data"
A = range(4)
B_MAPS = tuple(permutations(range(6), 4))
ORDERS = tuple(permutations(A, 3))
OFF = (1, 2, 3, 4, 6, 7, 8, 9, 11)
MARKS = (0, 5, 10)
ORDER = OFF + MARKS
GROUP_PAIRS = tuple(combinations(range(3), 2))


def need(condition, reason):
    if not condition:
        raise ValueError(reason)


def footprint(b, c):
    """In an injective quartet a footprint point chooses three different rows."""
    return tuple(60*a + 10*b[r] + c[s] for a, r, s in ORDERS)


def literal(b, c):
    return {60*a+10*x+y for a, x, y in product(A, range(6), range(10))
            if sum(r != a and b[r] != x and c[r] != y for r in A) <= 1}


def canonical(values):
    symbols = {}
    return ''.join(str(symbols.setdefault(v, len(symbols))) for v in values)


def valid_b():
    """Fix the first B map, then quotient the interchange of its two unused labels."""
    groups = [[x for x in OFF if x//4 in (i, j)] for i, j in GROUP_PAIRS]
    remaining = [[x for x in pair if x % 4 != a] for pair in groups for a in A]
    raw = 0
    for p, q in product(B_MAPS, repeat=2):
        b = (0, 1, 2, 3) + p + q
        # A removes up to two rows. B removes at most two, by injectivity.
        if any(len({b[x] for x in t}) < 4 for t in remaining if len(t) == 4):
            continue
        raw += 1
        if b.index(4) < b.index(5):
            yield b, remaining
    need(raw == 432, 'B count')


def catalogue():
    keys = set()
    b_count = 0
    for b, remaining in valid_b():
        b_count += 1
        forbidden = [set(range((j//4)*4, (j//4)*4+4)) - {j} for j in range(12)]
        for t in remaining:
            for v in range(6):
                left = [j for j in t if b[j] != v]
                need(len(left) >= 3, 'AB cap')
                if len(left) == 3:
                    for j in left:
                        forbidden[j].update(k for k in left if k != j)
        c = [-1]*12
        def visit(at, used):
            if at == 12:
                cover = set()
                for r in (0, 4, 8):
                    fp = footprint(b[r:r+4], c[r:r+4])
                    if not cover.isdisjoint(fp):
                        return
                    cover.update(fp)
                keys.add((canonical(b), canonical(c)))
                return
            j = ORDER[at]
            blocked = {c[k] for k in forbidden[j]}
            for v in range(min(used+1, 10)):
                if v not in blocked:
                    c[j] = v
                    visit(at+1, max(used, v+1))
                    c[j] = -1
        visit(0, 0)
    need(b_count == 216 and len(keys) == 1336, 'normalized catalogue')
    return keys


def extensions(taken):
    """Order by B then C, lexicographically, using zero-based labels."""
    # For B at row r and C at row s, only the two other A planes matter.
    plane = [[sum(1 << y for y in range(10) if 60*a+10*x+y not in taken)
              for x in range(6)] for a in A]
    allowed = [[[1023]*6 for _ in A] for _ in A]
    for r, s in permutations(A, 2):
        i, j = (a for a in A if a not in (r,s))
        allowed[r][s] = [left & right for left, right in zip(plane[i], plane[j])]
    labels = [tuple(y for y in range(10) if m & (1<<y)) for m in range(1024)]
    for b in B_MAPS:
        v, w, x, y = [labels[allowed[0][j][b[0]] & allowed[1][j][b[1]]
                             & allowed[2][j][b[2]] & allowed[3][j][b[3]]] for j in A]
        if not (v and w and x and y):
            continue
        for c in product(v, w, x, y):
            if len(set(c)) == 4:
                yield footprint(b, c)


def graph_counts(fps):
    # Store only edges i -> j with i < j. Each clique is counted once.
    incident = [0]*240
    for j, fp in enumerate(fps):
        flag = 1 << j
        for p in fp:
            incident[p] |= flag
    later = (1 << len(fps))-1
    adj = []
    for i, fp in enumerate(fps):
        later ^= 1 << i
        blocked = 0
        for p in fp:
            blocked |= incident[p]
        adj.append(later & ~blocked)
    edges = triangles = 0
    for neighbors in adj:
        edges += neighbors.bit_count()
        rest = neighbors
        while rest:
            bit = rest & -rest
            rest -= bit
            both = rest & adj[bit.bit_length()-1]
            triangles += both.bit_count()
            while both:
                bit = both & -both
                both -= bit
                need(not (adj[bit.bit_length()-1] & both), 'K4 found')
    return edges, triangles


def check_weights(record, fps, taken):
    d = record['den']
    need(type(d) is int and d > 0, 'denominator')
    kind, = (s for s in ('packing', 'cover') if s in record)
    weights = record[kind]
    need(all(type(i) is int and type(w) is int and w > 0 for i, w in weights), 'weights')
    need(len(dict(weights)) == len(weights), 'duplicate index')
    total = sum(w for _, w in weights)
    if kind == 'packing':
        load = [0]*240
        for i, w in weights:
            need(0 <= i < len(fps), 'candidate index')
            for p in fps[i]:
                load[p] += w
        need(max(load) <= d and total >= 4*d, 'invalid packing')
    else:
        costs = [0]*240
        for p, w in weights:
            need(0 <= p < 240 and p not in taken, 'cell index')
            costs[p] = w
        need(total < 4*d and all(sum(costs[p] for p in fp) >= d for fp in fps),
             'invalid cover')
    return kind


def verify_cell_weights():
    keys = catalogue()
    stats = Counter()
    saved_catalogue = DATA / "three_mark_catalogue.csv"
    certificates = DATA / "w8_cell_weight_certificates.jsonl"
    with saved_catalogue.open(newline="", encoding="utf-8-sig") as file:
        models = list(csv.DictReader(file))
    with certificates.open(encoding="ascii") as file:
        for i, (line, model) in enumerate(zip(file, models, strict=True), 1):
            row = json.loads(line)
            b = tuple(map(int, row["B"]))
            c = tuple(map(int, row["C"]))
            published_b = tuple(int(model[f"b{j}"]) for j in range(12))
            published_c = tuple(int(model[f"c{j}"]) for j in range(12))
            need(row["id"] == i == int(model["id"]), f"Catalogue id at {i}")
            need(b == published_b and c == published_c, f"Catalogue coordinates at {i}")
            need(row["n"] == int(model["candidates"]) and row["edges"] == int(model["edges"])
                 and int(model["k4"]) == 0, f"Catalogue counts at {i}")
            keys.remove((canonical(b), canonical(c)))
            taken = set()
            for r in (0, 4, 8):
                x, y = b[r:r+4], c[r:r+4]
                fp = literal(x, y)
                need(fp == set(footprint(x, y)) and taken.isdisjoint(fp), 'core')
                taken.update(fp)
            fps = list(extensions(taken))
            edges, triangles = graph_counts(fps)
            need(len(fps)==row['n'] and edges==row['edges'], f'graph mismatch at {i}')
            stats[check_weights(row, fps, taken)] += 1
            stats.update(candidates=len(fps), edges=edges, triangles=triangles)
    need(not keys, 'omitted core')
    need(stats == Counter(candidates=590436, edges=5280750, triangles=142358,
                          packing=1312, cover=24), 'wrong totals')
    return {"status": "PASS", "cores": len(models), "four_cliques": 0, **stats}


def main():
    print(json.dumps(verify_cell_weights(), indent=2, sort_keys=True))


if __name__ == '__main__':
    main()
