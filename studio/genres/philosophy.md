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

## Options only the stem can decide

The `options-only` model check flags a whole course when general knowledge finds the key without
the stem. Rewording the options does not fix that; the item's form has to change. What worked:

- **Every option true somewhere.** For an unstated premise, give the passage two inferences and
  ask for the bridge of one: the wrong options bridge the other inference, mix one inference's
  premise with the other's conclusion, or reverse the key. All five share one form ("Whoever is X
  is Y"), so none falls by being false or odd.
- **One option set, keys spread.** Within a point, reuse one set of role or verdict labels
  ("makes (2) relevant to (1)", "shows (3) true") and change the passage so each label is the key
  about equally often, the textbook verdict included as a wrong option where the case says so.
- **Paired verdicts.** "A judges the truth, B the relevance" with the swaps and "both" as the
  other options came out clean; a single label keyed to the same concept each time did not.
- **Invented facts, not world facts.** An objection item rests on facts the passage states; the
  wrong objections are as credible as the right one, so only the passage tells them apart.
- **Reasons true of their own label.** Where options pair a label with a reason ("deductive:
  denying the conclusion contradicts the premises"), every reason is right for its own label, so
  the definition alone picks nothing.
- **Cases in the stem, labels as options.** Describe five findings or claims in the stem and
  offer only their labels ("Study A" to "Study E", short names). Vary what the stem asks
  (strongest support, weakest, which one weakens the claim, which meets only one condition), so
  no kind of case is always the key. Never key the first-listed name: a model with no stem picks
  it.
- **Numbers decide.** For a calculation, each wrong option is what a wrong reading of the stem's
  own numbers gives; two options close together draw the guess to one of them.
- **Two speakers, ordered pairs.** "Which views do A and B hold?" with options from one fixed set
  of ordered view pairs, the swapped pair always among them; spread the keys over the pairs,
  since a model still prefers one natural-sounding pair.
- Watch the gate on the way: options that differ only by a number count as duplicates, and a stem
  word only the key repeats is `stem-echo`.
