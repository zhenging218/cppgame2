#include <type_traits>
#include <utility>

#include "test.hpp"
#include "memory/objects.hpp"

using namespace cppengine;

namespace {
    // Counts live objects of every tracked type. Each scenario calls reset() first, because
    // Catch2 re-runs a SCENARIO from the top for every leaf section.
    struct Life {
        static inline int constructed = 0;
        static inline int destroyed = 0;

        static void reset() {
            constructed = 0;
            destroyed = 0;
        }

        static int alive() {
            return constructed - destroyed;
        }
    };

    struct Base {
        int value;

        explicit Base(int value_) : value(value_) { ++Life::constructed; }
        Base(Base const &) = delete;
        Base &operator=(Base const &) = delete;
        virtual ~Base() { ++Life::destroyed; }
    };

    struct Derived : Base {
        int extra;

        Derived(int value_, int extra_) : Base(value_), extra(extra_) {}
    };

    struct Sibling : Base {
        explicit Sibling(int value_) : Base(value_) {}
    };

    struct Unrelated {
        virtual ~Unrelated() = default;
    };

    // Non-polymorphic base: deleting a PlainDerived through a PlainBase* would skip ~PlainDerived.
    struct PlainBase {
        int value = 1;
        PlainBase() { ++Life::constructed; }
        ~PlainBase() { ++Life::destroyed; }
    };

    struct PlainDerived : PlainBase {
        static inline int derivedDestroyed = 0;
        ~PlainDerived() { ++derivedDestroyed; }
    };

    // Multiple inheritance: Right sits at a non-zero offset inside Both.
    struct Left {
        long long left = 1;
        virtual ~Left() = default;
    };

    struct Right {
        long long right = 2;
        virtual ~Right() = default;
    };

    struct Both : Left, Right {
        Both() { ++Life::constructed; }
        ~Both() override { ++Life::destroyed; }
    };

    // Holds a weak handle to itself, so its destructor releases a weak reference
    // while the last strong handle is being released.
    struct SelfReferencing {
        WeakHandle<SelfReferencing> self;
        SelfReferencing() { ++Life::constructed; }
        ~SelfReferencing() { ++Life::destroyed; }
    };
}

// true if `a == b` compiles; only usable as a concept, since an invalid == outside a template is an error
template <typename A, typename B>
concept Comparable = requires(A const &a, B const &b) { a == b; };

// ---------------------------------------------------------------------------------------------
// Control block helpers
// ---------------------------------------------------------------------------------------------

SCENARIO("empty control blocks do nothing") {
    GIVEN("an empty control block") {
        auto block = ControlBlockHelper::makeEmptyControlBlock();

        THEN("it is empty and has no counter") {
            REQUIRE(ControlBlockHelper::isEmptyBlock(block));
            REQUIRE(ControlBlockHelper::getReferenceCounter(block) == nullptr);
            REQUIRE(ControlBlockHelper::getCount(block) == 0);
            REQUIRE(ControlBlockHelper::getWeakCount(block) == 0);
        }
        AND_THEN("counting operations are no-ops") {
            ControlBlockHelper::acquire(block);
            ControlBlockHelper::weakAcquire(block);
            REQUIRE(ControlBlockHelper::getCount(block) == 0);
            REQUIRE(ControlBlockHelper::getWeakCount(block) == 0);

            ControlBlockHelper::release(block);
            ControlBlockHelper::weakRelease(block);
            REQUIRE(ControlBlockHelper::isEmptyBlock(block));
        }
        AND_THEN("all empty blocks compare equal") {
            REQUIRE(block == ControlBlockHelper::makeEmptyControlBlock());
        }
    }
    GIVEN("a heap control block made for a null object") {
        auto block = ControlBlockHelper::makeHeapControlBlock<Base>(nullptr);

        THEN("it is an empty block") {
            REQUIRE(ControlBlockHelper::isEmptyBlock(block));
        }
    }
}

