#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// From minne (MIT, same authors). Turns whatever the learner picks (PDFs, slides, Word files, e-books,
// Canvas exports, notebooks, code, notes, images) into text chunks that keep
// track of where they came from. Pages that carry no text, such as scanned
// slides, become "vision" chunks: Claude reads those pages itself.
namespace ingest {

struct Chunk {
    QString locator;      // "Forelesning 3.pdf › p. 4–6"
    QString role = "material";  // material | syllabus | exam
    QString text;
    QString visionPath;   // file Claude should read instead of the text
    QString visionPages;  // "1-8" for PDFs
};

struct Result {
    QString kind;  // pdf, pptx, docx, epub, canvas, zip, text, code, image, ...
    QList<Chunk> chunks;
    QStringList warnings;
    QString error;
};

// Extracts `path`. Archives are unpacked under `workDir`, which must be
// inside the course's sources folder so Claude may read files from there.
Result extract(const QString &path, const QString &workDir);

// A role guessed from a file name: syllabi and learning outcomes steer what
// matters, past exams show what gets asked.
QString roleForName(const QString &name);

// Splits long text on paragraph boundaries into pieces of about `maxChars`.
QStringList split(const QString &text, int maxChars = 6000);

// Plain text from HTML, keeping headings, lists and code as Markdown.
QString htmlToText(const QString &html);

bool isSupported(const QString &path);

}  // namespace ingest
