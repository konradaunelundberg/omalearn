// The desktop app without main(): the core bridge, the theme, the translations, Claude drafting
// and the window. The tests build one of these and drive its window.
#pragma once

#include "claude/drafter.h"
#include "study.h"
#include "theme.h"
#include "translator.h"

#include <QQmlApplicationEngine>
#include <QQuickWindow>

struct Options
{
    /** Where the courses and records live; the platform's app data folder by default. */
    QString data;
    /** A pack or package to add and open. */
    QString course;
};

class App
{
public:
    /** Call after the QGuiApplication exists. */
    explicit App(const Options &options);

    QQuickWindow *window() const;
    Study &study() { return m_study; }
    Drafter &drafter() { return m_drafter; }

private:
    Translator m_translator;
    Theme m_theme;
    Study m_study;
    Drafter m_drafter;
    QQmlApplicationEngine m_engine;
};
