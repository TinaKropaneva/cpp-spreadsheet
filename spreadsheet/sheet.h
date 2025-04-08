#pragma once

#include "cell.h"
#include "common.h"

#include <functional>
#include <unordered_set>

class Sheet : public SheetInterface {
public:
    ~Sheet() override;

    void SetCell(Position pos, std::string text) override;

    [[nodiscard]] const CellInterface* GetCell(Position pos) const override;
    CellInterface* GetCell(Position pos) override;

    void ClearCell(Position pos) override;

    [[nodiscard]] Size GetPrintableSize() const override;

    void PrintValues(std::ostream& output) const override;
    void PrintTexts(std::ostream& output) const override;

private:
    std::vector<std::vector<std::unique_ptr<Cell>>> cells_;
    Size size_;
    void ResizeCells(Position pos);
    void UpdateSize(Position pos);
    void RecalculateSize();
    void HandleFormulaCell(Position pos, std::unique_ptr<Cell>&& old_cell, const std::vector<Position>& old_ref_cells);
    void UpdateDependencies(Position pos, const std::vector<Position> &new_dependencies);
    bool HasCircularDependency(Position pos);
    void InvalidateCache(Position pos);

    struct PositionHasher {
        std::size_t operator()(const Position& pos) const {
            return std::hash<int>()(pos.row) * 31 * 31 + std::hash<int>()(pos.col) * 31;
        }
    };

    std::unordered_map<Position, std::unordered_set<Position, PositionHasher>, PositionHasher> direct_deps_;
    std::unordered_map<Position, std::unordered_set<Position, PositionHasher>, PositionHasher> reverse_deps_;
};
