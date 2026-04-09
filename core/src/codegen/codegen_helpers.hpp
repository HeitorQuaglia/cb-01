#pragma once
#include <cstdio>
#include <stdexcept>
#include <string>

namespace cb {
namespace detail {

// Creates a unique temp directory and returns its absolute path.
inline std::string make_temp_dir(const std::string& prefix) {
    std::string tpl = "/tmp/" + prefix + "-XXXXXX";
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s", tpl.c_str());
    if (!mkdtemp(buf)) throw std::runtime_error("mkdtemp failed");
    return buf;
}

}  // namespace detail
}  // namespace cb
