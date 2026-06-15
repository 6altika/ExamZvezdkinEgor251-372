cmake_minimum_required(VERSION 3.20)
project(QuizServer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

set(CMAKE_PREFIX_PATH "C:/Qt/6.10.3/mingw_64")

find_package(Qt6 REQUIRED COMPONENTS Core Network)

add_executable(QuizServer
    main.cpp
    quizserver.h
    quizserver.cpp
)

target_link_libraries(QuizServer
    Qt6::Core
    Qt6::Network
)