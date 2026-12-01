#pragma once

#include <cstddef>
#include <cstdint>

struct os_mbuf {
  const char* data;
  std::size_t size;
};

int os_mbuf_copydata(const os_mbuf* buffer, int offset, int size, void* output);
