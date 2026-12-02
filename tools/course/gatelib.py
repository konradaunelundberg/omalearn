"""The release gate's checks, shared by tools/course/gate and tools/course/model-check.

A finding is (location, check, detail), printed as `<topic>/<item>: <check>: <detail>`. The
location is `<topic>/<item>` for an item, `<topic>/<item>.part<n>` for a part of a stepped item,
`<multistep>/<question>` for a multistep question, `<topic>/<kp>` for a knowledge point,
`<topic>/*` for a whole topic and `course/*` for the course. What each check looks for, and why,
is in studio/README.md, "The gate".

Standard library only. The pack comes from `omalearn course build`, so the core does the parsing;
the gate's own file, gate.yaml beside course.yaml, is a small YAML subset read here.
"""
import difflib
import fnmatch
import json
import os
import re
import subprocess

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
GENRES_DIR = os.path.join(ROOT, "studio", "genres")
DEFAULT_GENRE = "mathematics"

# Checks a genre switches off, with the reason in its studio/genres/<genre>.md.
GENRE_OFF = {
    # lesson-style 6.3 and 7.2: the solution is the worked template; each distractor's mistake is
    # a YAML comment the reviewer reads, which the pack does not keep.
    "mathematics": {"wrong-options-unexplained"},
}


# --- text -----------------------------------------------------------------------------------

def plain(md):
    """Markdown as plain words: TeX, images, link targets and emphasis marks removed."""
    s = re.sub(r"\$\$.*?\$\$", " ", md or "", flags=re.S)
    s = re.sub(r"\$[^$]*\$", " ", s)
    s = re.sub(r"!\[[^\]]*\]\([^)]*\)", " ", s)
    s = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", s)
    return re.sub(r"[*_`#>|]", " ", s)


def words(md):
    return re.findall(r"[^\W\d_]+(?:['’][^\W\d_]+)?", plain(md).lower())


def norm(md):
    """For comparing answers: case, spacing, `$` and a final full stop set aside; TeX kept."""
    s = (md or "").lower().replace("$", "")
    s = re.sub(r"\s+", "", s)
    return s.rstrip(".")


STOP = set("""a an the and or of to in on at by for with from as is are was were be been it its this
that these those which what who whom how why when where than then there their they them we our
you your he she his her not no do does did can could may might will would shall should has have
had into onto over under about between each other some any all most more less very also only
og i er på til det den de dei som av at med for har en ei et ein eit ikke ikkje kan vi me""".split())


def content_words(md):
    """Words of four letters or more that carry meaning, a plural `s` set aside."""
    out = set()
    for w in words(md):
        if len(w) >= 4 and w not in STOP:
            out.add(w[:-1] if w.endswith("s") and len(w) > 4 else w)
    return out


# --- the pack -------------------------------------------------------------------------------

class GateError(Exception):
    pass


def find_omalearn():
    if os.environ.get("OMALEARN"):
        return os.environ["OMALEARN"]
    built = os.path.join(ROOT, "build", "apps", "cli", "omalearn")
    return built if os.access(built, os.X_OK) else "omalearn"


def course_check(package, omalearn):
    """`omalearn course check`: (findings, passed). Errors and warnings are both findings."""
    run = subprocess.run([omalearn, "course", "check", package], capture_output=True, text=True)
    findings = []
    for line in run.stderr.splitlines():
        m = re.match(r"(error|warning): (.*)$", line)
        if not m:
            continue
        check = "course-check" if m.group(1) == "error" else "course-warning"
        rest = m.group(2)
        t = re.match(r"topics/([^/:]+)\.yaml: (.*)$", rest)
        if not t:
            findings.append(("course/*", check, rest))
            continue
        topic, rest = t.groups()
        p = re.match(r"([^\s:]+): (.*)$", rest)
        if p:
            findings.append((f"{topic}/{p.group(1)}", check, p.group(2)))
        else:
            findings.append((f"{topic}/*", check, rest))
    return findings, run.returncode == 0


def build_pack(package, omalearn):
    run = subprocess.run([omalearn, "course", "build", package], capture_output=True, text=True)
    if run.returncode != 0:
        raise GateError(run.stderr.strip() or "omalearn course build failed")
    return json.loads(run.stdout)


