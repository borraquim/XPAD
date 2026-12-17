cmake_minimum_required(VERSION 3.22.1)
project(xpad C)
# executável empacotado como .so para o Android extraí-lo junto com o app
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_LIBRARY_OUTPUT_DIRECTORY})
add_executable(libxpad.so xpad.c)
