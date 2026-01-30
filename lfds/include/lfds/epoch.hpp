#pragma once

namespace lfds::ebr {

// TODO: Optional epoch-based reclamation.
struct ThreadContext {
  void enter() {}
  void exit() {}
};

} // namespace lfds::ebr
