#ifndef SAGITTA_GPU_HOST_ERROR_HPP
#define SAGITTA_GPU_HOST_ERROR_HPP

#include <cstddef>
#include <cstdio>

namespace sagitta::detail {

inline void copy_error(char *error, std::size_t capacity,
                       const char *text) noexcept {
  if (error == nullptr || capacity == 0) {
    return;
  }
  if (text == nullptr) {
    error[0] = '\0';
    return;
  }
  std::snprintf(error, capacity, "%s", text);
}

} // namespace sagitta::detail

#endif
