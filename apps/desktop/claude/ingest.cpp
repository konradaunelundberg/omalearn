#include "ingest.h"

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QUrl>
#include <QAtomicInt>
#include <QRegularExpression>
#include <QXmlStreamReader>

namespace ingest {

static const QStringList kTextSuffixes{"txt", "md", "markdown", "rst", "org", "tex", "csv", "tsv"};
static const QHash<QString, QString> kCodeSuffixes{
    {"py", "python"},   {"java", "java"},   {"kt", "kotlin"},     {"c", "c"},           {"h", "c"},
    {"cpp", "cpp"},     {"cc", "cpp"},      {"hpp", "cpp"},       {"cs", "csharp"},     {"js", "javascript"},
    {"ts", "typescript"}, {"tsx", "tsx"},   {"jsx", "jsx"},       {"go", "go"},         {"rs", "rust"},
    {"rb", "ruby"},     {"php", "php"},     {"swift", "swift"},   {"scala", "scala"},   {"hs", "haskell"},
    {"sql", "sql"},     {"sh", "bash"},     {"r", "r"},           {"m", "matlab"},      {"lua", "lua"},
    {"ml", "ocaml"},    {"ex", "elixir"},   {"clj", "clojure"},   {"dart", "dart"},     {"asm", "asm"},
    {"s", "asm"},       {"v", "verilog"},   {"vhd", "vhdl"},      {"pl", "prolog"},     {"css", "css"},
    {"json", "json"},   {"yaml", "yaml"},   {"yml", "yaml"},      {"toml", "toml"},     {"xml", "xml"}};
static const QStringList kImageSuffixes{"png", "jpg", "jpeg", "webp", "gif"};
static const QStringList kHtmlSuffixes{"html", "htm", "xhtml"};

static const int kMaxDepth = 4;

QString roleForName(const QString &name) {
    static const QRegularExpression syllabus(
        "syllabus|emnebeskrivelse|emneside|l[æa]ringsutbytte|learning[ _-]?outcome|pensum|reading[ _-]?list|"
        "course[ _-]?(description|outline|plan)|undervisningsplan|leseliste",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression exam("eksamen|exam|midterm|midtveis|pr[øo]ve|quiz|tentamen|past[ _-]?paper",
                                         QRegularExpression::CaseInsensitiveOption);
    if (syllabus.match(name).hasMatch())
        return "syllabus";
    if (exam.match(name).hasMatch())
        return "exam";
    return "material";
}

bool isSupported(const QString &path) {
    const QString s = QFileInfo(path).suffix().toLower();
    return s == "pdf" || s == "docx" || s == "pptx" || s == "odt" || s == "odp" || s == "epub" || s == "imscc" ||
           s == "zip" || s == "ipynb" || kTextSuffixes.contains(s) || kCodeSuffixes.contains(s) ||
           kImageSuffixes.contains(s) || kHtmlSuffixes.contains(s) || QFileInfo(path).isDir();
}

QStringList split(const QString &text, int maxChars) {
    QStringList out;
    const QStringList paragraphs = text.split(QRegularExpression("\\n\\s*\\n"));
    QString current;
    for (QString p : paragraphs) {
        p = p.trimmed();
        if (p.isEmpty())
            continue;
        // A single paragraph longer than the limit is cut on line breaks, and
        // as a last resort hard-cut.
        while (p.size() > maxChars) {
            int cut = p.lastIndexOf('\n', maxChars);
            if (cut < maxChars / 2)
                cut = p.lastIndexOf(' ', maxChars);
            if (cut < maxChars / 2)
                cut = maxChars;
            if (!current.isEmpty()) {
                out << current;
                current.clear();
            }
            out << p.left(cut).trimmed();
            p = p.mid(cut).trimmed();
        }
        if (current.size() + p.size() + 2 > maxChars && !current.isEmpty()) {
            out << current;
            current.clear();
        }
        current += (current.isEmpty() ? "" : "\n\n") + p;
    }
    if (!current.trimmed().isEmpty())
        out << current;
    return out;
}

static QString decodeEntities(QString s) {
    static const QHash<QString, QString> named{{"amp", "&"},   {"lt", "<"},     {"gt", ">"},     {"quot", "\""},
                                               {"apos", "'"},  {"nbsp", " "},   {"aelig", "æ"},  {"AElig", "Æ"},
                                               {"oslash", "ø"}, {"Oslash", "Ø"}, {"aring", "å"},  {"Aring", "Å"},
                                               {"ndash", "–"}, {"mdash", "—"},  {"hellip", "…"}, {"laquo", "«"},
                                               {"raquo", "»"}, {"rsquo", "’"},  {"lsquo", "‘"},  {"rdquo", "”"},
                                               {"ldquo", "“"}, {"times", "×"},  {"rarr", "→"},   {"larr", "←"},
                                               {"le", "≤"},    {"ge", "≥"},     {"ne", "≠"},     {"middot", "·"},
                                               {"bull", "•"},  {"copy", "©"},   {"deg", "°"},    {"euro", "€"}};
    static const QRegularExpression entity("&(#x?[0-9a-fA-F]+|[a-zA-Z]+);");
    QString out;
    qsizetype last = 0;
    auto it = entity.globalMatch(s);
    while (it.hasNext()) {
        const auto m = it.next();
        out += s.mid(last, m.capturedStart() - last);
        const QString name = m.captured(1);
        if (name.startsWith('#')) {
            bool ok = false;
            const uint code = name.startsWith("#x") || name.startsWith("#X") ? name.mid(2).toUInt(&ok, 16)
                                                                              : name.mid(1).toUInt(&ok, 10);
            out += ok ? QString::fromUcs4(reinterpret_cast<const char32_t *>(&code), 1) : m.captured(0);
        } else {
            out += named.value(name, m.captured(0));
        }
        last = m.capturedEnd();
    }
    out += s.mid(last);
    return out;
}

QString htmlToText(const QString &input) {
    QString h = input;
    auto re = [](const char *pattern) {
        return QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption |
                                               QRegularExpression::DotMatchesEverythingOption);
    };
    h.remove(re("<!--.*?-->"));
    h.remove(re("<(script|style|head|nav|footer)[^>]*>.*?</\\1>"));
    // Code blocks keep their line breaks and become fenced Markdown.
    h.replace(re("<pre[^>]*>(.*?)</pre>"), "\n\n```\n\\1\n```\n\n");
    for (int level = 1; level <= 6; ++level)
        h.replace(re(QString("<h%1[^>]*>(.*?)</h%1>").arg(level).toUtf8().constData()),
                  QString("\n\n%1 \\1\n\n").arg(QString(level, '#')));
    h.replace(re("<li[^>]*>"), "\n- ");
    h.replace(re("<br\\s*/?>"), "\n");
    h.replace(re("</(p|div|tr|ul|ol|table|section|article|blockquote|dd|dt)>"), "\n\n");
    h.replace(re("</t[dh]>"), " | ");
    h.replace(re("<(strong|b)\\b[^>]*>(.*?)</\\1>"), "**\\2**");
    h.replace(re("<code[^>]*>(.*?)</code>"), "`\\1`");
    h.replace(re("<img[^>]*alt=\"([^\"]+)\"[^>]*>"), "[image: \\1]");
    h.remove(re("<[^>]+>"));
    h = decodeEntities(h);
    h.replace(QRegularExpression("[ \\t]+\\n"), "\n");
    h.replace(QRegularExpression("\\n{3,}"), "\n\n");
    return h.trimmed();
}

static QString readFile(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readAll());
}

