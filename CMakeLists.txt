cmake_minimum_required(VERSION 3.16)

project(PVM_Control_Engine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(sbell-client
    main.cpp

    auth/Login.cpp

    client/SbellClient.cpp

    commands/WhoAmICommand.cpp

    utils/Process.cpp
)
