# Genre: philosophy (argument)

Concepts and theories, and the work done with them: reconstructing an argument into premises and
conclusion, applying a theory to a case, weighing an objection. `spec/lesson-style.md` holds
except where this file says otherwise. Its mathematical rules (LaTeX for numbers, generated
number templates, "simplest form") do not apply.

## What the parts look like

- **Topic**: one concept, one theory, or one kind of move ("Reconstructing an Argument from
  Analogy", "The Experience Machine Objection").
- **Knowledge point**: one thing a learner does with it. A typical order: say what the concept or
  theory claims; tell it from its nearest rival; reconstruct an argument for it; apply it to a
  case; weigh an objection. Each point adds one step, as lesson-style 2.3 asks.
- **Worked example**: a short passage or case, then numbered steps that do the point's move: pick
  out the conclusion, list the premises (with the unstated one written out), name the form, then
  say what follows. The answer is one sentence.
- **Item**: a new passage or case of the same kind and length as the example, asking for the same
  move. "Which premise does the argument leave unstated?", "What does the theory say about this
  case?", "Which reply answers the objection?"
- **Solution**: the steps for this item, then one sentence per wrong option saying why it fails
  (the gate checks this: `wrong-options-unexplained` is on).

## Answer kinds

- `choice` for most items: premises, verdicts on a case, objections and replies are sentences, and
  a sentence typed freely cannot be checked by rule, and every answer is (CONT.22).
- `select` to rebuild an argument: each premise and the conclusion a drop-down blank.
- `stepped` for a reconstruction followed by a verdict.
- `text` only for a single term ("modus tollens", "utilitarianism"), with its spellings in `accept`.
- Never `selfrated`.

## Sources

The passage for a point is the text the point reads: the argument as the author states it, or a
standard reference entry, with the edition and pages on its first line. A point that reports a
philosopher's view cites where the view is stated, not a summary of it.

## Typical mistakes

- The key is the only careful, qualified option ("in most cases", "on some readings"): the
  `key-hedged` and `key-longest` cues. Qualify every option alike, or none.
- Wrong options that are absurd or say "always"/"never", so they fall without thought
  (`absolute-words`). Each wrong option is a real misreading or a rival view.
- The key repeats the stem's technical term (`stem-echo`).
- Two options both defensible on a fair reading; run `tools/course/model-check --checks solve`.
- A claim about what a philosopher held that the cited passage does not say (the model `source`
  check, and the reviewer).
- Items that test memory of the example's case instead of the move on a new one.
