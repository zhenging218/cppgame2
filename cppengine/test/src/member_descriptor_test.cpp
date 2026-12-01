//
// Created by Admin on 18/10/2026.
//

#include "test.hpp"
#include "reflection/reflection.hpp"

namespace cppengine {
    bool FieldDescriptor::returnsReference() const {
        return referenceGetter != nullptr;
    }
}

using namespace cppengine;

namespace {
    constexpr float epsilon = std::numeric_limits<float>::epsilon();

    struct Plain {
        int x;
        float y;
    };

    struct Unregistered {
        int x;
        float y;
    };

    struct Registered {
        int x;
        float y;
    };

    struct RegisteredConst {
        const int x;
    };

    // records how it came to hold its value: copies / moves are accumulated along the chain
    struct Tracked {
        int value = 0;
        int copies = 0;
        int moves = 0;
        bool movedFrom = false;

        Tracked() = default;
        explicit Tracked(int value_) : value(value_) {}

        Tracked(Tracked const &other) : value(other.value), copies(other.copies + 1), moves(other.moves) {}
        Tracked(Tracked &&other) noexcept : value(other.value), copies(other.copies), moves(other.moves + 1) {
            other.movedFrom = true;
        }

        Tracked &operator=(Tracked const &other) {
            value = other.value;
            copies = other.copies + 1;
            moves = other.moves;
            movedFrom = false;
            return *this;
        }

        Tracked &operator=(Tracked &&other) noexcept {
            value = other.value;
            copies = other.copies;
            moves = other.moves + 1;
            movedFrom = false;
            other.movedFrom = true;
            return *this;
        }
    };

    struct TrackedHolder {
        Tracked tracked;
    };

    struct Accessors {
        int count_ = 0;
        Tracked tracked_;

        // registered by value: reading yields a copy
        [[nodiscard]] int getCount() const { return count_; }
        void setCount(int count) { count_ = count; }

        // registered by reference: reading yields a reference
        [[nodiscard]] Tracked const &getTracked() const { return tracked_; }
        void setTracked(Tracked tracked) { tracked_ = std::move(tracked); }
    };
}

DECL_TYPE_DESCRIPTOR(Unregistered);
DECL_TYPE_DESCRIPTOR(Registered);
DECL_TYPE_DESCRIPTOR(RegisteredConst);
DECL_TYPE_DESCRIPTOR(Tracked);
DECL_TYPE_DESCRIPTOR(TrackedHolder);
DECL_TYPE_DESCRIPTOR(Accessors);

DECL_TYPE_MEMBERS(TrackedHolder)
    DECL_TYPE_MEMBER_FIELD(tracked)
END_DECL_TYPE_MEMBERS()

DECL_TYPE_MEMBERS(Accessors)
    DECL_TYPE_MEMBER_ACCESSORS(count, getCount, setCount),
    DECL_TYPE_MEMBER_ACCESSORS(tracked, getTracked, setTracked)
END_DECL_TYPE_MEMBERS()

DECL_TYPE_MEMBERS(Registered)
    DECL_TYPE_MEMBER_FIELD(x),
    DECL_TYPE_MEMBER_FIELD(y)
END_DECL_TYPE_MEMBERS()

DECL_TYPE_MEMBERS(RegisteredConst)
    DECL_TYPE_MEMBER_FIELD(x)
END_DECL_TYPE_MEMBERS()

SCENARIO("unregistered_type_test") {
    GIVEN("An unregistered type") {
        REQUIRE_FALSE(TypeTraits<Plain>::defined_trait_v);

        AND_GIVEN("its type descriptor") {
            TypeDescriptor const *descriptor = TypeDescriptor::getTypeDescriptor<Plain>();
            WHEN("its member list is queried") {
                const auto fields = descriptor->getFields();

                THEN("the fields list is empty") {
                    REQUIRE(fields.size() == 0);
                }
            }
        }
    }
}

SCENARIO("registered_type_no_registered_members_test") {
    GIVEN("A registered type with members not registered") {
        REQUIRE(TypeTraits<Unregistered>::defined_trait_v);

        AND_GIVEN("its type descriptor") {
            TypeDescriptor const *descriptor = TypeDescriptor::getTypeDescriptor<Unregistered>();

            WHEN("its member list is queried") {
                const auto fields = descriptor->getFields();

                THEN("the fields list is empty") {
                    REQUIRE(fields.size() == 0);
                }
            }
        }
    }
}