static bool run(const QString &program, const QStringList &args, QByteArray *out, QString *error,
                int timeoutMs = 120000) {
    QProcess p;
    p.start(program, args);
    if (!p.waitForStarted(5000)) {
        *error = QObject::tr("%1 is not installed.").arg(program);
        return false;
    }
    p.closeWriteChannel();
    if (!p.waitForFinished(timeoutMs)) {
        p.kill();
        *error = QObject::tr("%1 took too long.").arg(program);
        return false;
    }
    if (out)
        *out = p.readAllStandardOutput();
    if (p.exitCode() != 0) {
        *error = QString::fromUtf8(p.readAllStandardError()).trimmed().left(300);
        if (error->isEmpty())
            *error = QObject::tr("%1 failed.").arg(program);
        return false;
    }
    return true;
}

static bool unpack(const QString &archive, const QString &dir, QString *error) {
    QDir().mkpath(dir);
    return run("bsdtar", {"-xf", archive, "-C", dir}, nullptr, error, 300000);
}

static void addChunks(Result &r, const QString &locator, const QString &text, const QString &role) {
    const QStringList parts = split(text);
    for (int i = 0; i < parts.size(); ++i) {
        Chunk c;
        c.locator = parts.size() > 1 ? QString("%1 (%2/%3)").arg(locator).arg(i + 1).arg(parts.size()) : locator;
        c.text = parts[i];
        c.role = role;
        r.chunks << c;
    }
}

