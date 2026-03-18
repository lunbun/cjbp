#include "cjbp/constant_pool.h"

#include <algorithm>
#include <optional>
#include <sstream>

#include "cjbp/types.h"
#include "string_util.h"

namespace cjbp {

class ConstantPool::Entry {
public:
    static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    virtual ~Entry() = default;

    virtual Tag tag() const = 0;
    virtual std::string toString(const ConstantPool &constant_pool) const = 0;

    // Verify that the entry is valid, and perform any other necessary post-parsing operations.
    virtual Result PostParse(const ConstantPool &) { return Result::kOk; }
};

class ConstantPool::Utf8Entry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit Utf8Entry(std::string_view value) : value_(value) { }
    ~Utf8Entry() override = default;

    Tag tag() const override { return Tag::Utf8; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE std::string_view value() const { return this->value_; }

private:
    std::string_view value_;
};

class ConstantPool::IntegerEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit IntegerEntry(int32_t value) : value_(value) { }
    ~IntegerEntry() override = default;

    Tag tag() const override { return Tag::Integer; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE int32_t value() const { return this->value_; }

private:
    int32_t value_;
};

class ConstantPool::FloatEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit FloatEntry(float value) : value_(value) { }
    ~FloatEntry() override = default;

    Tag tag() const override { return Tag::Float; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE float value() const { return this->value_; }

private:
    float value_;
};

class ConstantPool::LongEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit LongEntry(int64_t value) : value_(value) { }
    ~LongEntry() override = default;

    Tag tag() const override { return Tag::Long; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE int64_t value() const { return this->value_; }

private:
    int64_t value_;
};

class ConstantPool::DoubleEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit DoubleEntry(double value) : value_(value) { }
    ~DoubleEntry() override = default;

    Tag tag() const override { return Tag::Double; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE double value() const { return this->value_; }

private:
    double value_;
};

class ConstantPool::ClassEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit ClassEntry(uint16_t nameIndex) : nameIndex_(nameIndex) { }
    ~ClassEntry() override = default;

    Tag tag() const override { return Tag::Class; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t nameIndex() const { return this->nameIndex_; }
    CJBP_INLINE std::string_view fqnName() const { return this->fqnName_; }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t nameIndex_;
    std::string fqnName_;
};

class ConstantPool::StringEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit StringEntry(uint16_t stringIndex) : stringIndex_(stringIndex) { }
    ~StringEntry() override = default;

    Tag tag() const override { return Tag::String; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t stringIndex() const { return this->stringIndex_; }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t stringIndex_;
};

class ConstantPool::FieldRefEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit FieldRefEntry(uint16_t classIndex, uint16_t nameAndTypeIndex) :
        classIndex_(classIndex), nameAndTypeIndex_(nameAndTypeIndex) { }
    ~FieldRefEntry() override = default;

    Tag tag() const override { return Tag::FieldRef; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t classIndex() const { return this->classIndex_; }
    CJBP_INLINE uint16_t nameAndTypeIndex() const { return this->nameAndTypeIndex_; }
    CJBP_INLINE const Descriptor &descriptor() const { return this->descriptor_.value(); }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t classIndex_;
    uint16_t nameAndTypeIndex_;
    std::optional<Descriptor> descriptor_;
};

class ConstantPool::MethodRefEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit MethodRefEntry(uint16_t classIndex, uint16_t nameAndTypeIndex) :
        classIndex_(classIndex), nameAndTypeIndex_(nameAndTypeIndex) { }
    ~MethodRefEntry() override = default;

    Tag tag() const override { return Tag::MethodRef; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t classIndex() const { return this->classIndex_; }
    CJBP_INLINE uint16_t nameAndTypeIndex() const { return this->nameAndTypeIndex_; }
    CJBP_INLINE const MethodDescriptor &descriptor() const { return this->descriptor_.value(); }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t classIndex_;
    uint16_t nameAndTypeIndex_;
    std::optional<MethodDescriptor> descriptor_;
};

class ConstantPool::InterfaceMethodRefEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit InterfaceMethodRefEntry(uint16_t classIndex, uint16_t nameAndTypeIndex) :
        classIndex_(classIndex), nameAndTypeIndex_(nameAndTypeIndex) { }
    ~InterfaceMethodRefEntry() override = default;

