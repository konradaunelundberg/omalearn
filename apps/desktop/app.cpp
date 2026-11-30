#include "app.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>

namespace {

QString dataDir(const Options &o)
{
    return o.data.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) : o.data;
}

} // namespace

App::App(const Options &options) : m_study(dataDir(options)), m_drafter(dataDir(options))
{
    QCoreApplication::installTranslator(&m_translator);
    if (QQuickStyle::name().isEmpty())
        QQuickStyle::setStyle("Material");
    QObject::connect(&m_drafter, &Drafter::drafted, &m_study, [this](const QString &id) {
        m_study.refreshCourses();
        m_study.openCourse(id);
    });
    m_study.startup(options.course);
    QQmlContext *context = m_engine.rootContext();
    context->setContextProperty("theme", &m_theme);
    context->setContextProperty("study", &m_study);
    context->setContextProperty("drafter", &m_drafter);
    m_engine.load(QUrl("qrc:/qml/Main.qml"));
}

QQuickWindow *App::window() const
{
    return m_engine.rootObjects().isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(m_engine.rootObjects().first());
}
