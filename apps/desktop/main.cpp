// OmaLearn on the desktop. With no arguments it opens the window; `omalearn course …`,
// `omalearn status` and `omalearn study` are the command-line tool's commands (apps/cli).
#include "app.h"

#include <QGuiApplication>
#include <QIcon>
#include <QStandardPaths>

#include <cstring>
#include <string>
#include <iostream>

int omalearnCliMain(int argc, char **argv);
void omalearnMoveOldLayout(const std::string &data);

int main(int argc, char **argv)
{
    if (argc > 1 && (!std::strcmp(argv[1], "course") || !std::strcmp(argv[1], "status") || !std::strcmp(argv[1], "study")))
        return omalearnCliMain(argc, argv);

    QGuiApplication app(argc, argv);
    app.setApplicationName("omalearn");
    app.setApplicationVersion("0.1.0");
    // Matches omalearn.desktop, so the compositor and the launcher find the icon.
    app.setDesktopFileName("omalearn");
    app.setWindowIcon(QIcon::fromTheme("omalearn"));

    Options options;
    const QStringList args = app.arguments();
    for (qsizetype i = 1; i < args.size(); ++i) {
        if (args[i] == "--data" && i + 1 < args.size())
            options.data = args[++i];
        else if (args[i] == "--course" && i + 1 < args.size())
            options.course = args[++i];
        else {
            std::cout << "usage:\n  omalearn [--data DIR] [--course PACK]   open the window\n";
            char help[] = "--help";
            char *cliArgs[] = {argv[0], help, nullptr};
            omalearnCliMain(2, cliArgs);
            return args[i] == "--help" || args[i] == "-h" ? 0 : 1;
        }
    }
    // The command-line tool shares the data folder; a record it kept the old way moves first.
    omalearnMoveOldLayout((options.data.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) : options.data).toStdString());
    App window(options);
    if (!window.window())
        return 1;
    return app.exec();
}
