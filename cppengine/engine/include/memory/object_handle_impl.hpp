//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_OBJECT_HANDLE_IMPL_HPP
#define CPPGAME_OBJECT_HANDLE_IMPL_HPP

#include <utility>
#include "memory/object_handle.hpp"

namespace cppengine {
    template<typename T>
    ObjectHandle<T>::ObjectHandle(T *object_, ControlBlock const &controlBlock_)
        : object(object_), controlBlock(object_ != nullptr ? controlBlock_ : ControlBlockHelper::makeEmptyControlBlock()) {
        ControlBlockHelper::acquire(controlBlock);
    }

    template <typename T>
    ObjectHandle<T>::ObjectHandle() noexcept : object(nullptr), controlBlock() {}

    template<typename T>
    ObjectHandle<T>::ObjectHandle(std::nullptr_t) noexcept : ObjectHandle() {}

    template<typename T>
    ObjectHandle<T>::ObjectHandle(ObjectHandle const &other)
        : object(other.object), controlBlock(other.controlBlock) {
        ControlBlockHelper::acquire(controlBlock);
    }

    template<typename T>
    ObjectHandle<T>::ObjectHandle(ObjectHandle &&other) noexcept
        : object(std::exchange(other.object, nullptr)),
          controlBlock(std::exchange(other.controlBlock, ControlBlockHelper::makeEmptyControlBlock())) {
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    ObjectHandle<T>::ObjectHandle(ObjectHandle<U> const &other)
    : object(other.object), controlBlock(other.controlBlock) {
        ControlBlockHelper::acquire(controlBlock);
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    ObjectHandle<T>::ObjectHandle(ObjectHandle<U> &&other) noexcept
    : object(std::exchange(other.object, nullptr)),
      controlBlock(std::exchange(other.controlBlock, ControlBlockHelper::makeEmptyControlBlock())) {
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    ObjectHandle<T>::ObjectHandle(U *object_)
        : object(object_), controlBlock(ControlBlockHelper::makeHeapControlBlock(object_)) {
        ControlBlockHelper::acquire(controlBlock);
    }

    template<typename T>
    ObjectHandle<T> & ObjectHandle<T>::operator=(ObjectHandle const &other) {
        operator=(ObjectHandle(other));
        return *this;
    }

    template<typename T>
    ObjectHandle<T> & ObjectHandle<T>::operator=(ObjectHandle &&other) noexcept {
        auto prev = std::exchange(controlBlock,
            std::exchange(
                other.controlBlock,
                ControlBlockHelper::makeEmptyControlBlock()));
        object = std::exchange(other.object, nullptr);
        ControlBlockHelper::release(prev);
        return *this;
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    ObjectHandle<T> & ObjectHandle<T>::operator=(ObjectHandle<U> const &other) {
        operator=(ObjectHandle(other));
        return *this;
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    ObjectHandle<T> & ObjectHandle<T>::operator=(ObjectHandle<U> &&other) noexcept {
        *this = ObjectHandle(std::move(other));
        return *this;
    }

    template<typename T>
    ObjectHandle<T> & ObjectHandle<T>::operator=(std::nullptr_t) noexcept {
        operator=(ObjectHandle());
        return *this;
    }

    template<typename T>
    T * ObjectHandle<T>::get() const noexcept {
        return object;
    }

    template<typename T>
    T & ObjectHandle<T>::operator*() const {
        return *object;
    }

    template<typename T>
    T * ObjectHandle<T>::operator->() const noexcept {
        return object;
    }

    template<typename T>
    ReferenceCounter::value_type ObjectHandle<T>::getCount() const {
        return ControlBlockHelper::getCount(controlBlock);
    }

    template<typename T>
    ReferenceCounter::value_type ObjectHandle<T>::getWeakCount() const {
        return ControlBlockHelper::getWeakCount(controlBlock);
    }

    template<typename T>
    ObjectHandle<T>::~ObjectHandle() {
        ControlBlockHelper::release(controlBlock);
    }

    template<typename T, typename ... Args>
    ObjectHandle<T> createHandle(Args &&...args) {
        T *object = new T(std::forward<Args>(args)...);
        return ObjectHandle(object, ControlBlockHelper::makeHeapControlBlock(object));
    }

    template<typename U, typename T>
    ObjectHandle<U> static_handle_cast(ObjectHandle<T> const &other) {
        return ObjectHandle<U>(static_cast<U *>(other.object), other.controlBlock);
    }

    template<typename U, typename T>
    ObjectHandle<U> const_handle_cast(ObjectHandle<T> const &other) {
        return ObjectHandle<U>(const_cast<U *>(other.object), other.controlBlock);
    }

    template<typename U, typename T>
    ObjectHandle<U> dynamic_handle_cast(ObjectHandle<T> const &other) {
        return ObjectHandle<U>(dynamic_cast<U *>(other.object), other.controlBlock);
    }

    template<typename T, typename U> requires ComparableHandles<T, U>
    bool operator==(ObjectHandle<T> const &lhs, ObjectHandle<U> const &rhs) {
        return lhs.controlBlock == rhs.controlBlock;
    }

    template<typename T>
    bool operator==(ObjectHandle<T> const &lhs, std::nullptr_t) {
        return lhs.object == nullptr;
    }
}

#endif //CPPGAME_OBJECT_HANDLE_IMPL_HPP
