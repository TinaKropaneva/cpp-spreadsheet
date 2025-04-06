#include "sheet.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <stack>
#include <utility>

using namespace std::literals;

Sheet::~Sheet() = default;

void Sheet::ResizeCells(Position pos) {
    if (static_cast<int>(cells_.size()) <= pos.row) {
        cells_.resize(pos.row + 1);
    }
    if (static_cast<int>(cells_[pos.row].size()) <= pos.col) {
        cells_[pos.row].resize(pos.col + 1);
    }
}

void Sheet::UpdateSize(Position pos) {
    size_.rows = std::max(size_.rows, pos.row + 1);
    size_.cols = std::max(size_.cols, pos.col + 1);
}

void Sheet::RecalculateSize() {
    size_ = {0, 0};
    for (int row = 0; row < static_cast<int>(cells_.size()); ++row) {
        for (int col = 0; col < static_cast<int>(cells_[row].size()); ++col) {
            if (cells_[row][col]) {
                size_.rows = std::max(size_.rows, row + 1);
                size_.cols = std::max(size_.cols, col + 1);
            }
        }
    }
}

void Sheet::UpdateDependencies(Position pos, const std::vector<Position>& referenced_cells) {
    if (!referenced_cells.empty()) {
        cell_to_cells_[pos].clear();
        cell_to_cells_[pos].insert(referenced_cells.begin(), referenced_cells.end());
    }
    /*
    Возможно, я уже ничего не понимаю, так как к дедлайну всё писалось в духе "лишь бы прошли тесты" (и сейчас многое в тумане ещё).
    В cell_to_cells_ ключ это позиция ячейки, а значение — сет позиций ячеек, от которых она зависит,
    и получается, что достаточно обновить так, убрав дубликаты из вектора, который получаем из метода GetReferencedCells().
    Тренажёр не снабжён тестами, которые как-то спотыкаются на этом месте (после правок всегда прогоняю решение там), но
    если всё ещё неправильно, то можете, пожалуйста, подсказать, что я делаю не так и что может пойти не так?
    Простите, что я такой проблемный студент, и спасибо за всю помощь и комментарии, всегда узнаю что-то новое, этот
    курс — мой первый опыт программирования, и было здорово учиться у вас (надеюсь, уместно выразить благодарность в комментариях).
     */
    InvalidateCache(pos);
}

void Sheet::InvalidateCache(Position pos) {
    std::unordered_set<Position, PositionHasher> invalidated;
    std::queue<Position> queue;
    queue.push(pos);
    invalidated.insert(pos);

    while (!queue.empty()) {
        Position current_pos = queue.front();
        queue.pop();

        if (auto* cell = dynamic_cast<Cell*>(GetCell(current_pos))) {
            cell->InvalidateCellCache();
        }

        for (const auto& [cell, r_cells] : cell_to_cells_) {
            if (r_cells.count(current_pos) && !invalidated.count(cell)) {
                queue.push(cell);
                invalidated.insert(cell);
            }
        }
    }
}

bool Sheet::HasCircularDependency(Position start_pos) {
    const auto& referenced_cells = cells_[start_pos.row][start_pos.col]->GetReferencedCells();
    std::unordered_set<Position, PositionHasher> visited;
    std::stack<Position> stack;

    for (const auto& pos : referenced_cells) {
        stack.push(pos);
    }

    while (!stack.empty()) {
        Position current = stack.top();
        stack.pop();

        if (current == start_pos) {
            return true;
        }

        if (!visited.insert(current).second) {
            continue;
        }

        if (cell_to_cells_.count(current)) {
            for (const auto& cell : cell_to_cells_.at(current)) {
                stack.push(cell);
            }
        }
    }
    return false;
}

void Sheet::HandleFormulaCell(Position pos, std::unique_ptr<Cell>& old_cell, const std::vector<Position>& old_ref_cells) {
    std::vector<Position> referenced_cells = cells_[pos.row][pos.col]->GetReferencedCells();

    for (const auto cell_pos : referenced_cells) {
        if (cell_pos == pos) {
            throw CircularDependencyException("Circular dependency"s);
        }
        ResizeCells(cell_pos);
        if (!GetCell(cell_pos)) {
            cells_[cell_pos.row][cell_pos.col] = std::make_unique<Cell>(*this);
            cells_[cell_pos.row][cell_pos.col]->Set("");
            UpdateDependencies(cell_pos, {});
        }
    }

    UpdateDependencies(pos, referenced_cells);

    if (HasCircularDependency(pos)) {
        UpdateDependencies(pos, old_ref_cells);
        if (old_cell) {
            cells_[pos.row][pos.col] = std::move(old_cell);
        } else {
            cells_[pos.row][pos.col].reset();
        }
        throw CircularDependencyException("Circular dependency");
    }
}

void Sheet::SetCell(Position pos, std::string text) {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Invalid position");
    }
    ResizeCells(pos);

    std::unique_ptr<Cell> old_cell;
    std::vector<Position> old_ref_cells;
    if (cells_[pos.row][pos.col]) {
        old_ref_cells = cells_[pos.row][pos.col]->GetReferencedCells();
        old_cell = std::move(cells_[pos.row][pos.col]);
    }

    cells_[pos.row][pos.col] = std::make_unique<Cell>(*this);
    try {
        cells_[pos.row][pos.col]->Set(text);
    } catch (...) {
        UpdateDependencies(pos, old_ref_cells);
        if (old_cell) {
            cells_[pos.row][pos.col] = std::move(old_cell);
        } else {
            cells_[pos.row][pos.col].reset();
        }
        throw FormulaException("Parsing error");
    }

    if (!text.empty() && text[0] == FORMULA_SIGN) {
        HandleFormulaCell(pos, old_cell, old_ref_cells);
    }

    UpdateSize(pos);
}

const CellInterface* Sheet::GetCell(Position pos) const {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Invalid position");
    }

    if (pos.row < static_cast<int>(cells_.size()) && pos.col < static_cast<int>(cells_[pos.row].size())) {
        return cells_[pos.row][pos.col].get();
    }

    return nullptr;
}

CellInterface* Sheet::GetCell(Position pos) {
    return const_cast<CellInterface*>(std::as_const(*this).GetCell(pos));
}

void Sheet::ClearCell(Position pos) {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Invalid Position");
    }
    if (pos.row < static_cast<int>(cells_.size()) && pos.col < static_cast<int>(cells_[pos.row].size()) && cells_[pos.row][pos.col]) {
        cells_[pos.row][pos.col].reset();
        UpdateDependencies(pos, {});
        RecalculateSize();
    }
}

Size Sheet::GetPrintableSize() const {
    return size_;
}

void Sheet::PrintValues(std::ostream& output) const {
    for (int row = 0; row < size_.rows; ++row) {
        for (int col = 0; col < size_.cols; ++col) {
            const Position pos = {row, col};
            if (const CellInterface* cell = GetCell(pos)) {
                std::visit([&output](const auto& value) {
                    output << value;
                }, cell->GetValue());
            }
            if (col < size_.cols - 1) {
                output << '\t';
            }
        }
        output << '\n';
    }
}

void Sheet::PrintTexts(std::ostream& output) const {
    for (int row = 0; row < size_.rows; ++row) {
        for (int col = 0; col < size_.cols; ++col) {
            const Position pos = {row, col};
            if (const CellInterface* cell = GetCell(pos)) {
                output << cell->GetText();
            }
            if (col < size_.cols - 1) {
                output << '\t';
            }
        }
        output << '\n';
    }
}

std::unique_ptr<SheetInterface> CreateSheet() {
    return std::make_unique<Sheet>();
}