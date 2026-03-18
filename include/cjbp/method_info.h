#pragma once

#include <cstdint>
#include <istream>
#include <memory>
#include <string>

#include "attribute.h"
#include "constant_pool.h"
#include "descriptor.h"
#include "inline.h"

namespace cjbp {

class ClassFile;
class CodeAttributeInfo;

/**
 * MethodInfo represents a method in a class file.
 */
class MethodInfo {
public:
    /**
     * Reads a MethodInfo from the given input stream. Intended for internal use only.
     */
    static Result Read(std::istream &s, const ConstantPool &constant_pool, std::unique_ptr<MethodInfo> &out);

    /**
     * Constructs a MethodInfo object. Intended for internal use only.
     */
    CJBP_INLINE MethodInfo(const ConstantPool &constant_pool, uint16_t accessFlags, const std::string &name, const std::string &type,
                           MethodDescriptor descriptor, CodeAttributeInfo *code_attribute, std::vector<std::unique_ptr<AttributeInfo>> attributes) :
        constant_pool_(constant_pool), access_flags_(accessFlags), name_(name), type_(type), descriptor_(std::move(descriptor)),
        code_attribute_(code_attribute), attributes_(std::move(attributes)) { }

    CJBP_INLINE const ConstantPool &ConstPool() const { return this->constant_pool_; }
    CJBP_INLINE uint16_t AccessFlags() const { return access_flags_; }
    CJBP_INLINE bool IsPublic() const { return (this->access_flags_ & 0x0001) != 0; }
    CJBP_INLINE bool IsPrivate() const { return (this->access_flags_ & 0x0002) != 0; }
    CJBP_INLINE bool IsProtected() const { return (this->access_flags_ & 0x0004) != 0; }
    CJBP_INLINE bool IsStatic() const { return (this->access_flags_ & 0x0008) != 0; }
    CJBP_INLINE bool IsFinal() const { return (this->access_flags_ & 0x0010) != 0; }
    CJBP_INLINE bool IsSynchronized() const { return (this->access_flags_ & 0x0020) != 0; }
    CJBP_INLINE bool IsBridge() const { return (this->access_flags_ & 0x0040) != 0; }
    CJBP_INLINE bool IsVarargs() const { return (this->access_flags_ & 0x0080) != 0; }
    CJBP_INLINE bool IsNative() const { return (this->access_flags_ & 0x0100) != 0; }
    CJBP_INLINE bool IsAbstract() const { return (this->access_flags_ & 0x0400) != 0; }
    CJBP_INLINE bool IsStrict() const { return (this->access_flags_ & 0x0800) != 0; }
    CJBP_INLINE bool IsSynthetic() const { return (this->access_flags_ & 0x1000) != 0; }

    CJBP_INLINE const std::string &name() const { return this->name_; }
    CJBP_INLINE const std::string &type() const { return this->type_; }
    CJBP_INLINE const MethodDescriptor &descriptor() const { return this->descriptor_; }
    CJBP_INLINE const std::vector<std::unique_ptr<AttributeInfo>> &attributes() const { return this->attributes_; }

    /// @return The CodeAttributeInfo of this method. May be nullptr if this method does not have a code attribute (e.g. if abstract or native).
    CJBP_INLINE CodeAttributeInfo *CodeAttr() const { return this->code_attribute_; }

    std::string ToString(const ConstantPool &constant_pool) const;

private:
    const ConstantPool &constant_pool_;
    uint16_t access_flags_;
    const std::string &name_;
    const std::string &type_;
    MethodDescriptor descriptor_;
    CodeAttributeInfo *code_attribute_; // May be nullptr
    std::vector<std::unique_ptr<AttributeInfo>> attributes_;
};

}; // namespace cjbp
