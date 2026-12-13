"""Verify the explicit W(7) decision tree using the CRT and the stride-two test."""

import argparse
from collections import Counter
from hashlib import sha256
from itertools import product
import json
from math import gcd
from pathlib import Path


ROOT = Path(__file__).resolve().parent
CERTIFICATE = ROOT / "data/adaptive/tree28.txt"
PRIMES = (3, 5, 7, 11, 13, 17)
PERIOD = 510510
DEPTH_LIMIT = 28


def verify_adaptive_w7(path=CERTIFICATE):
    words = list(product(*(range(1, p) for p in PRIMES)))
    size = len(words)
    units = [r for r in range(1, PERIOD, 2) if gcd(r, PERIOD) == 1]
    probes = {tuple(r % p for p in PRIMES): r for r in units}
    secrets = {tuple(-2 * r % p for p in PRIMES): r for r in units}
    if len(units) != size or probes.keys() != secrets.keys() or len(probes) != size:
        raise ValueError("The residue and step maps must be bijections")
    probe_by_label = [probes[word] for word in words]
    step_by_label = [secrets[word] for word in words]

    raw = path.read_bytes()
    tree = [int(token) for token in raw.split()]
    if len(tree) != 2 * size - 1:
        raise ValueError("Expected one leaf per step and a full binary tree")

    leaf_depths = Counter()
    comparisons = 0

    def visit(node, states, depth):
        nonlocal comparisons
        if node >= len(tree) or not states or depth > DEPTH_LIMIT:
            raise ValueError(f"Invalid subtree at node {node}")
        label = tree[node]
        if label < 0:
            if len(states) != 1 or states[0] != -1 - label:
                raise ValueError(f"Incorrect leaf at node {node}")
            leaf_depths[depth] += 1
            return node + 1
        if label >= size:
            raise ValueError(f"Invalid query label at node {node}")

        children = ([], [])
        q_word = words[label]
        q = probe_by_label[label]
        for state in states:
            answer = gcd(q + 2 * step_by_label[state], PERIOD) == 1
            if answer != all(v != w for v, w in zip(q_word, words[state])):
                raise ValueError(f"Graph and wheel responses differ at node {node}")
            children[answer].append(state)
        comparisons += len(states)
        after_zero = visit(node + 1, children[0], depth + 1)
        return visit(after_zero, children[1], depth + 1)

    if visit(0, list(range(size)), 0) != len(tree):
        raise ValueError("Trailing entries after the tree")
    return {
        "status": "PASS",
        "sha256": sha256(raw).hexdigest(),
        "states": size,
        "nodes": len(tree),
        "maximum_depth": max(leaf_depths),
        "depth_counts": dict(sorted(leaf_depths.items())),
        "arithmetic_comparisons": comparisons,
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tree", type=Path, nargs="?", default=CERTIFICATE)
    args = parser.parse_args()
    print(json.dumps(verify_adaptive_w7(args.tree), indent=2))