    Tag tag() const override { return Tag::InterfaceMethodRef; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t classIndex() const { return this->classIndex_; }
    CJBP_INLINE uint16_t nameAndTypeIndex() const { return this->nameAndTypeIndex_; }
    CJBP_INLINE const MethodDescriptor &descriptor() const { return this->descriptor_.value(); }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t classIndex_;
    uint16_t nameAndTypeIndex_;
    std::optional<MethodDescriptor> descriptor_;
};

class ConstantPool::NameAndTypeEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit NameAndTypeEntry(uint16_t nameIndex, uint16_t descriptorIndex) : nameIndex_(nameIndex), descriptorIndex_(descriptorIndex) { }
    ~NameAndTypeEntry() override = default;

    Tag tag() const override { return Tag::NameAndType; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t nameIndex() const { return this->nameIndex_; }
    CJBP_INLINE uint16_t descriptorIndex() const { return this->descriptorIndex_; }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t nameIndex_;
    uint16_t descriptorIndex_;
};

class ConstantPool::MethodHandleEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit MethodHandleEntry(uint8_t referenceKind, uint16_t referenceIndex) :
        referenceKind_(referenceKind), referenceIndex_(referenceIndex) { }
    ~MethodHandleEntry() override = default;

    Tag tag() const override { return Tag::MethodHandle; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint8_t referenceKind() const { return this->referenceKind_; }
    CJBP_INLINE uint16_t referenceIndex() const { return this->referenceIndex_; }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint8_t referenceKind_;
    uint16_t referenceIndex_;
};

class ConstantPool::MethodTypeEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit MethodTypeEntry(uint16_t descriptorIndex) : descriptorIndex_(descriptorIndex) { }
    ~MethodTypeEntry() override = default;

    Tag tag() const override { return Tag::MethodType; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t descriptorIndex() const { return this->descriptorIndex_; }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t descriptorIndex_;
};

class ConstantPool::InvokeDynamicEntry : public Entry {
public:
    CJBP_INLINE static Result Read(InputStream &s, std::unique_ptr<Entry> &out);

    CJBP_INLINE explicit InvokeDynamicEntry(uint16_t bootstrapMethodAttrIndex, uint16_t nameAndTypeIndex) :
        bootstrapMethodAttrIndex_(bootstrapMethodAttrIndex), nameAndTypeIndex_(nameAndTypeIndex) { }
    ~InvokeDynamicEntry() override = default;

    Tag tag() const override { return Tag::InvokeDynamic; }
    std::string toString(const ConstantPool &constant_pool) const override;
    CJBP_INLINE uint16_t bootstrapMethodAttrIndex() const { return this->bootstrapMethodAttrIndex_; }
    CJBP_INLINE uint16_t nameAndTypeIndex() const { return this->nameAndTypeIndex_; }

    Result PostParse(const ConstantPool &constant_pool) override;

private:
    uint16_t bootstrapMethodAttrIndex_;
    uint16_t nameAndTypeIndex_;
};

CJBP_INLINE bool ConstantPool::IsValidEntry(uint16_t index, Tag tag) const {
    if (index == 0 || index >= this->entries_.size() + 1) {
        return false;
    }

    const Entry *entry = this->entries_[index - 1].get();
    return entry != nullptr && entry->tag() == tag;
}

CJBP_INLINE const ConstantPool::Entry &ConstantPool::operator[](uint16_t index) const { return *this->entries_[index - 1]; }

Result ConstantPool::ClassEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->nameIndex_, Tag::Utf8))
        return Result::kErrCorrupt;

    std::string name(constant_pool.Utf8(this->nameIndex_));
    std::replace(name.begin(), name.end(), '/', '.');
    this->fqnName_ = std::move(name);
    return Result::kOk;
}

Result ConstantPool::StringEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->stringIndex_, Tag::Utf8))
        return Result::kErrCorrupt;
    return Result::kOk;
}

Result ConstantPool::FieldRefEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->classIndex_, Tag::Class))
        return Result::kErrCorrupt;
    if (!constant_pool.IsValidEntry(this->nameAndTypeIndex_, Tag::NameAndType))
        return Result::kErrCorrupt;
    Descriptor desc;
    CJBP_RET_IF_ERR(Descriptor::Read(constant_pool.Type(this->nameAndTypeIndex_), desc));
    descriptor_ = std::move(desc);
    return Result::kOk;
}