def key_of(item):
    """The right option's index, or None for a choice that is never asked (CONT.24)."""
    c = item.get("correct")
    if isinstance(c, list):
        return c[0] if len(c) == 1 else None
    return c


def all_items(pack):
    """(location, topic, kp, item, stem) for every item and stepped part, multistep questions too."""
    for t in pack.get("topics", []):
        for kp in t.get("knowledgePoints", []):
            for it in kp.get("items", []):
                loc = f"{t['id']}/{it['id']}"
                yield loc, t, kp, it, it.get("prompt", "")
                for n, part in enumerate(it.get("parts", []), 1):
                    yield f"{loc}.part{n}", t, kp, dict(part, solution=it.get("solution", "")), \
                        it.get("prompt", "") + "\n\n" + part.get("prompt", "")
    for m in pack.get("multisteps", []):
        for q in m.get("questions", []):
            yield f"{m['id']}/{q['id']}", None, None, q, m.get("context", "") + "\n\n" + q.get("prompt", "")


def choices(pack):
    """The asked choice items and choice parts: (location, topic, kp, item, stem, key)."""
    for loc, t, kp, it, stem in all_items(pack):
        if it.get("kind") == "choice" and key_of(it) is not None:
            yield loc, t, kp, it, stem, key_of(it)


# --- gate.yaml ------------------------------------------------------------------------------

def read_gate_file(package):
    """gate.yaml beside course.yaml: {genre, sources: {topic/kp: path}, waivers: [{check, item, reason}]}.

    The subset read: top-level `key: value`, a map of `key: value` lines under `sources:`, and a
    list of `- key: value` maps under `waivers:`; `#` starts a comment, values may be quoted.
    """
    path = os.path.join(package, "gate.yaml")
    out = {"genre": None, "sources": {}, "waivers": []}
    if not os.path.exists(path):
        return out
    section = None
    with open(path, encoding="utf-8") as f:
        lines = f.read().splitlines()
    for n, raw in enumerate(lines, 1):
        line = re.sub(r"(^|\s)#.*$", "", raw.rstrip("\n"))
        if not line.strip():
            continue
        indent = len(line) - len(line.lstrip())
        m = re.match(r"\s*(- )?([A-Za-z0-9_./*-]+):\s*(.*)$", line)
        if not m:
            raise GateError(f"gate.yaml:{n}: cannot read: {raw.strip()}")
        dash, key, value = m.groups()
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in "'\"":
            value = value[1:-1]
        if indent == 0 and not dash:
            if key in ("sources", "waivers") and not value:
                section = key
            elif key == "genre":
                out["genre"], section = value, None
            else:
                raise GateError(f"gate.yaml:{n}: unknown field {key}")
        elif section == "sources" and not dash:
            out["sources"][key] = value
        elif section == "waivers":
            if dash:
                out["waivers"].append({})
            elif not out["waivers"]:
                raise GateError(f"gate.yaml:{n}: a waiver starts with '- '")
            if key not in ("check", "item", "reason"):
                raise GateError(f"gate.yaml:{n}: unknown waiver field {key}")
            out["waivers"][-1][key] = value
        else:
            raise GateError(f"gate.yaml:{n}: cannot read: {raw.strip()}")
    return out


def known_genres():
    return sorted(f[:-3] for f in os.listdir(GENRES_DIR) if f.endswith(".md"))


def apply_waivers(findings, waivers):
    """(open findings, waived findings, waiver problems as findings, unused waivers)."""
    problems, used = [], set()
    for i, w in enumerate(waivers):
        if not w.get("check") or not w.get("item") or not w.get("reason"):
            problems.append(("course/*", "waiver", f"waiver {i + 1} needs check, item and reason"))
    open_, waived = [], []
    for f in findings:
        hit = None
        for i, w in enumerate(waivers):
            if w.get("reason") and w.get("check") == f[1] and fnmatch.fnmatchcase(f[0], w.get("item", "")):
                hit = i
                break
        if hit is None:
            open_.append(f)
        else:
            used.add(hit)
            waived.append(f)
    unused = [w for i, w in enumerate(waivers) if i not in used and w.get("reason")]
    return open_ + problems, waived, unused


