#include "claude/drafter.h"
#include "claude/ingest.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QThread>
#include <QUrl>

namespace {

const int ATTEMPTS = 3;
/** About 100k tokens of material: room for the draft in one answer. */
const int MATERIAL_CHARS = 400000;

QString readText(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

bool writeText(const QString &path, const QByteArray &bytes)
{
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
}

QJsonObject schema()
{
    const QJsonObject file{{"type", "object"},
                           {"properties", QJsonObject{{"path", QJsonObject{{"type", "string"}}},
                                                      {"text", QJsonObject{{"type", "string"}}}}},
                           {"required", QJsonArray{"path", "text"}},
                           {"additionalProperties", false}};
    return {{"type", "object"},
            {"properties", QJsonObject{{"files", QJsonObject{{"type", "array"}, {"items", file}}}}},
            {"required", QJsonArray{"files"}},
            {"additionalProperties", false}};
}

omalearn::PackageFiles packageOf(const QJsonArray &files)
{
    omalearn::PackageFiles out;
    for (const QJsonValue &f : files)
        out[f["path"].toString().toStdString()] = f["text"].toString().toStdString();
    return out;
}

QJsonArray filesOf(const omalearn::PackageFiles &package)
{
    QJsonArray out;
    for (const auto &[path, text] : package)
        out.append(QJsonObject{{"path", QString::fromStdString(path)}, {"text", QString::fromStdString(text)}});
    return out;
}

} // namespace

Drafter::Drafter(const QString &dataDir, QObject *parent) : QObject(parent), m_data(dataDir)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Drafter::attempt);
    const QJsonObject saved = QJsonDocument::fromJson(readText(jobDir() + "/job.json").toUtf8()).object();
    if (saved.isEmpty() || !available())
        return;
    m_job = saved;
    if (!QFile::exists(jobDir() + "/material.md"))
        QTimer::singleShot(0, this, &Drafter::ingest);
    else
        waitUntil(qint64(m_job["notBefore"].toDouble()));
}

QString Drafter::jobDir() const { return m_data + "/drafts/job"; }

void Drafter::save() { writeText(jobDir() + "/job.json", QJsonDocument(m_job).toJson()); }

void Drafter::setStatus(const QString &status)
{
    m_status = status;
    emit changed();
}

void Drafter::start(const QStringList &paths, const QString &goal)
{
    if (busy() || !available())
        return;
    QJsonArray files;
    for (const QString &p : paths)
        files.append(p.startsWith("file:") ? QUrl(p).toLocalFile() : p);
    if (files.isEmpty() && goal.trimmed().isEmpty())
        return;
    QDir(jobDir()).removeRecursively();
    m_problem.clear();
    m_job = {{"goal", goal.trimmed()}, {"paths", files}, {"attempt", 0}, {"waits", 0}};
    save();
    ingest();
}

void Drafter::cancel()
{
    m_timer.stop();
    delete m_call;
    m_job = {};
    QDir(jobDir()).removeRecursively();
    setStatus({});
}

/** Reads the material into material.md (on a thread: PDFs and archives take a while). */
void Drafter::ingest()
{
    setStatus(tr("Reading your material…"));
    const QStringList paths = m_job["paths"].toVariant().toStringList();
    const QString dir = jobDir();
    QThread *thread = QThread::create([paths, dir] {
        QString material, vision;
        for (const QString &path : paths) {
            const ingest::Result r = ingest::extract(path, dir + "/unpacked");
            for (const ingest::Chunk &c : r.chunks) {
                if (!c.visionPath.isEmpty())
                    vision += "- " + c.visionPath + (c.visionPages.isEmpty() ? "" : " (pages " + c.visionPages + ")") + "\n";
                else
                    material += "## " + c.locator + "\n\n" + c.text + "\n\n";
            }
            for (const QString &w : r.warnings + (r.error.isEmpty() ? QStringList() : QStringList{r.error}))
                material += "(note: " + w + ")\n\n";
        }
        if (material.size() > MATERIAL_CHARS)
            material = material.left(MATERIAL_CHARS) + "\n\n(The rest of the material was cut for length.)\n";
        if (!vision.isEmpty())
            material += "## Pages to read yourself\n\nThese have little text; read them with the Read tool:\n" + vision;
        writeText(dir + "/material.md", material.toUtf8());
    });
    connect(thread, &QThread::finished, this, [this, thread] {
        thread->deleteLater();
        if (busy())
            attempt();
    });
    thread->start();
}

