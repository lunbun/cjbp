#include "cjbp/class_file.h"

#include <cstdint>

#include "cjbp/constant_pool.h"
#include "cjbp/field_info.h"
#include "cjbp/method_info.h"
#include "string_util.h"

namespace cjbp {

Result ClassFile::Read(std::vector<u1> bytes, std::unique_ptr<ClassFile> &out) {
    InputStream s(bytes.data(), bytes.data() + bytes.size());

    uint32_t magic;
    CJBP_RET_IF_ERR(s.NextU4(magic));
    if (magic != 0xcafebabe) {
        return Result::kErrCorrupt;
    }

    uint16_t minor_version, major_version;
    CJBP_RET_IF_ERR(s.NextU2(minor_version));
    CJBP_RET_IF_ERR(s.NextU2(major_version));

    std::unique_ptr<ConstantPool> constant_pool;
    CJBP_RET_IF_ERR(ConstantPool::Read(s, constant_pool));

    uint16_t access_flags;
    CJBP_RET_IF_ERR(s.NextU2(access_flags));

    uint16_t this_class;
    CJBP_RET_IF_ERR(s.NextU2(this_class));
    std::string_view name = constant_pool->Class(this_class);

    uint16_t super_class;
    CJBP_RET_IF_ERR(s.NextU2(super_class));
    std::string_view superName = super_class == 0 ? "" : constant_pool->Class(super_class);
    if (superName.empty() && name != "java.lang.Object") {
        return Result::kErrCorrupt;
    }

    uint16_t interfaces_count;
    CJBP_RET_IF_ERR(s.NextU2(interfaces_count));
    std::vector<std::string_view> interfaces;
    interfaces.reserve(interfaces_count);
    for (uint16_t i = 0; i < interfaces_count; i++) {
        uint16_t interface;
        CJBP_RET_IF_ERR(s.NextU2(interface));
        interfaces.push_back(constant_pool->Class(interface));
    }

    uint16_t fields_count;
    CJBP_RET_IF_ERR(s.NextU2(fields_count));
    std::vector<std::unique_ptr<FieldInfo>> fields;
    fields.reserve(fields_count);
    for (uint16_t i = 0; i < fields_count; i++) {
        std::unique_ptr<FieldInfo> field;
        CJBP_RET_IF_ERR(FieldInfo::Read(s, *constant_pool, field));
        fields.push_back(std::move(field));
    }

    uint16_t methods_count;
    CJBP_RET_IF_ERR(s.NextU2(methods_count));
    std::vector<std::unique_ptr<MethodInfo>> methods;
    methods.reserve(methods_count);
    for (uint16_t i = 0; i < methods_count; i++) {
        std::unique_ptr<MethodInfo> method;
        CJBP_RET_IF_ERR(MethodInfo::Read(s, *constant_pool, method));
        methods.push_back(std::move(method));
    }

    std::vector<std::unique_ptr<AttributeInfo>> attributes;
    CJBP_RET_IF_ERR(AttributeInfo::ReadList(s, *constant_pool, attributes));

    out = std::make_unique<ClassFile>(minor_version, major_version, std::move(constant_pool), access_flags, name, superName, std::move(interfaces),
                                      std::move(fields), std::move(methods), std::move(attributes), std::move(bytes));
    return Result::kOk;
}

FieldInfo *ClassFile::LookupField(const std::string &name, const std::string &type) const {
    for (const auto &field : this->fields_) {
        if (field->Name() == name && field->Type() == type)
            return field.get();
    }
    return nullptr;
}

MethodInfo *ClassFile::LookupMethod(const std::string &name, const std::string &type) const {
    for (const auto &method : this->methods_) {
        if (method->name() == name && method->type() == type)
            return method.get();
    }
    return nullptr;
}

std::string ClassFile::ToString() const {
    std::string result;
    result += "Minor version: " + std::to_string(this->minor_version_) + '\n';
    result += "Major version: " + std::to_string(this->major_version_) + '\n';
    result += this->constant_pool_->ToString() + '\n';
    result += "Access flags: " + std::to_string(this->access_flags_) + '\n';
    result += "Name: " + std::string(this->name_) + '\n';
    if (!this->super_name_.empty())
        result += "Super name: " + std::string(this->super_name_) + '\n';

    result += "Interfaces: ";
    for (uint32_t i = 0; i < this->interfaces_.size(); i++) {
        result += this->interfaces_[i];
        if (i != this->interfaces_.size() - 1)
            result += ", ";
    }
    result += '\n';

    result += "Fields:";
    for (const auto &field : this->fields_) {
        result += '\n';
        result += indent(field->ToString(*this->constant_pool_), 1);
    }
    result += '\n';

    result += "Methods:";
    for (const auto &method : this->methods_) {
        result += '\n';
        result += indent(method->ToString(*this->constant_pool_), 1);
    }
    result += '\n';

    result += "Attributes:";
    for (const auto &attribute : this->attributes_) {
        result += '\n';
        result += indent(attribute->ToString(*this->constant_pool_), 1);
    }

    return result;
}

}  // namespace cjbp
