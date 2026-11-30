#include "theme.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QStyleHints>

namespace {

/** Omarchy's current theme folder: newer releases keep it in the state dir, older ones in ~/.config. */
QString omarchyDir()
{
    const QString home = QDir::homePath();
    const QString state = qEnvironmentVariable("XDG_STATE_HOME", home + "/.local/state");
    for (const QString &dir : {state + "/omarchy/current", home + "/.config/omarchy/current"})
        if (QDir(dir).exists())
            return dir;
    return {};
}

/** The `name = "#rrggbb"` lines of colors.toml. */
QHash<QString, QString> readColours(const QString &path)
{
    QHash<QString, QString> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return out;
    static const QRegularExpression line(R"(^\s*([a-z_]+)\s*=\s*"([^"]*)\")");
    for (const QByteArray &raw : f.readAll().split('\n')) {
        const auto m = line.match(QString::fromUtf8(raw));
        if (m.hasMatch())
            out[m.captured(1)] = m.captured(2);
    }
    return out;
}

QColor mix(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * t), float(a.greenF() + (b.greenF() - a.greenF()) * t),
                            float(a.blueF() + (b.blueF() - a.blueF()) * t));
}

} // namespace

Theme::Theme(QObject *parent) : QObject(parent), m_dir(omarchyDir())
{
    // A theme switch rewrites several files at once: settle before reading.
    m_settle.setSingleShot(true);
    m_settle.setInterval(150);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        load();
        watch();
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_settle, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_settle, qOverload<>(&QTimer::start));
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &Theme::load);
    load();
    watch();
}

void Theme::watch()
{
    if (m_dir.isEmpty())
        return;
    if (!m_watcher.files().isEmpty())
        m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    m_watcher.addPath(m_dir);
    for (const QString &p : {m_dir + "/theme", m_dir + "/theme/colors.toml", m_dir + "/theme.name"})
        if (QFile::exists(p))
            m_watcher.addPath(p);
}

void Theme::load()
{
    const QHash<QString, QString> c = m_dir.isEmpty() ? QHash<QString, QString>() : readColours(m_dir + "/theme/colors.toml");
    auto colour = [&](const char *name, const char *fallback) {
        const QColor v(c.value(name));
        return v.isValid() ? v : QColor(fallback);
    };
    if (c.contains("background") && c.contains("foreground")) {
        m_dark = c.value("mode", "dark") != "light";
        m_background = colour("background", "#1a1b26");
        m_text = colour("bright_foreground", c.value("foreground").toUtf8());
        m_muted = colour("foreground", "#a9b1d6");
        m_accent = colour("accent", c.value("blue", "#7aa2f7").toUtf8());
        m_good = colour("green", "#9ece6a");
        m_bad = colour("red", "#f7768e");
        m_warn = colour("yellow", "#e0af68");
    } else {
        m_dark = QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Light;
        m_background = m_dark ? QColor("#121214") : QColor("#f6f5f2");
        m_text = m_dark ? QColor("#e8e6df") : QColor("#1f1f22");
        m_muted = m_dark ? QColor("#a3a7b2") : QColor("#5d606a");
        m_accent = m_dark ? QColor("#7aa2f7") : QColor("#2f63d0");
        m_good = m_dark ? QColor("#8fcf7a") : QColor("#2e7d32");
        m_bad = m_dark ? QColor("#f08a72") : QColor("#c0392b");
        m_warn = m_dark ? QColor("#e6c06b") : QColor("#9a6700");
    }
    // Cards sit a little off the background, borders a little further.
    m_surface = mix(m_background, m_text, m_dark ? 0.045 : 0.0);
    if (!m_dark)
        m_surface = mix(m_background, QColor("#ffffff"), 0.7);
    m_border = mix(m_background, m_text, m_dark ? 0.14 : 0.16);
    m_accentText = m_accent.lightnessF() > 0.6 ? QColor("#101114") : QColor("#ffffff");
    emit changed();
}
