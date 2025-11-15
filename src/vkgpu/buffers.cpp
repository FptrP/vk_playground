
#include <vkgpu/buffers.hpp>

namespace vkgpu
{

BufferPtr Buffer::create(detail::InternalContextPtr &vkctx, size_t size_bytes, vk::BufferUsageFlags usage, bool cpu_mappable)
{
  VmaAllocationCreateInfo allocInfo {};
  allocInfo.usage = cpu_mappable? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
  if (cpu_mappable)
    allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT; // todo: distinct mapping for reading/writing and for writing only 

  vk::BufferCreateInfo bufInfo{};
  bufInfo.setUsage(usage);
  bufInfo.setSize(size_bytes);
  bufInfo.setSharingMode(vk::SharingMode::eExclusive); // now app supports one queue only

  VkBufferCreateInfo cbufInfo = bufInfo;

  VkBuffer buf;
  VmaAllocation allocation;

  auto result = vmaCreateBuffer(vkctx->getAllocator(), &cbufInfo, &allocInfo, &buf, &allocation, nullptr);
  if (result != VK_SUCCESS)
    throw std::runtime_error("Buffer allocation error");
  
  BufferPtr bufPtr;
  
  try 
  {
    bufPtr = std::make_shared<Buffer>(vkctx, vk::Buffer{buf}, allocation, bufInfo); 
  }
  catch (...)
  {
    vmaDestroyBuffer(vkctx->getAllocator(), buf, allocation);
    throw;
  }

  return bufPtr;
} 
  
}
