#ifndef TEXTURE_HPP
#define TEXTURE_HPP
#include <cstdint>
#include <string_view>
#include <string>

#include "reflection/type_descriptor.hpp"

namespace cppengine {
    class Texture {
    private:
        std::string name;

    public:
        constexpr Texture() = default;
        constexpr explicit Texture(std::string_view name_) : name(name_) {};
        Texture(Texture const &) = default;
        Texture &operator=(Texture const&other) = default;

        [[nodiscard]] std::string_view getName() const;
        [[nodiscard]] std::uint64_t getWidth() const;
        [[nodiscard]] std::uint64_t getHeight() const;

        ENABLE_REFLECTION();
    };
}

DECL_TYPE_DESCRIPTOR(cppengine::Texture);

DECL_TYPE_MEMBERS(cppengine::Texture)
    DECL_TYPE_MEMBER_FIELD(name)
END_DECL_TYPE_MEMBERS();

#endif