#include <cassert>
#include <vector>

#include "lfds/object_pool.hpp"

int main() {
  lfds::ObjectPool<int> pool(16);
  std::vector<int*> ptrs;

  for (int i = 0; i < 16; ++i) {
    int* p = pool.create(i);
    assert(p);
    ptrs.push_back(p);
  }

  int* extra = pool.create(99);
  assert(extra == nullptr);

  for (int i = 0; i < 16; ++i) {
    assert(*ptrs[i] == i);
    pool.destroy(ptrs[i]);
  }

  int* again = pool.create(123);
  assert(again);
  pool.destroy(again);

  return 0;
}
