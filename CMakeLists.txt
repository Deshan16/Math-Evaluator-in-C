cmake_minimum_required(VERSION 4.1)
project(test1 C)

set(CMAKE_C_STANDARD 11)

add_executable(test1 main.c
        Vec/vec.h
        Vec/vec.c
        Str/str.c
        Str/str.h)
