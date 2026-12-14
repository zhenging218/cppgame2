//
// Created by Admin on 8/11/2026.
//

#include <utility>

#include "rapidjson_integration.hpp"

namespace {
    cppengine::ObjectHandle<const rapidjson::Document> parseStreamAsDocument(rapidjson::IStreamWrapper &wrapper) {
        cppengine::ObjectHandle<rapidjson::Document> d = cppengine::createHandle<rapidjson::Document>();
        d->ParseStream(wrapper);
        if (d->HasParseError()) {
            auto errCode = d->GetParseError();

            throw std::runtime_error(std::format("parse error while reading from istream: {}", static_cast<int>(errCode)));
        }
        return const_handle_cast<const rapidjson::Document>(d);
    }

    constexpr char const * jsonNodeTypes[] = {
        "null",
        "boolean (false)",
        "boolean (true)",
        "object",
        "array",
        "string",
        "number"
    };

    int rapidjsonTypeToJsonNodeType(rapidjson::Type type) {
        switch (type) {
            case rapidjson::kNullType:
                return 0;
            case rapidjson::kFalseType:
                return 1;
            case rapidjson::kTrueType:
                return 2;
            case rapidjson::kObjectType:
                return 3;
            case rapidjson::kArrayType:
                return 4;
            case rapidjson::kStringType:
                return 5;
            case rapidjson::kNumberType:
                return 6;
            default:
                throw std::runtime_error(std::format("unknown rapidjson type {}", static_cast<int>(type)));
        }
    }

    template <typename T> requires(!std::same_as<T, bool> && !std::is_floating_point_v<T> && !std::same_as<T, std::string>)
    struct RangeChecking {
        template <typename U>
        static bool inRange(U const &value) {
            if constexpr(std::same_as<T, char> || std::same_as<T, unsigned char> || std::same_as<T, signed char>) {
                return std::numeric_limits<T>::min() <= value && std::numeric_limits<T>::max() >= value;
            } else {
                return std::in_range<T>(value);
            }
        }
    };


    template <typename T> requires (std::signed_integral<T> && !std::same_as<T, bool>)
    T read(rapidjson::Value const &value) {
        if constexpr (sizeof(T) <= sizeof(int)) {
            if (value.IsInt()) {
                auto v = value.GetInt();
                if (RangeChecking<T>::inRange(v)) {
                    return static_cast<T>(v);
                }
            }
        } else  {
            if (value.IsInt64()) {
                auto v = value.GetInt64();
                if (RangeChecking<T>::inRange(v)) {
                    return static_cast<T>(v);
                }
            }
        }

        throw std::invalid_argument("tried to deserialise integer value that is not an integer");
    }

    template <typename T> requires (std::unsigned_integral<T> && !std::same_as<T, bool>)
    T read(rapidjson::Value const &value) {
        if constexpr (sizeof(T) <= sizeof(unsigned int)) {
            if (value.IsUint()) {
                auto v =  value.GetUint();
                if (RangeChecking<T>::inRange(v)) {
                    return static_cast<T>(v);
                }
            }
        } else {
            if (value.IsUint64()) {
                auto v = value.GetUint64();
                if (RangeChecking<T>::inRange(v)) {
                    return static_cast<T>(v);
                }
            }
        }

        throw std::invalid_argument("tried to deserialise unsigned integer value that is not an unsigned integer");
    }

    template <typename T> requires std::is_floating_point_v<T>
    T read(rapidjson::Value const &value) {
        if constexpr (sizeof(T) <= sizeof(float)) {
            if (value.IsFloat() || value.IsInt64() || value.IsUint64()) {
                return value.GetFloat();
            }
        } else {
            if (value.IsNumber()) {
                return value.GetDouble();
            }
        }

        throw std::invalid_argument("tried to deserialise floating point value that is not a floating point");
    }

    template<typename T> requires std::same_as<T, bool>
    T read(rapidjson::Value const &value) {
        if (value.IsBool()) {
            return value.GetBool();
        }

        throw std::invalid_argument("tried to deserialise boolean value that is not a boolean");
    }

    template <typename T> requires std::same_as<T, std::string>
    T read(rapidjson::Value const &value) {
        if (value.IsString()) {
            return std::string(value.GetString());
        }

        throw std::invalid_argument("tried to deserialise string value that is not a string");
    }

}

namespace cppengine {
    ObjectHandle<Deserialiser> Deserialiser::createJsonDeserialiser(std::istream &stream) {
        return createHandle<RapidJsonDeserialiser>(stream);
    }

