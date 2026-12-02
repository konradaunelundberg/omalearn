# Course queue

Course tasks for the studio (process: `studio/README.md`), ordered by deadline, earliest first.
Each session takes the first open task. Mark `[x]` when done and add a line to the log. A task
names its course, genre, hours budget and deadline. Private courses (`courses/private/`) keep
their own queue there and are never listed here.

## Owner

Nothing here needs the owner.

## Queue

- [x] S0 (2026-12-02) Build the studio: the process (`studio/README.md`), the genres mathematics
  and philosophy, the release gate `tools/course/gate`, the opt-in `tools/course/model-check`
  and the study-time simulation `tools/course/studytime`.

No public course tasks yet.

## Log

- 2026-12-02 S0: studio built. The gate passes on `tests/fixtures/course`, its findings waived
  with reasons in its `gate.yaml` (a made-up test course whose shape the tests rely on).
