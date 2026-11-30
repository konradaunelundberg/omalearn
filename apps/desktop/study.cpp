#include "study.h"
#include "claude/claude.h"
#include "claude/opinion.h"
#include "markdown.h"

#include <omalearn/course.h>

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QUrl>

#include <algorithm>
#include <functional>
#include <map>

using json = nlohmann::json;

namespace {

/** Now, in days since the Unix epoch, as the command line counts them. */
double now() { return double(QDateTime::currentMSecsSinceEpoch()) / 86400000.0; }

QVariant toVariant(const json &j) { return QJsonDocument::fromJson(QByteArray::fromStdString(json::array({j}).dump())).array().first().toVariant(); }

json fromVariant(const QVariant &v)
{
    return json::parse(QJsonDocument(QJsonArray{QJsonValue::fromVariant(v)}).toJson(QJsonDocument::Compact).toStdString())[0];
}

QByteArray readBytes(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool writeAtomically(const QString &path, const QByteArray &bytes)
{
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
}

QString localPath(const QString &pathOrUrl) { return pathOrUrl.startsWith("file:") ? QUrl(pathOrUrl).toLocalFile() : pathOrUrl; }

QString issuesText(const omalearn::CourseError &e)
{
    QStringList lines;
    for (const omalearn::Issue &i : e.issues)
        if (i.error && lines.size() < 6)
            lines << QString::fromStdString(omalearn::issueText(i));
    return lines.join("\n");
}

/**
 * Rows for drawing the topic graph: each topic one row below its deepest prerequisite, and
 * within a row ordered by where its prerequisites sit, so lines cross less.
 */
QVariantMap layout(const json &graph)
{
    const json &topics = graph["topics"];
    std::map<std::string, int> index;
    for (size_t i = 0; i < topics.size(); ++i)
        index[topics[i]["id"]] = int(i);
    std::vector<std::vector<int>> parents(topics.size());
    QVariantList edges;
    for (const json &l : graph["links"]) {
        const int from = index.at(l["from"]), to = index.at(l["to"]);
        parents[size_t(to)].push_back(from);
        edges.append(QVariant(QVariantList{from, to}));
    }
    std::vector<int> row(topics.size(), -1);
    std::function<int(int)> depth = [&](int t) {
        if (row[size_t(t)] < 0) {
            int r = 0;
            for (int p : parents[size_t(t)])
                r = std::max(r, depth(p) + 1);
            row[size_t(t)] = r;
        }
        return row[size_t(t)];
    };
    int rows = 0;
    for (size_t t = 0; t < topics.size(); ++t)
        rows = std::max(rows, depth(int(t)) + 1);
    std::vector<double> x(topics.size(), 0);
    int widest = 1;
    for (int r = 0; r < rows; ++r) {
        std::vector<int> members;
        std::vector<double> key(topics.size(), 0);
        for (size_t t = 0; t < topics.size(); ++t) {
            if (row[t] != r)
                continue;
            members.push_back(int(t));
            double sum = 0;
            for (int p : parents[t])
                sum += x[size_t(p)];
            key[t] = parents[t].empty() ? double(t) : sum / double(parents[t].size());
        }
        std::stable_sort(members.begin(), members.end(), [&](int a, int b) { return key[size_t(a)] < key[size_t(b)]; });
        for (size_t k = 0; k < members.size(); ++k)
            x[size_t(members[k])] = double(k) - double(members.size() - 1) / 2;
        widest = std::max(widest, int(members.size()));
    }
    QVariantList nodes;
    for (size_t t = 0; t < topics.size(); ++t)
        nodes.append(QVariantMap{{"id", QString::fromStdString(topics[t]["id"])},
                                 {"title", QString::fromStdString(topics[t]["title"])},
                                 {"state", QString::fromStdString(topics[t]["state"])},
                                 {"row", row[t]},
                                 {"x", x[t]}});
    return {{"nodes", nodes}, {"edges", edges}, {"rows", rows}, {"widest", widest}};
}

} // namespace

Study::Study(const QString &dataDir, QObject *parent) : QObject(parent), m_data(dataDir), m_opinionCall(new Opinion(this))
{
    QDir().mkpath(m_data + "/courses");
    connect(m_opinionCall, &Opinion::given, this, &Study::secondOpinion);
    connect(m_opinionCall, &Opinion::failed, this, [this](const QString &item) {
        if (m_screen["item"].toMap()["id"].toString() == item) {
            m_opinion = "failed";
            emit changed();
        }
    });
    refreshCourses();
}

Study::~Study() = default;

bool Study::claude() const { return ClaudeCall::available(); }

QString Study::studyDir() const { return m_data + "/study/" + m_courseId; }

void Study::startup(const QString &course)
{
    if (!course.isEmpty()) {
        importCourse(course);
        return;
    }
    // The course with the newest record, else the only one.
    QString last;
    QDateTime newest;
    for (const QVariant &c : std::as_const(m_courses)) {
        const QString id = c.toMap()["id"].toString();
        const QFileInfo record(m_data + "/study/" + id + "/record.jsonl");
        if (record.exists() && (last.isEmpty() || record.lastModified() > newest)) {
            last = id;
            newest = record.lastModified();
        }
    }
    if (last.isEmpty() && m_courses.size() == 1)
        last = m_courses.first().toMap()["id"].toString();
    if (!last.isEmpty())
        openCourse(last);
}

void Study::refreshCourses()
{
    m_courses.clear();
    QStringList files = QDir(m_data + "/courses").entryList({"*.json"}, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const json pack = json::parse(readBytes(m_data + "/courses/" + file).toStdString(), nullptr, false);
        if (!pack.is_object() || !pack.contains("id"))
            continue;
        m_courses.append(QVariantMap{{"id", QString::fromStdString(pack["id"])},
                                     {"title", QString::fromStdString(pack.value("title", pack["id"].get<std::string>()))},
                                     {"topics", int(pack.value("topics", json::array()).size())}});
    }
    emit coursesChanged();
}

bool Study::importCourse(const QString &pathOrUrl)
{
    const QString path = localPath(pathOrUrl);
    json pack;
    try {
        if (QFileInfo(path).isDir()) {
            const QDir dir(path);
            if (!dir.exists("course.yaml"))
                return fail(tr("%1 is not a course package: it has no course.yaml.").arg(path));
            omalearn::PackageFiles files{{"course.yaml", readBytes(dir.filePath("course.yaml")).toStdString()}};
            for (const QString &f : QDir(dir.filePath("topics")).entryList({"*.yaml"}, QDir::Files))
                files["topics/" + f.toStdString()] = readBytes(dir.filePath("topics/" + f)).toStdString();
            for (const QString &f : QDir(dir.filePath("media")).entryList(QDir::Files))
                files["media/" + f.toStdString()] = readBytes(dir.filePath("media/" + f)).toStdString();
            pack = omalearn::buildPack(files);
        } else {
            pack = json::parse(readBytes(path).toStdString(), nullptr, false);
            omalearn::loadPack(pack);
        }
    } catch (const omalearn::CourseError &e) {
        return fail(tr("%1 is not a course OmaLearn can open:\n%2").arg(path, issuesText(e)));
    } catch (const std::exception &e) {
        return fail(tr("%1 is not a course OmaLearn can open: %2").arg(path, e.what()));
    }
    const QString id = QString::fromStdString(pack["id"]);
    if (!writeAtomically(m_data + "/courses/" + id + ".json", QByteArray::fromStdString(pack.dump() + "\n")))
        return fail(tr("Could not save the course in %1.").arg(m_data));
    // Media too big to embed stay as files, beside the saved pack.
    const QDir media(QFileInfo(path).isDir() ? path + "/media" : QFileInfo(path).absolutePath() + "/media");
    for (const QString &f : media.entryList(QDir::Files)) {
        const QString to = m_data + "/courses/" + id + "/media/" + f;
        QDir().mkpath(QFileInfo(to).absolutePath());
        QFile::remove(to);
        QFile::copy(media.filePath(f), to);
    }
    refreshCourses();
    return openCourse(id);
}

bool Study::openCourse(const QString &id)
{
    const json pack = json::parse(readBytes(m_data + "/courses/" + id + ".json").toStdString(), nullptr, false);
    try {
        auto runtime = std::make_unique<omalearn::Runtime>(pack, json{{"seed", QRandomGenerator::global()->bounded(1000000)}});
        std::vector<std::string> lines;
        for (const QByteArray &line : readBytes(m_data + "/study/" + id + "/record.jsonl").split('\n'))
            if (!line.trimmed().isEmpty())
                lines.push_back(line.toStdString());
        runtime->replay(lines, now());
        const json active = json::parse(readBytes(m_data + "/study/" + id + "/active.json").toStdString(), nullptr, false);
        m_runtime = std::move(runtime);
        m_courseId = id;
        m_cards.clear();
        clearError();
        show(active.is_object() ? m_runtime->resume(active, now()) : m_runtime->screen(now()));
        return true;
    } catch (const std::exception &e) {
        return fail(tr("Could not open the course %1: %2").arg(id, e.what()));
    }
}

template <class F> void Study::call(F &&f)
{
    if (!m_runtime)
        return;
    try {
        show(f(*m_runtime));
    } catch (const std::exception &e) {
        fail(QString::fromUtf8(e.what()));
    }
}

void Study::begin(int index)
{
    const QVariantList tasks = m_screen["tasks"].toList();
    if (m_screen["kind"] != "menu" || index < 0 || index >= tasks.size())
        return;
    call([&](omalearn::Runtime &rt) { return rt.begin(fromVariant(tasks[index]), now()); });
}

void Study::answer(const QVariantMap &input)
{
    const QVariantMap before = m_screen;
    call([&](omalearn::Runtime &rt) { return rt.answer(fromVariant(input), now()); });
    // After a self-rating, a second opinion in the background, when Claude is there.
    if (before["kind"] == "selfrate" && m_screen["kind"] == "feedback" && claude()) {
        const QVariant r = input["rating"];
        static const QStringList names{"again", "hard", "good", "easy"};
        const int rating = r.typeId() == QMetaType::QString ? int(names.indexOf(r.toString())) + 1 : r.toInt();
        m_opinion = "asking";
        m_opinionCall->ask(before, rating);
        emit changed();
    }
}

void Study::secondOpinion(const QString &item, int rating, const QString &reason)
{
    if (m_screen["kind"] != "feedback" || m_screen["item"].toMap()["id"].toString() != item)
        return;
    m_opinion.clear();
    call([&](omalearn::Runtime &rt) {
        return rt.secondOpinion({{"item", item.toStdString()}, {"rating", rating}, {"reason", reason.toStdString()}}, now());
    });
}

void Study::proceed()
{
    m_opinion.clear();
    call([](omalearn::Runtime &rt) { return rt.proceed(now()); });
}

void Study::keep()
{
    call([](omalearn::Runtime &rt) { return rt.answer({{"keep", true}}, now()); });
}

void Study::refresh()
{
    call([](omalearn::Runtime &rt) { return rt.screen(now()); });
}

/**
 * Lessons and reviews stack their screens as cards on one page: a question's feedback takes the
 * question's place, everything else goes below. Placement and quiz questions come one at a time.
 */
void Study::show(const json &next)
{
    const QVariantMap s = toVariant(next).toMap();
    const QString kind = s["kind"].toString();
    const QString task = s["task"].toMap()["kind"].toString();
    const QVariantMap last = m_cards.isEmpty() ? QVariantMap() : m_cards.last().toMap();
    const QString lastKind = last["kind"].toString();
    const bool sameItem = last["item"].toMap()["id"] == s["item"].toMap()["id"];
    if (kind == "menu")
        m_cards.clear();
    else if (kind == "placement-question" || kind == "placed" || task == "quiz")
        m_cards = {s};
    else if (!m_cards.isEmpty() && (s.contains("issue") || (lastKind == "question" && kind == "example") ||
                                    (QStringList{"question", "selfrate", "feedback"}.contains(lastKind) &&
                                     (kind == "selfrate" || kind == "feedback") && sameItem)))
        m_cards.last() = s;
    else
        m_cards.append(s);
    m_screen = s;
    if (kind != "feedback")
        m_opinion.clear();
    save();
    m_status = toVariant(m_runtime->status(now())).toMap();
    m_graph = layout(m_runtime->graph());
    emit changed();
}

void Study::save()
{
    const std::vector<std::string> events = m_runtime->takeEvents();
    QDir().mkpath(studyDir());
    if (!events.empty()) {
        QFile record(studyDir() + "/record.jsonl");
        bool ok = record.open(QIODevice::WriteOnly | QIODevice::Append);
        for (const std::string &e : events)
            ok = ok && record.write(QByteArray::fromStdString(e + "\n")) > 0;
        ok = ok && record.flush();
        if (!ok)
            fail(tr("Could not write to %1. What you just did may be lost.").arg(record.fileName()));
    }
    const json active = m_runtime->active();
    if (active.is_null())
        QFile::remove(studyDir() + "/active.json");
    else
        writeAtomically(studyDir() + "/active.json", QByteArray::fromStdString(active.dump() + "\n"));
}

QString Study::markdown(const QString &text) const { return markdownForQt(text); }

bool Study::fail(const QString &message)
{
    m_error = message;
    emit errorChanged();
    return false;
}

void Study::clearError()
{
    if (m_error.isEmpty())
        return;
    m_error.clear();
    emit errorChanged();
}
