#include <iostream>

#include "lfds/object_pool.hpp"

int main() {
  lfds::ObjectPool<int> pool(8);

  int* a = pool.create(7);
  int* b = pool.create(9);

  std::cout << "a=" << *a << " b=" << *b << "\n";

  pool.destroy(a);
  pool.destroy(b);

  return 0;
}
