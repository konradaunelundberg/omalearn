#!/usr/bin/env python3
"""Tests for the release gate (tools/course/gate, gatelib.py) and the model checks
(tools/course/model-check, with a stub in place of `claude`). Every check is run on a mock item
that has the defect and on a clean counterpart. All items are made up.

    python3 tools/course/test_gate.py      (bin/ci runs it after the build)
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import textwrap
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gatelib as g  # noqa: E402

FIXTURE = os.path.join(g.ROOT, "tests", "fixtures", "course")


def choice(iid, prompt, options, correct=0, solution="", shuffle=True):
    return dict(id=iid, kind="choice", prompt=prompt, options=options, correct=correct,
                solution=solution, misconceptions=[], shuffle=shuffle)


def write(path, text, mode="w"):
    with open(path, mode, encoding="utf-8") as f:
        f.write(text)


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def pack_of(items, language="en", example=None, topic="t", kp="k"):
    return {"id": "mock", "title": "Mock", "language": language,
            "topics": [{"id": topic, "title": "Mock Topic", "knowledgePoints": [
                {"id": kp, "title": "Mock Point", "example": example, "items": items}]}]}


def found(pack, check, gate=None):
    return [f for f in g.check_pack(pack, gate or {"genre": "philosophy", "sources": {}}) if f[1] == check]


class ChoiceChecks(unittest.TestCase):
    def test_key_longest(self):
        bad = ["Because the premise about free will is assumed without any argument at all",
               "Circular", "Valid", "Sound"]
        good = ["It assumes its conclusion", "It confuses two senses", "It attacks the speaker", "It generalises too fast"]
        self.assertTrue(g.key_longest(bad, 0))
        self.assertFalse(g.key_longest(good, 0))
        self.assertFalse(g.key_longest(["$\\frac{3}{4}$", "$2$", "$1$"], 0))  # mathematics: no words

    def test_key_hedged(self):
        self.assertTrue(g.key_hedged(["Pleasure is usually good", "Pleasure is good", "Pleasure is bad"], 0))
        self.assertTrue(g.key_hedged(["Nytelse er som regel godt", "Nytelse er godt", "Nytelse er vondt"], 0))
        self.assertFalse(g.key_hedged(["Pleasure is good in itself", "Pleasure is bad in itself",
                                       "Pleasure is neutral in itself"], 0))
        # Every option hedges: no cue.
        self.assertFalse(g.key_hedged(["It may hold", "It may fail", "It can vary"], 0))

    def test_stem_grammar(self):
        options = ["analytic truth", "contingent claim", "synthetic fact", "empirical guess"]
        self.assertTrue(g.stem_grammar(options, 0, "A claim that cannot be false is an"))
        self.assertFalse(g.stem_grammar(options, 0, "A claim that cannot be false is called"))
        self.assertFalse(g.stem_grammar(["analytic truth", "a priori truth", "empirical claim"], 0,
                                        "A claim that cannot be false is an"))

    def test_stem_echo(self):
        stem = "Which describes a deductive argument?"
        bad = ["A deductive argument guarantees its conclusion", "It makes its conclusion likely",
               "It appeals to authority", "It rests on analogy"]
        good = ["Its premises guarantee its conclusion"] + bad[1:]
        self.assertTrue(g.stem_echo(bad, 0, stem))
        self.assertFalse(g.stem_echo(good, 0, stem))

    def test_duplicate_options(self):
        self.assertTrue(g.duplicate_options(["$\\frac{1}{2}$", "$\\frac{1}{2}$ ", "$2$"]))
        self.assertTrue(g.duplicate_options(["The premises support the conclusion strongly",
                                             "The premises supports the conclusion strongly", "No support"]))
        self.assertFalse(g.duplicate_options(["$\\frac{3}{4}$", "$\\frac{4}{3}$", "$1$"]))
        self.assertFalse(g.duplicate_options(["The premises support the conclusion",
                                              "The conclusion supports the premises", "Neither"]))

    def test_all_none_above(self):
        for o in ["None of the above", "All of the above", "Ingen av de ovennevnte",
                  "Alle dei ovannemnde", "Ingen av alternativene ovenfor"]:
            self.assertTrue(g.all_none_above(["Red", "Blue", o]), o)
        self.assertFalse(g.all_none_above(["Red", "Blue", "No premise is false"]))

    def test_absolute_words(self):
        self.assertTrue(g.absolute_words(["Some swans are black", "All swans are white",
                                          "Swans are never black"], 0))
        self.assertTrue(g.absolute_words(["Noen svaner er svarte", "Svaner er alltid hvite"], 0))
        self.assertFalse(g.absolute_words(["Some swans are black", "Most swans are white",
                                           "Swans are grey"], 0))
        self.assertFalse(g.absolute_words(["Every swan seen was white", "All swans are black"], 0))


class ItemChecks(unittest.TestCase):
    def test_negated_stem(self):
        for stem in ["Which is NOT a primary colour?", "Which isn't valid?", "All of these hold except",
                     "Hvilken er ikke gyldig?", "Kva for ein er ikkje gyldig?", "Alle er gyldige unntatt"]:
            self.assertTrue(g.negated_stem(stem), stem)
        self.assertFalse(g.negated_stem("Which is a primary colour? Take note of the shade."))

    def test_answer_in_example(self):
        example = {"problem": "What is $3 \\times 4$?", "steps": [
            {"text": "Here the argument begs the question, so it fails."}], "answer": "$12$"}
        num = dict(id="n", kind="number", prompt="What is $2 \\times 6$?", value=12, solution="12.")
        self.assertTrue(g.answer_in_example(num, example))
        long = choice("c", "What is wrong here?", ["the argument begs the question", "nothing"], 0)
        self.assertTrue(g.answer_in_example(long, example))
        other = dict(num, value=15)
        self.assertFalse(g.answer_in_example(other, example))
        self.assertFalse(g.answer_in_example(choice("c", "?", ["it fails", "nothing"], 0), example))

    def test_wrong_options_unexplained(self):
        options = ["Modus ponens", "Modus tollens", "Affirming the consequent"]
        bad = choice("i", "Which form is this?", options, 0, "If P then Q, and P; so Q: modus ponens.")
        self.assertEqual(len(g.wrong_options_unexplained(bad, 0)), 2)
        good = choice("i", "Which form is this?", options, 0,
                      "If P then Q, and P; so Q: modus ponens. Modus tollens would need not-Q; "
                      "affirming the consequent would start from Q.")
        self.assertFalse(g.wrong_options_unexplained(good, 0))
        noted = dict(bad, misconceptions=[{"match": 1, "feedback": "x"}, {"match": 2, "feedback": "y"}])
        self.assertFalse(g.wrong_options_unexplained(noted, 0))

    def test_wrong_options_unexplained_is_off_in_mathematics(self):
        item = choice("i", "What is $1 + 1$?", ["$2$", "$3$", "$11$"], 0, "$1 + 1 = 2$.")
        self.assertTrue(found(pack_of([item]), "wrong-options-unexplained"))
        self.assertFalse(found(pack_of([item]), "wrong-options-unexplained", {"genre": "mathematics", "sources": {}}))

    def test_language(self):
        nb = "Hva er det som gjør at et argument er gyldig og ikke bare sterkt?"
        nn = "Kva er det som gjer at eit argument er gyldig og ikkje berre sterkt?"
        en = "What is it that makes an argument valid and not only strong?"
        self.assertTrue(g.wrong_language(nb, "en"))
        self.assertTrue(g.wrong_language(nn, "nb"))
        self.assertTrue(g.wrong_language(nb, "nn"))
        self.assertTrue(g.wrong_language(en, "nb-NO"))
        self.assertFalse(g.wrong_language(en, "en"))
        self.assertFalse(g.wrong_language(nb, "nb"))
        self.assertFalse(g.wrong_language(nn, "nn"))
        self.assertFalse(g.wrong_language(nb, "de"))  # no detector: not checked
        item = choice("i", nb, ["Ja", "Nei"], 0, "Ja.")
        self.assertTrue(found(pack_of([item]), "language"))
        self.assertFalse(found(pack_of([item], language="nb"), "language"))

    def test_key_position(self):
        # CONT.25: shuffled options reach the learner in an order drawn from the item, so authored
        # positions only matter for fixed-order items.
        fixed = [choice(f"i{n}", "?", ["a", "b", "c"], [0], shuffle=False) for n in range(4)]
        self.assertTrue(found(pack_of(fixed), "key-position"))
        self.assertFalse(found(pack_of([dict(i, shuffle=True) for i in fixed]), "key-position"))
        mixed = [dict(i, correct=[n % 3]) for n, i in enumerate(fixed)]
        self.assertFalse(found(pack_of(mixed), "key-position"))

    def test_no_source(self):
        p = pack_of([choice("i", "?", ["a", "b"], 0)])
        self.assertTrue(found(p, "no-source"))
        self.assertFalse(found(p, "no-source", {"genre": "philosophy", "sources": {"t/k": "src.txt"}}))
        with tempfile.TemporaryDirectory() as d:
            gate = {"genre": "philosophy", "sources": {"t/k": "missing.txt"}}
            self.assertTrue([f for f in g.check_pack(p, gate, d) if f[1] == "no-source"])

    def test_stepped_parts_and_format1_keys(self):
        stepped = dict(id="s", kind="stepped", prompt="Two steps.", solution="Done.", parts=[
            dict(kind="choice", prompt="First?", options=["None of the above", "b"], correct=1, misconceptions=[])])
        self.assertEqual(found(pack_of([stepped]), "all-none-above")[0][0], "t/s.part1")


class GateFile(unittest.TestCase):
    def test_read_and_waive(self):
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, "gate.yaml"), "w") as f:
                f.write(textwrap.dedent("""\
                    # comment
                    genre: philosophy
                    sources:
                      t/k: "sources/k.txt"   # the passage
                    waivers:
                      - check: negated-stem
                        item: t/*
                        reason: the stem stresses NOT in capitals
                      - check: language
                        item: t/x
                    """))
            gate = g.read_gate_file(d)
        self.assertEqual(gate["genre"], "philosophy")
        self.assertEqual(gate["sources"], {"t/k": "sources/k.txt"})
        findings = [("t/i", "negated-stem", "x"), ("u/i", "negated-stem", "x"), ("t/i", "language", "x")]
        open_, waived, unused = g.apply_waivers(findings, gate["waivers"])
        self.assertEqual(waived, [("t/i", "negated-stem", "x")])
        self.assertIn(("course/*", "waiver", "waiver 2 needs check, item and reason"), open_)
        self.assertIn(("u/i", "negated-stem", "x"), open_)
        self.assertEqual(unused, [])

    def test_bad_line(self):
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, "gate.yaml"), "w") as f:
                f.write("colour: red\n")
            with self.assertRaises(g.GateError):
                g.read_gate_file(d)


def omalearn_or_skip(test):
    cli = g.find_omalearn()
    if not shutil.which(cli) and not os.access(cli, os.X_OK):
        test.skipTest("omalearn is not built")
    return cli


class WholeGate(unittest.TestCase):
    def run_gate(self, package):
        return subprocess.run([sys.executable, os.path.join(HERE, "gate"), package], capture_output=True, text=True)

    def test_fixture_passes(self):
        omalearn_or_skip(self)
        run = self.run_gate(FIXTURE)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_findings_fail_until_waived(self):
        omalearn_or_skip(self)
        with tempfile.TemporaryDirectory() as d:
            package = os.path.join(d, "course")
            shutil.copytree(FIXTURE, package)
            path = os.path.join(package, "gate.yaml")
            text = read(path)
            write(path, text.replace("item: primaries/p4", "item: primaries/none"))
            run = self.run_gate(package)
            self.assertEqual(run.returncode, 1)
            self.assertEqual(run.stdout.splitlines(), ['primaries/p4: negated-stem: the stem is negated ("not")'])

    def test_unknown_genre(self):
        omalearn_or_skip(self)
        with tempfile.TemporaryDirectory() as d:
            package = os.path.join(d, "course")
            shutil.copytree(FIXTURE, package)
            path = os.path.join(package, "gate.yaml")
            write(path, read(path).replace("genre: mathematics", "genre: cooking"))
            run = self.run_gate(package)
            self.assertEqual(run.returncode, 1)
            self.assertIn("course/*: genre: no studio/genres/cooking.md", run.stdout.splitlines())

    def test_course_check_errors_are_findings(self):
        omalearn_or_skip(self)
        with tempfile.TemporaryDirectory() as d:
            package = os.path.join(d, "course")
            shutil.copytree(FIXTURE, package)
            path = os.path.join(package, "topics", "primaries.yaml")
            write(path, mode="a", text="colour: red\n")
            run = self.run_gate(package)
            self.assertEqual(run.returncode, 1)
            self.assertTrue(any(": course-check: " in line for line in run.stdout.splitlines()), run.stdout)


STUB = r'''#!/usr/bin/env python3
# A stand-in for `claude -p`: answers like a test-wise reader, deterministically and for free.
import json, os, re, sys
prompt = sys.stdin.read()
with open(os.environ["STUB_LOG"], "a") as log:
    log.write(json.dumps({"argv": sys.argv[1:], "cwd_files": os.listdir(".")}) + "\n")
options = re.findall(r"^([A-J])\. (.*)$", prompt, re.M)
longest = max(options, key=lambda o: len(o[1]))[0] if options else "A"
if "question itself is hidden" in prompt:
    reply = longest
elif "AMBIGUOUS" in prompt:
    reply = "AMBIGUOUS: two options fit" if "(also right)" in prompt else "ANSWER: " + longest
else:
    source = prompt.split("SOURCE:\n", 1)[1].split("\n\nLESSON:\n", 1)[0]
    explanation = prompt.split("\n\nLESSON:\n", 1)[1].split("\n\n")[1]
    reply = "SUPPORTED" if explanation in source else "UNSUPPORTED\n" + explanation
print(json.dumps({"result": reply, "total_cost_usd": 0.01}))
'''

COURSE = """\
id: mock.model
version: 1.0.0
title: Mock course
language: en
authors: [Tests]
licence: CC0-1.0
topics: [t]
"""

TOPIC = """\
title: Mock Topic
prerequisites: []
knowledgePoints:
  - id: a
    title: Point A
    explanation: Red, yellow and blue are the primaries.
    items:
      - {id: g1, kind: choice, prompt: Which is right?, options: [The long and careful right answer with detail, "No", "Yes", Maybe], correct: 0, solution: The long one.}
      - {id: f1, kind: choice, prompt: Which is red?, options: [Red one, Blue one, Gold one], correct: 0, solution: Red one.}
      - {id: a1, kind: choice, prompt: Which is blue?, options: [Blue, Green (also right), Red, Gold], correct: 0, solution: Blue.}
  - id: b
    title: Point B
    explanation: Green is a primary colour.
    items:
      - {id: b1, kind: text, prompt: Name a primary., accept: [red], solution: Red.}
      - {id: b2, kind: text, prompt: Name another primary., accept: [blue], solution: Blue.}
      - {id: b3, kind: text, prompt: Name a third primary., accept: [yellow], solution: Yellow.}
provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}
"""


class ModelChecks(unittest.TestCase):
    def setUp(self):
        omalearn_or_skip(self)
        self.dir = tempfile.mkdtemp()
        self.package = os.path.join(self.dir, "course")
        os.makedirs(os.path.join(self.package, "topics"))
        os.makedirs(os.path.join(self.package, "src"))
        write(os.path.join(self.package, "course.yaml"), COURSE)
        write(os.path.join(self.package, "topics", "t.yaml"), TOPIC)
        write(os.path.join(self.package, "src", "a.txt"), "In paint, Red, yellow and blue are the primaries.\n")
        write(os.path.join(self.package, "src", "b.txt"), "Green is mixed from yellow and blue.\n")
        write(os.path.join(self.package, "gate.yaml"),
            "genre: philosophy\nsources:\n  t/a: src/a.txt\n  t/b: src/b.txt\n")
        stub = os.path.join(self.dir, "claude")
        write(stub, STUB)
        os.chmod(stub, 0o755)
        self.log = os.path.join(self.dir, "log")
        self.env = dict(os.environ, OMALEARN_CLAUDE=stub, STUB_LOG=self.log)

    def tearDown(self):
        shutil.rmtree(self.dir)

    def model_check(self, *args):
        return subprocess.run([sys.executable, os.path.join(HERE, "model-check"), *args, self.package],
                              capture_output=True, text=True, env=self.env)

    def test_findings(self):
        run = self.model_check()
        self.assertEqual(run.returncode, 1, run.stderr)
        lines = run.stdout.splitlines()
        # options only: the giveaway g1 is found without its stem; f1 and a1 are not.
        self.assertIn("t/g1: options-only: picked the right option without the stem in 2 of 2 tries", lines)
        self.assertFalse([x for x in lines if x.startswith(("t/f1: options-only", "t/a1: options-only"))])
        # independent solve: a1 is ambiguous, f1 gets a wrong pick, g1 is solved.
        self.assertTrue([x for x in lines if x.startswith("t/a1: solve: called ambiguous")])
        self.assertTrue([x for x in lines if x.startswith("t/f1: solve: picked")])
        self.assertFalse([x for x in lines if x.startswith("t/g1: solve")])
        # source: point b's claim is not in its passage, point a's is.
        self.assertTrue([x for x in lines if x.startswith("t/b: source: against src/b.txt")])
        self.assertFalse([x for x in lines if x.startswith("t/a: source")])
        calls = [json.loads(x) for x in read(self.log).splitlines()]
        self.assertEqual(len(calls), 3 * 2 + 3 + 2)
        for c in calls:
            self.assertIn("--max-budget-usd", c["argv"])
            self.assertIn("--no-session-persistence", c["argv"])
            self.assertEqual(c["cwd_files"], [])  # a fresh, empty folder: no lesson to see

    def test_waived_findings_pass(self):
        with open(os.path.join(self.package, "gate.yaml"), "a") as f:
            f.write("waivers:\n  - check: solve\n    item: t/*\n    reason: reviewed by hand\n")
        run = self.model_check("--checks", "solve")
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_budget_stops(self):
        run = self.model_check("--budget", "0.025")
        self.assertEqual(run.returncode, 3, run.stdout + run.stderr)
        self.assertEqual(len(read(self.log).splitlines()), 3)

    def fail_stub(self, body):
        """Put a stub in front of the good one: it runs `body` (which may fail), then the good one."""
        good = self.env["OMALEARN_CLAUDE"]
        stub = os.path.join(self.dir, "flaky")
        write(stub, "#!/usr/bin/env python3\nimport os, sys\nfailed = os.environ['STUB_LOG'] + '.failed'\n"
              + body + f"\nos.execv({good!r}, [{good!r}] + sys.argv[1:])\n")
        os.chmod(stub, 0o755)
        self.env["OMALEARN_CLAUDE"] = stub

    def test_failed_call_is_retried(self):
        # The first call fails (non-zero exit, nothing on stdout); its retry succeeds: no finding.
        self.fail_stub("if not os.path.exists(failed):\n    open(failed, 'w').close()\n"
                       "    sys.stderr.write('overloaded')\n    sys.exit(1)")
        run = self.model_check("--checks", "solve", "--limit", "1")
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertEqual(run.stdout, "")
        self.assertEqual(len(read(self.log).splitlines()), 1)

    def test_failing_calls_are_not_checked(self):
        # Every call reports an error in its JSON: the run still completes, each question is listed
        # as not checked with the reason, and the cost of the failed calls is counted.
        self.fail_stub("print('{\"is_error\": true, \"subtype\": \"error_max_budget_usd\", "
                       "\"total_cost_usd\": 0.01}')\nsys.exit(1)")
        run = self.model_check()
        self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
        expected = [f"t/{i}: {c}: not checked (error_max_budget_usd)"
                    for c in ("options-only", "solve") for i in ("g1", "f1", "a1")]
        expected += [f"t/{k}: source: not checked (error_max_budget_usd)" for k in ("a", "b")]
        self.assertEqual(sorted(run.stdout.splitlines()), sorted(expected))
        # Two tries per question: the first options-only trial of each item, each solve, each source.
        self.assertIn("16 call(s), $0.16", run.stderr)

    def reply_stub(self, solve, source):
        """A stub that replies `solve` (a format string over `{longest}`, the letter of the longest
        option, the key of t/g1) to a solve question and `source` to a source check."""
        stub = os.path.join(self.dir, "replies")
        write(stub, "#!/usr/bin/env python3\nimport json, re, sys\nprompt = sys.stdin.read()\n"
              "options = re.findall(r'^([A-J])\\. (.*)$', prompt, re.M)\n"
              "longest = max(options, key=lambda o: len(o[1]))[0] if options else 'A'\n"
              f"reply = ({solve!r}).format(longest=longest) if options else {source!r}\n"
              "print(json.dumps({'result': reply, 'total_cost_usd': 0.01}))\n")
        os.chmod(stub, 0o755)
        self.env["OMALEARN_CLAUDE"] = stub

    def test_answer_after_reasoning(self):
        # R2.12: a reply that reasons first and gives ANSWER: on a later line is read, not "no answer".
        self.reply_stub("The colour (red -> blue): the long one fits best.\nSo:\nANSWER: {longest}", "SUPPORTED")
        run = self.model_check("--checks", "solve", "--limit", "1")
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertEqual(run.stdout, "")

    def test_ambiguous_after_reasoning(self):
        # R2.12: AMBIGUOUS: anywhere in the reply flags the item.
        self.reply_stub("Weighing them: two fit.\nAMBIGUOUS: {longest}, B. Both are defensible.", "SUPPORTED")
        run = self.model_check("--checks", "solve", "--limit", "1")
        self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
        self.assertTrue(run.stdout.startswith("t/g1: solve: called ambiguous: Weighing them"), run.stdout)

    def test_source_verdict_after_reasoning_and_long_findings(self):
        # R2.12: a verdict after reasoning is read; a long finding prints whole, every claim in it.
        claims = "\n".join(f"Claim {i}: the lesson says something the passage does not say at all." for i in range(6))
        self.reply_stub("ANSWER: {longest}", "Reading the passage first.\nUNSUPPORTED\n" + claims + "\nLast claim.")
        run = self.model_check("--checks", "source")
        self.assertEqual(run.returncode, 1, run.stdout + run.stderr)
        whole = " ".join(("Reading the passage first.\nUNSUPPORTED\n" + claims + "\nLast claim.").split())
        self.assertGreater(len(whole), 200)
        self.assertIn("t/a: source: against src/a.txt: " + whole, run.stdout.splitlines())
        self.reply_stub("ANSWER: {longest}", "The passage names the primaries.\nSUPPORTED")
        run = self.model_check("--checks", "source")
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_per_call_cap(self):
        # R2.12: each call is capped at $0.50 unless --max-budget-usd says otherwise.
        self.model_check("--checks", "solve", "--limit", "1")
        argv = json.loads(read(self.log).splitlines()[0])["argv"]
        self.assertEqual(argv[argv.index("--max-budget-usd") + 1], "0.5")


if __name__ == "__main__":
    unittest.main()