    struct RapidJsonDeserialiser::Frame {
        [[nodiscard]] virtual int getType() const = 0;
        [[nodiscard]] virtual std::string_view getName() const = 0;
        [[nodiscard]] virtual bool isRoot() const;
        virtual ~Frame() = 0;

        template <typename T, typename F> requires std::derived_from<F, Frame>
        static void readValue(T &dest, ObjectHandle<F> frame) {
            dest = frame->template getValue<T>();
        }

        template <typename T, typename F> requires std::derived_from<F, Frame>
        static void readValue(T &dest, ObjectHandle<F> frame, std::string_view name) {
            dest = frame->template getValue<T>(name);
        }

        template <typename T, typename F> requires std::derived_from<F, Frame>
        static void readValue(T &dest, ObjectHandle<F> frame, std::size_t at) {
            dest = frame->template getValue<T>(at);
        }
    };

    struct RapidJsonDeserialiser::ObjectFrame : Frame {
        using value_type = std::remove_cvref_t<decltype(std::declval<rapidjson::Value const &>().GetObject())>;

        std::string name;
        value_type object;

        ObjectFrame(const value_type &object_);
        ObjectFrame(std::string_view name_, const value_type &object_);

        [[nodiscard]] int getType() const override;
        [[nodiscard]] std::string_view getName() const override;
        [[nodiscard]] std::size_t getMemberCount() const;

        template <typename T> requires TriviallyIntrospectableType<T> || std::same_as<T, std::string>
        [[nodiscard]] T getValue(std::string_view fieldName) const;

        [[nodiscard]] ObjectHandle<ObjectFrame> getObject(std::string_view fieldName) const;

        [[nodiscard]] ObjectHandle<ArrayFrame> getArray(std::string_view fieldName) const;

        [[nodiscard]] std::string getMemberName(std::size_t at) const;

        ~ObjectFrame() override;
    };

    struct RapidJsonDeserialiser::ArrayFrame : Frame {
        using value_type = std::remove_cvref_t<decltype(std::declval<rapidjson::Value const &>().GetArray())>;

        std::string name;
        value_type array;

        ArrayFrame(value_type const &array_);

        [[nodiscard]] int getType() const override;
        [[nodiscard]] std::string_view getName() const override;
        [[nodiscard]] std::size_t getSize() const;

        template <typename U> requires TriviallyIntrospectableType<U> || std::same_as<U, std::string>
        [[nodiscard]] U getValue(std::size_t at) const;

        [[nodiscard]] ObjectHandle<ObjectFrame> getObject(std::size_t at) const;

        [[nodiscard]] ObjectHandle<ArrayFrame> getArray(std::size_t at) const;

        ~ArrayFrame() override;
    };

    struct RapidJsonDeserialiser::RootFrame : Frame {
        ObjectHandle<const rapidjson::Document> document;

        RootFrame(ObjectHandle<const rapidjson::Document> document_);

        [[nodiscard]] int getType() const override;
        [[nodiscard]] std::string_view getName() const override;
        [[nodiscard]] bool isRoot() const override;

        template <typename U> requires TriviallyIntrospectableType<U> || std::same_as<U, std::string>
        [[nodiscard]] U getValue() const;
        [[nodiscard]] ObjectHandle<ObjectFrame> getObject() const;
        [[nodiscard]] ObjectHandle<ArrayFrame> getArray() const;

        ~RootFrame() override;
    };

    bool RapidJsonDeserialiser::Frame::isRoot() const {
        return false;
    }

    RapidJsonDeserialiser::ObjectFrame::ObjectFrame(const value_type &object_) : ObjectFrame("", object_) {
    }

    RapidJsonDeserialiser::ObjectFrame::ObjectFrame(std::string_view name_, const value_type &object_) : name(name_), object(object_) {

    }

    int RapidJsonDeserialiser::ObjectFrame::getType() const {
        return rapidjsonTypeToJsonNodeType(rapidjson::kObjectType);
    }

    std::string_view RapidJsonDeserialiser::ObjectFrame::getName() const {
        return name;
    }

    std::size_t RapidJsonDeserialiser::ObjectFrame::getMemberCount() const {
        return object.MemberCount();
    }

