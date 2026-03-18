#include "cjbp/code_attribute.h"

#include <optional>

#include "cjbp/code_iterator.h"
#include "cjbp/control_flow_graph.h"
#include "stream_util.h"
#include "string_util.h"

namespace cjbp {

Result CodeAttributeInfo::Read(std::istream &s, const ConstantPool &constant_pool, std::unique_ptr<AttributeInfo> &out) {
    uint16_t max_stack, max_locals;
    uint32_t code_length;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, max_stack));
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, max_locals));
    CJBP_RET_IF_ERR(ReadBigEndian<uint32_t>(s, code_length));
    std::vector<uint8_t> code(code_length);
    s.read(reinterpret_cast<char *>(code.data()), code_length);
    uint16_t exception_table_length;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, exception_table_length));
    s.ignore(exception_table_length * 8);
    std::vector<std::unique_ptr<AttributeInfo>> attributes;
    CJBP_RET_IF_ERR(AttributeInfo::ReadList(s, constant_pool, attributes));

    StackMapTableAttributeInfo *stackMapTable = nullptr;
    for (const auto &attribute : attributes) {
        if (attribute->GetType() == Type::StackMapTable) {
            stackMapTable = static_cast<StackMapTableAttributeInfo *>(attribute.get());
            break;
        }
    }
    out = std::make_unique<CodeAttributeInfo>(max_stack, max_locals, std::move(code), stackMapTable, std::move(attributes));
    return Result::kOk;
}

CodeAttributeInfo::CodeAttributeInfo(uint16_t max_stack, uint16_t max_locals, std::vector<uint8_t> code, StackMapTableAttributeInfo *stack_map_table,
                                     std::vector<std::unique_ptr<AttributeInfo>> attributes) :
    max_stack_(max_stack), max_locals_(max_locals), code_(std::move(code)), stack_map_table_(stack_map_table), attributes_(std::move(attributes)) { }
CodeAttributeInfo::~CodeAttributeInfo() = default;

CodeIterator CodeAttributeInfo::CreateIterator() const { return CodeIterator(this->code_.data(), this->code_.size()); }
Result CodeAttributeInfo::GetCFG(ControlFlowGraph *&out) {
    if (this->cfg_ == nullptr)
        CJBP_RET_IF_ERR(ControlFlowGraph::Build(*this, this->cfg_));
    out = this->cfg_.get();
    return Result::kOk;
}

std::string CodeAttributeInfo::ToString(const ConstantPool &constant_pool) {
    std::string result;
    result += "Max Stack: " + std::to_string(this->max_stack_) + '\n';
    result += "Max Locals: " + std::to_string(this->max_locals_) + '\n';
    result += "Code:";
    for (CodeIterator iterator = this->CreateIterator(); !iterator.IsEOF();) {
        uint32_t index;
        Result iterator_res = iterator.Next(index);
        if (iterator_res != Result::kOk)
            return ResultToString(iterator_res);
        result += '\n';
        result += indent(std::to_string(index) + ": " + iterator.ToString(index), 1);
    }
    for (const auto &attribute : this->attributes_) {
        result += '\n';
        result += attribute->ToString(constant_pool);
    }
    return "Code Attribute:\n" + indent(result, 1);
}



Result VerificationTypeInfo::Read(std::istream &s, VerificationTypeInfo &out) {
    Tag tag;
    CJBP_RET_IF_ERR(ReadBigEndian<uint8_t>(s, reinterpret_cast<uint8_t &>(tag)));
    switch (tag) {
        case Tag::Top:
        case Tag::Integer:
        case Tag::Float:
        case Tag::Long:
        case Tag::Double:
        case Tag::Null:
        case Tag::UninitializedThis: {
            out = { tag };
            return Result::kOk;
        }
        case Tag::Object:
        case Tag::Uninitialized: {
            uint16_t data;
            CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, data));
            out = { tag, data };
            return Result::kOk;
        }
        default: return Result::kErrCorrupt;
    }
}

std::string VerificationTypeInfo::ToString() const {
    switch (this->tag_) {
        case Tag::Top: return "Top";
        case Tag::Integer: return "Integer";
        case Tag::Float: return "Float";
        case Tag::Long: return "Long";
        case Tag::Double: return "Double";
        case Tag::Null: return "Null";
        case Tag::UninitializedThis: return "UninitializedThis";
        case Tag::Object: return "Object [" + std::to_string(this->ConstPoolIndex()) + ']';
        case Tag::Uninitialized: return "Uninitialized " + std::to_string(this->Offset());
        default: return "Unknown";
    }
}

class StackMapFrame::Same : public StackMapFrame {
public:
    CJBP_INLINE static Result Read(std::istream &s, Type type, uint8_t rawType, std::unique_ptr<StackMapFrame> &out);

    CJBP_INLINE explicit Same(Type type, uint16_t offset_delta, std::optional<VerificationTypeInfo> stack) :
        type_(type), offset_delta_(offset_delta), stack_(std::move(stack)) { }
    ~Same() override = default;

