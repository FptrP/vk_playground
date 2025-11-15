cmake_minimum_required(VERSION 4.0)

set(HEADER_LIST 
  "${vk_playground_SOURCE_DIR}/include/vkgpu/vkgpu.hpp"
   "${vk_playground_SOURCE_DIR}/include/vkgpu/global_ctx.hpp"
   "${vk_playground_SOURCE_DIR}/include/vkgpu/internal_ctx.hpp"
   "${vk_playground_SOURCE_DIR}/include/vkgpu/buffers.hpp"
   "${vk_playground_SOURCE_DIR}/include/vkgpu/queue.hpp"
   "${vk_playground_SOURCE_DIR}/include/vkgpu/command_buffer.hpp")

add_library(vkgpu STATIC 
  vkgpu.cpp 
  ctx_init.cpp
  buffers.cpp
  queue.cpp
  command_buffer.cpp
  ${HEADER_LIST})


target_compile_definitions(vkgpu PUBLIC VMA_STATIC_VULKAN_FUNCTIONS=0 VMA_DYNAMIC_VULKAN_FUNCTIONS=1)

target_include_directories(vkgpu PUBLIC "${vk_playground_SOURCE_DIR}/include")
target_link_libraries(vkgpu PUBLIC Vulkan::Hpp GPUOpen::VulkanMemoryAllocator)
set_target_properties(vkgpu PROPERTIES CXX_STANDARD 23)