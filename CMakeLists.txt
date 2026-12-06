cmake_minimum_required(VERSION 3.16)
project(FullereneGameEngine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(fullerene_chess
        src/main_chess.cpp
        include/fullerene_engine.h
        include/Fullerene_Chess.h)
target_include_directories(fullerene_chess PRIVATE include)

add_executable(fullerene_snake
        src/main_snake.cpp
        include/fullerene_engine.h
        include/Snake_Engine.h)
target_include_directories(fullerene_snake PRIVATE include)
