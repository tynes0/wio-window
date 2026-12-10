cmake_minimum_required(VERSION 3.24)
project(WioWindow LANGUAGES NONE)

set(WIO_ROOT "$ENV{WIO_ROOT}" CACHE PATH "Path to the Wio toolchain root")
if(NOT WIO_ROOT)
    message(FATAL_ERROR "Set WIO_ROOT to the Wio toolchain root before configuring this project.")
endif()

include("${WIO_ROOT}/cmake/WioProject.cmake")
wio_add_project_targets(WioWindow WIO_ROOT "${WIO_ROOT}")