static QString pageRange(int first, int last) {
    return first == last ? QObject::tr("p. %1").arg(first) : QObject::tr("p. %1–%2").arg(first).arg(last);
}

static void extractPdf(Result &r, const QString &path, const QString &label, const QString &role) {
    QByteArray out;
    QString error;
    if (!run("pdftotext", {"-enc", "UTF-8", path, "-"}, &out, &error)) {
        r.error = error;
        return;
    }
    QStringList pages = QString::fromUtf8(out).split('\f');
    if (!pages.isEmpty() && pages.last().trimmed().isEmpty())
        pages.removeLast();
    int imagePages = 0;
    for (const QString &page : pages)
        imagePages += page.simplified().size() < 80;

    // Mostly-image PDFs (scans, slide decks exported as pictures) go to
    // Claude page by page; it reads diagrams and handwriting far better than OCR.
    if (pages.isEmpty() || imagePages * 10 >= pages.size() * 4) {
        const int total = qMax(1, int(pages.size()));
        for (int first = 1; first <= total; first += 8) {
            const int last = qMin(total, first + 7);
            Chunk c;
            c.locator = label + " › " + pageRange(first, last);
            c.visionPath = path;
            c.visionPages = QString("%1-%2").arg(first).arg(last);
            c.role = role;
            r.chunks << c;
        }
        r.warnings << QObject::tr("%1 has little text, so Claude will read its pages as images.").arg(label);
        return;
    }

    // Group pages into chunks of about 6000 characters, remembering the range.
    QString current;
    int first = 1;
    for (int i = 0; i < pages.size(); ++i) {
        QString page = pages[i];
        page.replace(QRegularExpression("[ \\t]{2,}"), " ");
        page = page.trimmed();
        if (!current.isEmpty() && current.size() + page.size() > 6000) {
            addChunks(r, label + " › " + pageRange(first, i), current, role);
            current.clear();
            first = i + 1;
        }
        current += (current.isEmpty() ? "" : "\n\n") + page;
    }
    if (!current.trimmed().isEmpty())
        addChunks(r, label + " › " + pageRange(first, int(pages.size())), current, role);
}

// Paragraph text from Office Open XML (docx) or OpenDocument (odt/odp).
static QString officeXmlText(const QString &xml, bool openDocument) {
    QXmlStreamReader reader(xml);
    QString out, paragraph;
    int heading = 0;
    const QString para = openDocument ? "p" : "p";
    while (!reader.atEnd()) {
        reader.readNext();
        const QStringView name = reader.name();
        if (reader.isStartElement()) {
            if (name == para || (openDocument && name == QLatin1String("h"))) {
                paragraph.clear();
                heading = 0;
                if (openDocument && name == QLatin1String("h"))
                    heading = qMax(1, reader.attributes().value("text:outline-level").toInt());
            } else if (!openDocument && name == QLatin1String("pStyle")) {
                const QString style = reader.attributes().value("w:val").toString();
                static const QRegularExpression h("(?:heading|overskrift|title)\\s*(\\d?)",
                                                  QRegularExpression::CaseInsensitiveOption);
                const auto m = h.match(style);
                if (m.hasMatch())
                    heading = m.captured(1).isEmpty() ? 1 : m.captured(1).toInt();
            } else if (name == QLatin1String("tab")) {
                paragraph += '\t';
            } else if (name == QLatin1String("br") || name == QLatin1String("line-break")) {
                paragraph += '\n';
            } else if (name == QLatin1String("s") && openDocument) {
                paragraph += ' ';
            }
        } else if (reader.isCharacters() && !reader.isWhitespace()) {
            paragraph += reader.text();
        } else if (reader.isCharacters()) {
            paragraph += reader.text();
        } else if (reader.isEndElement() && (name == para || (openDocument && name == QLatin1String("h")))) {
            const QString t = paragraph.trimmed();
            if (!t.isEmpty())
                out += (heading > 0 ? QString(qMin(heading, 6), '#') + " " : QString()) + t + "\n\n";
            paragraph.clear();
        }
    }
    return out;
}

