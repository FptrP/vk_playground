#include <vkgpu/command_buffer.hpp>

#include <print>

namespace vkgpu
{

static vk::raii::CommandPool create_cmd_pool(detail::InternalContextPtr &ctx)
{
  vk::CommandPoolCreateInfo poolInfo{};
  poolInfo.setQueueFamilyIndex(ctx->getMainQueue().getFamily());

  vk::raii::CommandPool pool{ctx->getDevice(), poolInfo};
  return pool;
}

CommandPool::CommandPool(const detail::InternalContextPtr &ctx, uint32_t num_buffers)
  : vkcontext{ctx}, pool{create_cmd_pool(vkcontext)}, queueFamilyIndex{vkcontext->getMainQueue().getFamily()}
{
  vk::CommandBufferAllocateInfo allocInfo{};
  allocInfo.setCommandBufferCount(num_buffers);
  allocInfo.setLevel(vk::CommandBufferLevel::ePrimary);
  allocInfo.setCommandPool(*pool);

  vk::raii::CommandBuffers allocBuffers{vkcontext->getDevice(), allocInfo};
  commandBuffers.reserve(allocBuffers.size());
  for (auto &cmd : allocBuffers)
    commandBuffers.emplace_back(std::move(cmd));
}

CommandPool::~CommandPool()
{
  QueueProgress gpuProgress = vkcontext->getMainQueue().fetchGPUProgress();
  for (auto &cmd : commandBuffers)
  {
    if (cmd.state == CommandBufferState::Pending && cmd.submitIndex > gpuProgress)
      std::println("WARNING: attempt to destroy command pool while one of command buffers is in pending state");
  }
}

bool CommandPool::AllocatedCommandBuffer::tryReset(CommandPool &pool, bool wait_pending)
{
  if (state == CommandBufferState::Initial)
    return true;
  
  if (state == CommandBufferState::Pending)
  {
    auto &mainQueue = pool.vkcontext->getMainQueue();
    if (mainQueue.fetchGPUProgress() < submitIndex && !wait_pending) // GPU is still executing commands from buffer, can't reset it
      return false;
    
    auto result = mainQueue.waitValue(submitIndex, UINT64_MAX);

    if (result != vk::Result::eSuccess || mainQueue.fetchGPUProgress() < submitIndex)
      throw std::runtime_error{"Error in resetting pending buffer"};
  }
  
  cmd.reset();
  state = CommandBufferState::Initial;
  return true;
}

}
