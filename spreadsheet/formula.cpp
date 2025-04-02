#include "formula.h"

#include "FormulaAST.h"

#include <algorithm>
#include <sstream>

using namespace std::literals;

FormulaError::FormulaError(Category category)
    : category_(category) {}

FormulaError::Category FormulaError::GetCategory() const {
    return category_;
}

bool FormulaError::operator==(FormulaError rhs) const {
    return category_ == rhs.category_;
}

std::string_view FormulaError::ToString() const {
    switch (category_) {
        case Category::Ref:
            return "#REF!";
        case Category::Value:
            return "#VALUE!";
        case Category::Arithmetic:
            return "#ARITHM!";
        default:
            return "#ERROR!";
    }
    return "";
}

std::ostream& operator<<(std::ostream& output, FormulaError fe) {
    return output << fe.ToString();
}

namespace {
    class Formula : public FormulaInterface {
    public:
        explicit Formula(const std::string& expression) try
            : ast_(ParseFormulaAST(expression)) {
        } catch (const std::exception& e) {
            throw FormulaException(e.what());
        }

        [[nodiscard]] Value Evaluate(const SheetInterface& sheet) const override {
            try {
                return ast_.Execute(sheet);
            } catch (const FormulaError& e) {
                return e.GetCategory();
            }
        }

        [[nodiscard]] std::string GetExpression() const override {
            std::ostringstream ss;
            ast_.PrintFormula(ss);
            return ss.str();
        }

        [[nodiscard]] std::vector<Position> GetReferencedCells() const override {
            std::vector<Position> cells;
            for (const auto& cell : ast_.GetCells()) {
                cells.push_back(cell);
            }
            // не нужно сортировать, так как это уже сделано в FormulaAST
            cells.resize(std::unique(cells.begin(), cells.end()) - cells.begin());
            return cells;
        }

    private:
        FormulaAST ast_;
    };
}  // namespace

std::unique_ptr<FormulaInterface> ParseFormula(std::string expression) {
    return std::make_unique<Formula>(std::move(expression));
}