def fmt(f):
    return f"{f[0]}: {f[1]}: {f[2]}"


# --- the deterministic checks ---------------------------------------------------------------
# Each takes one choice item (options, key, stem) or the pack and returns details, one per defect.

HEDGES = re.compile(r"\b(usually|often|generally|typically|sometimes|may|might|can|could|some|"
                    r"probably|likely|mainly|partly|tends? to|in most cases|as a rule|"
                    r"vanligvis|vanlegvis|ofte|gjerne|som regel|stort sett|kan|noen|nokre|nokon|"
                    r"enkelte|delvis|sannsynligvis|sannsynlegvis|kanskje|i de fleste tilfeller|"
                    r"i dei fleste tilfelle)\b", re.I)

ABSOLUTES = re.compile(r"\b(always|never|all|none|every|everyone|everything|nothing|nobody|only|"
                       r"completely|entirely|totally|impossible|invariably|"
                       r"alltid|aldri|alle|all|alt|ingen|ingenting|kun|bare|berre|utelukkende|"
                       r"umulig|umogleg|fullstendig)\b", re.I)

ABOVE = re.compile(r"\b((all|none|both|neither) of (the )?(above|these|the options)|all the above|"
                   r"(alle|ingen)( av)? (de|dei|det) (ovennevnte|ovanemnde|ovannemnde|ovenstående|ovanståande)|"
                   r"(alle|ingen|begge)( av)? (alternativene|alternativa|svarene|svara) "
                   r"(over|ovenfor|ovanfor)|(alt|ingenting) (av )?det (over|ovenfor|ovanfor))\b", re.I)

NEGATION = re.compile(r"\b(not|except|ikke|ikkje|unntatt|unnateke|unnateken|utenom|"
                      r"bortsett fr[aå])\b|n['’]t\b", re.I)


def key_longest(options, key, stem=""):
    """The right option clearly longer, in words, than every wrong one (more detail)."""
    n = [len(words(o)) for o in options]
    longest_wrong = max(n[i] for i in range(len(options)) if i != key)
    if n[key] >= 4 and n[key] >= 1.5 * longest_wrong and n[key] >= longest_wrong + 3:
        return [f"the right option has {n[key]} words, the longest wrong one {longest_wrong}"]
    return []


def key_hedged(options, key, stem=""):
    """Only the right option hedges ("usually", "kan", ...): careful wording gives it away."""
    k = HEDGES.search(plain(options[key]))
    if k and not any(HEDGES.search(plain(o)) for i, o in enumerate(options) if i != key):
        return [f"only the right option hedges (\"{k.group(0)}\")"]
    return []


def stem_grammar(options, key, stem=""):
    """A stem ending in "a"/"an" that only some options fit, the right one among them."""
    w = words(stem)
    if not w or w[-1] not in ("a", "an"):
        return []
    def fits(o):
        first = words(o)
        if not first:
            return True
        vowel = first[0][0] in "aeiou"
        return vowel == (w[-1] == "an")
    bad = [i for i, o in enumerate(options) if i != key and not fits(o)]
    if fits(options[key]) and bad:
        return [f"the stem ends in \"{w[-1]}\", which only fits some options, the right one among them"]
    return []


def stem_echo(options, key, stem=""):
    """A word of the stem that the right option repeats and no wrong option does."""
    s = content_words(stem)
    wrong = set().union(*(content_words(o) for i, o in enumerate(options) if i != key))
    echo = sorted((s & content_words(options[key])) - wrong)
    if echo:
        return [f"only the right option repeats the stem's {', '.join(echo)}"]
    return []


def duplicate_options(options, key=None, stem=""):
    """Two options the same, or nearly (prose of four words or more, 90% alike)."""
    out = []
    for i in range(len(options)):
        for j in range(i + 1, len(options)):
            a, b = norm(options[i]), norm(options[j])
            if a == b:
                out.append(f"options {i + 1} and {j + 1} are the same")
            elif min(len(words(options[i])), len(words(options[j]))) >= 4 and \
                    difflib.SequenceMatcher(None, a, b).ratio() >= 0.9:
                out.append(f"options {i + 1} and {j + 1} are nearly the same")
    return out


