#pragma once

#include <thread>
#include <mutex>
#include <vector>

#include "internal_ctx.hpp"
#include "buffers.hpp"

namespace vkgpu
{
/*
How to solve multithreading issue?
Each thread needs its own command pool to record command buffers 
command buffers can be sent to different thread - should it be allowed? 

Idea :
- Specify limited number of threads that can use CommandPool  
- CommandPool stores thread-id that initially set to invalid thread id
- if thread wants to allocate CommandBuffer, it looks up for CommandPool with no owner or with equal thread-id.
If such CommandPool is found, threads assigns it's thread-id to it, marking it as owned by specific thread
- CommandBufferRecorder also stores thread-id for validation that only one thread records it



*/

enum class CommandBufferState
{
  Initial,
  Recording,
  Executable,
  Pending,
  Invalid
};

class CommandBufferBase;
class CommandBufferRecorder;

// exclusive for one thread
class CommandPool : std::enable_shared_from_this<CommandPool>
{
public:
  CommandPool(const detail::InternalContextPtr &ctx, uint32_t num_buffers);
  ~CommandPool();

  CommandBufferRecorder startRecording();
  void resetPendingBuffers();

  CommandPool(const CommandPool &) = delete;
  CommandPool &operator=(const CommandPool &) = delete;
private:
  detail::InternalContextPtr vkcontext;

  vk::raii::CommandPool pool;
  std::thread::id ownerId;
  uint32_t queueFamilyIndex;

  struct AllocatedCommandBuffer
  {
    AllocatedCommandBuffer(vk::raii::CommandBuffer &&cmd_) : cmd{std::move(cmd_)} {}

    bool tryReset(CommandPool &pool, bool wait_pending);

    CommandBufferState state = CommandBufferState::Initial;
    vk::raii::CommandBuffer cmd;
    QueueProgress submitIndex{};
  };

  std::vector<AllocatedCommandBuffer> commandBuffers;

  friend class CommandBufferBase;
  friend class CommandBufferRecorder;
  friend class ExecutableCommandBuffer;
};

using CommandPoolPtr = std::shared_ptr<CommandPool>;

// base class, used in wrappers for specific command buffer states
class CommandBufferBase
{
protected:
  CommandBufferBase(const CommandPoolPtr &pool_, CommandPool::AllocatedCommandBuffer *alloc_)
    : pool{pool_}, alloc{alloc_}, cmdBuffer {*alloc->cmd} {}

  // return buffer to pool, reset if possible?
  ~CommandBufferBase() {}

  CommandPool &getPool() { return *pool; }
  CommandPool::AllocatedCommandBuffer &getAllocState() { return *alloc; }

  CommandBufferBase(CommandBufferBase &&rhs) : pool{std::move(rhs.pool)}, alloc{std::move(rhs.alloc)}
  {
    rhs.alloc = nullptr;
  }
  
  CommandBufferBase &operator=(CommandBufferBase &&rhs)
  {
    std::swap(pool, rhs.pool);
    std::swap(alloc, rhs.alloc);
    return *this;
  }

  CommandBufferBase(const CommandBufferBase &) = delete;
  CommandBufferBase &operator=(const CommandBufferBase &) = delete;

  vk::CommandBuffer cmdBuffer; // cached

  CommandBufferState getCommandBufferState() const { return alloc->state; }

private:
  std::shared_ptr<CommandPool> pool;
  CommandPool::AllocatedCommandBuffer *alloc = nullptr;
};

class CommandBufferRecorder : public CommandBufferBase
{
  CommandBufferRecorder(const CommandPoolPtr &pool, CommandPool::AllocatedCommandBuffer *alloc)
    : CommandBufferBase{pool, alloc} 
  {
    vk::CommandBufferBeginInfo beginInfo{};
    cmdBuffer.begin(beginInfo);
  }

  CommandBufferRecorder(CommandBufferRecorder &&rhs) : CommandBufferBase{std::move(rhs)} {}
  CommandBufferRecorder &operator=(CommandBufferRecorder &&rhs)
  {
    return *this;
  }


  void fillBuffer();
  void copyBuffer();
  void pipelineBarrier();

};

class ExecutableCommandBuffer : public CommandBufferBase
{

};

ExecutableCommandBuffer finish_recording(CommandBufferRecorder &&cmd);

}