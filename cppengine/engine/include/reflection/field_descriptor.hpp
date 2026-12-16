//
// Created by Admin on 18/10/2026.
//

#ifndef FIELD_DESCRIPTOR_HPP
#define FIELD_DESCRIPTOR_HPP

namespace cppengine {
    class TypeDescriptor;

    template <typename T>
    class FieldHandle;

    class FieldDescriptor {
    private:
        template <typename T>
        friend struct FieldDescriptorCreator;

        using reference_getter = void const *(*)(void const *);
        using value_getter = void (*)(void const *, void *);
        using lvalue_setter = void(*)(void *, void const *);
        using rvalue_setter = void(*)(void *, void *);

        char const *name;
        TypeDescriptor const *owner;
        TypeDescriptor const *descriptor;

        reference_getter referenceGetter;
        value_getter valueGetter;
        lvalue_setter lvalueSetter;
        rvalue_setter rvalueSetter;

        template <typename T>
        void checkType() const;

    public:
        FieldDescriptor(char const *name_,TypeDescriptor const * owner_, TypeDescriptor const *descriptor_,
            reference_getter reference_getter_, value_getter value_getter_,
            lvalue_setter lvalueSetter_, rvalue_setter rvalueSetter_);

        [[nodiscard]] char const *getName() const;
        [[nodiscard]] TypeDescriptor const *getOwner() const;
        [[nodiscard]] TypeDescriptor const *getTypeDescriptor() const;

        template <typename T>
        FieldHandle<T> get(void const *src) const;

        template <typename T>
        void set(void *dest, T &&value) const;

#ifdef CPPENGINE_TEST
        bool returnsReference() const;
#endif
    };
}

#include "reflection/field_descriptor_impl.hpp"

#endif //FIELD_DESCRIPTOR_HPP