def all_none_above(options, key=None, stem=""):
    return [f"option {i + 1} is \"{plain(o).strip()}\"" for i, o in enumerate(options) if ABOVE.search(plain(o))]


def absolute_words(options, key, stem=""):
    """Absolute words ("never", "alltid", ...) in wrong options while the right one has none."""
    if ABSOLUTES.search(plain(options[key])):
        return []
    hits = sorted({m.group(1).lower() for i, o in enumerate(options) if i != key
                   for m in ABSOLUTES.finditer(plain(o))})
    return [f"only wrong options say {', '.join(hits)}"] if hits else []


def negated_stem(stem):
    m = NEGATION.search(plain(stem))
    return [f"the stem is negated (\"{m.group(0)}\")"] if m else []


def wrong_options_unexplained(item, key):
    """The solution says nothing about a wrong option: neither its text nor two thirds of its key
    words, and no wrong-answer note covers it (CONT.41)."""
    sol = item.get("solution", "")
    notes = {m.get("match") for m in item.get("misconceptions", [])}
    sol_norm, sol_words = norm(sol), content_words(sol)
    out = []
    for i, o in enumerate(item["options"]):
        if i == key or i in notes:
            continue
        cw = content_words(o)
        if norm(o) and norm(o) in sol_norm:
            continue
        if cw and len(cw & sol_words) * 3 >= len(cw) * 2:
            continue
        out.append(f"the solution does not say why option {i + 1} (\"{plain(o).strip()[:40]}\") is wrong")
    return out


def answers(item):
    """The right answers an item asks for, as text."""
    k = item.get("kind")
    if k == "choice" and key_of(item) is not None:
        return [item["options"][key_of(item)]]
    if k == "text":
        return list(item.get("accept", []))
    if k in ("number", "expression"):
        v = item.get("value")
        return [v if isinstance(v, str) else json.dumps(v)]
    if k == "select":
        return [b["options"][key_of(b)] for b in item.get("blanks", []) if key_of(b) is not None]
    return []


def answer_in_example(item, example):
    """The item's answer is the example's answer, or (three words or more) is written in the example."""
    if not example:
        return []
    ex_answer = norm(example.get("answer", ""))
    whole = norm(" ".join([example.get("problem", ""), example.get("answer", "")] +
                          [s.get("text", "") for s in example.get("steps", [])]))
    for a in answers(item):
        if norm(a) and norm(a) == ex_answer:
            return [f"the answer \"{plain(a).strip() or a}\" is the worked example's answer"]
        if len(words(a)) >= 3 and norm(a) in whole:
            return [f"the answer \"{plain(a).strip()}\" is written in the worked example"]
    return []


# Stopwords that tell English, Bokmål and Nynorsk apart.
EN = set("""the and of to is are that which with this what it by from be as on not we has have how
an its into than when why does were was there these those""".split())
SCAND = set("og er på til det med for som av at den har om".split())
NB = set("""ikke jeg hva hvordan hvilken hvilke hvorfor hvis fra de noe noen mye også bare hun ble
en et ett uten disse selv hver være ham""".split())
NN = set("""ikkje eg kva korleis kvifor kven kvar frå dei noko nokon nokre mykje òg berre ho vart
ein eit utan desse sjølv vere då""".split())


def language_of(md):
    """Stopword counts {en, nb, nn, nb-only, nn-only} of a text."""
    w = words(md)
    shared = sum(x in SCAND for x in w)
    nb, nn = sum(x in NB for x in w), sum(x in NN for x in w)
    return {"en": sum(x in EN for x in w), "nb": shared + nb, "nn": shared + nn, "nb-only": nb, "nn-only": nn}


def wrong_language(md, language):
    """A detail if the text reads as another language than the course's (en, nb, nn or no)."""
    lang = (language or "").lower().split("-")[0]
    if lang not in ("en", "nb", "nn", "no"):
        return None
    c = language_of(md)
    counts = f"(en {c['en']}, nb {c['nb']}, nn {c['nn']})"
    if lang == "en":
        other = max(("nb", "nn"), key=lambda k: c[k])
        if c[other] >= 3 and c[other] > c["en"]:
            return f"reads as {other}, not en {counts}"
        return None
    scand = max(c["nb"], c["nn"])
    if c["en"] >= 3 and c["en"] > scand:
        return f"reads as en, not {lang} {counts}"
    if lang == "nb" and c["nn-only"] >= 2 and c["nn-only"] > c["nb-only"]:
        return f"reads as nn, not nb {counts}"
    if lang == "nn" and c["nb-only"] >= 2 and c["nb-only"] > c["nn-only"]:
        return f"reads as nb, not nn {counts}"
    return None


