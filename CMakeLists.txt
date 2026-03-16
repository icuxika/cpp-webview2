cmake_minimum_required(VERSION 3.31)
project(cpp_webview2)

set(CMAKE_CXX_STANDARD 23)

set(CMAKE_CXX_FLAGS "/utf-8 /EHsc")

add_subdirectory(src)
add_subdirectory(example)
