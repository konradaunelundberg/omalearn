"""Generate the dividing-fractions topic from fixed templates (lesson-style rules)."""
from fractions import Fraction as F
from math import gcd
import sys
import solution_trace as T  # tools/lessons/solution_trace.py

TOPIC = "dividing-fractions"

def tex(f):
    f = F(f)
    if f.denominator == 1:
        return str(f.numerator)
    s = "-" if f < 0 else ""
    return rf"{s}\frac{{{abs(f.numerator)}}}{{{f.denominator}}}"

def plain(f):
    f = F(f)
    return str(f.numerator) if f.denominator == 1 else f"{f.numerator}/{f.denominator}"

def frac(n, d):  # unsimplified tex fraction
    return rf"\frac{{{n}}}{{{d}}}"

def mixed(w, n, d):
    return rf"{w}\frac{{{n}}}{{{d}}}"

def quote(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

# ---------- the one explanation script, shared by intro, examples and every item ----------

def mark_reciprocal_only():
    T.op("swap-numerator-denominator")

def mark_reciprocal():
    """The step "replace the division by multiplication by the reciprocal"."""
    mark_reciprocal_only()
    T.op("division-to-multiplication")

def mark_over_one():
    T.op("write-over-one")

def mark_to_improper():
    T.op("mixed-to-improper")

def steps_kp1(a, b, c, d):
    """a/b ÷ c/d."""
    out = []
    mark_reciprocal()
    out.append(("Replace the division by multiplication by the reciprocal",
        f"First, we replace the division by multiplication by the reciprocal of ${frac(c,d)}$, which is ${frac(d,c)}$:\n\n"
        f"$$\n{frac(a,b)} \\div {frac(c,d)} = {frac(a,b)} \\times {frac(d,c)}.\n$$"))
    out += mult_and_simplify(a, b, d, c)
    return out

def steps_kp2(w, c, d):
    """w ÷ c/d."""
    out = []
    mark_over_one()
    mark_reciprocal()
    out.append(("Write the whole number as a fraction",
        f"First, we write the whole number ${w}$ as a fraction with denominator $1$:\n\n"
        f"$$\n{w} = {frac(w,1)}.\n$$"))
    out.append(("Replace the division by multiplication by the reciprocal",
        f"Now, we replace the division by multiplication by the reciprocal of ${frac(c,d)}$, which is ${frac(d,c)}$:\n\n"
        f"$$\n{frac(w,1)} \\div {frac(c,d)} = {frac(w,1)} \\times {frac(d,c)}.\n$$"))
    out += mult_and_simplify(w, 1, d, c, first=False)
    return out

def steps_kp3(m1, m2):
    """mixed ÷ mixed; m = (whole, num, den)."""
    (w1, n1, d1), (w2, n2, d2) = m1, m2
    a, b = w1 * d1 + n1, d1
    c, d = w2 * d2 + n2, d2
    out = []
    for _ in (m1, m2):
        mark_to_improper()
    mark_reciprocal()
    out.append(("Write each mixed number as an improper fraction",
        "First, we write each mixed number as an improper fraction:\n\n"
        f"$$\n\\begin{{aligned}}\n{mixed(w1,n1,d1)} &= \\frac{{{w1} \\times {d1} + {n1}}}{{{d1}}} = {frac(a,b)},\\\\\n"
        f"{mixed(w2,n2,d2)} &= \\frac{{{w2} \\times {d2} + {n2}}}{{{d2}}} = {frac(c,d)}.\n\\end{{aligned}}\n$$"))
    out.append(("Replace the division by multiplication by the reciprocal",
        f"Now, we replace the division by multiplication by the reciprocal of ${frac(c,d)}$, which is ${frac(d,c)}$:\n\n"
        f"$$\n{frac(a,b)} \\div {frac(c,d)} = {frac(a,b)} \\times {frac(d,c)}.\n$$"))
    out += mult_and_simplify(a, b, d, c, first=False)
    return out

def mult_and_simplify(a, b, c, d, first=True):
    """(a/b) × (c/d) → product → simplest form."""
    T.op("multiply-across")
    return _simplify_steps(a, b, c, d, first)

def _simplify_steps(a, b, c, d, first):
    n, m = a * c, b * d
    out = [("Multiply the numerators and the denominators",
        f"{'Then' if not first else 'Now'}, we multiply the numerators and multiply the denominators:\n\n"
        f"$$\n{frac(a,b)} \\times {frac(c,d)} = \\frac{{{a} \\times {c}}}{{{b} \\times {d}}} = {frac(n,m)}.\n$$")]
    if not first:
        out[0] = (out[0][0], out[0][1].replace("Then, we", "Then, we", 1))
    g = gcd(n, m)
    r = F(n, m)
    if g > 1:
        tail = (f"Finally, we simplify the fraction by dividing the numerator and the denominator by their greatest common factor, ${g}$:\n\n"
                f"$$\n{frac(n,m)} = \\frac{{{n} \\div {g}}}{{{m} \\div {g}}} = {tex(r)}.\n$$")
        out.append(("Simplify the fraction", tail))
        T.op("find-gcf")
        T.op("divide-by-gcf")
    else:
        T.op("find-gcf")
        T.op("confirm-gcf-is-one")
        out.append(("Check that the fraction is in simplest form",
            f"Finally, we check the result: ${n}$ and ${m}$ have no common factor other than $1$, so ${frac(n,m)}$ is already in simplest form."))
    return out

def conclude(expr, ans):
    return f"Therefore, ${expr} = {tex(ans)}$."

# ---------- distractors: each encodes one named mistake ----------

def distractors_div(a, b, c, d, ans, first=()):
    """Mistakes for a/b ÷ c/d. `first` holds mistakes specific to the knowledge point; they come first."""
    cand = list(first) + [
        (F(a * c, b * d), "multiplied without taking the reciprocal"),
        (F(b * c, a * d), "took the reciprocal of the first fraction instead of the second"),
        (F(b * d, a * c), "took the reciprocal of both fractions"),
        (F(a, b) - F(c, d) if F(a,b) > F(c,d) else F(c, d) - F(a, b), "subtracted instead of dividing"),
        (F(a + d, b + c), "added across after taking the reciprocal"),
        (F(a * d + 1, b * c), "slipped by one when multiplying the numerators"),
        (F(a * d, b * c + 1), "slipped by one when multiplying the denominators"),
    ]
    seen, out = {ans}, []
    for v, why in cand:
        if v > 0 and v not in seen:
            seen.add(v); out.append((v, why))
        if len(out) == 4:
            break
    assert len(out) == 4, (a, b, c, d)
    return out

# ---------- item builders ----------

def item_choice(iid, prompt, ans, wrong, steps, concl):
    opts = [ans] + [v for v, _ in wrong]
    lines = [f"  - id: {iid}", "    kind: choice", f"    prompt: {quote(prompt)}", "    options:"]
    for v in opts:
        lines.append(f"      - {quote('$' + tex(v) + '$')}")
    lines.append("    correct: 0")
    lines.append("    # Distractors, in option order after the correct one:")
    for v, why in wrong:
        lines.append(f"    #   {plain(v)}: {why}")
    lines.append("    solution: |")
    lines += ["      " + l if l else "" for l in ("\n\n".join([s for _, s in steps] + [concl])).split("\n")]
    return lines

def item_text(iid, prompt, ans, steps, concl):
    lines = [f"  - id: {iid}", "    kind: text", f"    prompt: {quote(prompt)}", f"    accept: [{quote(plain(ans))}]", "    solution: |"]
    lines += ["      " + l if l else "" for l in ("\n\n".join([s for _, s in steps] + [concl])).split("\n")]
    return lines

def example(problem, steps, concl):
    out = ["    example:", f"      problem: {quote(problem)}", "      steps:"]
    for goal, text in steps:
        out.append(f"        - goal: {quote(goal)}")
        out.append("          text: |")
        out += ["            " + l if l else "" for l in text.split("\n")]
    out.append(f"      answer: {quote(concl)}")
    return out

def indent_items(lines):
    return ["    " + l if l else "" for l in lines]

# ---------- KP data: (a, b, c, d) etc. Answer must be a proper fraction or whole number, never 1 ----------


import random
from math import gcd as _g

def _pick(cands, key, n, seed):
    rnd = random.Random(seed)
    rnd.shuffle(cands)
    used, out = set(), []
    for c in cands:
        k = key(c)
        if k in used:
            continue
        used.add(k); out.append(c)
        if len(out) == n:
            break
    assert len(out) == n
    return out

def _small(r):  # rule 4.7: answer is whole or has denominator <= 12
    return r.denominator <= 12

def _proper(n, d):
    return 0 < n < d and _g(n, d) == 1

# KP1: a/b ÷ c/d, all parts 2..12, proper and simplest, answer a proper fraction (not 1), product needs simplifying.
_kp1 = [(a, b, c, d) for b in range(2, 13) for a in range(1, b) for d in range(2, 13) for c in range(1, d)
        if _proper(a, b) and _proper(c, d) and b != d and F(a * d, b * c) < 1 and _g(a * d, b * c) > 1 and a * d <= 60 and b * c <= 100 and _small(F(a * d, b * c))]
KP1_EX, *KP1 = _pick(_kp1, lambda x: F(x[0] * x[3], x[1] * x[2]), 9, 61)
# KP2: w ÷ c/d with w 2..12, c/d proper and simplest, whole-number answer, w*d <= 100.
_kp2 = [(w, c, d) for w in range(2, 13) for d in range(2, 13) for c in range(2, d)
        if _proper(c, d) and w % c == 0 and w * d <= 100]
KP2_EX, *KP2 = _pick(_kp2, lambda x: F(x[0] * x[2], x[1]), 9, 62)
# KP3: mixed ÷ mixed, wholes 1..3, fraction parts proper with denominators 2..8, answer a proper fraction.
_mix = [(w, n, d) for w in range(1, 4) for d in range(2, 9) for n in range(1, d) if _proper(n, d)]
_kp3 = [(m1, m2) for m1 in _mix for m2 in _mix
        if F(m1[0] * m1[2] + m1[1], m1[2]) < F(m2[0] * m2[2] + m2[1], m2[2])
        and (m1[0] * m1[2] + m1[1]) * m2[2] <= 60 and m1[2] * (m2[0] * m2[2] + m2[1]) <= 100
        and _small(F((m1[0] * m1[2] + m1[1]) * m2[2], m1[2] * (m2[0] * m2[2] + m2[1])))]
KP3_EX, *KP3 = _pick(_kp3, lambda x: F((x[0][0] * x[0][2] + x[0][1]) * x[1][2], x[0][2] * (x[1][0] * x[1][2] + x[1][1])), 9, 63)

def improper(m):
    w, n, d = m
    return (w * d + n, d)

def build():
    L = []
    for i, x in enumerate(KP1 + [KP1_EX]):
        a, b, c, d = x
        r = F(a * d, b * c)
        assert r != 1 and (r < 1 or r.denominator == 1) and r.denominator <= 12, x
    for x in KP2 + [KP2_EX]:
        w, c, d = x
        r = F(w * d, c)
        assert r != 1 and (r < 1 or r.denominator == 1), x
    for m1, m2 in KP3 + [KP3_EX]:
        (a, b), (c, d) = improper(m1), improper(m2)
        r = F(a * d, b * c)
        assert r != 1 and (r < 1 or r.denominator == 1) and r.denominator <= 12, (m1, m2)
    return True

def kp1_item(iid, x, kind):
    a, b, c, d = x
    ans = F(a * d, b * c)
    expr = f"{frac(a,b)} \\div {frac(c,d)}"
    with T.item(iid, f"{TOPIC}/{KP_IDS['kp1']}"):
        steps = steps_kp1(a, b, c, d)
    if kind == "choice":
        return item_choice(iid, f"What is ${expr}$?", ans, distractors_div(a, b, c, d, ans), steps, conclude(expr, ans))
    return item_text(iid, f"In **simplest form**, ${expr} = $", ans, steps, conclude(expr, ans))

def kp2_item(iid, x, kind):
    w, c, d = x
    ans = F(w * d, c)
    expr = f"{w} \\div {frac(c,d)}"
    with T.item(iid, f"{TOPIC}/{KP_IDS['kp2']}"):
        steps = steps_kp2(w, c, d)
    if kind == "choice":
        return item_choice(iid, f"What is ${expr}$?", ans, distractors_div(w, 1, c, d, ans, [(F(d, w * c), "wrote the whole number as 1 over it")]), steps, conclude(expr, ans))
    return item_text(iid, f"In **simplest form**, ${expr} = $", ans, steps, conclude(expr, ans))

def kp3_item(iid, x, kind):
    m1, m2 = x
    (a, b), (c, d) = improper(m1), improper(m2)
    ans = F(a * d, b * c)
    expr = f"{mixed(*m1)} \\div {mixed(*m2)}"
    with T.item(iid, f"{TOPIC}/{KP_IDS['kp3']}"):
        steps = steps_kp3(m1, m2)
    if kind == "choice":
        spec = [(F(m1[1] * m2[2], m1[2] * m2[1]), "ignored the whole numbers"),
                (F((m1[0] + m1[1]) * d, m1[2] * (m2[0] + m2[1])), "added the whole number to the numerator instead of multiplying it by the denominator")]
        return item_choice(iid, f"What is ${expr}$?", ans, distractors_div(a, b, c, d, ans, spec), steps, conclude(expr, ans))
    return item_text(iid, f"In **simplest form**, ${expr} = $", ans, steps, conclude(expr, ans))

KP_IDS = {"kp1": "fraction-by-fraction", "kp2": "whole-by-fraction", "kp3": "mixed-by-mixed"}

KINDS = ["choice", "text"] * 4

def kp_block(kid, title, ex_problem, ex_steps, ex_concl, items, maker, prefix):
    out = [f"  - id: {kid}", f"    title: {quote(title)}"]
    out += example(ex_problem, ex_steps, ex_concl)
    out.append("    items:")
    for i, (x, k) in enumerate(zip(items, KINDS), 1):
        out += indent_items(maker(f"{prefix}{i}", x, k))
    return out

INTRO = r"""Remember that the **reciprocal** of a fraction $\frac{a}{b}$ is the fraction $\frac{b}{a}$: we swap the numerator and the denominator. To divide by a fraction, we multiply by its reciprocal.

For example, suppose we want to calculate

$$
\frac{2}{3} \div \frac{4}{5}.
$$

First, we replace the division by multiplication by the reciprocal of $\frac{4}{5}$, which is $\frac{5}{4}$:

$$
\frac{2}{3} \div \frac{4}{5} = \frac{2}{3} \times \frac{5}{4}.
$$

Now, we multiply the numerators and multiply the denominators:

$$
\frac{2}{3} \times \frac{5}{4} = \frac{2 \times 5}{3 \times 4} = \frac{10}{12}.
$$

Finally, we simplify the fraction by dividing the numerator and the denominator by their greatest common factor, $2$:

$$
\frac{10}{12} = \frac{10 \div 2}{12 \div 2} = \frac{5}{6}.
$$

Therefore, $\frac{2}{3} \div \frac{4}{5} = \frac{5}{6}$.

**Caution:** We take the reciprocal of the second fraction only. The first fraction stays the same."""

def main():
    build()
    out = ["# Generated by tools/lessons/dividing_fractions.py from the templates in spec/lesson-style.md.",
           "# Edit the generator, not this file.",
           "title: Dividing Fractions",
           "prerequisites: []",
           "strand: number",
           "module: fractions",
           "level: 6",
           "lessonMinutes: 10",
           "intro: |"]
    out += ["  " + l if l else "" for l in INTRO.split("\n")]
    out.append("knowledgePoints:")
    a, b, c, d = KP1_EX
    out += kp_block("fraction-by-fraction", "Dividing a Fraction by a Fraction",
        f"What is ${frac(a,b)} \\div {frac(c,d)}$?", steps_kp1(a, b, c, d),
        conclude(f"{frac(a,b)} \\div {frac(c,d)}", F(a*d, b*c)), KP1, kp1_item, "f")
    w, c, d = KP2_EX
    out += kp_block("whole-by-fraction", "Dividing a Whole Number by a Fraction",
        f"What is ${w} \\div {frac(c,d)}$?", steps_kp2(w, c, d),
        conclude(f"{w} \\div {frac(c,d)}", F(w*d, c)), KP2, kp2_item, "w")
    m1, m2 = KP3_EX
    (a, b), (c, d) = improper(m1), improper(m2)
    out += kp_block("mixed-by-mixed", "Dividing a Mixed Number by a Mixed Number",
        f"What is ${mixed(*m1)} \\div {mixed(*m2)}$?", steps_kp3(m1, m2),
        conclude(f"{mixed(*m1)} \\div {mixed(*m2)}", F(a*d, b*c)), KP3, kp3_item, "m")
    out.append("provenance: {draftedBy: ai, sources: [spec/lesson-style.md], reviewedBy: []}")
    if "--traces" in sys.argv:
        import json
        json.dump(T.take(), sys.stdout, indent=1)
        sys.stdout.write("\n")
    else:
        sys.stdout.write("\n".join(out) + "\n")

if __name__ == "__main__":
    main()
