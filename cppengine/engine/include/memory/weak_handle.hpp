#ifndef WEAK_HANDLE_HPP
#define WEAK_HANDLE_HPP

#include <cstddef>

#include "memory/handle_traits.hpp"
#include "memory/memory_control_block.hpp"

namespace cppengine {

    template <typename T>
    class ObjectHandle;

    template <typename T>
    class WeakHandle;

    template <typename T, typename U> requires ComparableHandles<T, U>
    bool operator==(WeakHandle<T> const &lhs, WeakHandle<U> const &rhs);

    template <typename T, typename U> requires ComparableHandles<T, U>
    bool operator==(WeakHandle<T> const &lhs, ObjectHandle<U> const &rhs);

    template <typename T>
    bool operator==(WeakHandle<T> const &lhs, std::nullptr_t);

    template <typename T>
    class WeakHandle {
    private:
        template <typename U>
        friend class ObjectHandle;

        template <typename U>
        friend class WeakHandle;

        T *object;
        ControlBlock controlBlock;

        template <typename U, typename V> requires ComparableHandles<U, V>
        friend bool operator==(WeakHandle<U> const &lhs, WeakHandle<V> const &rhs);

        template <typename U, typename V> requires ComparableHandles<U, V>
        friend bool operator==(WeakHandle<U> const &lhs, ObjectHandle<V> const &rhs);

        template <typename U>
        friend bool operator==(WeakHandle<U> const &lhs, std::nullptr_t);

        template <typename U>
        static ControlBlock const &getControlBlock(ObjectHandle<U> const &other);

    public:
        WeakHandle();
        WeakHandle(std::nullptr_t);

        template <typename U> requires ConvertibleHandles<T, U>
        WeakHandle(ObjectHandle<U> const &other);

        WeakHandle(WeakHandle const &other);
        WeakHandle(WeakHandle &&other) noexcept;

        template <typename U> requires ConvertibleHandles<T, U>
        WeakHandle(WeakHandle<U> const &other);

        template <typename U> requires ConvertibleHandles<T, U>
        WeakHandle(WeakHandle<U> && other) noexcept;

        WeakHandle &operator=(WeakHandle const &other);
        WeakHandle &operator=(WeakHandle &&other) noexcept;

        WeakHandle &operator=(std::nullptr_t) noexcept;

        template <typename U> requires ConvertibleHandles<T, U>
        WeakHandle &operator=(WeakHandle<U> const &other);

        template <typename U> requires ConvertibleHandles<T, U>
        WeakHandle &operator=(WeakHandle<U> &&other) noexcept;

        ObjectHandle<T> lock() const;
        [[nodiscard]] bool expired() const;

        [[nodiscard]] ReferenceCounter::value_type getCount() const;
        [[nodiscard]] ReferenceCounter::value_type getWeakCount() const;

        ~WeakHandle();
    };

}

#include "memory/weak_handle_impl.hpp"

#endif