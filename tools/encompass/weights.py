"""Encompassing weights computed from solution traces (proof of concept).

    python3 tools/encompass/weights.py

A trace is the list of steps an item's worked solution takes. A knowledge point's procedure is the
set of step lists its own items produce. An item of b runs knowledge point a when one of a's step
lists appears in the item's steps as an unbroken run. Nobody writes these links; they are found.

Prints
  1. P(a | b): the share of b's items that run a,
  2. w(A, B) for topics: the probability that a random item of B runs a random item of A
     (The Math Academy Way, p. 367), a random item being a uniformly chosen knowledge point and
     then a uniformly chosen item of it,
  3. notes on knowledge points of an encompassed topic that B's items never run.
Definitions: docs/problems/K1-representation.md and K5-encompassing.md, "Proposal".
"""
import os, subprocess, sys, json
from collections import defaultdict
from itertools import product

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

def topic(kp):
    return kp.split("/")[0]

def runs(steps, procedure):
    """True when `procedure` appears in `steps` as an unbroken run."""
    n = len(procedure)
    return any(tuple(steps[i:i + n]) == procedure for i in range(len(steps) - n + 1))

def load():
    import fixtures
    lessons = os.path.join(HERE, "..", "lessons")
    div = json.loads(subprocess.run([sys.executable, "dividing_fractions.py", "--traces"],
                                    cwd=lessons, capture_output=True, text=True, check=True).stdout)
    items = defaultdict(list)                     # kp -> step lists of its items
    for r in fixtures.build() + div:
        assert r["steps"], f"{r['kp']} item {r['item']} has an empty trace"
        items[r["kp"]].append(tuple(r["steps"]))
    return items

def compute(items):
    procedures = {kp: set(ts) for kp, ts in items.items()}
    kps_of = defaultdict(list)
    for kp in sorted(items):
        kps_of[topic(kp)].append(kp)

    def p(b, a):
        return sum(any(runs(t, pr) for pr in procedures[a]) for t in items[b]) / len(items[b])

    P = {(a, b): p(b, a) for a in items for b in items if a != b}
    W = {}
    for A, B in product(kps_of, kps_of):
        if A != B:
            pairs = list(product(kps_of[A], kps_of[B]))
            W[(A, B)] = sum(P[pair] for pair in pairs) / len(pairs)
    return P, W, kps_of

def main():
    items = load()
    P, W, kps_of = compute(items)
    print("Items per knowledge point:", ", ".join(f"{k} {len(v)}" for k, v in sorted(items.items())))

    B = "dividing-fractions"
    print(f"\n1. P(a | b): share of b's items that run a, for b in {B}")
    print(f"   {'a':45}" + "".join(f"{b.split('/')[1]:>22}" for b in kps_of[B]))
    for a in sorted(items):
        print(f"   {a:45}" + "".join(f"{P[(a, b)]:22.3f}" if a != b else f"{'-':>22}" for b in kps_of[B]))

    print("\n2. Topic weights w(A, B), every nonzero pair")
    for (A, Bt), v in sorted(W.items()):
        if v > 0:
            print(f"   {A + ' in ' + Bt:62}{v:6.3f}")

    print("\n3. Knowledge points of an encompassed topic that the encompassing topic never runs")
    for (A, Bt), v in sorted(W.items()):
        if v > 0:
            for a in kps_of[A]:
                if all(P[(a, b)] == 0 for b in kps_of[Bt]):
                    print(f"   {Bt} runs {A} but never {a}")

if __name__ == "__main__":
    main()
