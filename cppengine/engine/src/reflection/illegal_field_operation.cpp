//
// Created by Admin on 19/10/2026.
//

#include "reflection/illegal_field_operation.hpp"

#include <format>

#include "reflection/type_descriptor.hpp"

namespace cppengine {
    IllegalFieldOperation::IllegalFieldOperation(TypeDescriptor const *owner, TypeDescriptor const *field, std::string_view fieldName)
        : message(std::format("Illegal field operation performed on {2} {0}::{1}", owner->getName(), fieldName, field->getName())){

    }

    char const * IllegalFieldOperation::what() const noexcept {
        return message.c_str();
    }

    IllegalFieldOperation::~IllegalFieldOperation() = default;
}
