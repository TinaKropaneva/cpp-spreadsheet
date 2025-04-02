#pragma once

#include "common.h"

#include <memory>
#include <vector>

class FormulaInterface {
public:
    using Value = std::variant<double, FormulaError>;

    virtual ~FormulaInterface() = default;

    [[nodiscard]] virtual Value Evaluate(const SheetInterface& sheet) const = 0;

    [[nodiscard]] virtual std::string GetExpression() const = 0;

    [[nodiscard]] virtual std::vector<Position> GetReferencedCells() const = 0;
};

std::unique_ptr<FormulaInterface> ParseFormula(std::string expression);
