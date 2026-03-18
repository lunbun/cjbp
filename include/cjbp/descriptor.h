#pragma once

#include <cassert>
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "code_iterator.h"
#include "inline.h"

namespace cjbp {

/**
 * Descriptor represents a parsed type descriptor in the Java Virtual Machine.
 *
 * A raw type descriptor looks like a field descriptor: https://docs.oracle.com/javase/specs/jvms/se8/html/jvms-4.html#jvms-4.3.2
 */
class Descriptor {
public:
    enum class Type : uint8_t { Byte = 0, Char, Double, Float, Int, Long, Object, Short, Boolean, Void };

    /**
     * Reads a descriptor from a string.
     */
    CJBP_INLINE static Result Read(std::string_view s, Descriptor &out) {
        InputStream stream(reinterpret_cast<const u1 *>(s.data()), reinterpret_cast<const u1 *>(s.data() + s.size()));
        return Descriptor::Read(stream, out);
    }

    /**
     * Returns the formal size of the given type.
     *
     * In the Java Virtual Machine Specification, longs and doubles are considered as having a "size" of 2, while all other types
     * (e.g. integers, floats, references) are considered as having a "size" of 1.
     */
    CJBP_INLINE static uint32_t FormalSize(Type type) { return type == Type::Void ? 0 : (type == Type::Long || type == Type::Double ? 2 : 1); }

    /**
     * Converts the operand of a `newarray` instruction into a Descriptor.
     *
     * See https://docs.oracle.com/javase/specs/jvms/se8/html/jvms-4.html#jvms-4.10.1.9.newarray
     */
    CJBP_INLINE static constexpr Type FromNewArray(NewArrayType type);

    CJBP_INLINE Descriptor() = default;
    // NOLINTNEXTLINE(google-explicit-constructor)
    CJBP_INLINE /* implicit */ Descriptor(Type type) : Descriptor(type, 0) { }
    CJBP_INLINE /* implicit */ Descriptor(Type type, uint8_t arrayDimensions) : type_(type), array_dimensions_(arrayDimensions) {
        assert(type != Type::Object);
        assert(type != Type::Void || arrayDimensions == 0);
    }
    // NOLINTNEXTLINE(google-explicit-constructor)
    CJBP_INLINE /* implicit */ Descriptor(std::string class_name) : Descriptor(Type::Object, 0, std::move(class_name)) { }
    CJBP_INLINE /* implicit */ Descriptor(Type type, uint8_t array_dimensions, std::string class_name) :
        type_(type), array_dimensions_(array_dimensions), class_name_(std::move(class_name)) {
        assert(type == Type::Object);
    }

    CJBP_INLINE Type GetType() const { return this->type_; }
    CJBP_INLINE uint32_t FormalSize() const { return Descriptor::FormalSize(this->type_); }
    CJBP_INLINE bool IsArray() const { return this->array_dimensions_ > 0; }
    CJBP_INLINE uint8_t ArrayDimensions() const { return this->array_dimensions_; }
    CJBP_INLINE const std::string &ClassName() const {
        assert(this->type_ == Type::Object);
        return this->class_name_.value();
    }

    std::string ToString() const;

private:
    friend class MethodDescriptor;

    static Result Read(InputStream &s, Descriptor &out);

    Type type_;
    uint8_t array_dimensions_;
    std::optional<std::string> class_name_;
};

CJBP_INLINE constexpr Descriptor::Type Descriptor::FromNewArray(NewArrayType type) {
    switch (type) {
        case NewArrayType::Boolean: return Type::Boolean;
        case NewArrayType::Char: return Type::Char;
        case NewArrayType::Float: return Type::Float;
        case NewArrayType::Double: return Type::Double;
        case NewArrayType::Byte: return Type::Byte;
        case NewArrayType::Short: return Type::Short;
        case NewArrayType::Int: return Type::Int;
        case NewArrayType::Long: return Type::Long;
        default: return Type::Void;
    }
}



/**
 * MethodDescriptor represents a parsed method descriptor in the Java Virtual Machine.
 *
 * A raw method descriptor looks like: https://docs.oracle.com/javase/specs/jvms/se8/html/jvms-4.html#jvms-4.3.3
 */
class MethodDescriptor {
public:
    /**
     * Reads a method descriptor from a string.
     */
    CJBP_INLINE static Result Read(std::string_view s, MethodDescriptor &out) {
        InputStream stream(reinterpret_cast<const u1 *>(s.data()), reinterpret_cast<const u1 *>(s.data() + s.size()));
        return MethodDescriptor::Read(stream, out);
    }

    CJBP_INLINE MethodDescriptor() = default;

    CJBP_INLINE const std::vector<Descriptor> &Params() const { return this->parameters_; }

    /**
     * Returns the total formal size of all parameters.
     *
     * In the Java Virtual Machine Specification, longs and doubles are considered as having a "size" of 2, while all other types
     * (e.g. integers, floats, references) are considered as having a "size" of 1.
     */
    CJBP_INLINE uint32_t FormalParamSize() const { return this->formal_param_size_; }

    CJBP_INLINE const Descriptor &ReturnType() const { return this->return_type_; }

    std::string ToString() const;

private:
    static Result Read(InputStream &s, MethodDescriptor &out);

    std::vector<Descriptor> parameters_;
    uint32_t formal_param_size_;
    Descriptor return_type_;

    // NOLINTNEXTLINE(google-explicit-constructor)
    CJBP_INLINE /* implicit */ MethodDescriptor(std::vector<Descriptor> parameters, uint32_t formal_param_size, Descriptor return_type) :
        parameters_(std::move(parameters)), formal_param_size_(formal_param_size), return_type_(std::move(return_type)) { }
};

} // namespace cjbp
