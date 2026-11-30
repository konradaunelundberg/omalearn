# The desktop app: a Qt 6 Quick window over the core. The library holds everything but main(),
# so the tests drive the same app the binary opens.
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup()
set(CMAKE_AUTORCC OFF)

add_library(omalearn_desktop STATIC
  app.cpp app.h
  study.cpp study.h
  markdown.cpp markdown.h
  theme.cpp theme.h
  translator.cpp translator.h
  claude/claude.cpp claude/claude.h
  claude/drafter.cpp claude/drafter.h
  claude/ingest.cpp claude/ingest.h
  claude/opinion.cpp claude/opinion.h)
target_include_directories(omalearn_desktop PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(omalearn_desktop PUBLIC omalearn::core Qt6::Quick Qt6::QuickControls2)

qt_add_resources(omalearn_desktop ui
  PREFIX /
  FILES
    qml/Main.qml qml/Card.qml qml/Kicker.qml qml/Md.qml qml/Segments.qml qml/Choice.qml
    qml/CoursesPage.qml qml/DraftPage.qml qml/MenuPage.qml qml/TaskPage.qml qml/MapPage.qml
    qml/QuestionCard.qml qml/SelfrateCard.qml qml/FeedbackCard.qml qml/ExampleCard.qml qml/SummaryCard.qml
    i18n/en.json i18n/nb.json
    claude/draft.md claude/opinion.md)
# The course format is drafted against the spec itself, so the two never drift apart.
qt_add_resources(omalearn_desktop spec
  PREFIX /
  BASE ${PROJECT_SOURCE_DIR}
  FILES ${PROJECT_SOURCE_DIR}/spec/course-format.md)

# One binary: the window, and the command-line tool's commands (`omalearn course check …`).
add_executable(omalearn_desktop_app main.cpp ../cli/main.cpp)
set_source_files_properties(../cli/main.cpp PROPERTIES COMPILE_DEFINITIONS main=omalearnCliMain)
target_link_libraries(omalearn_desktop_app PRIVATE omalearn_desktop)
set_target_properties(omalearn_desktop_app PROPERTIES OUTPUT_NAME omalearn)
install(TARGETS omalearn_desktop_app RUNTIME DESTINATION bin)