SCENARIO("heap control blocks count and destroy") {
    Life::reset();

    GIVEN("a heap control block for an object, acquired once") {
        auto block = ControlBlockHelper::makeHeapControlBlock(new Base(1));
        ControlBlockHelper::acquire(block);

        THEN("it is not empty and counts one strong reference") {
            REQUIRE_FALSE(ControlBlockHelper::isEmptyBlock(block));
            CHECK(ControlBlockHelper::getReferenceCounter(block) != nullptr);
            CHECK(ControlBlockHelper::getCount(block) == 1);
            CHECK(ControlBlockHelper::getWeakCount(block) == 0);

            ControlBlockHelper::release(block);   // frees the object and the block
        }
        AND_WHEN("it is released") {
            ControlBlockHelper::release(block);

            THEN("the object is destroyed") {
                REQUIRE(Life::alive() == 0);
            }
        }
        AND_WHEN("a weak reference is held while the strong one is released") {
            ControlBlockHelper::weakAcquire(block);
            ControlBlockHelper::release(block);

            THEN("the object is destroyed but the counts are still readable") {
                CHECK(Life::alive() == 0);
                CHECK(ControlBlockHelper::getCount(block) == 0);
                CHECK(ControlBlockHelper::getWeakCount(block) == 1);
            }

            ControlBlockHelper::weakRelease(block);   // frees the block
        }
    }
}

// ---------------------------------------------------------------------------------------------
// ObjectHandle: compile-time properties
// ---------------------------------------------------------------------------------------------

SCENARIO("object handle conversions follow the pointer conversions") {
    THEN("derived converts to base and adds const, implicitly") {
        REQUIRE(std::is_convertible_v<ObjectHandle<Derived>, ObjectHandle<Base>>);
        REQUIRE(std::is_convertible_v<ObjectHandle<Base>, ObjectHandle<Base const>>);
        REQUIRE(std::is_convertible_v<ObjectHandle<Both>, ObjectHandle<Right>>);
    }
    AND_THEN("base does not convert to derived, const is not removed, unrelated types do not convert") {
        REQUIRE_FALSE(std::is_constructible_v<ObjectHandle<Derived>, ObjectHandle<Base> const &>);
        REQUIRE_FALSE(std::is_constructible_v<ObjectHandle<Base>, ObjectHandle<Base const> const &>);
        REQUIRE_FALSE(std::is_constructible_v<ObjectHandle<Base>, ObjectHandle<Unrelated> const &>);
        REQUIRE_FALSE(std::is_assignable_v<ObjectHandle<Derived> &, ObjectHandle<Base> const &>);
    }
    AND_THEN("raw pointers are only adopted explicitly") {
        REQUIRE(std::is_constructible_v<ObjectHandle<Base>, Derived *>);
        REQUIRE_FALSE(std::is_convertible_v<Derived *, ObjectHandle<Base>>);
        REQUIRE_FALSE(std::is_constructible_v<ObjectHandle<Derived>, Base *>);
    }
    AND_THEN("nullptr converts implicitly") {
        REQUIRE(std::is_convertible_v<std::nullptr_t, ObjectHandle<Base>>);
    }
    AND_THEN("moves and null assignment do not throw") {
        REQUIRE(std::is_nothrow_move_constructible_v<ObjectHandle<Base>>);
        REQUIRE(std::is_nothrow_move_assignable_v<ObjectHandle<Base>>);
        REQUIRE(std::is_nothrow_constructible_v<ObjectHandle<Base>, ObjectHandle<Derived> &&>);
        REQUIRE(std::is_nothrow_assignable_v<ObjectHandle<Base> &, std::nullptr_t>);
    }
    AND_THEN("only related handles can be compared") {
        REQUIRE(Comparable<ObjectHandle<Base>, ObjectHandle<Derived>>);
        REQUIRE(Comparable<ObjectHandle<Derived>, ObjectHandle<Base>>);
        REQUIRE_FALSE(Comparable<ObjectHandle<Base>, ObjectHandle<Unrelated>>);
    }
}

// ---------------------------------------------------------------------------------------------
// ObjectHandle: construction
// ---------------------------------------------------------------------------------------------

