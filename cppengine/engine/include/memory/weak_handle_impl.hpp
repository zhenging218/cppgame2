//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_WEAK_HANDLE_IMPL_HPP
#define CPPGAME_WEAK_HANDLE_IMPL_HPP

#include "memory/object_handle.hpp"
#include "memory/weak_handle.hpp"

namespace cppengine {
    template<typename T>
    template<typename U>
    ControlBlock const & WeakHandle<T>::getControlBlock(ObjectHandle<U> const &other) {
        return other.controlBlock;
    }

    template<typename T>
    WeakHandle<T>::WeakHandle() : object(nullptr), controlBlock() {
    }

    template<typename T>
    WeakHandle<T>::WeakHandle(std::nullptr_t) : WeakHandle() {

    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    WeakHandle<T>::WeakHandle(ObjectHandle<U> const &other)
        : object(other.object), controlBlock(other.controlBlock) {
        ControlBlockHelper::weakAcquire(controlBlock);
    }

    template<typename T>
    WeakHandle<T>::WeakHandle(WeakHandle const &other)
        : object(other.object), controlBlock(other.controlBlock) {
        ControlBlockHelper::weakAcquire(controlBlock);
    }

    template<typename T>
    WeakHandle<T>::WeakHandle(WeakHandle &&other) noexcept
        : object(std::exchange(other.object, nullptr)),
          controlBlock(std::exchange(other.controlBlock, ControlBlockHelper::makeEmptyControlBlock())) {
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    WeakHandle<T>::WeakHandle(WeakHandle<U> const &other)
        : object(other.object), controlBlock(other.controlBlock) {
        ControlBlockHelper::weakAcquire(controlBlock);
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    WeakHandle<T>::WeakHandle(WeakHandle<U> &&other) noexcept
        : object(std::exchange(other.object, nullptr)),
          controlBlock(std::exchange(other.controlBlock, ControlBlockHelper::makeEmptyControlBlock())) {
    }

    template<typename T>
    WeakHandle<T> & WeakHandle<T>::operator=(WeakHandle const &other) {
        operator=(WeakHandle(other));
        return *this;
    }

    template<typename T>
    WeakHandle<T> & WeakHandle<T>::operator=(WeakHandle &&other) noexcept {
        auto prev = std::exchange(
            controlBlock,
            std::exchange(other.controlBlock,
                ControlBlockHelper::makeEmptyControlBlock()));
        object = std::exchange(other.object, nullptr);
        ControlBlockHelper::weakRelease(prev);
        return *this;
    }

    template<typename T>
    WeakHandle<T> & WeakHandle<T>::operator=(std::nullptr_t) noexcept {
        operator=(WeakHandle());
        return *this;
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    WeakHandle<T> & WeakHandle<T>::operator=(WeakHandle<U> const &other) {
        operator=(WeakHandle(other));
        return *this;
    }

    template<typename T>
    template<typename U> requires ConvertibleHandles<T, U>
    WeakHandle<T> & WeakHandle<T>::operator=(WeakHandle<U> &&other) noexcept {
        *this = WeakHandle(std::move(other));
        return *this;
    }

    template<typename T>
    ObjectHandle<T> WeakHandle<T>::lock() const {
        if (ControlBlockHelper::getCount(controlBlock) == 0) {
            return nullptr;
        }

        return ObjectHandle<T>(object, controlBlock);
    }

    template<typename T>
    bool WeakHandle<T>::expired() const {
        return ControlBlockHelper::getCount(controlBlock) <= 0;
    }

    template<typename T>
    ReferenceCounter::value_type WeakHandle<T>::getCount() const {
        return ControlBlockHelper::getCount(controlBlock);
    }

    template<typename T>
    ReferenceCounter::value_type WeakHandle<T>::getWeakCount() const {
        return ControlBlockHelper::getWeakCount(controlBlock);
    }

    template<typename T>
    WeakHandle<T>::~WeakHandle() {
        ControlBlockHelper::weakRelease(controlBlock);
    }

    template<typename T, typename U> requires ComparableHandles<T, U>
    bool operator==(WeakHandle<T> const &lhs, WeakHandle<U> const &rhs) {
        return lhs.controlBlock == rhs.controlBlock;
    }

    template<typename T, typename U> requires ComparableHandles<T, U>
    bool operator==(WeakHandle<T> const &lhs, ObjectHandle<U> const &rhs) {
        return lhs.controlBlock == WeakHandle<T>::getControlBlock(rhs);
    }

    template<typename T>
    bool operator==(WeakHandle<T> const &lhs, std::nullptr_t) {
        return lhs.expired();
    }
}

#endif //CPPGAME_WEAK_HANDLE_IMPL_HPP
