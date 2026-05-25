cmake_minimum_required(VERSION 3.16)
project(EmailSystem LANGUAGES CXX)

# C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable Qt MOC, UIC, RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Find Qt5 Widgets
find_package(Qt5 REQUIRED COMPONENTS Widgets)

# Find MySQL client library
find_path(MYSQL_INCLUDE_DIR
    NAMES mysql.h
    PATH_SUFFIXES mysql
)
find_library(MYSQL_LIBRARY
    NAMES libmysql mysqlclient
)

if(NOT MYSQL_INCLUDE_DIR OR NOT MYSQL_LIBRARY)
    message(FATAL_ERROR "MySQL client library not found. Set MYSQL_INCLUDE_DIR and MYSQL_LIBRARY manually.")
endif()

# Collect source files
set(SOURCES
    src/main.cpp
    src/network/socket_manager.cpp
    src/protocol/smtp_client.cpp
    src/protocol/pop3_client.cpp
    src/protocol/email_parser.cpp
    src/data/email_store.cpp
    src/gui/main_window.cpp
    src/gui/compose_dialog.cpp
    src/gui/settings_dialog.cpp
    src/gui/network_worker.cpp
    src/utils/validator.cpp
    src/utils/base64.cpp
)

set(HEADERS
    include/socket_manager.h
    include/smtp_client.h
    include/pop3_client.h
    include/email_parser.h
    include/email_store.h
    include/main_window.h
    include/compose_dialog.h
    include/settings_dialog.h
    include/network_worker.h
    include/validator.h
    include/base64.h
)

# Main executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${MYSQL_INCLUDE_DIR}
)

# Link libraries: ws2_32 (Winsock), libmysql, Qt5::Widgets
target_link_libraries(${PROJECT_NAME} PRIVATE
    ws2_32
    ${MYSQL_LIBRARY}
    Qt5::Widgets
)

# Testing
option(BUILD_TESTS "Build unit and property-based tests" ON)

if(BUILD_TESTS)
    enable_testing()

    # Find or fetch Google Test
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.14.0
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    # Find or fetch RapidCheck (property-based testing)
    find_package(rapidcheck QUIET)
    if(NOT rapidcheck_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            rapidcheck
            GIT_REPOSITORY https://github.com/emil-e/rapidcheck.git
            GIT_TAG master
        )
        FetchContent_MakeAvailable(rapidcheck)
    endif()

    # Test executable
    set(TEST_SOURCES
        tests/test_main.cpp
        tests/test_validator.cpp
        tests/test_base64.cpp
        tests/test_email_parser.cpp
        src/utils/validator.cpp
        src/utils/base64.cpp
        src/protocol/email_parser.cpp
    )

    add_executable(${PROJECT_NAME}_tests ${TEST_SOURCES})

    target_include_directories(${PROJECT_NAME}_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${MYSQL_INCLUDE_DIR}
    )

    target_link_libraries(${PROJECT_NAME}_tests PRIVATE
        GTest::gtest
        GTest::gtest_main
        rapidcheck
        ws2_32
        ${MYSQL_LIBRARY}
        Qt5::Widgets
    )

    include(GoogleTest)
    gtest_discover_tests(${PROJECT_NAME}_tests)
endif()
