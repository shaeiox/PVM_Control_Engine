cmake_minimum_required(VERSION 3.16)

project(PVM_Control_Engine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Keep the build warning-clean.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Everything except main(): one source of truth shared by the
# executables below, so their file lists can never drift apart.
#
#   include/pvm/core      models (VmRecord, DesktopRecord, Identifiable),
#                         Xml, Format, IdentifierResolver
#   include/pvm/sbell     SbellClient, Process, object queries
#   include/pvm/auth      Login, TokenStore
#   include/pvm/services  shared command services (PowerActionRunner,
#                         PowerArgs, ActionTarget)
#   include/pvm/cli       CliApp and the command classes
add_library(pvm_core STATIC
    src/logging/LogConfig.cpp
    src/logging/Logger.cpp
    src/cli/Application.cpp
    src/cli/LoggingCommand.cpp
    src/core/Xml.cpp
    src/core/IdentifierResolver.cpp

    src/sbell/Process.cpp
    src/sbell/SbellClient.cpp
    src/sbell/ObjectsQuery.cpp
    src/sbell/VdiQuery.cpp

    src/auth/Login.cpp
    src/auth/TokenStore.cpp

    src/services/PowerArgs.cpp
    src/services/PowerActionRunner.cpp
    src/services/ActionTarget.cpp

    src/cli/CliApp.cpp
    src/cli/CommandAliases.cpp
    src/cli/HelpCommand.cpp
    src/cli/ListCommandsCommand.cpp
    src/cli/LoginCommand.cpp
    src/cli/VersionCommand.cpp
    src/cli/SbellCommands.cpp
    src/cli/WhoAmICommand.cpp
    src/cli/ListVMsCommand.cpp
    src/cli/ListVDIsCommand.cpp
    src/cli/VMCommand.cpp
    src/cli/VMActionCommand.cpp
    src/cli/VMStatusCommand.cpp
    src/cli/VMInfoCommand.cpp
    src/cli/ClusterCommand.cpp
    src/cli/VDICommand.cpp
    src/cli/VDIActionCommand.cpp
    src/cli/VDIStatusCommand.cpp
    src/cli/VDITemplateCommand.cpp
    src/cli/VDITemplateStatusCommand.cpp
    src/cli/VDITemplateActionCommand.cpp
)

target_include_directories(pvm_core PUBLIC include)

add_executable(pce src/main.cpp)
target_link_libraries(pce PRIVATE pvm_core)

# Offline smoke test: feeds a saved `sbell user objects` response through
# the parsers/formatters without needing a live sbell session.
# Usage: parse-smoke <exported-response.xml>
add_executable(parse-smoke tests/ParseSmokeTest.cpp)
target_link_libraries(parse-smoke PRIVATE pvm_core)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME parse-smoke-offline COMMAND parse-smoke ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/logging-smoke.xml)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_executable(logging-test-driver tests/LoggingDriver.cpp)
        target_link_libraries(logging-test-driver PRIVATE pvm_core)
        add_test(NAME logging-integration
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/LoggingIntegration.py
                    $<TARGET_FILE:logging-test-driver>)
        add_test(NAME query-concurrency
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/QueryConcurrency.py
                    $<TARGET_FILE:logging-test-driver>)
        set_tests_properties(logging-integration query-concurrency PROPERTIES TIMEOUT 120)
    endif()
    add_test(NAME logging-setup-syntax COMMAND bash -n ${CMAKE_CURRENT_SOURCE_DIR}/scripts/setup-logging.sh)
endif()
