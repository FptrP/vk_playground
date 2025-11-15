#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

#include <vkgpu/global_ctx.hpp>

#include <print>
#include <optional>

#if VULKAN_HPP_DISPATCH_LOADER_DYNAMIC
VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE;
#endif



namespace vkgpu
{

static vk::Bool32 debug_messenger_callback(vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                                     vk::DebugUtilsMessageTypeFlagsEXT messageTypes,
                                     const vk::DebugUtilsMessengerCallbackDataEXT * pCallbackData,
                                     void *pUserData)
{
  std::println("VKDRIVER: {}", pCallbackData->pMessage);
  return vk::False;
}

static vk::ApplicationInfo app_info {
  "vulkan_playground",
  VK_MAKE_VERSION(0, 1, 0),
  "vkgpu",
  VK_MAKE_VERSION(0, 1, 0),
  VK_API_VERSION_1_0 // todo: set vk api version manually
};

static std::optional<uint32_t> find_graphics_queue(vk::raii::PhysicalDevice &device)
{
  auto queueFamilies = device.getQueueFamilyProperties2();

  for (uint32_t i = 0; i < queueFamilies.size(); i++)
  {
    auto& queueInfo = queueFamilies[i];
    if (queueInfo.queueFamilyProperties.queueFlags & vk::QueueFlagBits::eGraphics)
      return {i};
  }
  
  return std::nullopt;
}

static VmaAllocator create_allocator(vk::raii::Context &ctx, vk::raii::Instance &instance, vk::raii::PhysicalDevice &physical_device, vk::raii::Device &device)
{
  VmaVulkanFunctions vulkanFunctions = {};
  vulkanFunctions.vkGetInstanceProcAddr = ctx.getDispatcher()->vkGetInstanceProcAddr;
  vulkanFunctions.vkGetDeviceProcAddr = device.getDispatcher()->vkGetDeviceProcAddr;

  VmaAllocatorCreateInfo allocatorCreateInfo = {};
  allocatorCreateInfo.flags = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
  allocatorCreateInfo.vulkanApiVersion = VK_API_VERSION_1_2;
  allocatorCreateInfo.physicalDevice = *physical_device;
  allocatorCreateInfo.device = *device;
  allocatorCreateInfo.instance = *instance;
  allocatorCreateInfo.pVulkanFunctions = &vulkanFunctions;
 
  VmaAllocator allocator;
  auto result = vmaCreateAllocator(&allocatorCreateInfo, &allocator);

  if (result != VK_SUCCESS)
    throw std::runtime_error(std::format("vmaCreateAllocator failed with code {}", uint32_t(result)));
  return allocator;
}

std::shared_ptr<detail::InternalContext> GlobalContext::create_vk_context()
{
  vk::raii::Context vkctx;
  uint32_t version = vkctx.enumerateInstanceVersion();
  
  std::println("vulkan: supported version {}.{}.{}", 
    VK_API_VERSION_MAJOR(version), 
    VK_API_VERSION_MINOR(version),
    VK_API_VERSION_PATCH(version));
  
  vk::ApplicationInfo appInfo = app_info;
  appInfo.setApiVersion(version);
  
  const char *enabledExtensions[] {
    vk::EXTDebugUtilsExtensionName
  };
  
  vk::InstanceCreateInfo instanceInfo {
    {}, &appInfo, nullptr, enabledExtensions 
  };

  vk::raii::Instance instance{vkctx, instanceInfo};

  std::println("instance created");

  vk::DebugUtilsMessengerCreateInfoEXT debugMessengerInfo {
    {}, 
    vk::DebugUtilsMessageSeverityFlagBitsEXT::eError 
      | vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo 
      | vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose 
      | vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
    vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral
      | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance
      | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
      | vk::DebugUtilsMessageTypeFlagBitsEXT::eDeviceAddressBinding,
    debug_messenger_callback,
    nullptr
  };

  vk::raii::DebugUtilsMessengerEXT debugMessenger{instance, debugMessengerInfo};

  auto devices = instance.enumeratePhysicalDevices();

  auto physicalDevice = std::move(devices[0]);
  devices.clear();

  auto deviceProperties = physicalDevice.getProperties2();
  std::println("found device: {}", std::string_view{deviceProperties.properties.deviceName}); 

  auto queueIndex = find_graphics_queue(physicalDevice);

  if (!queueIndex.has_value())
    throw std::runtime_error("graphics queue not found");

  vk::PhysicalDeviceFeatures deviceFeatures {};

  const float queuePriorities[] {1.f};
  
  vk::DeviceQueueCreateInfo queueInfo[] {
    {{}, *queueIndex, 1, queuePriorities}
  };

  vk::DeviceCreateInfo deviceCreateInfo {
    {}, queueInfo, {}, {}, &deviceFeatures
  };
  
  vk::raii::Device device {physicalDevice, deviceCreateInfo};
  std::println("device created");

  vk::raii::Queue mainQueue{device, *queueIndex, 0};

  auto allocator = create_allocator(vkctx, instance, physicalDevice, device);
  
  return std::make_shared<detail::InternalContext>(
    std::move(vkctx),
    std::move(instance),
    std::move(debugMessenger),
    std::move(physicalDevice),
    std::move(device), 
    std::move(mainQueue),
    *queueIndex,
    allocator
  );
}


std::expected<GlobalContextP, std::runtime_error> create_ctx()
{
  GlobalContextP gctx;
  gctx.reset(new GlobalContext{});
  return gctx;
}

} // namespace vkgpu