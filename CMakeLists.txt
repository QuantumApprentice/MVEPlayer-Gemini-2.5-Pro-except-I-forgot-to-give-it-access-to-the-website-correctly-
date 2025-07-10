cmake_minimum_required(VERSION 3.25)
project(QMVEPlayer_Gemini LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)

# find_package(SDL2 REQUIRED)

set(EXE_NAME "QMVEPlayer_Gemini")
add_executable(${EXE_NAME})
target_sources(
    ${EXE_NAME} PRIVATE
    mve_parser.cpp
    MveDecoder.cpp
    MveDecoder.h
)

# target_link_libraries(
#     ${EXE_NAME} PRIVATE
#     SDL2::SDL2
# )



# # Catch2 Testing
# include(FetchContent)

# FetchContent_Declare(
#   Catch2
#   GIT_REPOSITORY https://github.com/catchorg/Catch2.git
#   GIT_TAG v3.5.2 # Use latest stable tag
# )

# FetchContent_MakeAvailable(Catch2)

# add_executable(
#     tests

# )
# target_sources(
#     tests PRIVATE
#     tests/test_mve_parser.cpp
#     MVEParser.cpp
# )
# target_link_libraries(
#     tests PRIVATE
#     Catch2::Catch2WithMain
#     SDL2::SDL2
# )

# include(CTest)
# include(Catch)
# catch_discover_tests(tests)