SCENARIO("registered_type_with_registered_members_test") {
    GIVEN("A registered type with members registered") {
        REQUIRE(TypeTraits<Registered>::defined_trait_v);

        AND_GIVEN("its type descriptor") {
            TypeDescriptor const *descriptor = TypeDescriptor::getTypeDescriptor<Registered>();

            WHEN("its member list is queried") {
                const auto fields = descriptor->getFields();

                THEN("the size of the field list is the same as the number of the registered fields") {
                    REQUIRE(fields.size() == 2);
                }

                AND_WHEN("the member list is read") {

                    THEN("each member's names can be retrieved correctly") {
                        REQUIRE(strcmp(fields[0].getName(), "x") == 0);
                        REQUIRE(strcmp(fields[1].getName(), "y") == 0);
                    }
                }

                AND_GIVEN("an object of the registered type") {
                    Registered registered { .x = 1, .y = 2 };

                    WHEN("the field list is used to get the member values") {
                        auto x = fields[0].get<int>(&registered);
                        auto y = fields[1].get<float>(&registered);

                        THEN("The values can be retrieved successfully") {
                            REQUIRE(*x == 1);
                            REQUIRE(std::abs(2 - *y) < epsilon);
                        }

                        THEN("The values are references to the object's fields") {
                            REQUIRE(fields[0].returnsReference());
                            REQUIRE(x.isReference());
                            REQUIRE(&*x == &registered.x);

                            registered.x = 5;
                            REQUIRE(*x == 5);
                        }
                    }
                    AND_WHEN("the field list is used to get the member values as from a const version of the object") {
                        auto x = fields[0].get<int>(const_cast<Registered const *>(&registered));
                        auto y = fields[1].get<float>(const_cast<Registered const *>(&registered));

                        THEN("The values can be retrieved successfully") {
                            REQUIRE(*x == 1);
                            REQUIRE(std::abs(2 - *y) < epsilon);
                        }
                    }
                    AND_WHEN("the field list is used to get a member value with the wrong type") {
                        THEN("the get is rejected") {
                            REQUIRE_THROWS_AS(fields[0].get<float>(&registered), MismatchedFieldTypeOperation);
                        }
                    }
                    AND_WHEN("the field list is used to set member values") {
                        int i = 3;
                        float j = 4;

                        THEN("The values can be set successfully") {
                            REQUIRE_NOTHROW(fields[0].set(&registered, i));
                            REQUIRE_NOTHROW(fields[1].set(&registered, j));

                            REQUIRE(registered.x == i);
                            REQUIRE(std::abs(j - registered.y) < epsilon);
                        }
                    }
                    AND_WHEN("the field list is used to set a member value with the wrong type") {
                        THEN("the set is rejected") {
                            REQUIRE_THROWS_AS(fields[0].set(&registered, 3.0f), MismatchedFieldTypeOperation);
                        }
                    }
                }
            }
        }
    }
}

SCENARIO("registered_type_with_const_registered_members_test") {
    GIVEN("A registered type with members registered") {
        REQUIRE(TypeTraits<RegisteredConst>::defined_trait_v);

        AND_GIVEN("its type descriptor") {
            TypeDescriptor const *descriptor = TypeDescriptor::getTypeDescriptor<RegisteredConst>();

            WHEN("its member list is queried") {
                const auto fields = descriptor->getFields();

                THEN("the size of the field list is the same as the number of the registered fields") {
                    REQUIRE(fields.size() == 1);
                }

                AND_WHEN("the member list is read") {

                    THEN("each member's names can be retrieved correctly") {
                        REQUIRE(strcmp(fields[0].getName(), "x") == 0);
                    }
                }

                AND_GIVEN("an object of the registered type") {
                    RegisteredConst registered { .x = 1};

                    WHEN("the field list is used to get the member values from a const version of the object") {
                        auto x = fields[0].get<int>(const_cast<RegisteredConst const *>(&registered));

                        THEN("The values can be retrieved successfully") {
                            REQUIRE(x.isReference());
                            REQUIRE(*x == 1);
                        }
                    }
                    AND_WHEN("the field list is used to get the member values from a non const version of the object") {
                        auto x = fields[0].get<int>(&registered);

                        THEN("The values can be retrieved successfully") {
                            REQUIRE(x.isReference());
                            REQUIRE(*x == 1);
                        }
                    }
                    AND_WHEN("the field list is used to set the member values from a non const version of the object") {
                        THEN("the value cannot be set") {
                            int other = 2;
                            REQUIRE_THROWS_AS(fields[0].set(&registered, other), IllegalFieldOperation);
                            REQUIRE_THROWS_AS(fields[0].set(&registered, 2), IllegalFieldOperation);
                        }
                    }
                }
            }
        }
    }
}

