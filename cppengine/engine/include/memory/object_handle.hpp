#ifndef OBJECT_HANDLE_HPP
#define OBJECT_HANDLE_HPP

#include <cstddef>
#include <type_traits>

#include "handle_traits.hpp"
#include "memory_control_block.hpp"

namespace cppengine {

    template <typename T>
    class ObjectHandle;

    template <typename T>
    class WeakHandle;

    template <typename T, typename ... Args>
    ObjectHandle<T> createHandle(Args && ...args);

    template <typename U, typename T>
    ObjectHandle<U> static_handle_cast(ObjectHandle<T> const &other);

    template <typename U, typename T>
    ObjectHandle<U> const_handle_cast(ObjectHandle<T> const &other);

    template <typename U, typename T>
    ObjectHandle<U> dynamic_handle_cast(ObjectHandle<T> const &other);

    template <typename T, typename U> requires ComparableHandles<T, U>
    bool operator==(ObjectHandle<T> const &lhs, ObjectHandle<U> const &rhs);

    template <typename T>
    bool operator==(ObjectHandle<T> const &lhs, std::nullptr_t);

    template <typename T>
    class ObjectHandle {
    private:

        template <typename U>
        friend class ObjectHandle;

        template <typename U>
        friend class WeakHandle;

        template <typename U, std::size_t> requires (!std::is_reference_v<U> && !std::is_const_v<U>)
        friend class ObjectAllocator;

        template <typename U, typename ... Args>
        friend ObjectHandle<U> createHandle(Args &&... args);

        template <typename V, typename U>
        friend ObjectHandle<V> static_handle_cast(ObjectHandle<U> const &other);

        template <typename V, typename U>
        friend ObjectHandle<V> const_handle_cast(ObjectHandle<U> const &other);

        template <typename V, typename U>
        friend ObjectHandle<V> dynamic_handle_cast(ObjectHandle<U> const &other);

        template <typename U, typename V> requires ComparableHandles<U, V>
        friend bool operator==(ObjectHandle<U> const &lhs, ObjectHandle<V> const &rhs);

        template <typename U>
        friend bool operator==(ObjectHandle<U> const &lhs, std::nullptr_t);

        T *object;
        ControlBlock controlBlock;

        ObjectHandle(T *object, ControlBlock const &controlBlock_);

    public:
        ObjectHandle() noexcept;
        ObjectHandle(std::nullptr_t) noexcept;

        ObjectHandle(ObjectHandle const &other);
        ObjectHandle(ObjectHandle &&other) noexcept;

        template <typename U> requires ConvertibleHandles<T, U>
        ObjectHandle(ObjectHandle<U> const &other);

        template <typename U> requires ConvertibleHandles<T, U>
        ObjectHandle(ObjectHandle<U> &&other) noexcept;

        template<typename U> requires ConvertibleHandles<T, U>
        explicit ObjectHandle(U *object_);

        ObjectHandle &operator=(ObjectHandle const &other);
        ObjectHandle &operator=(ObjectHandle &&other) noexcept;

        template <typename U> requires ConvertibleHandles<T, U>
        ObjectHandle &operator=(ObjectHandle<U> const &other);

        template <typename U> requires ConvertibleHandles<T, U>
        ObjectHandle &operator=(ObjectHandle<U> &&other) noexcept;

        ObjectHandle &operator=(std::nullptr_t) noexcept;

        T *get() const noexcept;

        T &operator*() const;
        T *operator->() const noexcept;

        [[nodiscard]] ReferenceCounter::value_type getCount() const;
        [[nodiscard]] ReferenceCounter::value_type getWeakCount() const;

        ~ObjectHandle();
    };

}

#include "memory/object_handle_impl.hpp"

#endif