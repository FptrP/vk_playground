#pragma once

#include <expected>
#include <exception>
#include <memory>
#include <print>

#include <vulkan/vulkan_raii.hpp>
#include <vk_mem_alloc.h>

#include "internal_ctx.hpp"
#include "buffers.hpp"
#include "command_buffer.hpp"

namespace vkgpu
{

struct GlobalContext;
using GlobalContextP = std::unique_ptr<GlobalContext>;

struct GlobalContext
{
  ~GlobalContext()
  {
    if (internalCtx.use_count() > 1)
      std::println("Warning: InternalContext usage count {}", internalCtx.use_count());
  }

  BufferPtr createBuffer(size_t size_bytes, vk::BufferUsageFlags usage, bool cpu_mappable)
  {
    return Buffer::create(internalCtx, size_bytes, usage, cpu_mappable);
  }

  CommandPoolPtr createCommandPool(uint32_t num_buffers)
  {
    return std::make_shared<CommandPool>(internalCtx, num_buffers);
  }

private:
  GlobalContext()
    : internalCtx{create_vk_context()}
  {

  }

  detail::InternalContextPtr internalCtx; 
  // pools, tracking stuff, etc 

  static detail::InternalContextPtr create_vk_context();
  friend std::expected<GlobalContextP, std::runtime_error> create_ctx();
};

std::expected<GlobalContextP, std::runtime_error> create_ctx();

} // namespace vkgpu