SCENARIO("field_descriptor_set_forwards_value_category_test") {
    GIVEN("A registered type with a registered field") {
        auto const fields = TypeDescriptor::getTypeDescriptor<TrackedHolder>()->getFields();
        REQUIRE(fields.size() == 1);

        TrackedHolder holder;

        WHEN("the field is set with an rvalue") {
            Tracked source{ 3 };
            fields[0].set(&holder, std::move(source));

            THEN("the value is moved into the field") {
                REQUIRE(holder.tracked.value == 3);
                REQUIRE(holder.tracked.copies == 0);
                REQUIRE(holder.tracked.moves == 1);
                REQUIRE(source.movedFrom);
            }
        }

        AND_WHEN("the field is set with a temporary") {
            fields[0].set(&holder, Tracked{ 4 });

            THEN("the value is moved into the field") {
                REQUIRE(holder.tracked.value == 4);
                REQUIRE(holder.tracked.copies == 0);
                REQUIRE(holder.tracked.moves == 1);
            }
        }

        AND_WHEN("the field is set with an lvalue") {
            Tracked source{ 5 };
            fields[0].set(&holder, source);

            THEN("the value is copied into the field and the source is left intact") {
                REQUIRE(holder.tracked.value == 5);
                REQUIRE(holder.tracked.copies == 1);
                REQUIRE(holder.tracked.moves == 0);
                REQUIRE_FALSE(source.movedFrom);
            }
        }

        AND_WHEN("the field is set with a const rvalue") {
            Tracked const source{ 6 };
            fields[0].set(&holder, std::move(source));

            THEN("the value is copied into the field") {
                REQUIRE(holder.tracked.value == 6);
                REQUIRE(holder.tracked.copies == 1);
                REQUIRE(holder.tracked.moves == 0);
                REQUIRE_FALSE(source.movedFrom);
            }
        }
    }

    GIVEN("A registered type with a field registered through a by-value setter") {
        auto const fields = TypeDescriptor::getTypeDescriptor<Accessors>()->getFields();
        REQUIRE(fields.size() == 2);

        Accessors accessors;

        WHEN("the field is set with an rvalue") {
            Tracked source{ 7 };
            fields[1].set(&accessors, std::move(source));

            THEN("the value is moved all the way into the field") {
                REQUIRE(accessors.tracked_.value == 7);
                REQUIRE(accessors.tracked_.copies == 0);
                REQUIRE(source.movedFrom);
            }
        }

        AND_WHEN("the field is set with an lvalue") {
            Tracked source{ 8 };
            fields[1].set(&accessors, source);

            THEN("the value is copied exactly once and the source is left intact") {
                REQUIRE(accessors.tracked_.value == 8);
                REQUIRE(accessors.tracked_.copies == 1);
                REQUIRE_FALSE(source.movedFrom);
            }
        }
    }
}

SCENARIO("field_descriptor_get_keeps_registered_semantics_test") {
    GIVEN("A registered type with accessors registered by value and by reference") {
        auto const fields = TypeDescriptor::getTypeDescriptor<Accessors>()->getFields();
        REQUIRE(fields.size() == 2);

        Accessors accessors;
        accessors.count_ = 9;
        accessors.tracked_.value = 10;

        WHEN("the field whose getter returns by value is read") {
            auto count = fields[0].get<int>(&accessors);

            THEN("a copy is returned") {
                REQUIRE_FALSE(fields[0].returnsReference());
                REQUIRE_FALSE(count.isReference());
                REQUIRE(*count == 9);

                accessors.count_ = 11;
                REQUIRE(*count == 9);
            }
        }

        AND_WHEN("the field whose getter returns a reference is read") {
            auto tracked = fields[1].get<Tracked>(&accessors);

            THEN("a reference to the object's storage is returned without copying") {
                REQUIRE(fields[1].returnsReference());
                REQUIRE(tracked.isReference());
                REQUIRE(&*tracked == &accessors.tracked_);
                REQUIRE(tracked->copies == 0);

                accessors.tracked_.value = 12;
                REQUIRE(tracked->value == 12);
            }
        }

        AND_WHEN("a field is read with the wrong type") {
            THEN("the read is rejected") {
                REQUIRE_THROWS_AS(fields[0].get<float>(&accessors), MismatchedFieldTypeOperation);
            }
        }
    }
}