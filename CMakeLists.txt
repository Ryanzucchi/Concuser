cmake_minimum_required(VERSION 3.21)

project(Concuser
    VERSION 0.1.0
    DESCRIPTION "Plataforma local de resolucao de questoes para concursos"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(SQLite3 REQUIRED)

# Core library (database, models, seed/package loader, edital loader)
add_library(concuser_core STATIC
    src/core/Models.h
    src/core/Database.h
    src/core/Database.cpp
    src/core/SeedLoader.h
    src/core/SeedLoader.cpp
    src/core/EditalLoader.h
    src/core/EditalLoader.cpp
)

target_include_directories(concuser_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (TARGET SQLite3::SQLite3)
    set(CONCUSER_SQLITE_TARGET SQLite3::SQLite3)
else()
    set(CONCUSER_SQLITE_TARGET SQLite::SQLite3)
endif()

target_link_libraries(concuser_core
    PUBLIC
        Qt6::Core
        ${CONCUSER_SQLITE_TARGET}
)

target_compile_definitions(concuser_core
    PUBLIC
        CONCUSER_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(concuser_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Desktop executable
add_executable(concuser
    src/main.cpp
    src/ui/ScratchpadCanvas.h
    src/ui/ScratchpadCanvas.cpp
    src/ui/ScratchpadPanel.h
    src/ui/ScratchpadPanel.cpp
    src/ui/QuestionView.h
    src/ui/QuestionView.cpp
    src/ui/SimuladoDialog.h
    src/ui/SimuladoDialog.cpp
    src/ui/PerformanceDialog.h
    src/ui/PerformanceDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

target_link_libraries(concuser
    PRIVATE
        concuser_core
        Qt6::Gui
        Qt6::Widgets
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(concuser PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy data directory next to binary for portable execution
add_custom_command(TARGET concuser POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:concuser>/data"
    COMMENT "Copiando pasta data/ para o diretorio de build"
)

# Tests
enable_testing()

add_executable(concuser_core_tests
    tests/test_core.cpp
)

target_link_libraries(concuser_core_tests
    PRIVATE
        concuser_core
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(concuser_core_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME core_unit_tests COMMAND concuser_core_tests)
add_test(NAME app_smoke_test COMMAND concuser --smoke-test --db "${CMAKE_CURRENT_BINARY_DIR}/smoke_test.db")
set_tests_properties(app_smoke_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