Result ConstantPool::MethodRefEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->classIndex_, Tag::Class))
        return Result::kErrCorrupt;
    if (!constant_pool.IsValidEntry(this->nameAndTypeIndex_, Tag::NameAndType))
        return Result::kErrCorrupt;
    MethodDescriptor desc;
    CJBP_RET_IF_ERR(MethodDescriptor::Read(constant_pool.Type(this->nameAndTypeIndex_), desc));
    descriptor_ = std::move(desc);
    return Result::kOk;
}

Result ConstantPool::InterfaceMethodRefEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->classIndex_, Tag::Class))
        return Result::kErrCorrupt;
    if (!constant_pool.IsValidEntry(this->nameAndTypeIndex_, Tag::NameAndType))
        return Result::kErrCorrupt;
    MethodDescriptor desc;
    CJBP_RET_IF_ERR(MethodDescriptor::Read(constant_pool.Type(this->nameAndTypeIndex_), desc));
    descriptor_ = std::move(desc);
    return Result::kOk;
}

Result ConstantPool::NameAndTypeEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->nameIndex_, Tag::Utf8))
        return Result::kErrCorrupt;
    if (!constant_pool.IsValidEntry(this->descriptorIndex_, Tag::Utf8))
        return Result::kErrCorrupt;
    return Result::kOk;
}

Result ConstantPool::MethodHandleEntry::PostParse(const ConstantPool &constant_pool) {
    if (this->referenceKind_ < 1 || this->referenceKind_ > 9) {
        return Result::kErrCorrupt;
    }
    if (!constant_pool.IsValidEntry(this->referenceIndex_, Tag::FieldRef) && !constant_pool.IsValidEntry(this->referenceIndex_, Tag::MethodRef) &&
        !constant_pool.IsValidEntry(this->referenceIndex_, Tag::InterfaceMethodRef)) {
        return Result::kErrCorrupt;
    }
    return Result::kOk;
}

Result ConstantPool::MethodTypeEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->descriptorIndex_, Tag::Utf8))
        return Result::kErrCorrupt;
    return Result::kOk;
}

Result ConstantPool::InvokeDynamicEntry::PostParse(const ConstantPool &constant_pool) {
    if (!constant_pool.IsValidEntry(this->nameAndTypeIndex_, Tag::NameAndType))
        return Result::kErrCorrupt;
    return Result::kOk;
}

std::string ConstantPool::Utf8Entry::toString(const ConstantPool &) const {
    std::string s(value_);
    return "Utf8: \"" + escape(s) + '"';
}

std::string ConstantPool::IntegerEntry::toString(const ConstantPool &) const { return "Integer: " + std::to_string(this->value_); }

std::string ConstantPool::FloatEntry::toString(const ConstantPool &) const { return "Float: " + std::to_string(this->value_); }

std::string ConstantPool::LongEntry::toString(const ConstantPool &) const { return "Long: " + std::to_string(this->value_); }

std::string ConstantPool::DoubleEntry::toString(const ConstantPool &) const { return "Double: " + std::to_string(this->value_); }

std::string ConstantPool::ClassEntry::toString(const ConstantPool &) const { return "Class: " + this->fqnName_; }

std::string ConstantPool::StringEntry::toString(const ConstantPool &constant_pool) const {
    return "String: \"" + escape(std::string(constant_pool.Utf8(this->stringIndex_))) + '"';
}

std::string ConstantPool::FieldRefEntry::toString(const ConstantPool &constant_pool) const {
    return "FieldRef: " + std::string(constant_pool.Class(this->classIndex_)) + ' ' + std::string(constant_pool.Name(this->nameAndTypeIndex_)) + ' ' +
           std::string(constant_pool.Type(this->nameAndTypeIndex_));
}

std::string ConstantPool::MethodRefEntry::toString(const ConstantPool &constant_pool) const {
    return "MethodRef: " + std::string(constant_pool.Class(this->classIndex_)) + ' ' + std::string(constant_pool.Name(this->nameAndTypeIndex_)) +
           ' ' + std::string(constant_pool.Type(this->nameAndTypeIndex_));
}

