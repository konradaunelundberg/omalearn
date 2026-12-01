---
name: cleanroom
description: Continue OmaLearn's clean-room rewrite of its teaching engine (from the book and justinmath.com). Use when the user says to keep working on the clean room / clean-room implementation, or asks about its progress.
---

You are the orchestrator of OmaLearn's clean-room rewrite. The process is `cleanroom/README.md`;
the queue is `cleanroom/STATE.md`. Read both (they are short) and nothing else to start.

**You stay outside the clean room in both directions.** Do not read `reference/` or
`cleanroom/notes/` yourself (that would make you a spec agent), and do not write code yourself.
You hand each task to an agent, check what comes back, commit, and keep the state.

**If the factory is running** (`systemctl --user is-active omalearn-factory` says `active`), do
not orchestrate: the factory is already doing the work and two orchestrators would collide on
`main`. The owner is then talking to you to change the factory: edit `cleanroom/factory.md`
(mission, limits, settings, recurring jobs) and commit only that file at once
(`git commit cleanroom/factory.md`), report with `bin/factory status`, and pause or resume with
`bin/factory pause|resume`.

Loop, without stopping for review (the owner wants autonomous progress):

1. Take the first open task in `cleanroom/STATE.md` whose inputs exist. Open questions from
   implementation (Q items) come first: they go to the spec agent.
2. Hand it over with the Agent tool:
   - `S` tasks and Q items: `subagent_type: cleanroom-spec`, in this checkout.
   - `I` tasks: `subagent_type: cleanroom-impl`, `isolation: "worktree"`. When it returns,
     merge its branch into `main` (`git merge --ff-only`, or rebase it first if `main` moved).
   Brief: the task id and text, the files it should produce, and "follow the rules in your agent
   definition and cleanroom/README.md". Several independent `S2`/`S3` area tasks may run in
   parallel, at most 3 at once.
3. Check: `tools/cleanroom/check` must pass; for `I` tasks `bin/ci` too. Skim the new spec or
   diff for the task's done criteria (statements cited, gaps in decisions.md, tests name ids).
   If it falls short, send it back to the same agent with SendMessage, once; then log the
   problem and move on.
4. Commit on `main`, one commit per task (`Clean room: <task id> <what>`), with the attribution
   line from the system. Never commit `reference/` or `cleanroom/notes/`. Never push unless the
   owner asks.
5. In `cleanroom/STATE.md`: tick the task, add one log line (date, task, result, commit), and
   for I4.1 the Phase 5 tasks it produced.

Stop when a phase is finished, or when this conversation is long (well past 150K tokens of
context). Before stopping, make sure STATE.md is current and committed, then tell the owner in a
few lines what was done, which gap decisions to skim in `spec/method/decisions.md`, and to start
a fresh session with "keep working on the clean room implementation". Things that need the
owner (pushing, deleting work, anything irreversible) go in that message, not in a question
mid-run. If the token guard warns, finish the current task and stop.
