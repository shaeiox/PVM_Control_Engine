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
# Pinned BSD-licensed source, compiled in: no readline/ncurses runtime dependency.
add_library(pce_line_editor STATIC third_party/linenoise/linenoise.c)
target_include_directories(pce_line_editor PUBLIC third_party/linenoise)

add_library(pvm_core STATIC
    src/cli/CommandEngine.cpp
    src/shell/CommandHistory.cpp
    src/shell/InputParser.cpp
    src/shell/PromptRenderer.cpp
    src/cli/CommandCatalog.cpp
    src/shell/CompletionCache.cpp
    src/shell/LineEditor.cpp
    src/shell/InteractiveShell.cpp
    src/logging/LogConfig.cpp
    src/logging/Logger.cpp
    src/cli/Application.cpp
    src/cli/Banner.cpp
    src/cli/BannerCommand.cpp
    src/cli/LoggingCommand.cpp
    src/core/Error.cpp
    src/core/Xml.cpp
    src/core/IdentifierResolver.cpp

    src/sbell/Process.cpp
    src/sbell/SbellClient.cpp
    src/sbell/InventoryXml.cpp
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
target_link_libraries(pvm_core PRIVATE pce_line_editor)

add_executable(pce src/main.cpp)
target_link_libraries(pce PRIVATE pvm_core)

# Offline smoke test: feeds a saved `sbell user objects` response through
# the parsers/formatters without needing a live sbell session.
# Usage: parse-smoke <exported-response.xml>
add_executable(parse-smoke tests/ParseSmokeTest.cpp)
target_link_libraries(parse-smoke PRIVATE pvm_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(history-unit tests/HistoryUnit.cpp)
    target_link_libraries(history-unit PRIVATE pvm_core)
    add_test(NAME history-unit COMMAND history-unit)
    add_executable(inventory-unit tests/InventoryUnit.cpp)
    target_link_libraries(inventory-unit PRIVATE pvm_core)
    add_test(NAME inventory-unit COMMAND inventory-unit)
    add_executable(catalog-unit tests/CatalogUnit.cpp)
    target_link_libraries(catalog-unit PRIVATE pvm_core)
    add_test(NAME catalog-unit COMMAND catalog-unit)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_executable(token-store-unit tests/TokenStoreUnit.cpp)
        target_link_libraries(token-store-unit PRIVATE pvm_core)
        target_link_options(token-store-unit PRIVATE
            -Wl,--wrap=write -Wl,--wrap=fchmod -Wl,--wrap=fsync
            -Wl,--wrap=close -Wl,--wrap=renameat)
        add_test(NAME token-store-unit COMMAND token-store-unit)
        set_tests_properties(token-store-unit PROPERTIES TIMEOUT 30)
    endif()
    add_executable(error-unit tests/ErrorUnit.cpp)
    target_link_libraries(error-unit PRIVATE pvm_core)
    add_test(NAME error-unit COMMAND error-unit)
    add_executable(shell-unit tests/ShellUnit.cpp)
    target_link_libraries(shell-unit PRIVATE pvm_core)
    add_test(NAME shell-unit COMMAND shell-unit)
    add_test(NAME parse-smoke-offline COMMAND parse-smoke ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/logging-smoke.xml)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME error-catalog-policy
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/ErrorCatalogPolicy.py)
        add_executable(logging-test-driver tests/LoggingDriver.cpp)
        target_link_libraries(logging-test-driver PRIVATE pvm_core)
        add_test(NAME logging-integration
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/LoggingIntegration.py
                    $<TARGET_FILE:logging-test-driver>)
        add_test(NAME query-concurrency
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/QueryConcurrency.py
                    $<TARGET_FILE:logging-test-driver>)
        add_test(NAME shell-pty
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/ShellPty.py
                    $<TARGET_FILE:logging-test-driver>)
        set_tests_properties(logging-integration query-concurrency shell-pty PROPERTIES TIMEOUT 120)
    endif()
    add_test(NAME logging-setup-syntax COMMAND bash -n ${CMAKE_CURRENT_SOURCE_DIR}/scripts/setup-logging.sh)
endif()

include(GNUInstallDirs)
install(TARGETS pce RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES third_party/linenoise/LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/pce RENAME linenoise-LICENSE)
install(FILES docs/logging.md docs/query-concurrency.md docs/interactive-shell.md docs/errors.md docs/reliability.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/pce)
install(PROGRAMS scripts/setup-logging.sh DESTINATION ${CMAKE_INSTALL_DATADIR}/pce)
