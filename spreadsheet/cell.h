#pragma once

#include "common.h"
#include "formula.h"
#include <optional>

class Sheet;

class Cell : public CellInterface {
public:
    explicit Cell(Sheet& sheet);
    ~Cell() override;

    void Set(std::string text);
    void Clear();

    [[nodiscard]] Value GetValue() const override;
    [[nodiscard]] std::string GetText() const override;
    [[nodiscard]] std::vector<Position> GetReferencedCells() const override;
    [[nodiscard]] bool IsReferenced() const;
    void InvalidateCellCache() const;

private:
    class Impl;
    class EmptyImpl;
    class TextImpl;
    class FormulaImpl;

    Sheet& sheet_;
    std::unique_ptr<Impl> impl_;
    mutable std::optional<Value> cache_;
};