cmake_minimum_required(VERSION 4.0)

project(vk_playground)


include(cmake/CPM.cmake)


CPMAddPackage(
  URI "https://github.com/KhronosGroup/Vulkan-Hpp.git"
  VERSION "1.4.328"
  OPTIONS "VULKAN_HPP_DISPATCH_LOADER_DYNAMIC ON"
)

CPMAddPackage(
  URI "https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git"
  VERSION "3.3.0"
)

add_subdirectory(src/vkgpu)
add_subdirectory(samples/compute_image)