cmake_minimum_required(VERSION 3.16)

project(arithmetic_coding LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(arithmetic_coding main.cpp)

include(GNUInstallDirs)
install(TARGETS arithmetic_coding
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
