

#include "graphics/texture.hpp"

namespace cppengine {
    std::string_view Texture::getName() const {
        return name;
    }

    std::uint64_t Texture::getWidth() const {
        return 0;
    }

    std::uint64_t Texture::getHeight() const {
        return 0;
    }
}
