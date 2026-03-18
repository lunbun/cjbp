#pragma once

#include <cassert>
#include <cstdint>
#include <vector>

#include "attribute.h"
#include "constant_pool.h"
#include "inline.h"

namespace cjbp {

class CodeIterator;
class ControlFlowGraph;
class AbsoluteStackMapFrame;
class StackMapTableAttributeInfo;

/**
 * CodeAttributeInfo represents the Code attribute of a method.
 */
class CodeAttributeInfo : public AttributeInfo {
public:
    static Result Read(InputStream &s, const ConstantPool &constant_pool, std::unique_ptr<AttributeInfo> &out);

    CodeAttributeInfo(uint16_t max_stack, uint16_t max_locals, u4 code_length, const u1 *code, StackMapTableAttributeInfo *stack_map_table,
                      std::vector<std::unique_ptr<AttributeInfo>> attributes);
    ~CodeAttributeInfo() override;

    /**
     * Creates an iterator to step through the code instruction-by-instruction.
     */
    CodeIterator CreateIterator() const;

    /**
     * Computes and caches a ControlFlowGraph for the method.
     *
     * Note: CFG calculation currently makes use of the StackMapTable attribute. This attribute was introduced in Java 6;
     * thus, class files compiled with Java 5 may produce incorrect CFGs.
     */
    Result GetCFG(ControlFlowGraph *&out);

    CJBP_INLINE uint16_t MaxStack() const { return this->max_stack_; }
    CJBP_INLINE uint16_t MaxLocals() const { return this->max_locals_; }
    CJBP_INLINE u4 CodeLength() const { return this->code_length_; }
    CJBP_INLINE const u1 *Code() const { return this->code_; }
    CJBP_INLINE const StackMapTableAttributeInfo *StackMap() const { return this->stack_map_table_; }
    CJBP_INLINE const std::vector<std::unique_ptr<AttributeInfo>> &Attributes() const { return this->attributes_; }

    Type GetType() const override { return Type::Code; }
    std::string ToString(const ConstantPool &constant_pool) override;

private:
    uint16_t max_stack_;
    uint16_t max_locals_;
    u4 code_length_;
    const u1 *code_;
    StackMapTableAttributeInfo *stack_map_table_; // May be nullptr
    std::vector<std::unique_ptr<AttributeInfo>> attributes_;
    std::unique_ptr<ControlFlowGraph> cfg_;
};



class VerificationTypeInfo {
public:
    enum class Tag : uint8_t {
        Top = 0,
        Integer = 1,
        Float = 2,
        Long = 4,
        Double = 3,
        Null = 5,
        UninitializedThis = 6,
        Object = 7,
        Uninitialized = 8,

        Invalid = 9
    };

    static Result Read(InputStream &s, VerificationTypeInfo &out);

    CJBP_INLINE VerificationTypeInfo() : tag_(Tag::Invalid), data_(0) { }

    CJBP_INLINE Tag GetTag() const { return this->tag_; }

    // @formatter:off
    CJBP_INLINE uint16_t ConstPoolIndex() const {
        assert(this->tag_ == Tag::Object);
        return this->data_;
    }
    CJBP_INLINE uint16_t Offset() const {
        assert(this->tag_ == Tag::Uninitialized);
        return this->data_;
    }
    // @formatter:on

    std::string ToString() const;

private:
    Tag tag_;
    uint16_t data_;

    CJBP_INLINE /* implicit */ VerificationTypeInfo(Tag tag) : tag_(tag), data_(0) { } // NOLINT(google-explicit-constructor)
    CJBP_INLINE /* implicit */ VerificationTypeInfo(Tag tag, uint16_t data) : tag_(tag), data_(data) {
        assert(tag == Tag::Object || tag == Tag::Uninitialized);
    }
};

class StackMapFrame {
public:
    enum class Type : uint8_t {
        Same = 0,
        SameLocals1StackItem = 64,
        SameLocals1StackItemExtended = 247,
        Chop = 248,
        SameExtended = 251,
        Append = 252,
        Full = 255
    };

    static Result Read(InputStream &s, std::unique_ptr<StackMapFrame> &out);

    virtual ~StackMapFrame() noexcept = default;

    virtual Result Apply(const AbsoluteStackMapFrame &previous, AbsoluteStackMapFrame &out) const = 0;
    virtual std::string ToString() const = 0;

private:
    class Same;
    class Chop;
    class Append;
    class Full;
};

class StackMapTableAttributeInfo : public AttributeInfo {
public:
    static Result Read(InputStream &s, std::unique_ptr<AttributeInfo> &out);

    CJBP_INLINE explicit StackMapTableAttributeInfo(std::vector<std::unique_ptr<StackMapFrame>> entries) : entries_(std::move(entries)) { }
    ~StackMapTableAttributeInfo() override = default;

    CJBP_INLINE const std::vector<std::unique_ptr<StackMapFrame>> &Entries() const { return this->entries_; }

    Type GetType() const override { return Type::StackMapTable; }
    std::string ToString(const ConstantPool &constant_pool) override;

private:
    std::vector<std::unique_ptr<StackMapFrame>> entries_;
};

} // namespace cjbp