SCENARIO("null object handles") {
    GIVEN("a default constructed handle and a handle constructed from nullptr") {
        ObjectHandle<Base> defaulted;
        ObjectHandle<Base> fromNull = nullptr;

        THEN("both are null") {
            REQUIRE(defaulted == nullptr);
            REQUIRE(nullptr == defaulted);
            REQUIRE(fromNull == nullptr);
            REQUIRE(defaulted.get() == nullptr);
        }
        AND_THEN("neither counts references") {
            REQUIRE(defaulted.getCount() == 0);
            REQUIRE(defaulted.getWeakCount() == 0);
            REQUIRE(fromNull.getCount() == 0);
        }
        AND_THEN("they compare equal") {
            REQUIRE(defaulted == fromNull);
            REQUIRE_FALSE(defaulted != fromNull);
        }
        AND_THEN("copies and moves of them stay null") {
            ObjectHandle<Base> copy = defaulted;
            ObjectHandle<Base> moved = std::move(fromNull);
            REQUIRE(copy == nullptr);
            REQUIRE(moved == nullptr);
            REQUIRE(copy.getCount() == 0);
        }
    }
}

SCENARIO("creating object handles") {
    Life::reset();

    GIVEN("a handle made with createHandle") {
        {
            auto handle = createHandle<Base>(42);

            THEN("it owns one live object with one strong reference") {
                REQUIRE(handle != nullptr);
                REQUIRE(Life::alive() == 1);
                REQUIRE(handle.getCount() == 1);
                REQUIRE(handle.getWeakCount() == 0);
            }
            AND_THEN("the object is reachable through get, -> and *") {
                REQUIRE(handle.get() != nullptr);
                REQUIRE(handle->value == 42);
                REQUIRE((*handle).value == 42);
                REQUIRE(&*handle == handle.get());
            }
        }

        THEN("the object is destroyed when the handle goes out of scope") {
            REQUIRE(Life::alive() == 0);
        }
    }
    GIVEN("a base handle adopting a derived raw pointer") {
        {
            ObjectHandle<Base> handle(new Derived(1, 2));
            REQUIRE(handle.getCount() == 1);
            REQUIRE(static_cast<Derived *>(handle.get())->extra == 2);
        }

        THEN("the object is destroyed with the handle") {
            REQUIRE(Life::alive() == 0);
        }
    }
    GIVEN("a non-polymorphic base handle adopting a derived raw pointer") {
        PlainDerived::derivedDestroyed = 0;
        {
            ObjectHandle<PlainBase> handle(new PlainDerived());
        }

        THEN("the derived destructor runs, even though the base destructor is not virtual") {
            REQUIRE(PlainDerived::derivedDestroyed == 1);
            REQUIRE(Life::alive() == 0);
        }
    }
    GIVEN("a handle adopting a null raw pointer") {
        ObjectHandle<Base> handle(static_cast<Base *>(nullptr));

        THEN("it is a null handle") {
            REQUIRE(handle == nullptr);
            REQUIRE(handle.getCount() == 0);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// ObjectHandle: copy and move construction
// ---------------------------------------------------------------------------------------------

SCENARIO("copying and moving object handles of the same type") {
    Life::reset();

    GIVEN("a handle") {
        auto handle = createHandle<Base>(7);

        WHEN("it is copied") {
            {
                auto copy = handle;

                THEN("both share the object and count two references") {
                    REQUIRE(copy == handle);
                    REQUIRE(copy.get() == handle.get());
                    REQUIRE(handle.getCount() == 2);
                    REQUIRE(copy.getCount() == 2);
                    REQUIRE(Life::alive() == 1);
                }
            }

            THEN("destroying the copy drops the count and keeps the object") {
                REQUIRE(handle.getCount() == 1);
                REQUIRE(Life::alive() == 1);
            }
        }
        WHEN("it is moved") {
            auto *object = handle.get();
            auto moved = std::move(handle);

            THEN("the new handle owns the object without counting again") {
                REQUIRE(moved.get() == object);
                REQUIRE(moved.getCount() == 1);
                REQUIRE(Life::alive() == 1);
            }
            AND_THEN("the moved-from handle is null") {
                REQUIRE(handle == nullptr);
                REQUIRE(handle.getCount() == 0);
            }
        }
    }
}

SCENARIO("copying and moving object handles across types") {
    Life::reset();

    GIVEN("a derived handle") {
        auto derived = createHandle<Derived>(1, 2);

        WHEN("it is copied into a base handle") {
            ObjectHandle<Base> base = derived;

            THEN("both share the object") {
                REQUIRE(base == derived);
                REQUIRE(derived == base);
                REQUIRE(base.get() == static_cast<Base *>(derived.get()));
                REQUIRE(derived.getCount() == 2);
            }
        }
        WHEN("it is moved into a base handle") {
            auto *object = derived.get();
            ObjectHandle<Base> base = std::move(derived);

            THEN("the base handle owns it and the derived handle is null") {
                REQUIRE(base.get() == static_cast<Base *>(object));
                REQUIRE(base.getCount() == 1);
                REQUIRE(derived == nullptr);
            }
        }
        WHEN("it is copied into a const handle") {
            ObjectHandle<Derived const> constHandle = derived;

            THEN("both share the object") {
                REQUIRE(constHandle == derived);
                REQUIRE(constHandle->extra == 2);
                REQUIRE(derived.getCount() == 2);
            }
        }
    }
    GIVEN("a handle to a class with two polymorphic bases") {
        auto both = createHandle<Both>();

        WHEN("it is converted to a handle of its second base") {
            ObjectHandle<Right> right = both;

            THEN("the pointer is adjusted to the base subobject") {
                REQUIRE(right.get() == static_cast<Right *>(both.get()));
                REQUIRE(right->right == 2);
            }
            AND_THEN("the handles still compare equal") {
                REQUIRE(right == both);
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// ObjectHandle: assignment
// ---------------------------------------------------------------------------------------------

SCENARIO("assigning object handles of the same type") {
    Life::reset();

    GIVEN("two handles to different objects") {
        auto first = createHandle<Base>(1);
        auto second = createHandle<Base>(2);

        WHEN("the second is copy assigned to the first") {
            first = second;

            THEN("the first object is destroyed and both handles share the second") {
                REQUIRE(Life::alive() == 1);
                REQUIRE(first == second);
                REQUIRE(first->value == 2);
                REQUIRE(second.getCount() == 2);
            }
        }
        WHEN("the second is move assigned to the first") {
            first = std::move(second);

            THEN("the first object is destroyed") {
                REQUIRE(Life::alive() == 1);
            }
            AND_THEN("the first handle owns the second object alone") {
                REQUIRE(first->value == 2);
                REQUIRE(first.getCount() == 1);
            }
            AND_THEN("the moved-from handle is null") {
                REQUIRE(second == nullptr);
            }
        }
        WHEN("a handle is assigned a copy of itself") {
            auto &alias = first;
            first = alias;

            THEN("nothing changes") {
                REQUIRE(first->value == 1);
                REQUIRE(first.getCount() == 1);
                REQUIRE(Life::alive() == 2);
            }
        }
        WHEN("a handle is move assigned to itself") {
            auto &alias = first;
            first = std::move(alias);

            THEN("the object is not destroyed and the handle still owns it") {
                REQUIRE(Life::alive() == 2);
                REQUIRE(first != nullptr);
                REQUIRE(first->value == 1);
                REQUIRE(first.getCount() == 1);
            }
        }
        WHEN("both handles already share an object and one is assigned the other") {
            first = second;
            first = second;

            THEN("the count is not inflated") {
                REQUIRE(second.getCount() == 2);
            }
        }
    }
}

SCENARIO("assigning object handles across types") {
    Life::reset();

    GIVEN("a base handle and a derived handle") {
        auto base = createHandle<Base>(1);
        auto derived = createHandle<Derived>(2, 3);

        WHEN("the derived handle is copy assigned to the base handle") {
            base = derived;

            THEN("the old base object is destroyed and both share the derived object") {
                REQUIRE(Life::alive() == 1);
                REQUIRE(base == derived);
                REQUIRE(base->value == 2);
                REQUIRE(derived.getCount() == 2);
            }
        }
        WHEN("the derived handle is move assigned to the base handle") {
            base = std::move(derived);

            THEN("the old base object is destroyed and the derived handle is null") {
                REQUIRE(Life::alive() == 1);
                REQUIRE(base->value == 2);
                REQUIRE(base.getCount() == 1);
                REQUIRE(derived == nullptr);
            }
        }
        WHEN("a fresh derived handle is assigned straight from createHandle") {
            base = createHandle<Derived>(4, 5);

            THEN("the base handle owns the new object alone") {
                REQUIRE(Life::alive() == 2);
                REQUIRE(base->value == 4);
                REQUIRE(base.getCount() == 1);
            }
        }
    }
}

SCENARIO("assigning nullptr to object handles") {
    Life::reset();

    GIVEN("a handle that owns the only reference") {
        auto handle = createHandle<Base>(1);

        WHEN("nullptr is assigned") {
            handle = nullptr;

            THEN("the object is destroyed and the handle is null") {
                REQUIRE(Life::alive() == 0);
                REQUIRE(handle == nullptr);
                REQUIRE(handle.getCount() == 0);
            }
            AND_WHEN("nullptr is assigned again") {
                handle = nullptr;

                THEN("nothing happens") {
                    REQUIRE(handle == nullptr);
                }
            }
        }
    }
    GIVEN("two handles sharing an object") {
        auto handle = createHandle<Base>(1);
        auto other = handle;

        WHEN("nullptr is assigned to one") {
            handle = nullptr;

            THEN("the object survives in the other") {
                REQUIRE(Life::alive() == 1);
                REQUIRE(other.getCount() == 1);
                REQUIRE(other->value == 1);
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// ObjectHandle: comparison
// ---------------------------------------------------------------------------------------------

SCENARIO("comparing object handles") {
    Life::reset();

    GIVEN("handles to two different objects") {
        auto first = createHandle<Derived>(1, 1);
        auto second = createHandle<Derived>(1, 1);
        ObjectHandle<Base> firstAsBase = first;

        THEN("handles to the same object are equal, whatever their type") {
            REQUIRE(first == first);
            REQUIRE(firstAsBase == first);
            REQUIRE(first == firstAsBase);
        }
        AND_THEN("handles to different objects are not equal, even with equal values") {
            REQUIRE(first != second);
            REQUIRE(firstAsBase != second);
            REQUIRE(second != firstAsBase);
        }
        AND_THEN("live handles are not equal to nullptr or to a null handle") {
            REQUIRE(first != nullptr);
            REQUIRE(nullptr != first);
            REQUIRE(first != ObjectHandle<Derived>());
            REQUIRE(firstAsBase != ObjectHandle<Derived>());
        }
    }
}

// ---------------------------------------------------------------------------------------------
// ObjectHandle: casts
// ---------------------------------------------------------------------------------------------

SCENARIO("casting object handles") {
    Life::reset();

    GIVEN("a base handle to a derived object") {
        ObjectHandle<Base> base = createHandle<Derived>(1, 9);

        WHEN("it is static cast to the derived type") {
            auto derived = static_handle_cast<Derived>(base);

            THEN("the result shares the object") {
                REQUIRE(derived->extra == 9);
                REQUIRE(derived == base);
                REQUIRE(base.getCount() == 2);
            }
            AND_WHEN("the original handle is dropped") {
                base = nullptr;

                THEN("the cast handle keeps the object alive") {
                    REQUIRE(Life::alive() == 1);
                    REQUIRE(derived.getCount() == 1);
                }
            }
        }
        WHEN("it is dynamic cast to the derived type") {
            auto derived = dynamic_handle_cast<Derived>(base);

            THEN("the cast succeeds and shares the object") {
                REQUIRE(derived != nullptr);
                REQUIRE(derived->extra == 9);
                REQUIRE(base.getCount() == 2);
            }
        }
        WHEN("it is dynamic cast to a sibling type") {
            auto sibling = dynamic_handle_cast<Sibling>(base);

            THEN("the result is a null handle that holds no reference") {
                REQUIRE(sibling == nullptr);
                REQUIRE(sibling.getCount() == 0);
                REQUIRE(base.getCount() == 1);
            }
            AND_THEN("it does not compare equal to the source") {
                REQUIRE(sibling != base);
            }
        }
    }
    GIVEN("a const handle") {
        ObjectHandle<Base const> constHandle = createHandle<Base>(3);

        WHEN("const is cast away") {
            auto mutableHandle = const_handle_cast<Base>(constHandle);

            THEN("the result shares the object and can modify it") {
                REQUIRE(mutableHandle == constHandle);
                REQUIRE(constHandle.getCount() == 2);
                mutableHandle->value = 4;
                REQUIRE(constHandle->value == 4);
            }
        }
    }
    GIVEN("a null handle") {
        ObjectHandle<Base> null;

        THEN("every cast of it is null and counts nothing") {
            REQUIRE(static_handle_cast<Derived>(null) == nullptr);
            REQUIRE(dynamic_handle_cast<Derived>(null) == nullptr);
            REQUIRE(static_handle_cast<Derived>(null).getCount() == 0);
            REQUIRE(const_handle_cast<Base const>(null) == nullptr);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// WeakHandle: compile-time properties
// ---------------------------------------------------------------------------------------------

SCENARIO("weak handle conversions follow the pointer conversions") {
    THEN("weak handles convert from related strong and weak handles") {
        REQUIRE(std::is_convertible_v<ObjectHandle<Base>, WeakHandle<Base>>);
        REQUIRE(std::is_convertible_v<ObjectHandle<Derived>, WeakHandle<Base>>);
        REQUIRE(std::is_convertible_v<WeakHandle<Derived>, WeakHandle<Base>>);
    }
    AND_THEN("base does not convert to derived and unrelated types do not convert") {
        REQUIRE_FALSE(std::is_constructible_v<WeakHandle<Derived>, ObjectHandle<Base> const &>);
        REQUIRE_FALSE(std::is_constructible_v<WeakHandle<Derived>, WeakHandle<Base> const &>);
        REQUIRE_FALSE(std::is_constructible_v<WeakHandle<Derived>, WeakHandle<Base> &&>);
        REQUIRE_FALSE(std::is_constructible_v<WeakHandle<Base>, WeakHandle<Unrelated> const &>);
        REQUIRE_FALSE(std::is_assignable_v<WeakHandle<Derived> &, WeakHandle<Base> const &>);
        REQUIRE_FALSE(std::is_assignable_v<WeakHandle<Derived> &, WeakHandle<Base> &&>);
    }
    AND_THEN("only related handles can be compared") {
        REQUIRE(Comparable<WeakHandle<Base>, WeakHandle<Derived>>);
        REQUIRE(Comparable<WeakHandle<Base>, ObjectHandle<Derived>>);
        REQUIRE(Comparable<ObjectHandle<Derived>, WeakHandle<Base>>);
        REQUIRE_FALSE(Comparable<WeakHandle<Base>, WeakHandle<Unrelated>>);
        REQUIRE_FALSE(Comparable<WeakHandle<Base>, ObjectHandle<Unrelated>>);
    }
    AND_THEN("moves and null assignment do not throw") {
        REQUIRE(std::is_nothrow_move_constructible_v<WeakHandle<Base>>);
        REQUIRE(std::is_nothrow_move_assignable_v<WeakHandle<Base>>);
        REQUIRE(std::is_nothrow_assignable_v<WeakHandle<Base> &, std::nullptr_t>);
    }
}

// ---------------------------------------------------------------------------------------------
// WeakHandle: behaviour
// ---------------------------------------------------------------------------------------------

SCENARIO("null weak handles") {
    GIVEN("a default constructed weak handle and one constructed from nullptr") {
        WeakHandle<Base> defaulted;
        WeakHandle<Base> fromNull = nullptr;

        THEN("both are null and expired") {
            REQUIRE(defaulted == nullptr);
            REQUIRE(nullptr == defaulted);
            REQUIRE(fromNull == nullptr);
            REQUIRE(defaulted.expired());
        }
        AND_THEN("neither counts references") {
            REQUIRE(defaulted.getCount() == 0);
            REQUIRE(defaulted.getWeakCount() == 0);
        }
        AND_THEN("locking gives a null handle") {
            REQUIRE(defaulted.lock() == nullptr);
        }
        AND_THEN("they compare equal") {
            REQUIRE(defaulted == fromNull);
        }
    }
    GIVEN("a weak handle made from a null object handle") {
        WeakHandle<Base> weak = ObjectHandle<Base>();

        THEN("it is null and counts nothing") {
            REQUIRE(weak == nullptr);
            REQUIRE(weak.getWeakCount() == 0);
        }
    }
}

SCENARIO("weak handles observe an object without owning it") {
    Life::reset();

    GIVEN("an object handle") {
        auto strong = createHandle<Base>(5);

        WHEN("a weak handle is made from it") {
            WeakHandle<Base> weak = strong;

            THEN("the weak count goes up and the strong count does not") {
                REQUIRE(strong.getCount() == 1);
                REQUIRE(strong.getWeakCount() == 1);
                REQUIRE(weak.getCount() == 1);
                REQUIRE(weak.getWeakCount() == 1);
            }
            AND_THEN("the weak handle is live and equal to the strong handle") {
                REQUIRE_FALSE(weak.expired());
                REQUIRE(weak != nullptr);
                REQUIRE(weak == strong);
                REQUIRE(strong == weak);
            }
            AND_WHEN("it is locked") {
                auto locked = weak.lock();

                THEN("the locked handle shares the object and counts a strong reference") {
                    REQUIRE(locked == strong);
                    REQUIRE(locked->value == 5);
                    REQUIRE(strong.getCount() == 2);
                    REQUIRE(strong.getWeakCount() == 1);
                }
                AND_WHEN("the original strong handle is dropped") {
                    strong = nullptr;

                    THEN("the locked handle keeps the object alive") {
                        REQUIRE(Life::alive() == 1);
                        REQUIRE_FALSE(weak.expired());
                    }
                }
            }
            AND_WHEN("the last strong handle is dropped") {
                strong = nullptr;

                THEN("the object is destroyed and the weak handle is expired") {
                    REQUIRE(Life::alive() == 0);
                    REQUIRE(weak.expired());
                    REQUIRE(weak == nullptr);
                    REQUIRE(weak.getCount() == 0);
                    REQUIRE(weak.getWeakCount() == 1);
                }
                AND_THEN("locking gives a null handle") {
                    REQUIRE(weak.lock() == nullptr);
                    REQUIRE(weak.lock().getCount() == 0);
                }
            }
        }
        WHEN("a weak handle is made and destroyed") {
            {
                WeakHandle<Base> weak = strong;
                REQUIRE(strong.getWeakCount() == 1);
            }

            THEN("the weak count goes back to zero") {
                REQUIRE(strong.getWeakCount() == 0);
                REQUIRE(strong.getCount() == 1);
            }
        }
    }
}

SCENARIO("copying, moving and assigning weak handles") {
    Life::reset();

    GIVEN("a strong handle and a weak handle to it") {
        auto strong = createHandle<Derived>(1, 2);
        WeakHandle<Derived> weak = strong;

        WHEN("the weak handle is copied") {
            auto copy = weak;

            THEN("both observe the object and the weak count is two") {
                REQUIRE(copy == weak);
                REQUIRE(strong.getWeakCount() == 2);
            }
        }
        WHEN("the weak handle is moved") {
            auto moved = std::move(weak);

            THEN("the new handle observes the object without counting again") {
                REQUIRE(moved == strong);
                REQUIRE(strong.getWeakCount() == 1);
            }
            AND_THEN("the moved-from handle is null") {
                REQUIRE(weak == nullptr);
                REQUIRE(weak.getWeakCount() == 0);
            }
        }
        WHEN("the weak handle is copied into a base weak handle") {
            WeakHandle<Base> base = weak;

            THEN("both observe the object") {
                REQUIRE(base == weak);
                REQUIRE(base == strong);
                REQUIRE(strong.getWeakCount() == 2);
                REQUIRE(base.lock()->value == 1);
            }
        }
        WHEN("the weak handle is moved into a base weak handle") {
            WeakHandle<Base> base = std::move(weak);

            THEN("the base handle observes the object and the source is null") {
                REQUIRE(base == strong);
                REQUIRE(weak == nullptr);
                REQUIRE(strong.getWeakCount() == 1);
            }
        }
        WHEN("the strong handle is used to make a base weak handle directly") {
            WeakHandle<Base> base = strong;

            THEN("it observes the object") {
                REQUIRE(base == strong);
                REQUIRE(strong.getWeakCount() == 2);
            }
        }
        WHEN("another weak handle to a different object is assigned over it") {
            auto other = createHandle<Derived>(3, 4);
            WeakHandle<Derived> otherWeak = other;
            weak = otherWeak;

            THEN("the counts move from the old object to the new one") {
                REQUIRE(strong.getWeakCount() == 0);
                REQUIRE(other.getWeakCount() == 2);
                REQUIRE(weak == other);
            }
        }
        WHEN("a weak handle is move assigned over it") {
            auto other = createHandle<Derived>(3, 4);
            WeakHandle<Derived> otherWeak = other;
            weak = std::move(otherWeak);

            THEN("the old object loses its weak reference and the source is null") {
                REQUIRE(strong.getWeakCount() == 0);
                REQUIRE(other.getWeakCount() == 1);
                REQUIRE(otherWeak == nullptr);
            }
        }
        WHEN("a derived weak handle is assigned to a base weak handle") {
            auto other = createHandle<Base>(9);
            WeakHandle<Base> base = other;
            base = weak;

            THEN("the base weak handle now observes the derived object") {
                REQUIRE(base == strong);
                REQUIRE(other.getWeakCount() == 0);
                REQUIRE(strong.getWeakCount() == 2);
            }
        }
        WHEN("a strong handle is assigned to the weak handle") {
            auto other = createHandle<Derived>(3, 4);
            weak = other;

            THEN("the weak handle observes the new object") {
                REQUIRE(weak == other);
                REQUIRE(strong.getWeakCount() == 0);
                REQUIRE(other.getWeakCount() == 1);
                REQUIRE(other.getCount() == 1);
            }
        }
        WHEN("nullptr is assigned to the weak handle") {
            weak = nullptr;

            THEN("it is null and the weak count drops") {
                REQUIRE(weak == nullptr);
                REQUIRE(strong.getWeakCount() == 0);
                REQUIRE(Life::alive() == 1);
            }
        }
        WHEN("the weak handle is assigned a copy of itself") {
            auto &alias = weak;
            weak = alias;

            THEN("nothing changes") {
                REQUIRE(weak == strong);
                REQUIRE(strong.getWeakCount() == 1);
            }
        }
        WHEN("the weak handle is move assigned to itself") {
            auto &alias = weak;
            weak = std::move(alias);

            THEN("it still observes the object") {
                REQUIRE(weak == strong);
                REQUIRE(strong.getWeakCount() == 1);
            }
        }
    }
}

SCENARIO("comparing weak handles") {
    Life::reset();

    GIVEN("weak handles to two different objects") {
        auto first = createHandle<Derived>(1, 1);
        auto second = createHandle<Derived>(1, 1);
        WeakHandle<Derived> firstWeak = first;
        WeakHandle<Base> firstWeakAsBase = first;
        WeakHandle<Derived> secondWeak = second;

        THEN("weak handles to the same object are equal, whatever their type") {
            REQUIRE(firstWeak == firstWeakAsBase);
            REQUIRE(firstWeakAsBase == firstWeak);
        }
        AND_THEN("weak handles to different objects are not equal") {
            REQUIRE(firstWeak != secondWeak);
            REQUIRE(firstWeakAsBase != secondWeak);
        }
        AND_THEN("weak and strong handles compare by object, in either order") {
            REQUIRE(firstWeak == first);
            REQUIRE(first == firstWeak);
            REQUIRE(firstWeakAsBase == first);
            REQUIRE(firstWeak != second);
            REQUIRE(second != firstWeak);
        }
    }
}

SCENARIO("weak handles keep the base subobject address") {
    Life::reset();

    GIVEN("a weak handle to the second base of a class with two polymorphic bases") {
        auto both = createHandle<Both>();
        WeakHandle<Right> weak = both;

        WHEN("it is locked") {
            auto locked = weak.lock();

            THEN("the locked handle points at the base subobject, not the start of the object") {
                REQUIRE(locked.get() == static_cast<Right *>(both.get()));
                REQUIRE(locked->right == 2);
            }
        }
        WHEN("a weak handle to the full object is converted to the second base") {
            WeakHandle<Both> bothWeak = both;
            WeakHandle<Right> converted = bothWeak;

            THEN("locking it gives the base subobject address") {
                REQUIRE(converted.lock().get() == static_cast<Right *>(both.get()));
            }
        }
    }
}

SCENARIO("an object that holds a weak handle to itself") {
    Life::reset();

    GIVEN("an object whose member weak handle points at itself") {
        auto handle = createHandle<SelfReferencing>();
        handle->self = handle;

        THEN("it counts one strong and one weak reference") {
            REQUIRE(handle.getCount() == 1);
            REQUIRE(handle.getWeakCount() == 1);
            REQUIRE(handle->self.lock() == handle);
        }
        WHEN("the last strong handle is dropped") {
            handle = nullptr;

            THEN("the object is destroyed exactly once") {
                REQUIRE(Life::destroyed == 1);
                REQUIRE(Life::alive() == 0);
            }
        }
    }
}