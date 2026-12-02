# libomalearn: the portable core. C++20 standard library and vendored nlohmann/json only.
add_library(omalearn_core STATIC
  src/model/rng.cpp
  src/model/graph.cpp
  src/model/schedule.cpp
  src/model/speed.cpp
  src/model/flow.cpp
  src/model/taskrun.cpp
  src/model/xp.cpp
  src/model/placement.cpp
  src/model/remediation.cpp
  src/model/quiz.cpp
  src/model/menu.cpp
  src/model/profile.cpp
  src/model/ladder.cpp
  src/model/belief.cpp
  src/model/mastery.cpp
  src/model/credit.cpp
  src/model/planner.cpp
  src/model/learner.cpp
  src/model/engine.cpp
  src/model/calibration.cpp
  src/course/yaml.cpp
  src/course/sha256.cpp
  src/course/validate.cpp
  src/course/pack.cpp
  src/runtime/check.cpp
  src/runtime/placement.cpp
  src/runtime/record.cpp
  src/runtime/replay.cpp
  src/runtime/runtime.cpp
  src/runtime/screens.cpp
  src/runtime/tasks.cpp
)
add_library(omalearn::core ALIAS omalearn_core)
target_include_directories(omalearn_core
  PUBLIC include
  PUBLIC third_party
  PRIVATE src/model)
target_compile_features(omalearn_core PUBLIC cxx_std_20)
set_target_properties(omalearn_core PROPERTIES OUTPUT_NAME omalearn)