// Text runs (<a:t>) from a DrawingML part, one line per paragraph.
static QString drawingText(const QString &xml) {
    QXmlStreamReader reader(xml);
    QString out, line;
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name() == QLatin1String("t"))
            line += reader.readElementText();
        else if (reader.isEndElement() && reader.name() == QLatin1String("p")) {
            if (!line.trimmed().isEmpty())
                out += line.trimmed() + "\n";
            line.clear();
        }
    }
    return out.trimmed();
}

static QStringList naturalSorted(QStringList list) {
    QCollator collator;
    collator.setNumericMode(true);
    std::sort(list.begin(), list.end(), collator);
    return list;
}

static void extractPptx(Result &r, const QString &dir, const QString &label, const QString &role) {
    const QStringList slides = naturalSorted(QDir(dir + "/ppt/slides").entryList({"slide*.xml"}, QDir::Files));
    QString current;
    int first = 1, number = 0, textChars = 0;
    for (const QString &file : slides) {
        ++number;
        QString text = drawingText(readFile(dir + "/ppt/slides/" + file));
        const QString notes = drawingText(readFile(dir + "/ppt/notesSlides/notesSlide" +
                                                   file.mid(5)));  // slideN.xml -> notesSlideN.xml
        textChars += text.size();
        text = QObject::tr("Slide %1").arg(number) + ":\n" + text;
        if (!notes.isEmpty())
            text += "\n" + QObject::tr("Speaker notes") + ": " + notes;
        if (!current.isEmpty() && current.size() + text.size() > 6000) {
            addChunks(r, label + " › " + QObject::tr("slides %1–%2").arg(first).arg(number - 1), current, role);
            current.clear();
            first = number;
        }
        current += (current.isEmpty() ? "" : "\n\n") + text;
    }
    if (!current.isEmpty())
        addChunks(r, label + " › " + QObject::tr("slides %1–%2").arg(first).arg(number), current, role);
    if (number > 0 && textChars / number < 30)
        r.warnings << QObject::tr("%1 is mostly pictures; export it as PDF for Claude to read the images.").arg(label);
}

static void extractEpub(Result &r, const QString &dir, const QString &label, const QString &role) {
    QXmlStreamReader container(readFile(dir + "/META-INF/container.xml"));
    QString opfPath;
    while (!container.atEnd() && opfPath.isEmpty()) {
        container.readNext();
        if (container.isStartElement() && container.name() == QLatin1String("rootfile"))
            opfPath = container.attributes().value("full-path").toString();
    }
    if (opfPath.isEmpty()) {
        r.error = QObject::tr("This e-book has no table of contents (container.xml).");
        return;
    }
    const QString base = QFileInfo(dir + "/" + opfPath).absolutePath();
    QXmlStreamReader opf(readFile(dir + "/" + opfPath));
    QHash<QString, QString> manifest;
    QStringList spine;
    while (!opf.atEnd()) {
        opf.readNext();
        if (!opf.isStartElement())
            continue;
        if (opf.name() == QLatin1String("item"))
            manifest.insert(opf.attributes().value("id").toString(), opf.attributes().value("href").toString());
        else if (opf.name() == QLatin1String("itemref"))
            spine << opf.attributes().value("idref").toString();
    }
    int chapter = 0;
    for (const QString &id : spine) {
        const QString href = QUrl::fromPercentEncoding(manifest.value(id).toUtf8());
        if (href.isEmpty())
            continue;
        const QString html = readFile(base + "/" + href);
        const QString text = htmlToText(html);
        if (text.size() < 200)
            continue;  // covers, title pages, blank separators
        ++chapter;
        static const QRegularExpression heading("^#+ (.+)$", QRegularExpression::MultilineOption);
        const auto m = heading.match(text);
        const QString title = m.hasMatch() ? m.captured(1).left(80) : QObject::tr("part %1").arg(chapter);
        addChunks(r, label + " › " + title, text, role);
    }
}

