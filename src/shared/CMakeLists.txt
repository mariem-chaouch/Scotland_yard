
set(lib_shared_target shared_static)

# Generate header files from dia UML files
generate_dia_header("${CMAKE_CURRENT_SOURCE_DIR}/../state.dia")
generate_dia_header("${CMAKE_CURRENT_SOURCE_DIR}/../engine.dia")
generate_dia_header("${CMAKE_CURRENT_SOURCE_DIR}/../ai.dia")

# Find all source files to compile into a library
file(GLOB_RECURSE shared_sources *.cpp)

# Build the "shared" library and add required includes
add_library(${lib_shared_target} STATIC ${shared_sources} ${jsoncpp_sources}
        state/Connection.cpp
        state/GameState.cpp
        state/Observer.cpp
        state/Observable.cpp
        ai/RandomAI.cpp
        ai/AI.cpp
        ai/PathFinder.cpp
        ai/AIFactory.cpp
        ai/AdvancedAI.cpp
        ai/MrXAdvanceAI.cpp)
add_dependencies(${lib_shared_target} generate-headers)
target_include_directories(${lib_shared_target} PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${jsoncpp_include_dir}
  )
target_include_directories(${lib_shared_target} PUBLIC ${Boost_INCLUDE_DIRS})
target_compile_options(${lib_shared_target} PUBLIC -include boost/graph/adjacency_list.hpp)
# vim: set sw=2 sts=2 et:

