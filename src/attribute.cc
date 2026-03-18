#include "cjbp/attribute.h"

#include "cjbp/code_attribute.h"
#include "stream_util.h"
#include "string_util.h"

namespace cjbp {

Result AttributeInfo::ReadList(std::istream &s, const ConstantPool &constant_pool, std::vector<std::unique_ptr<AttributeInfo>> &out) {
    uint16_t count;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, count));

    std::vector<std::unique_ptr<AttributeInfo>> result;
    out.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        std::unique_ptr<AttributeInfo> attribute;
        CJBP_RET_IF_ERR(Read(s, constant_pool, attribute));
        out.push_back(std::move(attribute));
    }
    return Result::kOk;
}

Result AttributeInfo::Read(std::istream &s, const ConstantPool &constantPool, std::unique_ptr<AttributeInfo> &out) {
    uint16_t name_index;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, name_index));
    const std::string &name = constantPool.Utf8(name_index);

    uint32_t length;
    CJBP_RET_IF_ERR(ReadBigEndian<uint32_t>(s, length));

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

Result UnknownAttributeInfo::Read(std::istream &s, const std::string &name, uint32_t length, std::unique_ptr<AttributeInfo> &out) {
    std::vector<uint8_t> data(length);
    s.read(reinterpret_cast<char *>(data.data()), length);
    out = std::make_unique<UnknownAttributeInfo>(name, std::move(data));
    return Result::kOk;
}

std::string UnknownAttributeInfo::ToString(const ConstantPool &) {
    std::string result;
    result += "Unknown Attribute: " + this->name_ + '\n';
    result += hexDump(this->data_.data(), this->data_.size(), 1);
    return result;
}

} // namespace cjbp
