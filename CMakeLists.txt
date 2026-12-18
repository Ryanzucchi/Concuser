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

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Qml Svg)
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

# Desktop & Android executable (Qt Quick / QML)
qt_add_executable(concuser
    MANUAL_FINALIZATION
    src/main.cpp
    src/app/AppController.h
    src/app/AppController.cpp
    src/qml/qml.qrc
    data/data.qrc
)

set_target_properties(concuser PROPERTIES
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    QT_ANDROID_VERSION_CODE 1
    QT_ANDROID_VERSION_NAME "0.3.0"
)

target_link_libraries(concuser
    PRIVATE
        concuser_core
        Qt6::Gui
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Qml
        Qt6::Svg
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(concuser PRIVATE -Wall -Wextra -Wpedantic)
endif()

qt_finalize_executable(concuser)

if (NOT ANDROID)
    # Copy data directory next to binary for portable execution
    add_custom_command(TARGET concuser POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data"
            "$<TARGET_FILE_DIR:concuser>/data"
        COMMENT "Copiando pasta data/ para o diretorio de build"
    )
endif()

# Tests
enable_testing()

if (NOT CMAKE_CROSSCOMPILING)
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
endif()
