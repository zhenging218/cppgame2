#ifndef SHADER_HELPER_HPP
#define SHADER_HELPER_HPP
#include <string>
#include <utility>
#include <string_view>

namespace cppengine {
    namespace ShaderHelper {
        std::pair<std::string, std::string> getShaderSourcePaths(std::string_view name);
    }
}

#endif