std::string ConstantPool::InterfaceMethodRefEntry::toString(const ConstantPool &constant_pool) const {
    return "InterfaceMethodRef: " + std::string(constant_pool.Class(this->classIndex_)) + ' ' +
           std::string(constant_pool.Name(this->nameAndTypeIndex_)) + ' ' + std::string(constant_pool.Type(this->nameAndTypeIndex_));
}

std::string ConstantPool::NameAndTypeEntry::toString(const ConstantPool &constant_pool) const {
    return "NameAndType: " + std::string(constant_pool.Utf8(this->nameIndex_)) + ' ' + std::string(constant_pool.Utf8(this->descriptorIndex_));
}

std::string ConstantPool::MethodHandleEntry::toString(const ConstantPool &) const { return "MethodHandle: " + std::to_string(this->referenceIndex_); }

std::string ConstantPool::MethodTypeEntry::toString(const ConstantPool &constant_pool) const {
    return "MethodType: " + std::string(constant_pool.Type(this->descriptorIndex_));
}

std::string ConstantPool::InvokeDynamicEntry::toString(const ConstantPool &constant_pool) const {
    return "InvokeDynamic: " + std::to_string(this->bootstrapMethodAttrIndex_) + ' ' + std::string(constant_pool.Name(this->nameAndTypeIndex_)) +
           ' ' + std::string(constant_pool.Type(this->nameAndTypeIndex_));
}

