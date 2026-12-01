"""Test fixtures: the smaller knowledge points whose steps dividing fractions takes.

Not course content. Each knowledge point's items are made by the same step functions the
dividing-fractions generator uses, so both name their steps the same way.
"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "lessons"))
from math import gcd
import solution_trace as T
import dividing_fractions as D

def _items(kp, args, run):
    for i, x in enumerate(args, 1):
        with T.item(f"{kp.split('/')[1]}-{i}", kp):
            run(*x)

def build():
    proper = [(n, d) for d in range(2, 10) for n in range(1, d) if gcd(n, d) == 1]
    # Every product of two proper fractions in simplest form with denominators 2..9.
    _items("multiplying-fractions/fraction-by-fraction",
           [(a, b, c, d) for a, b in proper for c, d in proper],
           lambda a, b, c, d: D.mult_and_simplify(a, b, c, d))
    # Every unsimplified fraction n/m with 2 <= m <= 30 and 1 <= n < m, split by whether it simplifies.
    pairs = [(n, m) for m in range(2, 31) for n in range(1, m)]
    _items("simplifying-fractions/by-gcf", [p for p in pairs if gcd(*p) > 1],
           lambda n, m: D._simplify_steps(n, m, 1, 1, True))
    _items("simplifying-fractions/check-simplest", [p for p in pairs if gcd(*p) == 1],
           lambda n, m: D._simplify_steps(n, m, 1, 1, True))
    _items("reciprocals/of-fraction", proper, lambda n, d: D.mark_reciprocal_only())
    _items("whole-numbers-as-fractions/over-one", [(w,) for w in range(2, 13)],
           lambda w: D.mark_over_one())
    _items("mixed-numbers/to-improper", [(m,) for m in D._mix], lambda m: D.mark_to_improper())
    return T.take()
