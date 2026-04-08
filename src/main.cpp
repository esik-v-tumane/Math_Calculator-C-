#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <set>
#include <algorithm>
#include <limits>
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "vichislyator/vichislyator.hpp"
#include "proisvonaja/proisvonaja.hpp"
#include "ast_print/ast_print.hpp"
#include "errors/errors.hpp"

static const std::set<std::string> FUNKCII = {
    "sin", "cos", "tan", "asin", "acos", "atan", "exp", "log", "sqrt"
};

int main() {
    std::string komanda;
    int n;
    std::map<std::string, double> peremennye;
    std::string vved_vyraz;

    std::getline(std::cin, komanda);
    // обрезаем пробелы по краям
    size_t start = komanda.find_first_not_of(" \t\r\n");
    size_t end = komanda.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) komanda = "";
    else komanda = komanda.substr(start, end - start + 1);

    if (!(std::cin >> n) || n < 0) {
        std::cout << "ERROR: некорректное количество переменных" << std::endl;
        return 1;
    }

    std::vector<std::string> imena(static_cast<size_t>(n));
    for (int i = 0; i < n; i++) {
        std::cin >> imena[i];
        // приводим к lowercase, как делает лексер
        std::transform(imena[i].begin(), imena[i].end(), imena[i].begin(),
            [](unsigned char c){ return tolower(c); });
        // запрет имён совпадающих с функциями
        if (FUNKCII.count(imena[i])) {
            std::cout << "ERROR: имя переменной совпадает с функцией: " << imena[i] << std::endl;
            return 1;
        }
    }
    for (int i = 0; i < n; i++) {
        double znach;
        std::cin >> znach;
        peremennye[imena[i]] = znach;
    }

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, vved_vyraz);

    try {
        Parser parser(vved_vyraz);
        auto derevo = parser.parse();

        if (komanda == "evaluate") {
            double result = vichislit(derevo.get(), peremennye);
            std::cout << result << std::endl;

        } else if (komanda == "derivative") {
            std::string pervaya_peremen = (n > 0) ? imena[0] : "";
            auto proizv = proizvodnaya(derevo.get(), pervaya_peremen);
            std::cout << nice_AST_print(proizv.get()) << std::endl;

        } else if (komanda == "evaluate_derivative") {
            std::string pervaya_peremen = (n > 0) ? imena[0] : "";
            auto proizv = proizvodnaya(derevo.get(), pervaya_peremen);
            double result = vichislit(proizv.get(), peremennye);
            std::cout << result << std::endl;

        } else {
            std::cout << "ERROR: неизвестная команда: " << komanda << std::endl;
        }
    } catch (const LexerError& e) {
        std::cout << "ERROR: " << e.what() << std::endl;
    } catch (const ParserError& e) {
        std::cout << "ERROR: " << e.what() << std::endl;
    } catch (const VichislitError& e) {
        std::cout << "ERROR: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cout << "ERROR: " << e.what() << std::endl;
    }

    return 0;
}
