# Project structure
- Lib + samples
- can be used in as lib for rendering 


### Project structure

- lib
  - src
  - include
  - 3rdParty
  - CMakeLists.txt

- samples 
  - sample1
    - main.cpp
    - CMakeLists.txt 
  - sample2 
  

### compute image sample
- create buffer to store compute shader output - done 
- create compute pipeline 
- create CommandBufferPool and command buffer 
- create descriptor set 
- record dispatch 
- execute 

Requirements:

- BufferPool 
- PipelinePool ?
- DescriptorSetLayout lib  


CommandBufferPool;
  allocate() -> CommandBufferRecorder
  reset(CommandBufferRecorder &&)
  reset(CommandBufferRecorder &&)


CommandBufferRecorder 
{
  dispatch()
  draw()
  bind()

private:
  shared_ptr pool;

  resources,
  syncState,
  commandBuffer
}

ExecutableCommandBuffer 
{
  onSubmit(QueueProgress progres);

  shared_ptr pool;
  resources
  cmd
}