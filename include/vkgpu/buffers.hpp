#pragma once

#include "internal_ctx.hpp"

namespace vkgpu
{

class Buffer;
using BufferPtr = std::shared_ptr<Buffer>;

class Buffer
{
public:
  Buffer(detail::InternalContextPtr &ctx_, vk::Buffer &&buffer_, VmaAllocation alloc_, const vk::BufferCreateInfo &create_info)
    : vkctx{ctx_}, apiBuffer(std::move(buffer_)), memAllocation{alloc_}, 
      byteSize{create_info.size}, usageFlags{create_info.usage}
  {}

  ~Buffer()
  {
    vmaDestroyBuffer(vkctx->getAllocator(), apiBuffer, memAllocation);
  }

  static BufferPtr create(detail::InternalContextPtr &vkctx, size_t size_bytes, 
                          vk::BufferUsageFlags usage, bool cpu_mappable); //

  vk::Buffer getVkBuffer() const { return apiBuffer; }
  size_t getSize() const { return byteSize; }
  vk::BufferUsageFlags getUsage() const { return usageFlags; }
  VmaAllocation getAllocation() const { return memAllocation; }
  detail::InternalContextPtr &getContext() { return vkctx; }


  Buffer(const Buffer &) = delete;
  Buffer &operator=(const Buffer &) = delete;

private:
  detail::InternalContextPtr vkctx;
  vk::Buffer apiBuffer;
  VmaAllocation memAllocation;

  size_t byteSize;
  vk::BufferUsageFlags usageFlags;
};

template <typename T>
struct MappedBufferMemory
{
  MappedBufferMemory(){}

  MappedBufferMemory(const BufferPtr &buffer)
  {
    void *mappedPtr = nullptr;
    auto result = vmaMapMemory(buffer->getContext()->getAllocator(), buffer->getAllocation(), &mappedPtr);
    if (result == VK_SUCCESS)
    {
      source = buffer;
      numMappedElems = source->getSize() / sizeof(T);
      data = reinterpret_cast<T*>(mappedPtr);
    }
  }

  ~MappedBufferMemory()
  {
    if (data != nullptr)
      vmaUnmapMemory(source->getContext()->getAllocator(), source->getAllocation());
  }

  T& operator[](uint32_t offset)
  {
    if (offset >= numMappedElems)
      throw std::runtime_error(std::format("MappedBufferMemory: index {} is out of range {}", offset, numMappedElems));
    return data[offset];
  }

  const T& operator[](uint32_t offset) const 
  {
    if (offset >= numMappedElems)
      throw std::runtime_error(std::format("MappedBufferMemory: index {} is out of range {}", offset, numMappedElems));
    return data[offset];
  }

  size_t size() const { return numMappedElems; }

  explicit operator bool() const { return data != nullptr; }

  MappedBufferMemory(const MappedBufferMemory &) = delete;
  MappedBufferMemory &operator=(const MappedBufferMemory &) = delete; 

private:
  BufferPtr source {}; // TODO: should shared_ptr be added here to prevent access of deleted buffer?
  T *data = nullptr;
  uint32_t numMappedElems = 0;
};


}


