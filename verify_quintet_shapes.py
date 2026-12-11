"""Reproduce the finite ABC footprint classification in Appendix F.1."""

import json
from itertools import permutations, product
from math import prod

from verify_tables import require


ALPHABETS = (4, 6, 10)
ROWS = 5


def partitions(alphabet_size):
    """Generate equality patterns, numbering blocks by first occurrence."""
    def extend(prefix, used):
        if len(prefix) == ROWS:
            yield prefix
            return
        for value in range(min(used + 1, alphabet_size)):
            yield from extend((*prefix, value), max(used, value + 1))

    return list(extend((0,), 1))


def masks(column, alphabet_size):
    return [sum(1 << row for row, value in enumerate(column) if value == symbol)
            for symbol in range(alphabet_size)]


def relabel(column):
    labels = {}
    return tuple(labels.setdefault(value, len(labels)) for value in column)


def orbit(columns):
    return {
        tuple(relabel(column[row] for row in order) for column in columns)
        for order in permutations(range(ROWS))
    }


def verify_quintet_shapes():
    cases = [[(column, masks(column, size)) for column in partitions(size)]
             for size in ALPHABETS]
    counts = tuple(map(len, cases))
    require(counts == (51, 52, 52), "Wrong numbers of coordinate partitions")

    without_prefix = set()
    with_prefix = set()
    eleven_without_prefix = 0
    for a, a_masks in cases[0]:
        for b, b_masks in cases[1]:
            ab_masks = [ma | mb for ma, mb in product(a_masks, b_masks)]
            for c, c_masks in cases[2]:
                footprint_size = complete_prefixes = 0
                for mab in ab_masks:
                    for mc in c_masks:
                        matched = (mab | mc).bit_count()
                        footprint_size += matched >= 4
                        complete_prefixes += matched == ROWS
                if footprint_size == 10:
                    (with_prefix if complete_prefixes else without_prefix).add((a, b, c))
                if footprint_size == 11 and not complete_prefixes:
                    eleven_without_prefix += 1

    type_x = orbit(((0, 0, 1, 2, 3), (0, 1, 0, 2, 3), (0, 1, 2, 3, 4)))
    type_y = {(a, c, b) for a, b, c in type_x}
    complete_type = orbit(((0, 0, 1, 2, 3), (0, 1, 2, 3, 4), (0, 1, 2, 2, 3)))
    require(len(type_x) == len(type_y) == 60 and not type_x & type_y
            and without_prefix == type_x | type_y, "Incomplete or different X/Y classification")
    require(len(complete_type) == 30 and with_prefix == complete_type,
            "Incomplete or different complete-prefix classification")
    require(eleven_without_prefix == 0, "A footprint of eleven lacks a complete prefix")
    return {
        "labelled_equality_patterns": prod(counts),
        "prefixes_per_pattern": prod(ALPHABETS),
        "footprint_ten_without_complete_prefix": len(without_prefix),
        "type_X": len(type_x),
        "type_Y": len(type_y),
        "footprint_ten_with_complete_prefix": len(with_prefix),
        "footprint_eleven_without_complete_prefix": eleven_without_prefix,
    }


if __name__ == "__main__":
    print(json.dumps(verify_quintet_shapes(), indent=2))
