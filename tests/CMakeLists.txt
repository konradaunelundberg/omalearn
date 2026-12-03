add_executable(core_tests
  core/main.cpp
  core/golden.cpp
  core/yaml_tests.cpp
  core/course_tests.cpp
  core/runtime_tests.cpp
  core/method_graph_tests.cpp
  core/method_rng_tests.cpp
  core/content_tests.cpp
  core/method_schedule_tests.cpp
  core/method_speed_tests.cpp
  core/method_flow_tests.cpp
  core/method_taskrun_tests.cpp
  core/method_xp_tests.cpp
  core/method_golden_tests.cpp
  core/method_placement_tests.cpp
  core/method_remediation_tests.cpp
  core/method_quiz_tests.cpp
  core/method_menu_tests.cpp
  core/method_profile_tests.cpp
  core/method_sequence_tests.cpp
  core/method_record_tests.cpp
  core/method_multistep_tests.cpp
  core/method_reference_tests.cpp
  core/method_graphs_tests.cpp
  core/simulation_tests.cpp
  core/method_gravity_tests.cpp
  core/method_testprep_tests.cpp
  core/method_exam_tests.cpp
  core/method_practice_tests.cpp
  core/record_tests.cpp)
target_link_libraries(core_tests PRIVATE omalearn::core)
target_include_directories(core_tests PRIVATE third_party ${CMAKE_SOURCE_DIR}/core/src)
target_compile_definitions(core_tests PRIVATE
  GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
  FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/course"
  MULTISTEP_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/multistep"
  SIM_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sim"
  SIM_REPEAT_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/simrepeat")
add_test(NAME core COMMAND core_tests)

# The I5.20 simulation report (tests/sim): seeded learners through the runtime, printed as tables.
add_executable(omalearn_sim sim/main.cpp)
target_link_libraries(omalearn_sim PRIVATE omalearn::core)
target_compile_definitions(omalearn_sim PRIVATE SIM_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sim")

# How long a course takes to complete, for the studio's scope step (tools/course/studytime).
add_executable(omalearn_studytime sim/studytime.cpp)
target_link_libraries(omalearn_studytime PRIVATE omalearn::core)

add_executable(cli_tests cli/cli_tests.cpp)
target_link_libraries(cli_tests PRIVATE omalearn::core)
target_include_directories(cli_tests PRIVATE third_party)
target_compile_definitions(cli_tests PRIVATE
  OMALEARN_BIN="$<TARGET_FILE:omalearn_cli>"
  FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/course"
  WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/cli-work")
add_dependencies(cli_tests omalearn_cli)
add_test(NAME cli COMMAND cli_tests)

if(OMALEARN_BUILD_DESKTOP)
  find_package(Qt6 REQUIRED COMPONENTS Test)
  add_executable(desktop_tests desktop/desktop_tests.cpp)
  set_target_properties(desktop_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(desktop_tests PRIVATE omalearn_desktop Qt6::Test)
  target_compile_definitions(desktop_tests PRIVATE
    FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/course"
    STEPS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/steps"
    DESKTOP_DIR="${PROJECT_SOURCE_DIR}/apps/desktop"
    SELECT_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/select"
    MULTISTEP_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/multistep"
    SEQUENCE_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sequence"
    CONTRAST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/contrast"
    SCREENSHOT="${CMAKE_CURRENT_BINARY_DIR}/screenshot.png")
  add_test(NAME desktop COMMAND desktop_tests)
  set_tests_properties(desktop PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;OMALEARN_CLAUDE=${CMAKE_CURRENT_SOURCE_DIR}/desktop/fake-claude;LANG=C.UTF-8;LANGUAGE=en")
endif()
