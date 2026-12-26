#pragma once
#include <cstdlib>
constexpr int MALLOC_CAP_INTERNAL=1, MALLOC_CAP_8BIT=2, MALLOC_CAP_SPIRAM=4;
static size_t hostAllocationBytes=0, hostAllocationCount=0, hostLargestBlock=50000;
inline size_t heap_caps_get_largest_free_block(int){return hostLargestBlock;}
inline void heap_caps_free(void* memory){std::free(memory);}
inline void* heap_caps_malloc(size_t size,int) {
  void* result=std::malloc(size);
  if(result) {hostAllocationBytes+=size;++hostAllocationCount;}
  return result;
}
