#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "attribute.h"
#include "constant_pool.h"
#include "field_info.h"
#include "inline.h"
#include "method_info.h"

namespace cjbp {

/**
 * ClassFile represents a Java class file.
 */
class ClassFile {
public:
    /**
     * Reads a ClassFile from the given bytes.
     */
    static Result Read(std::vector<u1> bytes, std::unique_ptr<ClassFile> &out);

    /**
     * Constructs a ClassFile object with the given parameters. Intended for internal use only.
     */
    CJBP_INLINE ClassFile(uint16_t minor_version, uint16_t major_version, std::unique_ptr<ConstantPool> constant_pool, uint16_t access_flags,
                          std::string_view name, std::string_view super_name, std::vector<std::string_view> interfaces,
                          std::vector<std::unique_ptr<FieldInfo>> fields, std::vector<std::unique_ptr<MethodInfo>> methods,
                          std::vector<std::unique_ptr<AttributeInfo>> attributes, std::vector<u1> bytes) :
        minor_version_(minor_version), major_version_(major_version), constant_pool_(std::move(constant_pool)), access_flags_(access_flags), name_(name),
        super_name_(super_name), interfaces_(std::move(interfaces)), fields_(std::move(fields)), methods_(std::move(methods)),
        attributes_(std::move(attributes)), bytes_(std::move(bytes)) { }

    CJBP_INLINE uint16_t MinorVersion() const { return this->minor_version_; }
    CJBP_INLINE uint16_t MajorVersion() const { return this->major_version_; }
    CJBP_INLINE const ConstantPool &ConstPool() const { return *this->constant_pool_; }
    CJBP_INLINE uint16_t AccessFlags() const { return this->access_flags_; }

    /// @return The name of the class as a fully-qualified name (e.g. "java.lang.String").
    CJBP_INLINE std::string_view Name() const { return this->name_; }

    /// @return The name of the superclass as a fully-qualified name (e.g. "java.lang.Object"). Can be empty if the class has no superclass.
    CJBP_INLINE std::string_view SuperName() const { return this->super_name_; }

    /// @return The list of interfaces implemented by the class. None of the pointers will be nullptr.
    CJBP_INLINE const std::vector<std::string_view> &Interfaces() const { return this->interfaces_; }

    CJBP_INLINE const std::vector<std::unique_ptr<FieldInfo>> &Fields() const { return this->fields_; }
    CJBP_INLINE const std::vector<std::unique_ptr<MethodInfo>> &Methods() const { return this->methods_; }
    CJBP_INLINE const std::vector<std::unique_ptr<AttributeInfo>> &Attributes() const { return this->attributes_; }

    /**
     * Searches for a field by name and type (raw descriptor) in the class file.
     *
     * If the field or method is not found, nullptr is returned.
     */
    FieldInfo *LookupField(const std::string &name, const std::string &type) const;

    /**
     * Searches for a method by name and type (raw descriptor) in the class file.
     *
     * If the field or method is not found, nullptr is returned.
     */
    MethodInfo *LookupMethod(const std::string &name, const std::string &type) const;

    /**
     * Generates a human-readable string representation of the ClassFile.
     */
    std::string ToString() const;

private:
    uint16_t minor_version_;
    uint16_t major_version_;
    std::unique_ptr<ConstantPool> constant_pool_;
    uint16_t access_flags_;
    std::string_view name_;
    std::string_view super_name_; // Can be empty (signifies no super class)
    std::vector<std::string_view> interfaces_;
    std::vector<std::unique_ptr<FieldInfo>> fields_;
    std::vector<std::unique_ptr<MethodInfo>> methods_;
    std::vector<std::unique_ptr<AttributeInfo>> attributes_;

    // We must hold a reference to the original bytes to ensure that all references
    // (e.g. string_views) remain valid.
    std::vector<u1> bytes_;
};

} // namespace cjbp
