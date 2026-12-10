cmake_minimum_required(VERSION 3.16)

project(PVM_Control_Engine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Keep the build warning-clean.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

add_executable(sbell-client
    main.cpp

    auth/Login.cpp
    auth/TokenStore.cpp

    cli/CliApp.cpp
    cli/CommandAliases.cpp
    cli/HelpCommand.cpp
    cli/ListCommandsCommand.cpp
    cli/LoginCommand.cpp
    cli/VersionCommand.cpp

    client/SbellClient.cpp

    commands/SbellCommands.cpp
    commands/WhoAmICommand.cpp
    commands/ObjectsQuery.cpp
    commands/ListVMsCommand.cpp
    commands/IdentifierResolver.cpp
    commands/PowerActionRunner.cpp
    commands/PowerArgs.cpp
    commands/ActionTarget.cpp
    commands/VdiQuery.cpp
    commands/VMCommand.cpp
    commands/VMActionCommand.cpp
    commands/VMStatusCommand.cpp
    commands/VMInfoCommand.cpp
    commands/ListVDIsCommand.cpp
    commands/VDICommand.cpp
    commands/VDIActionCommand.cpp
    commands/VDIStatusCommand.cpp
    commands/VDITemplateCommand.cpp
    commands/VDITemplateStatusCommand.cpp
    commands/VDITemplateActionCommand.cpp
    commands/ClusterCommand.cpp

    utils/Process.cpp
    utils/Xml.cpp
)

# Offline smoke test: feeds a saved `sbell user objects` response through
# the parsers/formatters without needing a live sbell session.
# Usage: parse-smoke <exported-response.xml>
add_executable(parse-smoke
    tests/ParseSmokeTest.cpp

    client/SbellClient.cpp

    commands/ObjectsQuery.cpp
    commands/ListVMsCommand.cpp
    commands/VMStatusCommand.cpp
    commands/VMInfoCommand.cpp
    commands/IdentifierResolver.cpp
    commands/ClusterCommand.cpp

    utils/Process.cpp
    utils/Xml.cpp
)
