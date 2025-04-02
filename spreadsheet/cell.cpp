#include "cell.h"
#include "sheet.h"

#include <string>
#include <optional>

class Cell::Impl {
    public:
    virtual ~Impl() = default;
    [[nodiscard]] virtual Value GetValue() const = 0;
    [[nodiscard]] virtual std::string GetText() const = 0;
    [[nodiscard]] virtual std::vector<Position> GetReferencedCells() const = 0;
};

class Cell::EmptyImpl : public Impl {
public:
    [[nodiscard]] Value GetValue() const override {
        return "";
    }
    [[nodiscard]] std::string GetText() const override {
        return "";
    }

    [[nodiscard]] std::vector<Position> GetReferencedCells() const override {
        return {};
    }
};

class Cell::TextImpl : public Impl {
public:
    explicit TextImpl(std::string text)
        : text_(std::move(text)) {}

    [[nodiscard]] Value GetValue() const override {
        if (!text_.empty() && text_.front() == ESCAPE_SIGN) {
            return text_.substr(1);
        }
        return text_;
    }

    [[nodiscard]] std::string GetText() const override {
        return text_;
    }

    [[nodiscard]] std::vector<Position> GetReferencedCells() const override {
        return {};
    }

private:
    std::string text_;
};

class Cell::FormulaImpl : public Impl {
public:
    explicit FormulaImpl(std::string expression, Sheet& sheet)
        : formula_(ParseFormula(expression.substr(1)))
        , sheet_f_(sheet) {}

    [[nodiscard]] Value GetValue() const override {
        auto result = formula_->Evaluate(sheet_f_);

        if (const double* num = std::get_if<double>(&result)) {
            return *num;
        }

        return std::get<FormulaError>(result).GetCategory();
    }

    [[nodiscard]] std::string GetText() const override {
        return "=" + formula_->GetExpression();
    }

    [[nodiscard]] std::vector<Position> GetReferencedCells() const override {
        return formula_->GetReferencedCells();
    }

private:
    std::unique_ptr<FormulaInterface> formula_;
    Sheet& sheet_f_;
};

Cell::Cell(Sheet &sheet)
    : sheet_(sheet)
    , impl_(std::make_unique<EmptyImpl>()) {}

Cell::~Cell() = default;

void Cell::Set(std::string text) {
    if (text.empty()) {
        impl_ = std::make_unique<EmptyImpl>();
    } else if (text[0] == FORMULA_SIGN && text.size() > 1) {
        impl_ = std::make_unique<FormulaImpl>(std::move(text), sheet_);
    } else {
        impl_ = std::make_unique<TextImpl>(std::move(text));
    }
    cache_.reset();
}

void Cell::Clear() {
    Set("");
}

Cell::Value Cell::GetValue() const {
    return cache_ ? *cache_ : *(cache_ = impl_->GetValue());
}

std::string Cell::GetText() const {
    return impl_->GetText();
}

std::vector<Position> Cell::GetReferencedCells() const {
    return impl_->GetReferencedCells();
}

bool Cell::IsReferenced() const {
    return !GetReferencedCells().empty();
}

void Cell::InvalidateCellCache() const {
    cache_.reset();
}