    Result Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const override;
    std::string ToString() const override;

private:
    Type type_;
    uint16_t offset_delta_;
    std::optional<VerificationTypeInfo> stack_;
};

class StackMapFrame::Chop : public StackMapFrame {
public:
    CJBP_INLINE static Result Read(std::istream &s, uint8_t rawType, std::unique_ptr<StackMapFrame> &out);

    CJBP_INLINE Chop(uint16_t offset_delta, uint8_t chopNum) : offset_delta_(offset_delta), chopNum_(chopNum) { }
    ~Chop() override = default;

    Result Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const override;
    std::string ToString() const override;

private:
    uint16_t offset_delta_;
    uint8_t chopNum_;
};

class StackMapFrame::Append : public StackMapFrame {
public:
    CJBP_INLINE static Result Read(std::istream &s, uint8_t rawType, std::unique_ptr<StackMapFrame> &out);

    CJBP_INLINE Append(uint16_t offset_delta, std::vector<VerificationTypeInfo> locals) : offset_delta_(offset_delta), locals_(std::move(locals)) { }
    ~Append() override = default;

    Result Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const override;
    std::string ToString() const override;

private:
    uint16_t offset_delta_;
    std::vector<VerificationTypeInfo> locals_;
};

class StackMapFrame::Full : public StackMapFrame {
public:
    CJBP_INLINE static Result Read(std::istream &s, std::unique_ptr<StackMapFrame> &out);

    CJBP_INLINE Full(uint16_t offset_delta, std::vector<VerificationTypeInfo> locals, std::vector<VerificationTypeInfo> stack) :
        offset_delta_(offset_delta), locals_(std::move(locals)), stack_(std::move(stack)) { }
    ~Full() override = default;

    Result Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const override;
    std::string ToString() const override;

private:
    uint16_t offset_delta_;
    std::vector<VerificationTypeInfo> locals_;
    std::vector<VerificationTypeInfo> stack_;
};

CJBP_INLINE Result StackMapFrame::Same::Read(std::istream &s, Type type, uint8_t rawType, std::unique_ptr<StackMapFrame> &out) {
    uint16_t offset_delta;
    std::optional<VerificationTypeInfo> stack;
    switch (type) {
        case Type::Same: offset_delta = rawType; break;
        case Type::SameExtended: CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, offset_delta)); break;
        case Type::SameLocals1StackItem: {
            VerificationTypeInfo stack_tmp;
            offset_delta = rawType - 64;
            CJBP_RET_IF_ERR(VerificationTypeInfo::Read(s, stack_tmp));
            stack = std::move(stack_tmp);
            break;
        }
        case Type::SameLocals1StackItemExtended: {
            VerificationTypeInfo stack_tmp;
            CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, offset_delta));
            CJBP_RET_IF_ERR(VerificationTypeInfo::Read(s, stack_tmp));
            stack = std::move(stack_tmp);
            break;
        }
        default: return Result::kErrCorrupt;
    }
    out = std::make_unique<Same>(type, offset_delta, std::move(stack));
    return Result::kOk;
}

CJBP_INLINE Result StackMapFrame::Chop::Read(std::istream &s, uint8_t rawType, std::unique_ptr<StackMapFrame> &out) {
    uint16_t offset_delta;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, offset_delta));
    out = std::make_unique<Chop>(offset_delta, 251 - rawType);
    return Result::kOk;
}

CJBP_INLINE Result StackMapFrame::Append::Read(std::istream &s, uint8_t rawType, std::unique_ptr<StackMapFrame> &out) {
    uint16_t offset_delta;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, offset_delta));
    uint8_t num_locals = rawType - 251;
    std::vector<VerificationTypeInfo> locals(num_locals);
    for (uint8_t i = 0; i < num_locals; i++) {
        CJBP_RET_IF_ERR(VerificationTypeInfo::Read(s, locals[i]));
    }
    out = std::make_unique<Append>(offset_delta, std::move(locals));
    return Result::kOk;
}

CJBP_INLINE Result StackMapFrame::Full::Read(std::istream &s, std::unique_ptr<StackMapFrame> &out) {
    uint16_t offset_delta;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, offset_delta));

    uint16_t num_locals;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, num_locals));

    std::vector<VerificationTypeInfo> locals(num_locals);
    for (uint16_t i = 0; i < num_locals; i++) {
        CJBP_RET_IF_ERR(VerificationTypeInfo::Read(s, locals[i]));
    }

    uint16_t num_stack;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, num_stack));
    std::vector<VerificationTypeInfo> stack(num_stack);
    for (uint16_t i = 0; i < num_stack; i++) {
        CJBP_RET_IF_ERR(VerificationTypeInfo::Read(s, stack[i]));
    }
    out = std::make_unique<Full>(offset_delta, std::move(locals), std::move(stack));
    return Result::kOk;
}

namespace {

CJBP_INLINE uint32_t applyoffset_delta(uint32_t start, uint16_t offset_delta) {
    // As per https://docs.oracle.com/javase/specs/jvms/se7/html/jvms-4.html#jvms-4.7.4, the all but the first frame
    // use the formula start + offset_delta + 1 to calculate the start of the frame, the first frame uses start +
    // offset_delta.
    return start + offset_delta + (start == 0 ? 0 : 1);
}

}  // namespace