static void extractNotebook(Result &r, const QString &path, const QString &label, const QString &role) {
    const QJsonObject nb = QJsonDocument::fromJson(readFile(path).toUtf8()).object();
    const QString lang = nb.value("metadata").toObject().value("kernelspec").toObject().value("language").toString("python");
    QString text;
    for (const QJsonValue &cellValue : nb.value("cells").toArray()) {
        const QJsonObject cell = cellValue.toObject();
        QString source;
        const QJsonValue s = cell.value("source");
        if (s.isArray())
            for (const QJsonValue &line : s.toArray())
                source += line.toString();
        else
            source = s.toString();
        if (cell.value("cell_type").toString() == "code")
            text += "```" + lang + "\n" + source.trimmed() + "\n```\n\n";
        else
            text += source.trimmed() + "\n\n";
    }
    addChunks(r, label, text, role);
}

static void extractInto(Result &r, const QString &path, const QString &label, const QString &workDir, int depth,
                        const QString &inheritedRole);

// Canvas common cartridge: follow the module order in imsmanifest.xml, then
// pick up any files the modules don't reference.
static void extractCanvas(Result &r, const QString &dir, const QString &label, const QString &workDir, int depth) {
    QXmlStreamReader manifest(readFile(dir + "/imsmanifest.xml"));
    QStringList itemOrder;           // identifierref in module order
    QHash<QString, QString> itemTitle;
    QHash<QString, QStringList> resourceFiles;
    QString currentItemRef, currentResource;
    bool inItem = false;
    while (!manifest.atEnd()) {
        manifest.readNext();
        if (manifest.isStartElement()) {
            const auto a = manifest.attributes();
            if (manifest.name() == QLatin1String("item")) {
                currentItemRef = a.value("identifierref").toString();
                inItem = true;
                if (!currentItemRef.isEmpty())
                    itemOrder << currentItemRef;
            } else if (manifest.name() == QLatin1String("title") && inItem && !currentItemRef.isEmpty()) {
                itemTitle.insert(currentItemRef, manifest.readElementText().trimmed());
            } else if (manifest.name() == QLatin1String("resource")) {
                currentResource = a.value("identifier").toString();
                const QString href = a.value("href").toString();
                if (!href.isEmpty())
                    resourceFiles[currentResource] << href;
            } else if (manifest.name() == QLatin1String("file") && !currentResource.isEmpty()) {
                const QString href = a.value("href").toString();
                if (!resourceFiles[currentResource].contains(href))
                    resourceFiles[currentResource] << href;
            }
        } else if (manifest.isEndElement() && manifest.name() == QLatin1String("item")) {
            inItem = false;
        }
    }

    QStringList ordered;
    for (const QString &ref : itemOrder)
        for (const QString &file : resourceFiles.value(ref))
            if (!ordered.contains(file))
                ordered << file;
    // The syllabus first, since it says what the course is for.
    if (QFileInfo::exists(dir + "/course_settings/syllabus.html"))
        ordered.prepend("course_settings/syllabus.html");

    QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
    QStringList rest;
    while (it.hasNext()) {
        const QString rel = QDir(dir).relativeFilePath(it.next());
        if (!ordered.contains(rel))
            rest << rel;
    }
    ordered += naturalSorted(rest);

    for (const QString &rel : ordered) {
        if (rel.startsWith("course_settings/") && rel != "course_settings/syllabus.html")
            continue;  // Canvas settings, rubrics and assignment groups as XML
        const QString suffix = QFileInfo(rel).suffix().toLower();
        if (suffix == "xml" || suffix == "qti" || rel == "imsmanifest.xml")
            continue;
        const QString full = dir + "/" + rel;
        if (!QFileInfo::exists(full) || !isSupported(full))
            continue;
        const QString role = rel == "course_settings/syllabus.html" ? "syllabus" : roleForName(rel);
        extractInto(r, full, label + " › " + QFileInfo(rel).fileName(), workDir, depth + 1, role);
    }
}

