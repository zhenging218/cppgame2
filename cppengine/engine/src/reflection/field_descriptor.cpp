//
// Created by Admin on 18/10/2026.
//

#include "reflection/field_descriptor.hpp"

namespace cppengine {
    FieldDescriptor::FieldDescriptor(char const *name_, TypeDescriptor const *owner_, TypeDescriptor const *descriptor_,
        reference_getter reference_getter_, value_getter value_getter_, lvalue_setter lvalueSetter_,
        rvalue_setter rvalueSetter_)
    : name(name_), owner(owner_), descriptor(descriptor_), referenceGetter(reference_getter_), valueGetter(value_getter_), lvalueSetter(lvalueSetter_), rvalueSetter(rvalueSetter_) {
    }

    char const *FieldDescriptor::getName() const { return name; }

    TypeDescriptor const *FieldDescriptor::getOwner() const { return owner; }
    TypeDescriptor const *FieldDescriptor::getTypeDescriptor() const { return descriptor; }

}
