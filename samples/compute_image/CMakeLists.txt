cmake_minimum_required(VERSION 4.0)

add_executable(compute_image main.cpp)
target_link_libraries(compute_image PRIVATE png vkgpu)

set_target_properties(compute_image PROPERTIES CXX_STANDARD 23)