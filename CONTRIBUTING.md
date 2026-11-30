# Contributing

Read [DOCTRINE.md](DOCTRINE.md) first: it says what OmaLearn values and how decisions are made.
Pull requests are welcome. They are judged on whether they make OmaLearn better for learners and
simpler to work on. The lead maintainer has the final say.

**Issues are for verified bugs.** Ideas, feature requests and questions go to Discussions. The
best way to propose a feature is a small pull request that shows it.

## Run it

```sh
bin/setup    # checks the tools you need and says how to get the missing ones
bin/dev      # builds and opens the desktop app on the test course
bin/ci       # everything a pull request must pass: build, tests, format check
```

## The few rules

1. **Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) first.** The core is pure C++ with no Qt, no
   clock, no files and no network. Front ends only draw what the core hands them.
2. **Small, focused pull requests.** Discuss a new model, a format change or a big feature in an
   issue first, so nobody's afternoon is wasted.
3. **Pedagogy needs evidence.** Changing what learners are taught or when must name the mechanism
   and the evidence (a paper, a dataset, a simulation). No "learning styles".
4. **Formats are promises.** `spec/` changes keep old course packs and records loading.
5. **Tests come with the change, and `bin/ci` passes on your machine.** Prefer tests that drive a
   whole study session through the core over tests full of mocks.
6. **No new dependencies** without a good reason. Vendored, header-only, MIT/BSD-style only.

Courses are not written in this repository. They are their own repositories in the
[course format](spec/course-format.md); this one carries only test fixtures.

By contributing you agree your work is licensed under the MIT License.