    ObjectHandle<RapidJsonDeserialiser::ObjectFrame> RapidJsonDeserialiser::ObjectFrame::getObject(
        std::string_view fieldName) const {
        auto nameView = rapidjson::Value(rapidjson::StringRef(fieldName.data(), fieldName.length()));
        const auto &it = object.FindMember(nameView);

        if (it != object.MemberEnd() && it->value.IsObject()) {
            return createHandle<ObjectFrame>(it->name.GetString(), it->value.GetObject());
        }

        throw std::runtime_error(std::format("object has no such member {} of type {}", fieldName, jsonNodeTypes[getType()]));
    }

    ObjectHandle<RapidJsonDeserialiser::ArrayFrame> RapidJsonDeserialiser::ObjectFrame::getArray(
        std::string_view fieldName) const {

        auto nameView = rapidjson::Value(rapidjson::StringRef(fieldName.data(), fieldName.length()));
        const auto &it = object.FindMember(nameView);

        if (it != object.MemberEnd() && it->value.IsArray()) {
            return createHandle<ArrayFrame>(it->value.GetArray());
        }

        throw std::runtime_error(std::format("object has no such member {} of type {}", fieldName, jsonNodeTypes[getType()]));
    }

    std::string RapidJsonDeserialiser::ObjectFrame::getMemberName(std::size_t at) const {
        auto it = object.MemberBegin();
        auto count = getMemberCount();
        for (std::size_t i = 0; i < count && it != object.MemberEnd(); ++i, ++it) {
            if (i == at) {
                return it->name.GetString();
            }
        }

        throw std::runtime_error(std::format("could not get member name of field at position {} in object tree", at));
    }

    template <typename T> requires TriviallyIntrospectableType<T> || std::same_as<T, std::string>
    T RapidJsonDeserialiser::ObjectFrame::getValue(std::string_view fieldName) const {
        auto nameView = rapidjson::Value(rapidjson::StringRef(fieldName.data(), fieldName.length()));
        const auto &it = object.FindMember(nameView);

        if (it != object.MemberEnd()) {
            return read<T>(it->value);
        }

        throw std::runtime_error(std::format("object has no such member {} of type {}", fieldName, TypeDescriptor::getTypeDescriptor<T>()->getName()));
    }

    RapidJsonDeserialiser::ArrayFrame::ArrayFrame(value_type const &array_) : array(array_) {
    }

    int RapidJsonDeserialiser::ArrayFrame::getType() const {
        return rapidjsonTypeToJsonNodeType(rapidjson::kArrayType);
    }

    std::string_view RapidJsonDeserialiser::ArrayFrame::getName() const {
        return name;
    }

    std::size_t RapidJsonDeserialiser::ArrayFrame::getSize() const {
        return array.Size();
    }

    ObjectHandle<RapidJsonDeserialiser::ObjectFrame> RapidJsonDeserialiser::ArrayFrame::getObject(
        std::size_t at) const {

        if (at >= array.Size()) {
            throw std::out_of_range("tried to deserialise array value outside of its range");
        }

        if (array[at].IsObject()) {
            return createHandle<ObjectFrame>(array[at].GetObject());
        }

        throw std::invalid_argument("tried to deserialise object value that is not an object");
    }

    ObjectHandle<RapidJsonDeserialiser::ArrayFrame> RapidJsonDeserialiser::ArrayFrame::getArray(
        std::size_t at) const {

        if (at >= array.Size()) {
            throw std::out_of_range("tried to deserialise array value outside of its range");
        }

        if (array[at].IsArray()) {
            return createHandle<ArrayFrame>(array[at].GetArray());
        }

        throw std::invalid_argument("tried to deserialise array value that is not an array");
    }

    template<typename T> requires TriviallyIntrospectableType<T> || std::same_as<T, std::string>
    T RapidJsonDeserialiser::ArrayFrame::getValue(std::size_t at) const {
        if (at < array.Size()) {
            return read<T>(array[at]);
        }

        throw std::out_of_range("tried to deserialise array value outside of its range");
    }

    RapidJsonDeserialiser::Frame::~Frame() = default;

    RapidJsonDeserialiser::ObjectFrame::~ObjectFrame() = default;

    RapidJsonDeserialiser::ArrayFrame::~ArrayFrame() = default;

    RapidJsonDeserialiser::RootFrame::RootFrame(ObjectHandle<const rapidjson::Document> document_) : document(std::move(document_)) {
    }

    int RapidJsonDeserialiser::RootFrame::getType() const {
        return rapidjsonTypeToJsonNodeType(document->GetType());
    }

    std::string_view RapidJsonDeserialiser::RootFrame::getName() const {
        return "";
    }

    bool RapidJsonDeserialiser::RootFrame::isRoot() const {
        return true;
    }

