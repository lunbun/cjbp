#include "cjbp/control_flow_graph.h"

#include <queue>
#include <stdexcept>
#include <string>

#include "cjbp/code_attribute.h"
#include "cjbp/code_iterator.h"
#include "string_util.h"

namespace cjbp {

AbsoluteStackMapFrame::AbsoluteStackMapFrame() : start_(0) { this->locals_ = std::make_shared<std::vector<VerificationTypeInfo>>(); }

AbsoluteStackMapFrame::AbsoluteStackMapFrame(uint32_t start, std::shared_ptr<std::vector<VerificationTypeInfo>> locals,
                                             std::vector<VerificationTypeInfo> stack) :
    start_(start), locals_(std::move(locals)), stack_(std::move(stack)) { }

AbsoluteStackMapFrame::~AbsoluteStackMapFrame() noexcept = default;

BasicBlock::BasicBlock(AbsoluteStackMapFrame stack_map, uint32_t end, std::vector<uint32_t> successors, std::vector<uint32_t> predecessors) :
    stack_map_(std::move(stack_map)), end_(end), successors_(std::move(successors)), predecessors_(std::move(predecessors)) { }



namespace {

CJBP_INLINE bool isBranchInsn(uint8_t opcode) {
    return (Opcode::IfEq <= opcode && opcode <= Opcode::Ret) || opcode == Opcode::IfNull || opcode == Opcode::IfNonNull;
}

CJBP_INLINE std::vector<uint32_t> successors(CodeIterator iterator, uint32_t index) {
    uint8_t opcode = iterator[index];
    switch (opcode) {
        case Opcode::Goto: return { index + iterator.Read<int16_t>(index + 1) };
        case Opcode::Jsr:
            return { index + iterator.Read<int16_t>(index + 1), index + 3 };
            // TODO: not supported
        case Opcode::TableSwitch: abort();
        case Opcode::LookupSwitch: abort();
        case Opcode::IfEq:
        case Opcode::IfNe:
        case Opcode::IfLt:
        case Opcode::IfGe:
        case Opcode::IfGt:
        case Opcode::IfLe:
        case Opcode::IfICmpEq:
        case Opcode::IfICmpNe:
        case Opcode::IfICmpLt:
        case Opcode::IfICmpGe:
        case Opcode::IfICmpGt:
        case Opcode::IfICmpLe:
        case Opcode::IfACmpEq:
        case Opcode::IfACmpNe:
        case Opcode::IfNull:
        case Opcode::IfNonNull: return { index + iterator.Read<int16_t>(index + 1), index + 3 };
        case Opcode::Return:
        case Opcode::AReturn:
        case Opcode::DReturn:
        case Opcode::FReturn:
        case Opcode::IReturn:
        case Opcode::LReturn: return {};
        default: return { iterator.Peek() };
    }
}

}  // namespace

Result ControlFlowGraph::Build(const CodeAttributeInfo &code, std::unique_ptr<ControlFlowGraph> &out) {
    const StackMapTableAttributeInfo *stackMap = code.StackMap();
    AbsoluteStackMapFrame frame;
    std::map<uint32_t, BasicBlock> blocks;
    if (stackMap == nullptr) {
        // Implicit stack map table (i.e. single basic block)
        blocks.emplace(0, BasicBlock(std::move(frame), code.Code().size(), {}, {}));
    } else {
        // Explicit stack map table
        for (const auto &entry : stackMap->Entries()) {
            AbsoluteStackMapFrame next_frame;
            CJBP_RET_IF_ERR(entry->Apply(frame, next_frame));
            blocks.emplace(frame.Start(), BasicBlock(std::move(frame), next_frame.Start(), {}, {}));
            frame = std::move(next_frame);
        }

        // Add the last frame
        blocks.emplace(frame.Start(), BasicBlock(std::move(frame), code.Code().size(), {}, {}));

        // For some reason, StackMapTable basic blocks do not terminate at branch instructions, so we need to split them
        // manually (we also add successors for the branch instructions).
        CodeIterator iterator = code.CreateIterator();
        std::queue<uint32_t> unanalyzedBlocks;
        for (auto &[start, block] : blocks) unanalyzedBlocks.push(start);
        while (!unanalyzedBlocks.empty()) {
            uint32_t start = unanalyzedBlocks.front();
            unanalyzedBlocks.pop();

            BasicBlock &block = blocks.at(start);
            iterator.MoveTo(start);
            uint32_t index;
            while (!iterator.IsEOF() && iterator.Peek() < block.End()) {
                CJBP_RET_IF_ERR(iterator.Next(index));
                if (!isBranchInsn(iterator[index]))
                    continue;

                uint32_t nextIndex = iterator.Peek();
                if (nextIndex < block.End()) {
                    // Split the block
                    AbsoluteStackMapFrame newFrame = block.StackMap();
                    newFrame.SetStart(nextIndex);
                    blocks.emplace(newFrame.Start(), BasicBlock(std::move(newFrame), block.End(), {}, {}));

                    block.SetEnd(nextIndex);
                    unanalyzedBlocks.push(nextIndex);
                    break;
                }
            }

            // Add successors
            block.SetSuccessors(successors(iterator, index));
        }

        // Add predecessors
        for (auto &[start, block] : blocks) {
            for (uint32_t successor : block.Successors()) blocks.at(successor).AddPredecessor(start);
        }
    }

    out = std::make_unique<ControlFlowGraph>(std::move(blocks));
    return Result::kOk;
}

std::string ControlFlowGraph::ToString(const CodeAttributeInfo &code) const {
    CodeIterator iterator = code.CreateIterator();
    std::string result = "Control Flow Graph:";
    for (const auto &[start, block] : this->blocks_) {
        result += '\n';
        result += indent("Block " + std::to_string(start) + ':', 1);

        iterator.MoveTo(start);
        uint32_t index;
        while (!iterator.IsEOF()) {
            Result iterator_res = iterator.Next(index);
            if (iterator_res != Result::kOk)
                return ResultToString(iterator_res);
            if (index >= block.End())
                break;
            result += '\n';
            result += indent(std::to_string(index) + ": " + iterator.ToString(index), 2);
        }
    }
    return result;
}

}  // namespace cjbp
