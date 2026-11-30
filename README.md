# OmaLearn

![A lesson: the introduction, a worked example and the feedback on an answer, stacked on one page](docs/screenshot.png)

A free, offline tutor that teaches by mastery. A course is a graph of small topics. OmaLearn
finds out what you already know, teaches the next thing you are ready for in short lessons,
and brings back what you learned just before you would forget it. Every answer shows the worked
solution. A course is a folder of plain text files, in any subject and any language.

## Run it

```
bin/setup              # checks the tools and prints install hints for your system
bin/dev                # builds the desktop app and opens the test course with a throwaway data folder
bin/build --desktop    # build/apps/desktop/omalearn
bin/ci                 # builds and tests the core, the command line and (with Qt 6) the desktop app
bin/install            # Arch: installs the package, so OmaLearn shows up in the app launcher
```

`omalearn [--data DIR] [--course PACK]` opens the window. Your courses and your record live in
the platform's app data folder unless you give `--data`. The Courses page adds a course from a
package folder or a pack. When [Claude Code](https://claude.com/claude-code) is installed, it
can also draft a course from your notes or a goal, and give a second opinion on answers you
rated yourself.

## Keys

| Key | Action |
|---|---|
| Enter | Answer, or go on |
| Space | Go on |
| 1–9 | Pick an option, a task or a rating |
| D | Don't know |
| E | Example |
| K | Keep my own rating over the second opinion |
| L | Tasks |
| M | Overview |
| C | Courses |
| Esc | Leave the answer field, or go back |
| Ctrl+Enter | Send a long answer |
| ↑↓ | Scroll |
| ←→ | Scroll the graph |
| ?/F1 | Show or hide the shortcuts |
| Q/Ctrl+Q | Quit |

## Three front ends, one core

All teaching decisions live in the portable C++ core (`core/`). The front ends only show its
screens and keep the files.

- **Desktop** (`apps/desktop`): Qt 6 Quick. It follows the Omarchy theme live, and otherwise
  the system's light or dark mode.
- **Command line** (`apps/cli`): `omalearn course check|build|graph|preview`, `omalearn status`,
  `omalearn study`. The desktop binary includes these commands.
- **Web** (`apps/web`): the core compiled to WebAssembly. Build it with `bin/build --web`.

## More

- [manual/](manual/01-welcome.md): how to study with OmaLearn and how to write a course
- [DOCTRINE.md](DOCTRINE.md): what OmaLearn believes about learning, and why
- [CONTRIBUTING.md](CONTRIBUTING.md): how to work on it
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): how the pieces fit together
- [spec/](spec/): the course format, the screens and the record format
- [AGENTS.md](AGENTS.md): a short brief for coding agents
