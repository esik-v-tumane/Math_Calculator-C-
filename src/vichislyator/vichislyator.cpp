#include "vichislyator/vichislyator.hpp"
#include "errors/errors.hpp"
#include <cmath>

double vichislit(const Node* node, const std::map<std::string, double>& peremennye){

    if (const Number* chislo = dynamic_cast<const Number*>(node)){
        return chislo->znach;
    }

    if (const Peremen* permen = dynamic_cast<const Peremen*>(node)){
        auto it = peremennye.find(permen->name);
        if (it == peremennye.end()){
            throw VichislitError("неизвестная переменная: " + permen->name);
        }
        return it->second;
    }

    if (const UnarnOper* unOp = dynamic_cast<const UnarnOper*>(node)){
        double znach = vichislit(unOp->one.get(), peremennye);
        if (unOp->operation == '-') return -znach;
        return znach;
    }

    if (const BinarnOper* binOp = dynamic_cast<const BinarnOper*>(node)){
        double left = vichislit(binOp->left.get(), peremennye);
        double right = vichislit(binOp->right.get(), peremennye);

        if (binOp->operation == '+') 
            return left + right;
        if (binOp->operation == '-') 
            return left - right;

        if (binOp->operation == '*')
            return left * right;
        if (binOp->operation == '/')
            return left / right;

        if (binOp->operation == '^') 
            return std::pow(left, right);
    }

    if (const Function* func = dynamic_cast<const Function*>(node)){
        double znach_arg = vichislit(func->argum.get(), peremennye);
        if (func->name == "sin")  
            return std::sin(znach_arg);

        if (func->name == "cos")
            return std::cos(znach_arg);

        if (func->name == "tan")
            return std::tan(znach_arg);
        if (func->name == "asin")
            return std::asin(znach_arg);
        if (func->name == "acos") 
            return std::acos(znach_arg);
        if (func->name == "atan") 
            return std::atan(znach_arg);
        if (func->name == "exp")  
            return std::exp(znach_arg);

        if (func->name == "log")
            return std::log(znach_arg);
        
        if (func->name == "sqrt"){
            if (znach_arg < 0) throw VichislitError("sqrt от отрицательного числа");
            return std::sqrt(znach_arg);
        }
    }

    throw VichislitError("неизвестный тип узла выражения");
}
