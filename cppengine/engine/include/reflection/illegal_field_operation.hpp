//
// Created by Admin on 19/10/2026.
//

#ifndef ILLEGAL_FIELD_OPERATION_HPP
#define ILLEGAL_FIELD_OPERATION_HPP
#include <exception>

#include <string>
#include <string_view>

namespace cppengine {
    class TypeDescriptor;

    class IllegalFieldOperation : public std::exception {
    private:
        std::string message;
    public:
        IllegalFieldOperation(TypeDescriptor const *owner, TypeDescriptor const *field, std::string_view fieldName);

        [[nodiscard]] char const * what() const noexcept override;
        ~IllegalFieldOperation() override;
    };
}

#endif //ILLEGAL_FIELD_OPERATION_HPP
