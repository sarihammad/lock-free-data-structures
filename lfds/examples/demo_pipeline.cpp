#include <iostream>
#include <thread>

#include "lfds/spsc_ring.hpp"

int main() {
  lfds::SpscRing<int> q(1024);

  std::thread producer([&] {
    for (int i = 0; i < 10; ++i) {
      while (!q.try_push(i)) {
      }
    }
  });

  std::thread consumer([&] {
    int out = 0;
    for (int i = 0; i < 10; ++i) {
      while (!q.try_pop(out)) {
      }
      std::cout << "got " << out << "\n";
    }
  });

  producer.join();
  consumer.join();
  return 0;
}