void Drafter::attempt()
{
    if (!busy() || m_call)
        return;
    const int n = m_job["attempt"].toInt();
    setStatus(n == 0 ? tr("Claude is drafting your course…") : tr("Claude is fixing the draft (try %1 of %2)…").arg(n + 1).arg(ATTEMPTS));

    ClaudeRequest request;
    request.system = readText(":/claude/draft.md") + readText(":/spec/course-format.md");
    QString prompt;
    if (!m_job["goal"].toString().isEmpty())
        prompt += "# What the learner wants to learn\n\n" + m_job["goal"].toString() + "\n\n";
    const QString material = readText(jobDir() + "/material.md");
    if (!material.trimmed().isEmpty())
        prompt += "# The material\n\n" + material + "\n";
    if (m_job.contains("issues")) {
        prompt += "# Your earlier draft\n\n" + QString::fromUtf8(QJsonDocument(m_job["previous"].toArray()).toJson()) +
                  "\n# Issues found by the check\n\n" + m_job["issues"].toVariant().toStringList().join("\n") + "\n";
    }
    request.prompt = prompt;
    request.schema = schema();
    if (material.contains("## Pages to read yourself")) {
        for (const QString &p : m_job["paths"].toVariant().toStringList())
            request.readDirs << (QFileInfo(p).isDir() ? p : QFileInfo(p).path());
        request.readDirs << jobDir() + "/unpacked";
    }
    m_call = new ClaudeCall(request, this);
    connect(m_call, &ClaudeCall::finished, this, &Drafter::finished);
    m_call->start();
}

void Drafter::finished(const ClaudeResult &result)
{
    m_call->deleteLater();
    m_call = nullptr;
    if (result.rateLimited) {
        // Subscription limits reset on their own: wait, and try again.
        const int waits = m_job["waits"].toInt() + 1;
        m_job["waits"] = waits;
        const qint64 at = QDateTime::currentMSecsSinceEpoch() + qint64(qMin(60, 10 * waits)) * 60000;
        m_job["notBefore"] = double(at);
        save();
        setStatus(tr("Claude's usage limit is reached. Trying again at %1.")
                      .arg(QDateTime::fromMSecsSinceEpoch(at).toString("HH:mm")));
        waitUntil(at);
        return;
    }
    if (result.authProblem)
        return fail(result.error);

    const int n = m_job["attempt"].toInt() + 1;
    m_job["attempt"] = n;
    QStringList issues;
    omalearn::PackageFiles files;
    if (!result.ok) {
        issues << result.error;
    } else {
        files = packageOf(result.output["files"].toArray());
        issues = check(files);
        if (issues.isEmpty())
            return install(files);
        m_job["issues"] = QJsonArray::fromStringList(issues);
        m_job["previous"] = filesOf(files);
    }
    if (n >= ATTEMPTS)
        return fail(tr("Claude's draft still had problems after %1 tries: %2").arg(ATTEMPTS).arg(issues.mid(0, 3).join(" ")));
    save();
    waitUntil(result.ok ? 0 : QDateTime::currentMSecsSinceEpoch() + 30000);
}

void Drafter::waitUntil(qint64 msecsSinceEpoch)
{
    m_timer.start(int(qBound(qint64(0), msecsSinceEpoch - QDateTime::currentMSecsSinceEpoch(), qint64(3600000))));
}

QStringList Drafter::check(const omalearn::PackageFiles &files)
{
    QStringList out;
    for (const auto &[path, text] : files) {
        const QString p = QString::fromStdString(path);
        if (p != "course.yaml" && !(p.startsWith("topics/") && p.endsWith(".yaml") && p.count('/') == 1))
            out << QString("error: %1: not a file of a course package (course.yaml, topics/<id>.yaml)").arg(p);
    }
    for (const omalearn::Issue &i : omalearn::validate(files))
        if (i.error)
            out << QString::fromStdString(omalearn::issueText(i));
    if (!out.isEmpty())
        return out;
    const nlohmann::json pack = omalearn::buildPack(files);
    for (const nlohmann::json &t : pack["topics"])
        if (!t.contains("provenance") || t["provenance"].value("draftedBy", "") != "ai")
            out << QString("error: topics/%1.yaml: provenance.draftedBy: must be ai").arg(QString::fromStdString(t["id"]));
    return out;
}

void Drafter::install(const omalearn::PackageFiles &files)
{
    const nlohmann::json pack = omalearn::buildPack(files);
    const QString id = QString::fromStdString(pack["id"].get<std::string>());
    // The package stays beside the courses, for the learner to read, edit and rebuild.
    const QString package = m_data + "/drafts/" + id;
    QDir(package).removeRecursively();
    bool ok = true;
    for (const auto &[path, text] : files)
        ok = ok && writeText(package + "/" + QString::fromStdString(path), QByteArray::fromStdString(text));
    ok = ok && writeText(m_data + "/courses/" + id + ".json", QByteArray::fromStdString(pack.dump() + "\n"));
    if (!ok)
        return fail(tr("Could not save the drafted course in %1.").arg(m_data));
    m_job = {};
    QDir(jobDir()).removeRecursively();
    setStatus({});
    emit drafted(id);
}

void Drafter::fail(const QString &problem)
{
    m_job = {};
    QDir(jobDir()).removeRecursively();
    m_problem = problem;
    setStatus({});
}
