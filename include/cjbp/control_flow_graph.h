#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <vector>

#include "inline.h"
#include "types.h"

namespace cjbp {

class CodeAttributeInfo;
class VerificationTypeInfo;

class AbsoluteStackMapFrame {
public:
    AbsoluteStackMapFrame();
    AbsoluteStackMapFrame(uint32_t start, std::shared_ptr<std::vector<VerificationTypeInfo>> locals,
                          std::vector<VerificationTypeInfo> stack);
    ~AbsoluteStackMapFrame() noexcept;

    AbsoluteStackMapFrame(const AbsoluteStackMapFrame &) = default;
    AbsoluteStackMapFrame(AbsoluteStackMapFrame &&) = default;
    AbsoluteStackMapFrame &operator=(const AbsoluteStackMapFrame &) = default;
    AbsoluteStackMapFrame &operator=(AbsoluteStackMapFrame &&) = default;

    CJBP_INLINE uint32_t Start() const { return this->start_; }
    CJBP_INLINE const std::vector<VerificationTypeInfo> &Locals() const { return *this->locals_; }
    CJBP_INLINE const std::vector<VerificationTypeInfo> &Stack() const { return this->stack_; }
    CJBP_INLINE const std::shared_ptr<std::vector<VerificationTypeInfo>> &LocalsPtr() const { return this->locals_; }

protected:
    friend class ControlFlowGraph;

    void SetStart(uint32_t start) { this->start_ = start; }

private:
    uint32_t start_;
    std::shared_ptr<std::vector<VerificationTypeInfo>> locals_;
    std::vector<VerificationTypeInfo> stack_;
};

class BasicBlock {
public:
    BasicBlock(AbsoluteStackMapFrame stack_map, uint32_t end, std::vector<uint32_t> successors,
               std::vector<uint32_t> predecessors);

    BasicBlock(const BasicBlock &) = delete;
    BasicBlock(BasicBlock &&) = default;
    BasicBlock &operator=(const BasicBlock &) = delete;
    BasicBlock &operator=(BasicBlock &&) = default;

    CJBP_INLINE const AbsoluteStackMapFrame &StackMap() const { return this->stack_map_; }
    CJBP_INLINE uint32_t Start() const { return this->stack_map_.Start(); }
    CJBP_INLINE uint32_t End() const { return this->end_; }
    CJBP_INLINE const std::vector<VerificationTypeInfo> &Locals() const { return this->stack_map_.Locals(); }
    CJBP_INLINE const std::vector<VerificationTypeInfo> &Stack() const { return this->stack_map_.Stack(); }
    CJBP_INLINE const std::vector<uint32_t> &Successors() const { return this->successors_; }
    CJBP_INLINE const std::vector<uint32_t> &Predecessors() const { return this->predecessors_; }

protected:
    friend class ControlFlowGraph;

    CJBP_INLINE void SetEnd(uint32_t end) { this->end_ = end; }
    CJBP_INLINE void SetSuccessors(std::vector<uint32_t> successors) { this->successors_ = std::move(successors); }
    CJBP_INLINE void AddPredecessor(uint32_t predecessor) { this->predecessors_.push_back(predecessor); }

private:
    AbsoluteStackMapFrame stack_map_;
    uint32_t end_;  // Exclusive
    std::vector<uint32_t> successors_;
    std::vector<uint32_t> predecessors_;
};

class ControlFlowGraph {
public:
    static Result Build(const CodeAttributeInfo &code, std::unique_ptr<ControlFlowGraph> &out);

    CJBP_INLINE ControlFlowGraph(std::map<uint32_t, BasicBlock> blocks) : blocks_(std::move(blocks)) { }

    CJBP_INLINE const BasicBlock &Block(uint32_t start) const { return this->blocks_.at(start); }

    std::string ToString(const CodeAttributeInfo &code) const;

private:
    std::map<uint32_t, BasicBlock> blocks_;
};

} // namespace cjbp
