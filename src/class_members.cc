#include "cjbp/field_info.h"
#include "cjbp/method_info.h"

#include "cjbp/code_attribute.h"
#include "string_util.h"

namespace cjbp {

Result FieldInfo::Read(InputStream &s, const ConstantPool &constant_pool, std::unique_ptr<FieldInfo> &out) {
    uint16_t access_flags, name_index, type_index;
    CJBP_RET_IF_ERR(s.NextU2(access_flags));
    CJBP_RET_IF_ERR(s.NextU2(name_index));
    CJBP_RET_IF_ERR(s.NextU2(type_index));
    std::string_view name = constant_pool.Utf8(name_index);
    std::string_view type = constant_pool.Utf8(type_index);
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

    result = "Field: " + std::string(this->name_) + ' ' + std::string(this->type_) + indent(result, 1) + '\n';
    return result;
}



Result MethodInfo::Read(InputStream &s, const ConstantPool &constant_pool, std::unique_ptr<MethodInfo> &out) {
    uint16_t access_flags, name_index, type_index;
    CJBP_RET_IF_ERR(s.NextU2(access_flags));
    CJBP_RET_IF_ERR(s.NextU2(name_index));
    CJBP_RET_IF_ERR(s.NextU2(type_index));
    std::string_view name = constant_pool.Utf8(name_index);
    std::string_view type = constant_pool.Utf8(type_index);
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

    result = "Method: " + std::string(this->name_) + ' ' + std::string(this->type_) + indent(result, 1) + '\n';
    return result;
}

} // namespace cjbp
