#pragma once

#include <cstdint>
#include <istream>
#include <memory>
#include <string>

#include "attribute.h"
#include "descriptor.h"
#include "constant_pool.h"
#include "inline.h"

namespace cjbp {

/**
 * FieldInfo represents a field in a Java class file.
 */
class FieldInfo {
public:
    /**
     * Reads a FieldInfo from the given input stream. Intended for internal use only.
     */
    static Result Read(std::istream &s, const ConstantPool &constant_pool, std::unique_ptr<FieldInfo> &out);

    /**
     * Constructs a FieldInfo object with the given parameters. Intended for internal use only.
     */
    CJBP_INLINE FieldInfo(uint16_t access_flags, const std::string &name, const std::string &type, Descriptor descriptor,
                          std::vector<std::unique_ptr<AttributeInfo>> attributes) :
        access_flags_(access_flags), name_(name), type_(type), descriptor_(std::move(descriptor)), attributes_(std::move(attributes)) { }

    CJBP_INLINE uint16_t AccessFlags() const { return this->access_flags_; }
    CJBP_INLINE bool IsPublic() const { return (this->access_flags_ & 0x0001) != 0; }
    CJBP_INLINE bool IsPrivate() const { return (this->access_flags_ & 0x0002) != 0; }
    CJBP_INLINE bool IsProtected() const { return (this->access_flags_ & 0x0004) != 0; }
    CJBP_INLINE bool IsStatic() const { return (this->access_flags_ & 0x0008) != 0; }
    CJBP_INLINE bool IsFinal() const { return (this->access_flags_ & 0x0010) != 0; }
    CJBP_INLINE bool IsVolatile() const { return (this->access_flags_ & 0x0040) != 0; }
    CJBP_INLINE bool IsTransient() const { return (this->access_flags_ & 0x0080) != 0; }
    CJBP_INLINE bool IsSynthetic() const { return (this->access_flags_ & 0x1000) != 0; }

    CJBP_INLINE const std::string &Name() const { return this->name_; }
    CJBP_INLINE const std::string &Type() const { return this->type_; }
    CJBP_INLINE const Descriptor &GetDescriptor() const { return this->descriptor_; }
    CJBP_INLINE const std::vector<std::unique_ptr<AttributeInfo>> &Attributes() const { return this->attributes_; }

    std::string ToString(const ConstantPool &constant_pool) const;

private:
    uint16_t access_flags_;
    const std::string &name_;
    const std::string &type_;
    Descriptor descriptor_;
    std::vector<std::unique_ptr<AttributeInfo>> attributes_;
};

} // namespace cjbp
