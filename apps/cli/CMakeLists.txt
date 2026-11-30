# The omalearn command: course authoring and terminal study. Standard library only.
add_executable(omalearn_cli main.cpp)
target_link_libraries(omalearn_cli PRIVATE omalearn::core)
set_target_properties(omalearn_cli PROPERTIES OUTPUT_NAME omalearn)
