cmake_minimum_required(VERSION 3.16)
project(thryon LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_WITH_TESTS "Build service with tests support" OFF)

option(USERVER_FEATURE_CORE "Provide a core library with coroutines" ON)
option(USERVER_FEATURE_CHAOTIC "Provide chaotic-codegen for jsonschema" ON)
option(USERVER_FEATURE_POSTGRESQL "Provide asynchronous driver for PostgreSQL" ON)
option(USERVER_FEATURE_RABBITMQ "Provide asynchronous driver for RabbitMQ" ON)
set(USERVER_FEATURE_HTTP ON)
set(USERVER_DOWNLOAD_PACKAGE_GBENCH OFF)
set(USERVER_FEATURE_PATCH_LIBPQ OFF)
set(USERVER_FEATURE_CRYPTO OFF CACHE BOOL "" FORCE)
set(USERVER_FEATURE_BENCHMARK OFF CACHE BOOL "" FORCE)

option(USERVER_BUILD_TESTS "Build unit tests, functional tests and benchmarks" OFF)
option(USERVER_BUILD_SAMPLES "Build userver samples" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(DownloadUserver)

find_package(userver COMPONENTS core postgresql rabbitmq QUIET)
if(NOT userver_FOUND)
    download_userver(TRY_DIR external/userver VERSION 2.8)
endif()

userver_setup_environment()

add_subdirectory(external/Bcrypt.cpp)

set(JWT_BUILD_EXAMPLES OFF CACHE BOOL "Disable building examples" FORCE)
set(JWT_BUILD_TESTS OFF CACHE BOOL "Disable building tests" FORCE)
add_subdirectory(external/jwt-cpp)

find_package(Boost REQUIRED COMPONENTS system date_time)

file(GLOB_RECURSE SOURCES
        app/*.[ch]pp
        api/*.[ch]pp
        domain/*.[ch]pp
        infrastructure/*.[ch]pp
        usecases/*.[ch]pp
        serialization/*.[ch]pp
)

add_executable(${PROJECT_NAME}
        ${SOURCES}
        main.cpp
)

find_package(OpenSSL REQUIRED)

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR})

target_link_libraries(${PROJECT_NAME} PRIVATE
        userver::core
        userver::postgresql
        userver::rabbitmq
        bcrypt
        jwt-cpp::jwt-cpp
        Boost::system
        Boost::date_time
        OpenSSL::SSL
        OpenSSL::Crypto
)

if(BUILD_WITH_TESTS)
    userver_testsuite_add(
            SERVICE_TARGET ${PROJECT_NAME}
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tests
            PYTHON_BINARY ${TESTSUITE_PYTHON_BINARY}
            PYTEST_ARGS
            --service-config=${CMAKE_CURRENT_SOURCE_DIR}/configs/static-config.yaml
            --service-binary=${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}
            --service-config-vars=${CMAKE_CURRENT_SOURCE_DIR}/configs/config-vars.yaml
    )
endif()
