#pragma once

#include <istream>
#include <memory>
#include <string>
#include <vector>

#include "constant_pool.h"
#include "inline.h"
#include "types.h"

namespace cjbp {

/**
 * AttributeInfo represents an attribute in a Java class file.
 */
class AttributeInfo {
public:
    enum class Type : uint8_t { Code, StackMapTable, Unknown };

    /**
     * Reads a list of AttributeInfo from the given input stream. Intended for internal use only.
     */
    static Result ReadList(std::istream &s, const ConstantPool &constant_pool, std::vector<std::unique_ptr<AttributeInfo>> &out);

    /**
     * Reads an AttributeInfo from the given input stream. Intended for internal use only.
     */
    static Result Read(std::istream &s, const ConstantPool &constantPool, std::unique_ptr<AttributeInfo> &out);

    virtual ~AttributeInfo() = default;

    /// @return The type of the attribute.
    virtual Type GetType() const = 0;

    /**
     * Generates a human-readable string representation of the attribute.
     */
    virtual std::string ToString(const ConstantPool &constantPool) = 0;
};

/**
 * UnknownAttributeInfo represents an unknown attribute in a Java class file.
 */
class UnknownAttributeInfo : public AttributeInfo {
public:
    /**
     * Reads an UnknownAttributeInfo from the given input stream. Intended for internal use only.
     */
    static Result Read(std::istream &s, const std::string &name, uint32_t length, std::unique_ptr<AttributeInfo> &out);

    CJBP_INLINE UnknownAttributeInfo(const std::string &name, std::vector<uint8_t> data) : name_(name), data_(std::move(data)) { }
    ~UnknownAttributeInfo() override = default;

    Type GetType() const override { return Type::Unknown; }

    std::string ToString(const ConstantPool &constantPool) override;

private:
    const std::string &name_;
    std::vector<uint8_t> data_;
};

} // namespace cjbp
