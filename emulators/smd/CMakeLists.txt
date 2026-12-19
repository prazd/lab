cmake_minimum_required(VERSION 3.15)
project(SegaMegaDrive)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#set(SANITIZER_FLAGS "-fsanitize=undefined")
#set(OPTIMIZE_FLAGS "-O3 -march=native -fno-rtti")
set(OPTIMIZE_FLAGS "-g -O0")

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${SANITIZER_FLAGS} ${OPTIMIZE_FLAGS}")
set(CMAKE_OBJCXX_FLAGS "${CMAKE_OBJCXX_FLAGS} ${SANITIZER_FLAGS} ${OPTIMIZE_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${SANITIZER_FLAGS} ${OPTIMIZE_FLAGS}")

set(RAYLIB_DIR "/usr/local/Cellar/raylib/") 

include_directories(include)

find_package(raylib REQUIRED HINTS ${RAYLIB_DIR})
find_package(nlohmann_json REQUIRED)

set(SOURCES    
    src/CPU.cpp
    main.cpp
)

set(TESTS
        src/CPU.cpp
        tests/m68k_tests.cpp
)

set(VDP_TESTS
        tests/vdp_tests.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE
        raylib
)

add_executable(tests ${TESTS})
target_link_libraries(tests PRIVATE
        nlohmann_json::nlohmann_json
)

add_executable(vdp_tests ${VDP_TESTS})
target_link_libraries(vdp_tests PRIVATE
        raylib
)