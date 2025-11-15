#include <print>
#include <cstdint>

#include <png++/png.hpp>

#include <vkgpu/vkgpu.hpp>

int main(int argc, char **argv)
{
  png::image<png::rgb_pixel> outputImage(800, 600);
  
  auto res = vkgpu::create_ctx();

  if (res.has_value())
    std::println("vkgpu initialized successfuly");
  else
  {
    std::println("vkgpu initialization failed with error : {}", res.error().what());
    return 1;
  }

  auto vkctx = std::move(res).value();

  size_t bufferSize = outputImage.get_height() * outputImage.get_width() * sizeof(float) * 3; 

  auto outputBuffer = vkctx->createBuffer(
    bufferSize,
    vk::BufferUsageFlagBits::eTransferSrc|vk::BufferUsageFlagBits::eStorageBuffer,
    false);
  
  auto transferBuffer = vkctx->createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferDst, true);
  auto commandPool = vkctx->createCommandPool(3);
  
  {
    vkgpu::MappedBufferMemory<float> bufMmap{transferBuffer};
    if (!bufMmap)
      throw std::runtime_error("Can't map buffer memory");

    for (uint32_t i = 0; i < bufMmap.size(); i++)
      bufMmap[i] = 0.f;
  }


  outputImage.write("output.png");
  std::cout << "Done\n";
  return 0;
}