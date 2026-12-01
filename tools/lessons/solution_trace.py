"""Solution traces: the steps an item's worked solution takes, in order.

A generator wraps each item in `item(...)`, and its step functions call `op(name)` for each step
as they write the solution text, so the trace and the text cannot disagree. Outside `item(...)`
`op` does nothing, so the same step functions also write the examples. Traces hold steps only;
which other knowledge points a solution runs is found by tools/encompass/weights.py, not written
by the author. Format: docs/problems/K1-representation.md, "Proposal".
"""
from contextlib import contextmanager

_open = []       # the item being traced, if any
_done = []       # finished items: {"item": id, "kp": "topic/kp", "steps": [names]}

@contextmanager
def item(iid, kp):
    rec = {"item": iid, "kp": kp, "steps": []}
    _open.append(rec)
    try:
        yield
    finally:
        _open.pop()
        _done.append(rec)

def op(name):
    if _open:
        _open[-1]["steps"].append(name)

def take():
    """Return and clear the traces recorded so far."""
    out = list(_done)
    _done.clear()
    return out
