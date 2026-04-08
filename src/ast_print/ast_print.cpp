#include "ast_print/ast_print.hpp"
#include <iomanip>
#include <sstream>
#include <stdexcept>

static std::string format_znach(double znach) {
    std::ostringstream out;
    out << std::setprecision(15) << std::defaultfloat << znach;
    std::string stroka = out.str();

    if (stroka.find_first_of("eE") == std::string::npos) {
        std::size_t dot = stroka.find('.');
        if (dot != std::string::npos) {
            while (!stroka.empty() && stroka.back() == '0') {
                stroka.pop_back();
            }
            if (!stroka.empty() && stroka.back() == '.') {
                stroka.pop_back();
            }
        }
    }

    if (stroka == "-0") {
        return "0";
    }
    return stroka;
}

std::string nice_AST_print(const Node* uzel) {

    if (const Number* chislo = dynamic_cast<const Number*>(uzel)) {
        return format_znach(chislo->znach);
    }

    if (const Peremen* peremen = dynamic_cast<const Peremen*>(uzel)) {
        return peremen->name;
    }

    if (const UnarnOper* unOp = dynamic_cast<const UnarnOper*>(uzel)) {
        std::string inner_str = nice_AST_print(unOp->one.get());
        return std::string(1, unOp->operation) + "(" + inner_str + ")";
    }

    if (const BinarnOper* binOp = dynamic_cast<const BinarnOper*>(uzel)) {
        std::string left_str = nice_AST_print(binOp->left.get());
        std::string right_str = nice_AST_print(binOp->right.get());
        return "(" + left_str + std::string(1, binOp->operation) + right_str + ")";
    }

    if (const Function* func = dynamic_cast<const Function*>(uzel)) {
        std::string arg_str = nice_AST_print(func->argum.get());
        return func->name + "(" + arg_str + ")";
    }

    throw std::runtime_error("печать выражения: неизвестный тип узла");
}
