#pragma once

#include <vulkan/vulkan_raii.hpp>
#include <compare>

#include <mutex>

namespace vkgpu
{

class QueueWithSemaphore;

class QueueProgress
{
public:
  QueueProgress() {}
  explicit QueueProgress(uint64_t v) : value{v} {}
  std::strong_ordering operator<=>(const QueueProgress &rhs) const { return value <=> rhs.value; }  

private:
  uint64_t getValue() const { return value; }
  uint64_t value = 0;

  friend class QueueWithSemaphore;
};

class TimelineSemaphore
{
public:
  TimelineSemaphore(vk::raii::Device &device, uint64_t init_value = 0ull);
  TimelineSemaphore(TimelineSemaphore &&rhs) : sem{std::move(rhs.sem)} {}

  void signalValue(uint64_t val);
  vk::Result waitValue(uint64_t val, uint64_t timeout);

  uint64_t queryValue() const;

  TimelineSemaphore &operator=(TimelineSemaphore &&rhs)
  {
    std::swap(sem, rhs.sem);
    return *this;
  }

  vk::Semaphore getVkSem() const { return sem; }

  TimelineSemaphore(const TimelineSemaphore &) = delete;
  TimelineSemaphore &operator=(const TimelineSemaphore &) = delete;
private:
  vk::raii::Semaphore sem;
};

// part of InternalContext, can keep device reference?
class QueueWithSemaphore
{
public:
  QueueWithSemaphore(vk::raii::Device &device_, vk::raii::Queue &&queue_, uint32_t family, uint32_t index)
    : queue{std::move(queue_)}, semaphore {device_, 0}, queueFamily{family}, queueIndex{index} {}

  // submit. Todo: provide interface for "smart" command buffers
  QueueProgress submit(vk::raii::CommandBuffer &cmd);

  QueueProgress fetchGPUProgress() const { return QueueProgress{semaphore.queryValue()}; }

  vk::Result waitValue(QueueProgress progress, uint64_t timeout)
  { 
    return semaphore.waitValue(progress.getValue(), timeout); 
  }

  uint32_t getFamily() const { return queueFamily; }
  uint32_t getIndex() const { return queueIndex; }

private:
  std::mutex progressLock;

  vk::raii::Queue queue;
  TimelineSemaphore semaphore;
  uint32_t queueFamily;
  uint32_t queueIndex;

  uint64_t submitCounter = 0ull;
};


}