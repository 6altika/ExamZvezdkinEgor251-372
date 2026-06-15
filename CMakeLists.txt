cmake_minimum_required(VERSION 3.20)
project(Echoserv)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Указываем путь к Qt6 (MinGW версия, как у вас в логе)
set(CMAKE_PREFIX_PATH "C:/Qt/6.10.3/mingw_64")

find_package(Qt6 REQUIRED COMPONENTS Core Network)

add_executable(Echoserv main.cpp)

target_link_libraries(Echoserv
    Qt6::Core
    Qt6::Network
)