#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "descriptor.h"
#include "inline.h"

namespace cjbp {

/**
 * ConstantPool represents the constant pool of a Java class file.
 */
class ConstantPool {
public:
    enum class Tag : uint8_t {
        Utf8 = 1,
        Integer = 3,
        Float = 4,
        Long = 5,
        Double = 6,
        Class = 7,
        String = 8,
        FieldRef = 9,
        MethodRef = 10,
        InterfaceMethodRef = 11,
        NameAndType = 12,
        MethodHandle = 15,
        MethodType = 16,
        InvokeDynamic = 18,

        Invalid = 19
    };
    class Entry;

    static Result Read(InputStream &s, std::unique_ptr<ConstantPool> &out);

    // NOLINTNEXTLINE(google-explicit-constructor)
    /* implicit */ ConstantPool(std::vector<std::unique_ptr<Entry>> entries);
    ~ConstantPool() noexcept;

    /// @return The type of the entry at the given index.
    Tag GetTag(uint16_t index) const;

    /// @return The UTF-8 string at the given index. The entry must be of type `Utf8`.
    std::string_view Utf8(uint16_t index) const;

    /// @return The integer value at the given index. The entry must be of type `Integer`.
    int32_t Integer(uint16_t index) const;

    /// @return The float value at the given index. The entry must be of type `Float`.
    float Float(uint16_t index) const;

    /// @return The long value at the given index. The entry must be of type `Long`.
    int64_t Long(uint16_t index) const;

    /// @return The double value at the given index. The entry must be of type `Double`.
    double Double(uint16_t index) const;

    /// @return The raw class name at the given index (e.g. "java/lang/String"). The entry must be of type `Class`.
    std::string_view ClassRaw(uint16_t index) const;

    /// @return The fully-qualified class name at the given index (e.g. "java.lang.String"). The entry must be of type `Class`.
    std::string_view Class(uint16_t index) const;

    /// @return The string at the given index. The entry must be of type `String`.
    std::string_view String(uint16_t index) const;

    /// @return The class name of the field reference at the given index. The entry must be of type `FieldRef`.
    std::string_view FieldRefClass(uint16_t index) const;

    /// @return The name of the field reference at the given index. The entry must be of type `FieldRef`.
    std::string_view FieldRefName(uint16_t index) const;

    /// @return The raw type of the field reference at the given index. The entry must be of type `FieldRef`.
    std::string_view FieldRefType(uint16_t index) const;

    /// @return A parsed version of the type of the field reference at the given index. The entry must be of type `FieldRef`.
    const Descriptor &FieldRefDesc(uint16_t index) const;

    /// @return The class name of the method reference at the given index. The entry must be of type `MethodRef`.
    std::string_view MethodRefClass(uint16_t index) const;

    /// @return The name of the method reference at the given index. The entry must be of type `MethodRef`.
    std::string_view MethodRefName(uint16_t index) const;

    /// @return The raw type of the method reference at the given index. The entry must be of type `MethodRef`.
    std::string_view MethodRefType(uint16_t index) const;

    /// @return A parsed version of the type of the method reference at the given index. The entry must be of type `MethodRef`.
    const MethodDescriptor &MethodRefDesc(uint16_t index) const;

    /// @return The class name of the interface method reference at the given index. The entry must be of type `InterfaceMethodRef`.
    std::string_view InterfaceMethodRefClass(uint16_t index) const;

    /// @return The name of the interface method reference at the given index. The entry must be of type `InterfaceMethodRef`.
    std::string_view InterfaceMethodRefName(uint16_t index) const;

    /// @return The raw type of the interface method reference at the given index. The entry must be of type `InterfaceMethodRef`.
    std::string_view InterfaceMethodRefType(uint16_t index) const;

    /// @return A parsed version of the type of the interface method reference at the given index. The entry must be of type `InterfaceMethodRef`.
    const MethodDescriptor &InterfaceMethodRefDesc(uint16_t index) const;

    std::string ToString() const;

private:
    class Utf8Entry;
    class IntegerEntry;
    class FloatEntry;
    class LongEntry;
    class DoubleEntry;
    class ClassEntry;
    class StringEntry;
    class FieldRefEntry;
    class MethodRefEntry;
    class InterfaceMethodRefEntry;
    class NameAndTypeEntry;
    class MethodHandleEntry;
    class MethodTypeEntry;
    class InvokeDynamicEntry;

    std::vector<std::unique_ptr<Entry>> entries_;

    bool IsValidEntry(uint16_t index, Tag tag) const;
    const Entry &operator[](uint16_t index) const;
    std::string_view Name(uint16_t index) const;
    std::string_view Type(uint16_t index) const;
};

} // namespace cjbp