    ObjectHandle<RapidJsonDeserialiser::ObjectFrame> RapidJsonDeserialiser::RootFrame::getObject() const {
        if (getType() == rapidjsonTypeToJsonNodeType(rapidjson::kObjectType)) {
            return createHandle<ObjectFrame>(document->GetObject());
        }

        throw std::invalid_argument("tried to deserialise object value that is not an object");
    }

    ObjectHandle<RapidJsonDeserialiser::ArrayFrame> RapidJsonDeserialiser::RootFrame::getArray() const {
        if (getType() == rapidjsonTypeToJsonNodeType(rapidjson::kArrayType)) {
            return createHandle<ArrayFrame>(document->GetArray());
        }

        throw std::invalid_argument("tried to deserialise array value that is not an array");
    }

    template<typename U> requires TriviallyIntrospectableType<U> || std::same_as<U, std::string>
    U RapidJsonDeserialiser::RootFrame::getValue() const {
        return read<U>(*document);
    }

    RapidJsonDeserialiser::RootFrame::~RootFrame() = default;

    bool RapidJsonDeserialiser::convertBooleanValue(std::string_view value) {
        return value == "true";
    }

    void RapidJsonDeserialiser::processSeparator() {
    }

    std::string RapidJsonDeserialiser::getFieldKey(std::size_t at) {
        return std::string{static_handle_cast<ObjectFrame>(frames.top())->getMemberName(at)};
    }

    void RapidJsonDeserialiser::beginObject() {
        // should only ever be called on the root
        auto root = frames.top();
        frames.emplace(static_handle_cast<RootFrame>(root)->getObject());
    }

    void RapidJsonDeserialiser::beginObject(std::string_view name) {
        auto parent = frames.top();
        frames.emplace(static_handle_cast<ObjectFrame>(parent)->getObject(name));
    }

    void RapidJsonDeserialiser::beginObject(std::size_t at) {
        auto parent = frames.top();
        frames.emplace(static_handle_cast<ArrayFrame>(parent)->getObject(at));
    }

    void RapidJsonDeserialiser::endObject() {
        frames.pop();
    }

    std::size_t RapidJsonDeserialiser::beginArray() {
        // should only ever be called on the root
        auto root = frames.top();
        auto array = static_handle_cast<RootFrame>(root)->getArray();
        auto size = array->getSize();
        frames.emplace(array);
        return size;
    }

    std::size_t RapidJsonDeserialiser::beginArray(std::string_view name) {
        auto parent = frames.top();
        auto array = static_handle_cast<ObjectFrame>(parent)->getArray(name);
        auto size = array->getSize();
        frames.emplace(array);
        return size;
    }

    std::size_t RapidJsonDeserialiser::beginArray(std::size_t at) {
        auto parent = frames.top();
        auto array = static_handle_cast<ArrayFrame>(parent)->getArray(at);
        auto size = array->getSize();
        frames.emplace(array);
        return size;
    }

    void RapidJsonDeserialiser::endArray() {
        frames.pop();
    }

    void RapidJsonDeserialiser::deserialiseValue(char &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(unsigned char &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(short &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(unsigned short &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(int &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(unsigned &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(long &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(unsigned long &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(long long &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(unsigned long long &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(float &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(double &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(bool &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string &value) {
        auto root = frames.top();
        Frame::readValue(value, static_handle_cast<RootFrame>(root));
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, char &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);

    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, unsigned char &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, short &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, unsigned short &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, int &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, unsigned &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, long &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, unsigned long &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, long long &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, unsigned long long &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, float &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, double &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, bool &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::string_view name, std::string &value) {
        auto parent = frames.top();
        Frame::readValue(value, static_handle_cast<ObjectFrame>(parent), name);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, char &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, unsigned char &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, short &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, unsigned short &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, int &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, unsigned &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, long &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, unsigned long &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, long long &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, unsigned long long &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, float &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, double &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, bool &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    void RapidJsonDeserialiser::deserialiseValue(std::size_t at, std::string &value) {
        auto array = frames.top();
        Frame::readValue(value, static_handle_cast<ArrayFrame>(array), at);
    }

    RapidJsonDeserialiser::RapidJsonDeserialiser(std::istream &is) : wrapper(is),
        frames(std::deque<ObjectHandle<Frame>>{createHandle<RootFrame>(parseStreamAsDocument(wrapper))}) {
    }

    RapidJsonDeserialiser::~RapidJsonDeserialiser() = default;

}
