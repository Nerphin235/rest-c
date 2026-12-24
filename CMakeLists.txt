cmake_minimum_required(VERSION 3.10)
project(rest_c_server VERSION 1.0)

# ----------------------------------------------------------------------------
# Стандарт C++17 (нужен для inline-переменных и structured bindings)
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------------
# Собираем все .cpp и .hpp файлы проекта
# ----------------------------------------------------------------------------
file(GLOB_RECURSE SOURCES "main.cpp" "src/**/*.hpp" "src/**/*.cpp")
add_executable(rest_server ${SOURCES})

# ----------------------------------------------------------------------------
# Многопоточность (используется httplib.h)
# ----------------------------------------------------------------------------
find_package(Threads REQUIRED)
target_link_libraries(rest_server PRIVATE Threads::Threads)

# ----------------------------------------------------------------------------
# Модульные тесты индивидуального модуля (без запуска сервера)
# ----------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
    add_executable(test_variant_mine tests/test_variant_mine.cpp)
    target_include_directories(test_variant_mine PRIVATE ${CMAKE_SOURCE_DIR})
    add_custom_command(TARGET test_variant_mine POST_BUILD
        COMMAND $<TARGET_FILE:test_variant_mine>
        COMMENT "Running variant_mine unit tests..."
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    )
    add_test(NAME variant_mine COMMAND test_variant_mine)
endif()

# ----------------------------------------------------------------------------
# Платформенные зависимости
# ----------------------------------------------------------------------------
if(WIN32)
    # Windows: сокеты линкуются отдельно
    target_link_libraries(rest_server PRIVATE ws2_32)
else()
    # Linux / macOS: system SQLite. FindSQLite3 exposes the imported target
    # SQLite::SQLite3 on supported CMake releases, while older package modules
    # may only provide include and library variables.
    find_package(SQLite3 REQUIRED)
    if(TARGET SQLite::SQLite3)
        target_link_libraries(rest_server PRIVATE SQLite::SQLite3)
    elseif(TARGET SQLite3::SQLite3)
        target_link_libraries(rest_server PRIVATE SQLite3::SQLite3)
    else()
        target_include_directories(rest_server PRIVATE ${SQLite3_INCLUDE_DIRS})
        target_link_libraries(rest_server PRIVATE ${SQLite3_LIBRARIES})
    endif()
endif()
