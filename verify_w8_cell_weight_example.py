"""Small obstruction to the strict cell-weight test, entirely by direct counting."""
from collections import Counter
from itertools import product, combinations

# The first three pairs are core 75 in WhlClq. Read each word in A order 0,1,2,3.
words = [
    ('3012', '8012'), ('3024', '3845'), ('4503', '6780'),
    ('0514', '5927'), ('1452', '2461'), ('1532', '9273'), ('2315', '3594'),
    ('2413', '9106'), ('4051', '0596'), ('5241', '5147'), ('5420', '4932')
]
rows = [list(zip(range(4), map(int,b), map(int,c))) for b,c in words]
grid = list(product(range(4), range(6), range(10)))


def need(test):
    if not test:
        raise ValueError('Certificate rejected')


def left(group, z):
    a,b,c = z
    return sum(i!=a and j!=b and k!=c for i,j,k in group)


for group in rows:
    for axis, n in zip(zip(*group), (4,6,10)):
        need(len(set(axis)) == 4 and all(0 <= v < n for v in axis))
off = [[r for r in rows[i] if r[0] != i] for i in range(3)]
for u,v in combinations(off, 2):
    need(min(left(u+v,z) for z in grid) >= 2)
fp = [{z for z in grid if left(group,z) <= 1} for group in rows]
need(all(len(f) == 24 for f in fp))
core = set.union(*fp[:3])
need(len(core)==72 and all(core.isdisjoint(f) for f in fp[3:]))
depths = Counter(sum(z in f for f in fp[3:]) for z in set(grid)-core)
need(depths == {0:30, 1:84, 2:54})
print('PASS. Available cells by depth', dict(depths))
print('8 footprints with depth at most 2 force total weight at least 8/2 = 4.')