CJBP_INLINE Result ConstantPool::Utf8Entry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t length;
    CJBP_RET_IF_ERR(s.NextU2(length));
    const u1 *data;
    CJBP_RET_IF_ERR(s.NextBytes(length, data));
    std::string_view view(reinterpret_cast<const char *>(data), length);
    out = std::make_unique<Utf8Entry>(view);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::IntegerEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    u4 val;
    CJBP_RET_IF_ERR(s.NextU4(val));
    out = std::make_unique<IntegerEntry>(*reinterpret_cast<int32_t *>(&val));
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::FloatEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    union {
        u4 u32;
        float f32;
    };
    CJBP_RET_IF_ERR(s.NextU4(u32));
    out = std::make_unique<FloatEntry>(f32);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::LongEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    u4 low, high;
    CJBP_RET_IF_ERR(s.NextU4(high));
    CJBP_RET_IF_ERR(s.NextU4(low));
    uint64_t val = static_cast<uint64_t>(high) << 32ULL | low;
    out = std::make_unique<LongEntry>(*reinterpret_cast<int64_t *>(&val));
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::DoubleEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    u4 low, high;
    CJBP_RET_IF_ERR(s.NextU4(high));
    CJBP_RET_IF_ERR(s.NextU4(low));
    union {
        uint64_t u64;
        double f64;
    };
    u64 = static_cast<uint64_t>(high) << 32ULL | low;
    out = std::make_unique<DoubleEntry>(f64);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::ClassEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t name_index;
    CJBP_RET_IF_ERR(s.NextU2(name_index));
    out = std::make_unique<ClassEntry>(name_index);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::StringEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t string_index;
    CJBP_RET_IF_ERR(s.NextU2(string_index));
    out = std::make_unique<StringEntry>(string_index);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::FieldRefEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t classIndex, nameAndTypeIndex;
    CJBP_RET_IF_ERR(s.NextU2(classIndex));
    CJBP_RET_IF_ERR(s.NextU2(nameAndTypeIndex));
    out = std::make_unique<FieldRefEntry>(classIndex, nameAndTypeIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::MethodRefEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t classIndex, nameAndTypeIndex;
    CJBP_RET_IF_ERR(s.NextU2(classIndex));
    CJBP_RET_IF_ERR(s.NextU2(nameAndTypeIndex));
    out = std::make_unique<MethodRefEntry>(classIndex, nameAndTypeIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::InterfaceMethodRefEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t classIndex, nameAndTypeIndex;
    CJBP_RET_IF_ERR(s.NextU2(classIndex));
    CJBP_RET_IF_ERR(s.NextU2(nameAndTypeIndex));
    out = std::make_unique<InterfaceMethodRefEntry>(classIndex, nameAndTypeIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::NameAndTypeEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t nameIndex, descriptorIndex;
    CJBP_RET_IF_ERR(s.NextU2(nameIndex));
    CJBP_RET_IF_ERR(s.NextU2(descriptorIndex));
    out = std::make_unique<NameAndTypeEntry>(nameIndex, descriptorIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::MethodHandleEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint8_t referenceKind;
    uint16_t referenceIndex;
    CJBP_RET_IF_ERR(s.NextU1(referenceKind));
    CJBP_RET_IF_ERR(s.NextU2(referenceIndex));
    out = std::make_unique<MethodHandleEntry>(referenceKind, referenceIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::MethodTypeEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t descriptorIndex;
    CJBP_RET_IF_ERR(s.NextU2(descriptorIndex));
    out = std::make_unique<MethodTypeEntry>(descriptorIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::InvokeDynamicEntry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    uint16_t bootstrapMethodAttrIndex, nameAndTypeIndex;
    CJBP_RET_IF_ERR(s.NextU2(bootstrapMethodAttrIndex));
    CJBP_RET_IF_ERR(s.NextU2(nameAndTypeIndex));
    out = std::make_unique<InvokeDynamicEntry>(bootstrapMethodAttrIndex, nameAndTypeIndex);
    return Result::kOk;
}

CJBP_INLINE Result ConstantPool::Entry::Read(InputStream &s, std::unique_ptr<Entry> &out) {
    u1 tag;
    CJBP_RET_IF_ERR(s.NextU1(tag));
    switch (static_cast<Tag>(tag)) {
        case Tag::Utf8: return Utf8Entry::Read(s, out);
        case Tag::Integer: return IntegerEntry::Read(s, out);
        case Tag::Float: return FloatEntry::Read(s, out);
        case Tag::Long: return LongEntry::Read(s, out);
        case Tag::Double: return DoubleEntry::Read(s, out);
        case Tag::Class: return ClassEntry::Read(s, out);
        case Tag::String: return StringEntry::Read(s, out);
        case Tag::FieldRef: return FieldRefEntry::Read(s, out);
        case Tag::MethodRef: return MethodRefEntry::Read(s, out);
        case Tag::InterfaceMethodRef: return InterfaceMethodRefEntry::Read(s, out);
        case Tag::NameAndType: return NameAndTypeEntry::Read(s, out);
        case Tag::MethodHandle: return MethodHandleEntry::Read(s, out);
        case Tag::MethodType: return MethodTypeEntry::Read(s, out);
        case Tag::InvokeDynamic: return InvokeDynamicEntry::Read(s, out);
        default: return Result::kErrCorrupt;
    }
}

Result ConstantPool::Read(InputStream &s, std::unique_ptr<ConstantPool> &out) {
    uint16_t count;
    CJBP_RET_IF_ERR(s.NextU2(count));
    if (count == 0)
        return Result::kErrCorrupt;

    std::vector<std::unique_ptr<Entry>> entries(count - 1);
    for (uint16_t i = 1; i < count;) {
        std::unique_ptr<Entry> entry;
        CJBP_RET_IF_ERR(Entry::Read(s, entry));

        Tag tag = entry->tag();
        entries[i - 1] = std::move(entry);

        i += (tag == Tag::Long || tag == Tag::Double) ? 2 : 1;
    }

    std::unique_ptr<ConstantPool> constant_pool = std::make_unique<ConstantPool>(std::move(entries));
    for (const auto &entry : constant_pool->entries_) {
        if (entry != nullptr)
            CJBP_RET_IF_ERR(entry->PostParse(*constant_pool));
    }

    out = std::move(constant_pool);
    return Result::kOk;
}

ConstantPool::ConstantPool(std::vector<std::unique_ptr<Entry>> entries) : entries_(std::move(entries)) { }

ConstantPool::~ConstantPool() noexcept = default;

ConstantPool::Tag ConstantPool::GetTag(uint16_t index) const {
    if (index == 0 || index >= this->entries_.size() + 1 || this->entries_[index - 1] == nullptr)
        return Tag::Invalid;
    return this->entries_[index - 1]->tag();
}

std::string_view ConstantPool::Utf8(uint16_t index) const { return static_cast<const Utf8Entry &>(this->operator[](index)).value(); }

int32_t ConstantPool::Integer(uint16_t index) const { return static_cast<const IntegerEntry &>(this->operator[](index)).value(); }

float ConstantPool::Float(uint16_t index) const { return static_cast<const FloatEntry &>(this->operator[](index)).value(); }

int64_t ConstantPool::Long(uint16_t index) const { return static_cast<const LongEntry &>(this->operator[](index)).value(); }

double ConstantPool::Double(uint16_t index) const { return static_cast<const DoubleEntry &>(this->operator[](index)).value(); }

std::string_view ConstantPool::ClassRaw(uint16_t index) const {
    return this->Utf8(static_cast<const ClassEntry &>(this->operator[](index)).nameIndex());
}

std::string_view ConstantPool::Class(uint16_t index) const { return static_cast<const ClassEntry &>(this->operator[](index)).fqnName(); }

std::string_view ConstantPool::String(uint16_t index) const {
    return this->Utf8(static_cast<const StringEntry &>(this->operator[](index)).stringIndex());
}

std::string_view ConstantPool::FieldRefClass(uint16_t index) const {
    return this->Class(static_cast<const FieldRefEntry &>(this->operator[](index)).classIndex());
}

std::string_view ConstantPool::FieldRefName(uint16_t index) const {
    return this->Name(static_cast<const FieldRefEntry &>(this->operator[](index)).nameAndTypeIndex());
}

std::string_view ConstantPool::FieldRefType(uint16_t index) const {
    return this->Type(static_cast<const FieldRefEntry &>(this->operator[](index)).nameAndTypeIndex());
}

const Descriptor &ConstantPool::FieldRefDesc(uint16_t index) const {
    return static_cast<const FieldRefEntry &>(this->operator[](index)).descriptor();
}

std::string_view ConstantPool::MethodRefClass(uint16_t index) const {
    return this->Class(static_cast<const MethodRefEntry &>(this->operator[](index)).classIndex());
}

std::string_view ConstantPool::MethodRefName(uint16_t index) const {
    return this->Name(static_cast<const MethodRefEntry &>(this->operator[](index)).nameAndTypeIndex());
}

std::string_view ConstantPool::MethodRefType(uint16_t index) const {
    return this->Type(static_cast<const MethodRefEntry &>(this->operator[](index)).nameAndTypeIndex());
}

const MethodDescriptor &ConstantPool::MethodRefDesc(uint16_t index) const {
    return static_cast<const MethodRefEntry &>(this->operator[](index)).descriptor();
}

std::string_view ConstantPool::InterfaceMethodRefClass(uint16_t index) const {
    return this->Class(static_cast<const InterfaceMethodRefEntry &>(this->operator[](index)).classIndex());
}

std::string_view ConstantPool::InterfaceMethodRefName(uint16_t index) const {
    return this->Name(static_cast<const InterfaceMethodRefEntry &>(this->operator[](index)).nameAndTypeIndex());
}

std::string_view ConstantPool::InterfaceMethodRefType(uint16_t index) const {
    return this->Type(static_cast<const InterfaceMethodRefEntry &>(this->operator[](index)).nameAndTypeIndex());
}

const MethodDescriptor &ConstantPool::InterfaceMethodRefDesc(uint16_t index) const {
    return static_cast<const InterfaceMethodRefEntry &>(this->operator[](index)).descriptor();
}

std::string ConstantPool::ToString() const {
    std::string result;
    for (uint32_t i = 0; i < this->entries_.size(); i++) {
        const Entry *entry = this->entries_[i].get();
        if (entry == nullptr)
            continue;

        if (i != 0)
            result += '\n';
        result += std::to_string(i + 1) + ' ' + entry->toString(*this);
    }
    result = "Constant pool:\n" + indent(result, 1);
    return result;
}

std::string_view ConstantPool::Name(uint16_t index) const {
    return this->Utf8(static_cast<const NameAndTypeEntry &>(this->operator[](index)).nameIndex());
}

std::string_view ConstantPool::Type(uint16_t index) const {
    return this->Utf8(static_cast<const NameAndTypeEntry &>(this->operator[](index)).descriptorIndex());
}

}  // namespace cjbp
