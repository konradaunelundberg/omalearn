// The window's colours. On Omarchy they follow the desktop theme live (its colors.toml); elsewhere
// a calm light or dark default that follows the system's colour scheme.
#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>

class Theme : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dark MEMBER m_dark NOTIFY changed)
    Q_PROPERTY(QColor background MEMBER m_background NOTIFY changed)
    Q_PROPERTY(QColor surface MEMBER m_surface NOTIFY changed)
    Q_PROPERTY(QColor border MEMBER m_border NOTIFY changed)
    Q_PROPERTY(QColor text MEMBER m_text NOTIFY changed)
    Q_PROPERTY(QColor muted MEMBER m_muted NOTIFY changed)
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY changed)
    Q_PROPERTY(QColor accentText MEMBER m_accentText NOTIFY changed)
    Q_PROPERTY(QColor good MEMBER m_good NOTIFY changed)
    Q_PROPERTY(QColor bad MEMBER m_bad NOTIFY changed)
    Q_PROPERTY(QColor warn MEMBER m_warn NOTIFY changed)
    Q_PROPERTY(int radius MEMBER m_radius CONSTANT)

public:
    explicit Theme(QObject *parent = nullptr);

signals:
    void changed();

private:
    void load();
    void watch();

    QString m_dir;
    QFileSystemWatcher m_watcher;
    QTimer m_settle;
    bool m_dark = true;
    QColor m_background, m_surface, m_border, m_text, m_muted, m_accent, m_accentText, m_good, m_bad, m_warn;
    int m_radius = 8;
};
