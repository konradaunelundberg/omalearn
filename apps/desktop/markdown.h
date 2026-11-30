// Course text is Markdown with TeX between $…$. Qt renders the Markdown; the maths becomes plain
// Unicode in a code span (fractions as a/b, powers as superscripts), which reads well for the
// school-level maths courses use and needs no maths engine.
#pragma once

#include <QString>

/** `text` with each $…$ and $$…$$ turned into a code span of Unicode maths. */
QString markdownForQt(const QString &text);
