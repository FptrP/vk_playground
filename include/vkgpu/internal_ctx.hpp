#pragma once

#include <vulkan/vulkan_raii.hpp>
#include <vk_mem_alloc.h>

#include <memory>

#include "queue.hpp"

namespace vkgpu::detail
{

struct InternalContext
{
  InternalContext(
    vk::raii::Context &&context_,
    vk::raii::Instance &&instance_,
    vk::raii::DebugUtilsMessengerEXT &&msg_,
    vk::raii::PhysicalDevice &&phys_device_,
    vk::raii::Device &&device_,
    vk::raii::Queue &&main_queue_,
    uint32_t main_queue_family_,
    VmaAllocator alloc)
  : vkcontext{std::move(context_)},
    instance{std::move(instance_)},
    messenger{std::move(msg_)},
    physicalDevice{std::move(phys_device_)},
    device{std::move(device_)},
    mainQueue {device, std::move(main_queue_), main_queue_family_, 0},
    allocator{alloc}
  {}
  
  ~InternalContext()
  {
    if (allocator)
      vmaDestroyAllocator(allocator);
  }

  vk::Instance getInstance() { return *instance; }
  vk::raii::Device& getDevice() { return device; }

  QueueWithSemaphore &getMainQueue() { return mainQueue; }

  VmaAllocator getAllocator() { return allocator; }

private:
  vk::raii::Context vkcontext;
  vk::raii::Instance instance;
  vk::raii::DebugUtilsMessengerEXT messenger;
  vk::raii::PhysicalDevice physicalDevice;
  vk::raii::Device device;
  
  QueueWithSemaphore mainQueue;

  VmaAllocator allocator;
};

using InternalContextPtr = std::shared_ptr<InternalContext>;

} // namespace vkgpu::detail