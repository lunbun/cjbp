#include "cjbp/attribute.h"

#include "cjbp/code_attribute.h"
#include "string_util.h"

namespace cjbp {

Result AttributeInfo::ReadList(InputStream &s, const ConstantPool &constant_pool, std::vector<std::unique_ptr<AttributeInfo>> &out) {
    uint16_t count;
    CJBP_RET_IF_ERR(s.NextU2(count));

    std::vector<std::unique_ptr<AttributeInfo>> result;
    out.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        std::unique_ptr<AttributeInfo> attribute;
        CJBP_RET_IF_ERR(Read(s, constant_pool, attribute));
        out.push_back(std::move(attribute));
    }
    return Result::kOk;
}

Result AttributeInfo::Read(InputStream &s, const ConstantPool &constantPool, std::unique_ptr<AttributeInfo> &out) {
    uint16_t name_index;
    CJBP_RET_IF_ERR(s.NextU2(name_index));
    std::string_view name = constantPool.Utf8(name_index);

    uint32_t length;
    CJBP_RET_IF_ERR(s.NextU4(length));

    // TODO: tellg is not reliable, figure out a better way to check this
    // uint32_t position = s.tellg();

    if (name == "Code") {
        CJBP_RET_IF_ERR(CodeAttributeInfo::Read(s, constantPool, out));
    } else if (name == "StackMapTable") {
        CJBP_RET_IF_ERR(StackMapTableAttributeInfo::Read(s, out));
    } else {
        CJBP_RET_IF_ERR(UnknownAttributeInfo::Read(s, name, length, out));
    }

    // if (s.tellg() != position + length) throw CorruptClassFile("Attribute length mismatch");
    return Result::kOk;
}

Result UnknownAttributeInfo::Read(InputStream &s, std::string_view name, uint32_t length, std::unique_ptr<AttributeInfo> &out) {
    const u1 *data;
    CJBP_RET_IF_ERR(s.NextBytes(length, data));
    out = std::make_unique<UnknownAttributeInfo>(name, data, length);
    return Result::kOk;
}

std::string UnknownAttributeInfo::ToString(const ConstantPool &) {
    std::string result;
    result += "Unknown Attribute: " + std::string(name_) + '\n';
    result += hexDump(data_, length_, 1);
    return result;
}

} // namespace cjbp
