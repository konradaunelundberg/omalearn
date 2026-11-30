# The core as WebAssembly: omalearn.js (an ES module) and omalearn.wasm. Build with apps/web/build.
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "apps/web needs Emscripten: configure with emcmake (see apps/web/build)")
endif()

# Native WebAssembly exceptions, in the core too: the core throws, the binding catches.
target_compile_options(omalearn_core PRIVATE -fwasm-exceptions -Oz)

add_executable(omalearn_web src/binding.cpp)
target_link_libraries(omalearn_web PRIVATE omalearn::core)
target_compile_options(omalearn_web PRIVATE -fwasm-exceptions -Oz)
set_target_properties(omalearn_web PROPERTIES OUTPUT_NAME omalearn SUFFIX ".js")
target_link_options(omalearn_web PRIVATE
  -fwasm-exceptions -Oz -lembind
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createOmaLearn
  -sENVIRONMENT=web,worker,node
  -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1
  -sDYNAMIC_EXECUTION=0)
