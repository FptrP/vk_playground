#include <vkgpu/queue.hpp>

namespace vkgpu
{

static vk::raii::Semaphore create_timeline_sem(vk::raii::Device &device, uint64_t init_value = 0ull)
{
  vk::SemaphoreTypeCreateInfo timelineInfo {};
  timelineInfo.setSemaphoreType(vk::SemaphoreType::eTimeline);
  timelineInfo.setInitialValue(init_value);

  vk::SemaphoreCreateInfo semInfo {};
  semInfo.setPNext(&timelineInfo);

  return vk::raii::Semaphore{device, semInfo};
}

TimelineSemaphore::TimelineSemaphore(vk::raii::Device &device, uint64_t init_value)
  : sem {create_timeline_sem(device, init_value)} {}

void TimelineSemaphore::signalValue(uint64_t val)
{
  vk::SemaphoreSignalInfo sigInfo{};
  sigInfo.setSemaphore(sem);
  sigInfo.setValue(val);
  sem.getDevice().signalSemaphore(sigInfo);
}

vk::Result TimelineSemaphore::waitValue(uint64_t val, uint64_t timeout)
{
  vk::Semaphore waitSem[] { sem };
  uint64_t waitValues[] { val };

  vk::SemaphoreWaitInfo semWait{};
  semWait.setSemaphores(waitSem);
  semWait.setValues(waitValues);

  return sem.getDevice().waitSemaphores(semWait, timeout);
}

uint64_t TimelineSemaphore::queryValue() const
{
  return sem.getCounterValue();
}

QueueProgress QueueWithSemaphore::submit(vk::raii::CommandBuffer &cmd)
{
  std::lock_guard lock{progressLock};

  vk::SemaphoreSubmitInfo waitInfo{};
  waitInfo.setSemaphore(semaphore.getVkSem());
  waitInfo.setValue(submitCounter);
  waitInfo.setStageMask(vk::PipelineStageFlagBits2::eAllCommands);

  vk::SemaphoreSubmitInfo signalInfo{};
  signalInfo.setSemaphore(semaphore.getVkSem());
  signalInfo.setValue(submitCounter + 1);
  signalInfo.setStageMask(vk::PipelineStageFlagBits2::eAllCommands);

  vk::CommandBufferSubmitInfo cmdInfo {};
  cmdInfo.setCommandBuffer(cmd);

  vk::SubmitInfo2 submitInfo{};
  submitInfo.setWaitSemaphoreInfos(waitInfo);
  submitInfo.setSignalSemaphoreInfos(signalInfo);
  submitInfo.setCommandBufferInfos(cmdInfo);
  
  queue.submit2(submitInfo);
  submitCounter++;
  return QueueProgress{submitCounter};
}

}