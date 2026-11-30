# Drafting with Claude

This is optional and only on the desktop. When [Claude Code](https://claude.com/claude-code)
is installed and signed in, the Courses page offers **Draft a course with Claude…**. Nothing else
needs setting up, and OmaLearn works the same without it.

Say what you want to learn, add your material (notes, slides, PDFs, a folder), or both. Claude
writes a course package, OmaLearn checks it, sends any problems back for a fix, and adds the
course when it passes. It takes some minutes and runs in the background.

A draft is a start, not a finished course. Every topic is marked as drafted by AI, and its
id starts with `draft.`. Read it, fix what is wrong, and study with care: an AI can be
confidently mistaken. The draft is a normal package in `drafts/` in the data folder, so you
can edit it like any course ([Writing a course](03-writing-a-course.md)).

The same feature gives a second opinion on answers you rated yourself. You always rate first;
only a big disagreement replaces your rating, and K keeps yours. Your answer is sent to Claude
for this, with the question and its model answer.
