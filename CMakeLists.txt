cmake_minimum_required(VERSION 3.31)
project(kiv_pc_lisp C)

set(CMAKE_C_STANDARD 99)

add_executable(kiv_pc_lisp
        main.c
        tokenizer.c
        parser.c
        filereader.c
        list.c
        lisp.c
        evaluation.h
        evaluation.c
        environment.h
        environment.c
        functions.c
        functions.h
        gc.h
        gc.c
)
