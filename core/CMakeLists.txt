# libomalearn: the portable core. C++20 standard library and vendored nlohmann/json only.
add_library(omalearn_core STATIC
  src/model/util.cpp
  src/model/jsnumber.cpp
  src/model/rng.cpp
  src/model/graph.cpp
  src/model/memory.cpp
  src/model/ladder.cpp
  src/model/fsrs.cpp
  src/model/belief.cpp
  src/model/mastery.cpp
  src/model/credit.cpp
  src/model/planner.cpp
  src/model/learner.cpp
  src/model/engine.cpp
  src/course/yaml.cpp
  src/course/sha256.cpp
  src/course/validate.cpp
  src/course/pack.cpp
  src/runtime/check.cpp
  src/runtime/runtime.cpp
)
add_library(omalearn::core ALIAS omalearn_core)
target_include_directories(omalearn_core
  PUBLIC include
  PUBLIC third_party
  PRIVATE src/model)
target_compile_features(omalearn_core PUBLIC cxx_std_20)
set_target_properties(omalearn_core PROPERTIES OUTPUT_NAME omalearn)
