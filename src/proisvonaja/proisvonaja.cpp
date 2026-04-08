#include "proisvonaja/proisvonaja.hpp"

// клонирование узла
static std::unique_ptr<Node> klon(const Node* node){
    if (const Number* chislo = dynamic_cast<const Number*>(node))
        return std::make_unique<Number>(chislo->znach);

    if (const Peremen* permen = dynamic_cast<const Peremen*>(node))
        return std::make_unique<Peremen>(permen->name);

    if (const UnarnOper* unOp = dynamic_cast<const UnarnOper*>(node))
        return std::make_unique<UnarnOper>(unOp->operation, klon(unOp->one.get()));

    if (const BinarnOper* binOp = dynamic_cast<const BinarnOper*>(node))
        return std::make_unique<BinarnOper>(binOp->operation, klon(binOp->left.get()), klon(binOp->right.get()));

    if (const Function* func = dynamic_cast<const Function*>(node))
        return std::make_unique<Function>(func->name, klon(func->argum.get()));

    return nullptr;
}

std::unique_ptr<Node> proizvodnaya(const Node* node, const std::string& peremen){

    // (const)' = 0
    if (const Number* chislo = dynamic_cast<const Number*>(node)){
        (void)chislo;
        return std::make_unique<Number>(0.0);
    }

    // (x)'=1, (y)' =0
    if (const Peremen* permen = dynamic_cast<const Peremen*>(node)){
        if (permen->name == peremen)
            return std::make_unique<Number>(1.0);
        return std::make_unique<Number>(0.0);
    }

    // (-u)'=-(u'), (+u)'= +(u')
    if (const UnarnOper* unOp = dynamic_cast<const UnarnOper*>(node)){
        auto du = proizvodnaya(unOp->one.get(), peremen);
        return std::make_unique<UnarnOper>(unOp->operation, std::move(du));
    }

    if (const BinarnOper* binOp = dynamic_cast<const BinarnOper*>(node)){
        // (u+ v)' = u'+v', (u-v)' = u'-v'
        if (binOp->operation == '+'){
            auto dl = proizvodnaya(binOp->left.get(), peremen);
            auto dr = proizvodnaya(binOp->right.get(), peremen);
            return std::make_unique<BinarnOper>('+', std::move(dl), std::move(dr));
        }
        if (binOp->operation == '-'){
            auto dl = proizvodnaya(binOp->left.get(), peremen);
            auto dr = proizvodnaya(binOp->right.get(), peremen);
            return std::make_unique<BinarnOper>('-', std::move(dl), std::move(dr));
        }

        // (u*v)' = u'*v + u*v'
        if (binOp->operation == '*'){
            auto dl = proizvodnaya(binOp->left.get(), peremen);
            auto dr = proizvodnaya(binOp->right.get(), peremen);
            auto chast1 = std::make_unique<BinarnOper>('*', std::move(dl), klon(binOp->right.get()));
            auto chast2 = std::make_unique<BinarnOper>('*', klon(binOp->left.get()), std::move(dr));
            return std::make_unique<BinarnOper>('+', std::move(chast1), std::move(chast2));
        }
        // (u/v)' = (u'*v - u*v') / (v*v)
        if (binOp->operation == '/'){
            auto dl = proizvodnaya(binOp->left.get(), peremen);
            auto dr = proizvodnaya(binOp->right.get(), peremen);
            auto chast1 = std::make_unique<BinarnOper>('*', std::move(dl), klon(binOp->right.get()));
            auto chast2 = std::make_unique<BinarnOper>('*', klon(binOp->left.get()), std::move(dr));
            auto chislitel = std::make_unique<BinarnOper>('-', std::move(chast1), std::move(chast2));
            auto znamel = std::make_unique<BinarnOper>('*', klon(binOp->right.get()), klon(binOp->right.get()));
            return std::make_unique<BinarnOper>('/', std::move(chislitel), std::move(znamel));
        }

        // (u^v)' = u^v * (v'*log(u) + v*u'/u)
        if (binOp->operation == '^'){
            auto du = proizvodnaya(binOp->left.get(), peremen);
            auto dv = proizvodnaya(binOp->right.get(), peremen);
            if (const Number* exp_num = dynamic_cast<const Number*>(binOp->right.get())) {
                // (u^c)' = c * u^(c-1) * u'
                double c = exp_num->znach;
                auto c_node = std::make_unique<Number>(c);
                auto c_minus_1 = std::make_unique<Number>(c - 1.0);
                auto u_pow = std::make_unique<BinarnOper>('^', klon(binOp->left.get()), std::move(c_minus_1));
                auto c_times_pow = std::make_unique<BinarnOper>('*', std::move(c_node), std::move(u_pow));
                return std::make_unique<BinarnOper>('*', std::move(c_times_pow), std::move(du));
            }
            // общий случай u^v через логарифм
            auto log_u = std::make_unique<Function>("log", klon(binOp->left.get()));
            auto slagaem1 = std::make_unique<BinarnOper>('*', std::move(dv), std::move(log_u));
            auto v_du = std::make_unique<BinarnOper>('*', klon(binOp->right.get()), std::move(du));
            auto slagaem2 = std::make_unique<BinarnOper>('/', std::move(v_du), klon(binOp->left.get()));
            auto suma = std::make_unique<BinarnOper>('+', std::move(slagaem1), std::move(slagaem2));
            auto stepen = std::make_unique<BinarnOper>('^', klon(binOp->left.get()), klon(binOp->right.get()));
            return std::make_unique<BinarnOper>('*', std::move(stepen), std::move(suma));
        }
    }

    if (const Function* func = dynamic_cast<const Function*>(node)){
        auto du = proizvodnaya(func->argum.get(), peremen);

        // (sin(u))' = cos(u) * u'
        if (func->name == "sin"){
            auto cos_u = std::make_unique<Function>("cos", klon(func->argum.get()));
            return std::make_unique<BinarnOper>('*', std::move(cos_u), std::move(du));
        }

        // (cos(u))' = -sin(u) * u'
        if (func->name == "cos"){
            auto sin_u = std::make_unique<Function>("sin", klon(func->argum.get()));
            auto otric_sin = std::make_unique<UnarnOper>('-', std::move(sin_u));
            return std::make_unique<BinarnOper>('*', std::move(otric_sin), std::move(du));
        }

        // (tan(u))' = u' / cos(u)^2
        if (func->name == "tan"){
            auto cos_u = std::make_unique<Function>("cos", klon(func->argum.get()));
            auto cos2 = std::make_unique<BinarnOper>('^', std::move(cos_u), std::make_unique<Number>(2.0));
            return std::make_unique<BinarnOper>('/', std::move(du), std::move(cos2));
        }

        // (asin(u))' = u' / sqrt(1 - u^2)
        if (func->name == "asin"){
            auto u2 = std::make_unique<BinarnOper>('^', klon(func->argum.get()), std::make_unique<Number>(2.0));
            auto pod_kornem = std::make_unique<BinarnOper>('-', std::make_unique<Number>(1.0), std::move(u2));
            auto koren = std::make_unique<Function>("sqrt", std::move(pod_kornem));
            return std::make_unique<BinarnOper>('/', std::move(du), std::move(koren));
        }

        // (acos(u))' = -u' / sqrt(1 - u^2)
        if (func->name == "acos"){
            auto u2 = std::make_unique<BinarnOper>('^', klon(func->argum.get()), std::make_unique<Number>(2.0));
            auto pod_kornem = std::make_unique<BinarnOper>('-', std::make_unique<Number>(1.0), std::move(u2));
            auto koren = std::make_unique<Function>("sqrt", std::move(pod_kornem));
            auto otric_du = std::make_unique<UnarnOper>('-', std::move(du));
            return std::make_unique<BinarnOper>('/', std::move(otric_du), std::move(koren));
        }

        // (atan(u))' = u' / (1 + u^2)
        if (func->name == "atan"){
            auto u2 = std::make_unique<BinarnOper>('^', klon(func->argum.get()), std::make_unique<Number>(2.0));
            auto znamel = std::make_unique<BinarnOper>('+', std::make_unique<Number>(1.0), std::move(u2));
            return std::make_unique<BinarnOper>('/', std::move(du), std::move(znamel));
        }

        // (exp(u))' = exp(u) * u'
        if (func->name == "exp"){
            auto exp_u = std::make_unique<Function>("exp", klon(func->argum.get()));
            return std::make_unique<BinarnOper>('*', std::move(exp_u), std::move(du));
        }

        // (log(u))' = u' / u
        if (func->name == "log"){
            return std::make_unique<BinarnOper>('/', std::move(du), klon(func->argum.get()));
        }

        // (sqrt(u))' = u' / (2 * sqrt(u))
        if (func->name == "sqrt"){
            auto sqrt_u = std::make_unique<Function>("sqrt", klon(func->argum.get()));
            auto dve_sqrt = std::make_unique<BinarnOper>('*', std::make_unique<Number>(2.0), std::move(sqrt_u));
            return std::make_unique<BinarnOper>('/', std::move(du), std::move(dve_sqrt));
        }
    }

    return nullptr;
}