Result StackMapFrame::Same::Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const {
    std::vector<VerificationTypeInfo> stack;
    if (this->stack_.has_value())
        stack.push_back(this->stack_.value());
    out = { applyoffset_delta(previous.Start(), this->offset_delta_), previous.LocalsPtr(), stack };
    return Result::kOk;
}

Result StackMapFrame::Chop::Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const {
    if (this->chopNum_ >= previous.Locals().size()) return Result::kErrCorrupt;
    auto locals = std::make_shared<std::vector<VerificationTypeInfo>>();
    locals->reserve(previous.Locals().size() - this->chopNum_);
    locals->insert(locals->end(), previous.Locals().begin(), previous.Locals().end() - this->chopNum_);
    out = { applyoffset_delta(previous.Start(), this->offset_delta_), std::move(locals), previous.Stack() };
    return Result::kOk;
}

Result StackMapFrame::Append::Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const {
    auto locals = std::make_shared<std::vector<VerificationTypeInfo>>();
    locals->reserve(previous.Locals().size() + this->locals_.size());
    locals->insert(locals->end(), previous.Locals().begin(), previous.Locals().end());
    locals->insert(locals->end(), this->locals_.begin(), this->locals_.end());
    out = { applyoffset_delta(previous.Start(), this->offset_delta_), std::move(locals), previous.Stack() };
    return Result::kOk;
}

Result StackMapFrame::Full::Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const {
    auto locals = std::make_shared<std::vector<VerificationTypeInfo>>(this->locals_);
    out = { applyoffset_delta(previous.Start(), this->offset_delta_), std::move(locals), this->stack_ };
    return Result::kOk;
}

std::string StackMapFrame::Same::ToString() const {
    switch (this->type_) {
        case Type::Same: return "Same: offset_delta=" + std::to_string(this->offset_delta_);
        case Type::SameExtended: return "Same Extended: offset_delta=" + std::to_string(this->offset_delta_);
        case Type::SameLocals1StackItem:
            return "Same Locals 1 Stack Item: offset_delta=" + std::to_string(this->offset_delta_) + ", info=" + this->stack_->ToString();
        case Type::SameLocals1StackItemExtended:
            return "Same Locals 1 Stack Item Extended: offset_delta=" + std::to_string(this->offset_delta_) + ", info=" + this->stack_->ToString();
        default: return "StackMapFrame::Same::ToString: Invalid type";
    }
}

std::string StackMapFrame::Chop::ToString() const {
    return "Chop: offset_delta=" + std::to_string(this->offset_delta_) + ", chopNum=" + std::to_string(this->chopNum_);
}

std::string StackMapFrame::Append::ToString() const {
    std::string result = "Append: offset_delta=" + std::to_string(this->offset_delta_);
    for (const auto &local : this->locals_) {
        result += '\n';
        result += indent(local.ToString(), 1);
    }
    return result;
}

std::string StackMapFrame::Full::ToString() const {
    std::string result = "Full: offset_delta=" + std::to_string(this->offset_delta_);
    for (const auto &local : this->locals_) {
        result += '\n';
        result += indent(local.ToString(), 1);
    }
    for (const auto &stack : this->stack_) {
        result += '\n';
        result += indent(stack.ToString(), 1);
    }
    return result;
}

Result StackMapFrame::Read(std::istream &s, std::unique_ptr<StackMapFrame> &out) {
    uint8_t rawType;
    CJBP_RET_IF_ERR(ReadBigEndian<uint8_t>(s, rawType));
    if (rawType == 255)
        return Full::Read(s, out);
    if (rawType >= 252)
        return Append::Read(s, rawType, out);
    if (rawType == 251)
        return Same::Read(s, Type::SameExtended, rawType, out);
    if (rawType >= 248)
        return Chop::Read(s, rawType, out);
    if (rawType == 247)
        return Same::Read(s, Type::SameLocals1StackItemExtended, rawType, out);
    if (rawType >= 64)
        return Same::Read(s, Type::SameLocals1StackItem, rawType, out);
    return Same::Read(s, Type::Same, rawType, out);
}

Result StackMapTableAttributeInfo::Read(std::istream &s, std::unique_ptr<AttributeInfo> &out) {
    uint16_t entry_count;
    CJBP_RET_IF_ERR(ReadBigEndian<uint16_t>(s, entry_count));
    std::vector<std::unique_ptr<StackMapFrame>> entries(entry_count);
    for (uint16_t i = 0; i < entry_count; i++) {
        CJBP_RET_IF_ERR(StackMapFrame::Read(s, entries[i]));
    }
    out = std::make_unique<StackMapTableAttributeInfo>(std::move(entries));
    return Result::kOk;
}

std::string StackMapTableAttributeInfo::ToString(const ConstantPool &) {
    std::string result;
    for (const auto &entry : this->entries_) {
        result += '\n';
        result += indent(entry->ToString(), 1);
    }
    return "Stack Map Table Attribute:" + result;
}

}  // namespace cjbp
