# OmaLearn on the web

The core compiled to WebAssembly, and a web UI in plain HTML, CSS and JavaScript modules. No
npm, no bundler, no build step for the UI: only the core is compiled.

```
apps/web/build      # core -> public/omalearn.js + omalearn.wasm (needs Emscripten; sources emsdk if emcc is missing)
apps/web/serve      # serves public/ on a free local port and prints the URL
apps/web/test/run   # Node tests (node --test, no packages); run build first
```

Open `http://localhost:PORT/?course=fixture` for the test course. A learner opens a course
pack (`omalearn course build DIR OUT`) or a course package folder, which the core builds in
the browser; drop either on the page, or link `?course=https://…/pack.json` or a hosted package
folder, `?course=https://…/my-course/` (see `spec/course-format.md`, "Media").

## Layout

- `src/binding.cpp`: embind binding; JSON strings in, `{ok}` or `{error, issues}` out.
- `public/js/core.js`: loads the module; `Runtime`, `buildPack`, `validate` on plain values.
- `public/js/session.js`: runtime + record, no DOM (the tests drive it).
- `public/js/screens.js`: one renderer per screen kind in `spec/screens.md`; `item.js` the
  answer area; `graph.js` the topic map; `text.js` Markdown and TeX.
- `public/js/store.js`: IndexedDB (packs, the record, the open task). The record exports and
  imports as `.jsonl` from the Courses page.
- `public/sw.js`, `manifest.webmanifest`: offline and installable.
- `public/vendor/`: [marked](https://marked.js.org) 18.3.0 and [KaTeX](https://katex.org)
  0.19.1, both MIT, with their licences. KaTeX loads only when a text has `$…$`.

## Deploy

`public/` after a build is a static site: copy it to any static host. Serve `.wasm` as
`application/wasm` (most hosts do). `fixture.json` is for development and can be left out.
