#include "cjbp/descriptor.h"

namespace cjbp {

Result Descriptor::Read(InputStream &s, Descriptor &out) {
    u1 c;
    CJBP_RET_IF_ERR(s.NextU1(c));
    uint8_t arrayDimensions = 0;
    while (c == '[') {
        arrayDimensions++;
        CJBP_RET_IF_ERR(s.NextU1(c));
    }

    switch (c) {
        case 'B': out = { Type::Byte, arrayDimensions }; return Result::kOk;
        case 'C': out = { Type::Char, arrayDimensions }; return Result::kOk;
        case 'D': out = { Type::Double, arrayDimensions }; return Result::kOk;
        case 'F': out = { Type::Float, arrayDimensions }; return Result::kOk;
        case 'I': out = { Type::Int, arrayDimensions }; return Result::kOk;
        case 'J': out = { Type::Long, arrayDimensions }; return Result::kOk;
        case 'S': out = { Type::Short, arrayDimensions }; return Result::kOk;
        case 'Z': out = { Type::Boolean, arrayDimensions }; return Result::kOk;
        case 'V': {
            if (arrayDimensions > 0) return Result::kErrCorrupt;
            out = { Type::Void, 0 };
            return Result::kOk;
        }
        case 'L': {
            std::string className;
            while (c != ';') {
                CJBP_RET_IF_ERR(s.NextU1(c));
                if (c == '/') c = '.';
                className += c;
            }
            out = { Type::Object, arrayDimensions, std::move(className) };
            return Result::kOk;
        }
        default: return Result::kErrCorrupt;
    }
}

std::string Descriptor::ToString() const {
    std::string result;
    switch (this->type_) {
        case Type::Byte: result = "byte"; break;
        case Type::Char: result = "char"; break;
        case Type::Double: result = "double"; break;
        case Type::Float: result = "float"; break;
        case Type::Int: result = "int"; break;
        case Type::Long: result = "long"; break;
        case Type::Short: result = "short"; break;
        case Type::Boolean: result = "boolean"; break;
        case Type::Void: result = "void"; break;
        case Type::Object: result = this->class_name_.value(); break;
    }
    for (uint8_t i = 0; i < this->array_dimensions_; i++) {
        result += "[]";
    }
    return result;
}



Result MethodDescriptor::Read(InputStream &s, MethodDescriptor &out) {
    u1 c;
    CJBP_RET_IF_ERR(s.NextU1(c));
    if (c != '(') return Result::kErrCorrupt;

    std::vector<Descriptor> parameters;
    uint32_t formalParamSize = 0;
    while (true) {
        u1 c2;
        CJBP_RET_IF_ERR(s.PeekU1(c2));
        if (c2 == ')')
            break;
        Descriptor d;
        CJBP_RET_IF_ERR(Descriptor::Read(s, d));
        formalParamSize += d.FormalSize();
        parameters.push_back(std::move(d));
    }
    CJBP_RET_IF_ERR(s.NextU1(c));  // consume ')'

    Descriptor returnType;
    CJBP_RET_IF_ERR(Descriptor::Read(s, returnType));
    out = { std::move(parameters), formalParamSize, std::move(returnType) };
    return Result::kOk;
}

std::string MethodDescriptor::ToString() const {
    std::string result = "(";
    for (size_t i = 0; i < this->parameters_.size(); i++) {
        result += this->parameters_[i].ToString();
        if (i != this->parameters_.size() - 1) result += ", ";
    }
    result += ") -> " + this->return_type_.ToString();
    return result;
}

}  // namespace cjbp
