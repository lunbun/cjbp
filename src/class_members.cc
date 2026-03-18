#include "cjbp/field_info.h"
#include "cjbp/method_info.h"

#include "cjbp/code_attribute.h"
#include "stream_util.h"
#include "string_util.h"

namespace cjbp {

Result FieldInfo::Read(std::istream &s, const ConstantPool &constant_pool, std::unique_ptr<FieldInfo> &out) {
    uint16_t access_flags, name_index, type_index;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, access_flags));
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, name_index));
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, type_index));
    const std::string &name = constant_pool.Utf8(name_index);
    const std::string &type = constant_pool.Utf8(type_index);
    std::vector<std::unique_ptr<AttributeInfo>> attributes;
    CJBP_RET_IF_ERR(AttributeInfo::ReadList(s, constant_pool, attributes));
    Descriptor desc;
    CJBP_RET_IF_ERR(Descriptor::Read(type, desc));
    out = std::make_unique<FieldInfo>(access_flags, name, type, std::move(desc), std::move(attributes));
    return Result::kOk;
}

std::string FieldInfo::ToString(const ConstantPool &constant_pool) const {
    std::string result;
    for (const auto &attribute: this->attributes_) {
        result += '\n';
        result += attribute->ToString(constant_pool);
    }

    result = "Field: " + this->name_ + ' ' + this->type_ + indent(result, 1) + '\n';
    return result;
}



Result MethodInfo::Read(std::istream &s, const ConstantPool &constant_pool, std::unique_ptr<MethodInfo> &out) {
    uint16_t access_flags, name_index, type_index;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, access_flags));
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, name_index));
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, type_index));
    const std::string &name = constant_pool.Utf8(name_index);
    const std::string &type = constant_pool.Utf8(type_index);
    std::vector<std::unique_ptr<AttributeInfo>> attributes;
    CJBP_RET_IF_ERR(AttributeInfo::ReadList(s, constant_pool, attributes));

    CodeAttributeInfo *codeAttribute = nullptr;
    for (auto &attribute: attributes) {
        if (attribute->GetType() == AttributeInfo::Type::Code) {
            codeAttribute = static_cast<CodeAttributeInfo *>(attribute.get());
            break;
        }
    }

    MethodDescriptor desc;
    CJBP_RET_IF_ERR(MethodDescriptor::Read(type, desc));
    out = std::make_unique<MethodInfo>(constant_pool, access_flags, name, type, desc, codeAttribute, std::move(attributes));
    return Result::kOk;
}

std::string MethodInfo::ToString(const ConstantPool &constant_pool) const {
    std::string result;
    for (const auto &attribute : this->attributes_) {
        result += '\n';
        result += attribute->ToString(constant_pool);
    }

    result = "Method: " + this->name_ + ' ' + this->type_ + indent(result, 1) + '\n';
    return result;
}

} // namespace cjbp