def texts(pack):
    """(location, field, Markdown) for every text a learner reads."""
    yield "course/*", "title", pack.get("title", "")
    yield "course/*", "description", pack.get("description", "")
    for t in pack.get("topics", []):
        yield f"{t['id']}/*", "title", t.get("title", "")
        yield f"{t['id']}/*", "intro", t.get("intro", "")
        for kp in t.get("knowledgePoints", []):
            loc = f"{t['id']}/{kp['id']}"
            yield loc, "title", kp.get("title", "")
            yield loc, "explanation", kp.get("explanation", "")
            ex = kp.get("example") or {}
            yield loc, "example", " ".join([ex.get("problem", ""), ex.get("answer", "")] +
                                           [f"{s.get('goal', '')} {s.get('text', '')}" for s in ex.get("steps", [])])
    for loc, t, kp, it, stem in all_items(pack):
        yield loc, "prompt", it.get("prompt", "")
        yield loc, "options", " ".join(it.get("options", []))
        yield loc, "solution", it.get("solution", "")
        for m in it.get("misconceptions", []):
            yield loc, "wrong-answer note", m.get("feedback", "")


def key_positions(pack):
    """CONT.25 shows each item's options in an order drawn from its identity, so where the author
    put the right option never reaches the learner. Only items that keep their written order
    (format 1, `shuffle: false`) can give it away: per topic, one position holding more than half
    of their right options, among four or more such items."""
    out = []
    for t in pack.get("topics", []):
        pos = [key_of(it) for kp in t.get("knowledgePoints", []) for it in kp.get("items", [])
               if it.get("kind") == "choice" and it.get("shuffle") is False and key_of(it) is not None]
        if len(pos) >= 4:
            top = max(set(pos), key=pos.count)
            if pos.count(top) * 2 > len(pos):
                out.append((f"{t['id']}/*", "key-position",
                            f"{pos.count(top)} of {len(pos)} fixed-order items have the right option at {top + 1}"))
    return out


CHOICE_CHECKS = [
    ("key-longest", key_longest),
    ("key-hedged", key_hedged),
    ("stem-grammar", stem_grammar),
    ("stem-echo", stem_echo),
    ("duplicate-options", duplicate_options),
    ("all-none-above", all_none_above),
    ("absolute-words", absolute_words),
]


def check_pack(pack, gate, package=None):
    """Every deterministic finding for a built pack and its gate.yaml contents."""
    genre = gate.get("genre") or DEFAULT_GENRE
    off = GENRE_OFF.get(genre, set())
    out = []
    for loc, t, kp, it, stem, key in choices(pack):
        for name, fn in CHOICE_CHECKS:
            out += [(loc, name, d) for d in fn(it["options"], key, stem)]
        if "wrong-options-unexplained" not in off and not loc.split("/")[-1].count(".part"):
            out += [(loc, "wrong-options-unexplained", d) for d in wrong_options_unexplained(it, key)]
    for loc, t, kp, it, stem in all_items(pack):
        if ".part" not in loc:
            out += [(loc, "negated-stem", d) for d in negated_stem(it.get("prompt", ""))]
            if kp is not None:
                out += [(loc, "answer-in-example", d) for d in answer_in_example(it, kp.get("example"))]
    out += key_positions(pack)
    for loc, field, md in texts(pack):
        d = wrong_language(md, pack.get("language"))
        if d:
            out.append((loc, "language", f"{field} {d}"))
    for t in pack.get("topics", []):
        for kp in t.get("knowledgePoints", []):
            key = f"{t['id']}/{kp['id']}"
            src = gate.get("sources", {}).get(key)
            if not src:
                out.append((key, "no-source", "gate.yaml cites no source passage for this knowledge point"))
            elif package and not os.path.exists(os.path.join(package, src)):
                out.append((key, "no-source", f"the source passage {src} does not exist"))
    return out