static void extractInto(Result &r, const QString &path, const QString &label, const QString &workDir, int depth,
                        const QString &inheritedRole) {
    const QFileInfo info(path);
    const QString suffix = info.suffix().toLower();
    QString role = roleForName(info.fileName());
    if (role == "material" && !inheritedRole.isEmpty())
        role = inheritedRole;
    if (depth > kMaxDepth)
        return;

    if (info.isDir()) {
        QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
        QStringList files;
        while (it.hasNext())
            files << it.next();
        for (const QString &file : naturalSorted(files))
            if (isSupported(file))
                extractInto(r, file, label + " › " + QDir(path).relativeFilePath(file), workDir, depth + 1, role);
        return;
    }

    if (suffix == "pdf") {
        Result inner;
        extractPdf(inner, path, label, role);
        r.chunks += inner.chunks;
        r.warnings += inner.warnings;
        if (!inner.error.isEmpty())
            r.warnings << label + ": " + inner.error;
        return;
    }
    if (kTextSuffixes.contains(suffix)) {
        addChunks(r, label, readFile(path), role);
        return;
    }
    if (kCodeSuffixes.contains(suffix)) {
        addChunks(r, label, "```" + kCodeSuffixes.value(suffix) + "\n" + readFile(path) + "\n```", role);
        return;
    }
    if (kHtmlSuffixes.contains(suffix)) {
        const QString html = readFile(path);
        static const QRegularExpression title("<title>(.*?)</title>", QRegularExpression::CaseInsensitiveOption);
        const auto m = title.match(html);
        const QString text = htmlToText(html);
        if (!text.isEmpty())
            addChunks(r, m.hasMatch() ? label + " (" + m.captured(1).trimmed() + ")" : label,
                      (m.hasMatch() ? "# " + m.captured(1).trimmed() + "\n\n" : QString()) + text, role);
        return;
    }
    if (suffix == "ipynb") {
        extractNotebook(r, path, label, role);
        return;
    }
    if (kImageSuffixes.contains(suffix)) {
        Chunk c;
        c.locator = label;
        c.visionPath = path;
        c.role = role;
        r.chunks << c;
        return;
    }

    // Everything else here is a zip container: unpack it beside the copy.
    if (suffix == "docx" || suffix == "pptx" || suffix == "odt" || suffix == "odp" || suffix == "epub" ||
        suffix == "zip" || suffix == "imscc") {
        static QAtomicInt counter;
        const QString dir = workDir + QString("/%1-%2").arg(info.completeBaseName()).arg(counter.fetchAndAddRelaxed(1) + 1);
        QString error;
        if (!unpack(path, dir, &error)) {
            r.warnings << QObject::tr("Could not unpack %1: %2").arg(label, error);
            return;
        }
        if (suffix == "docx")
            addChunks(r, label, officeXmlText(readFile(dir + "/word/document.xml"), false), role);
        else if (suffix == "odt")
            addChunks(r, label, officeXmlText(readFile(dir + "/content.xml"), true), role);
        else if (suffix == "odp")
            addChunks(r, label, officeXmlText(readFile(dir + "/content.xml"), true), role);
        else if (suffix == "pptx")
            extractPptx(r, dir, label, role);
        else if (suffix == "epub")
            extractEpub(r, dir, label, role);
        else if (QFileInfo::exists(dir + "/imsmanifest.xml"))
            extractCanvas(r, dir, label, workDir, depth);
        else
            extractInto(r, dir, label, workDir, depth, role);
        return;
    }
    r.warnings << QObject::tr("Skipped %1: OmaLearn cannot read this kind of file.").arg(label);
}

Result extract(const QString &path, const QString &workDir) {
    Result r;
    const QFileInfo info(path);
    if (!info.exists()) {
        r.error = QObject::tr("%1 does not exist.").arg(path);
        return r;
    }
    const QString suffix = info.suffix().toLower();
    r.kind = info.isDir() ? "folder" : suffix == "imscc" ? "canvas" : suffix;
    if (suffix == "zip") {
        QByteArray listing;
        QString error;
        if (run("bsdtar", {"-tf", path}, &listing, &error) && listing.contains("imsmanifest.xml"))
            r.kind = "canvas";
    }
    QDir().mkpath(workDir);
    extractInto(r, path, info.fileName(), workDir, 0, {});
    if (r.chunks.isEmpty() && r.error.isEmpty())
        r.error = r.warnings.isEmpty() ? QObject::tr("No text found in %1.").arg(info.fileName()) : r.warnings.join(" ");
    return r;
}

}  // namespace ingest
