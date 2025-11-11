#pragma once
#include <atomic>
namespace aether {
struct Metrics {
  std::atomic<uint64_t> requests{0};
};
} // namespace aether
