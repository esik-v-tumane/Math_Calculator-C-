#include <catch2/catch.hpp>

#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "ast_print/ast_print.hpp"
#include "errors/errors.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "proisvonaja/proisvonaja.hpp"
#include "vichislyator/vichislyator.hpp"

#define REQUIRE_MSG(vyrazhenie, soobshenie) \
    do { \
        INFO(soobshenie); \
        REQUIRE(vyrazhenie); \
    } while (false)

#define REQUIRE_THROWS_AS_MSG(vyrazhenie, tip_isklucheniya, soobshenie) \
    do { \
        INFO(soobshenie); \
        REQUIRE_THROWS_AS(vyrazhenie, tip_isklucheniya); \
    } while (false)

static std::vector<Ya_Token> vse_tokeny(const std::string& stroka) {
    Klassnij_Lexer lexer(stroka);
    std::vector<Ya_Token> rez;

    while (true) {
        Ya_Token token = lexer.next();
        rez.push_back(token);
        if (token.getType() == TokenType::End) {
            break;
        }
    }

    return rez;
}

static std::unique_ptr<Node> postroit_ast(const std::string& stroka) {
    Parser parser(stroka);
    return parser.parse();
}

static double poschitat_znachenie(
    const std::string& stroka,
    const std::map<std::string, double>& peremennye = {}
) {
    auto derevo = postroit_ast(stroka);
    return vichislit(derevo.get(), peremennye);
}

static double poschitat_proizvodnuyu(
    const std::string& stroka,
    const std::string& po_peremen,
    const std::map<std::string, double>& peremennye = {}
) {
    auto derevo = postroit_ast(stroka);
    auto proizv = proizvodnaya(derevo.get(), po_peremen);
    return vichislit(proizv.get(), peremennye);
}

static std::string pechat_proizvodnoy(
    const std::string& stroka,
    const std::string& po_peremen
) {
    auto derevo = postroit_ast(stroka);
    auto proizv = proizvodnaya(derevo.get(), po_peremen);
    return nice_AST_print(proizv.get());
}

static bool est_podstroka(const std::string& stroka, const std::string& fragment) {
    return stroka.find(fragment) != std::string::npos;
}

template <typename TipOshibki, typename Func>
static std::string tekst_oshibki(Func deystvie) {
    try {
        deystvie();
    } catch (const TipOshibki& oshibka) {
        return oshibka.what();
    } catch (...) {
        return "";
    }
    return "";
}

TEST_CASE("Лексер: базовая последовательность токенов читается корректно") {
    std::vector<Ya_Token> tokeny = vse_tokeny("x + 2*(y-3)");

    REQUIRE_MSG(tokeny.size() == 10, "Ожидалось 10 токенов (включая End) для выражения x + 2*(y-3)");
    REQUIRE_MSG(tokeny[0].getType() == TokenType::Identifikator, "Первый токен должен быть идентификатором x");
    REQUIRE_MSG(tokeny[1].getType() == TokenType::Plus, "Второй токен должен быть оператором +");
    REQUIRE_MSG(tokeny[2].getType() == TokenType::Number, "Третий токен должен быть числом 2");
    REQUIRE_MSG(tokeny[3].getType() == TokenType::Umnoz, "После 2 должен идти оператор умножения *");
    REQUIRE_MSG(tokeny[4].getType() == TokenType::LSkob, "После * должна идти открывающая круглая скобка");
    REQUIRE_MSG(tokeny[5].getType() == TokenType::Identifikator, "Внутри скобок должен идти идентификатор y");
    REQUIRE_MSG(tokeny[6].getType() == TokenType::Minus, "После y должен идти оператор -");
    REQUIRE_MSG(tokeny[7].getType() == TokenType::Number, "После - должно идти число 3");
    REQUIRE_MSG(tokeny[8].getType() == TokenType::RSkob, "Скобочное выражение должно закрываться )");
    REQUIRE_MSG(tokeny[9].getType() == TokenType::End, "Последний токен должен быть End");
}

TEST_CASE("Лексер: регистр идентификаторов приводится к нижнему") {
    std::vector<Ya_Token> tokeny = vse_tokeny("SiN");

    REQUIRE_MSG(tokeny.size() == 2, "Ожидалось два токена: идентификатор и End");
    REQUIRE_MSG(tokeny[0].getType() == TokenType::Identifikator, "SiN должен быть распознан как идентификатор");
    REQUIRE_MSG(tokeny[0].getText() == "sin", "Имя функции должно быть приведено к виду sin");
}

TEST_CASE("Лексер: научная запись с e распознается как число") {
    std::vector<Ya_Token> tokeny = vse_tokeny("12.5e-2");

    REQUIRE_MSG(tokeny[0].getType() == TokenType::Number, "12.5e-2 должно распознаваться как Number");
    REQUIRE_MSG(tokeny[0].getText() == "12.5e-2", "Текст числа в научной записи должен сохраняться без искажений");
}

TEST_CASE("Лексер: научная запись с E и знаком плюса распознается как число") {
    std::vector<Ya_Token> tokeny = vse_tokeny("7E+3");

    REQUIRE_MSG(tokeny[0].getType() == TokenType::Number, "7E+3 должно распознаваться как Number");
    REQUIRE_MSG(tokeny[0].getText() == "7E+3", "Текст числа 7E+3 должен быть сохранен полностью");
}

TEST_CASE("Лексер: ведущие нули запрещены и дают понятную ошибку") {
    std::string tekst = tekst_oshibki<LexerError>([]() {
        Klassnij_Lexer lexer("007");
        (void)lexer.next();
    });

    REQUIRE_MSG(!tekst.empty(), "Для числа с ведущими нулями должно выбрасываться LexerError");
    REQUIRE_MSG(est_podstroka(tekst, "ведущие нули"), "Текст ошибки должен явно объяснять запрет ведущих нулей");
}

TEST_CASE("Лексер: точка без дробной части дает понятную ошибку") {
    std::string tekst = tekst_oshibki<LexerError>([]() {
        Klassnij_Lexer lexer("2.");
        (void)lexer.next();
    });

    REQUIRE_MSG(!tekst.empty(), "Для записи 2. должно выбрасываться LexerError");
    REQUIRE_MSG(est_podstroka(tekst, "после точки"), "Текст ошибки должен объяснять, что после точки нужны цифры");
}

TEST_CASE("Лексер: буква после числа запрещена и объясняется в тексте ошибки") {
    std::string tekst = tekst_oshibki<LexerError>([]() {
        Klassnij_Lexer lexer("2x");
        (void)lexer.next();
    });

    REQUIRE_MSG(!tekst.empty(), "Для записи 2x должно выбрасываться LexerError");
    REQUIRE_MSG(est_podstroka(tekst, "после числа"), "Текст ошибки должен объяснять, почему 2x недопустимо");
}

TEST_CASE("Лексер: недопустимый символ дает понятную ошибку") {
    std::string tekst = tekst_oshibki<LexerError>([]() {
        Klassnij_Lexer lexer("@");
        (void)lexer.next();
    });

    REQUIRE_MSG(!tekst.empty(), "Для символа @ должно выбрасываться LexerError");
    REQUIRE_MSG(est_podstroka(tekst, "недопустимый символ"), "Текст ошибки должен сообщать о недопустимом символе");
}

TEST_CASE("Лексер: пустая строка должна сразу давать End") {
    Klassnij_Lexer lexer("");
    Ya_Token token = lexer.next();

    REQUIRE_MSG(token.getType() == TokenType::End, "Для пустой строки первый токен обязан быть End");
}

TEST_CASE("Лексер: квадратные и фигурные скобки распознаются отдельными токенами") {
    std::vector<Ya_Token> tokeny = vse_tokeny("[x]{y}");

    REQUIRE_MSG(tokeny.size() == 7, "Ожидалось 7 токенов для строки [x]{y} с учетом End");
    REQUIRE_MSG(tokeny[0].getType() == TokenType::LBracket, "Первый токен должен быть [");
    REQUIRE_MSG(tokeny[2].getType() == TokenType::RBracket, "Третий токен должен быть ]");
    REQUIRE_MSG(tokeny[3].getType() == TokenType::LBrace, "Четвертый токен должен быть {");
    REQUIRE_MSG(tokeny[5].getType() == TokenType::RBrace, "Шестой токен должен быть }");
}

TEST_CASE("Парсер: число превращается в Number с правильным значением") {
    auto derevo = postroit_ast("42");
    const Number* chislo = dynamic_cast<const Number*>(derevo.get());

    REQUIRE_MSG(chislo != nullptr, "Корень AST для строки 42 должен быть узлом Number");
    REQUIRE_MSG(chislo->znach == Approx(42.0), "Значение в узле Number должно быть равно 42");
}

TEST_CASE("Парсер: переменная приводится к lowercase") {
    auto derevo = postroit_ast("X");
    const Peremen* perem = dynamic_cast<const Peremen*>(derevo.get());

    REQUIRE_MSG(perem != nullptr, "Корень AST для X должен быть узлом Peremen");
    REQUIRE_MSG(perem->name == "x", "Имя переменной X должно приводиться к x");
}

TEST_CASE("Парсер: приоритет умножения выше сложения") {
    auto derevo = postroit_ast("2 + 3 * 4");
    const BinarnOper* koren = dynamic_cast<const BinarnOper*>(derevo.get());

    REQUIRE_MSG(koren != nullptr, "Корень AST должен быть бинарной операцией");
    REQUIRE_MSG(koren->operation == '+', "В выражении 2 + 3 * 4 корнем должен быть оператор +");

    const BinarnOper* prav = dynamic_cast<const BinarnOper*>(koren->right.get());
    REQUIRE_MSG(prav != nullptr, "Правая часть суммы должна быть бинарной операцией");
    REQUIRE_MSG(prav->operation == '*', "В правой части суммы должен быть оператор *");
}

TEST_CASE("Парсер: степень является правоассоциативной") {
    auto derevo = postroit_ast("2^3^2");
    const BinarnOper* koren = dynamic_cast<const BinarnOper*>(derevo.get());

    REQUIRE_MSG(koren != nullptr, "Корень AST для 2^3^2 должен быть бинарной операцией");
    REQUIRE_MSG(koren->operation == '^', "Корнем выражения 2^3^2 должен быть оператор ^");

    const BinarnOper* prav = dynamic_cast<const BinarnOper*>(koren->right.get());
    REQUIRE_MSG(prav != nullptr, "Правая часть у 2^3^2 тоже должна быть бинарной операцией");
    REQUIRE_MSG(prav->operation == '^', "Правая часть должна быть степенью 3^2, а не простым числом");
}

TEST_CASE("Парсер: унарный минус ниже по приоритету, чем степень") {
    auto derevo = postroit_ast("-x^2");
    const UnarnOper* unar = dynamic_cast<const UnarnOper*>(derevo.get());

    REQUIRE_MSG(unar != nullptr, "В выражении -x^2 корнем должен быть унарный минус");
    REQUIRE_MSG(unar->operation == '-', "Корневая унарная операция должна быть именно '-'");

    const BinarnOper* vnutri = dynamic_cast<const BinarnOper*>(unar->one.get());
    REQUIRE_MSG(vnutri != nullptr, "Внутри унарного минуса должно быть выражение степени");
    REQUIRE_MSG(vnutri->operation == '^', "Внутри унарного минуса ожидается оператор ^");
}

TEST_CASE("Парсер: функция с аргументом-выражением собирается корректно") {
    auto derevo = postroit_ast("sin(x+1)");
    const Function* fun = dynamic_cast<const Function*>(derevo.get());

    REQUIRE_MSG(fun != nullptr, "Корень AST для sin(x+1) должен быть узлом Function");
    REQUIRE_MSG(fun->name == "sin", "Имя функции должно быть sin");
    REQUIRE_MSG(dynamic_cast<const BinarnOper*>(fun->argum.get()) != nullptr,
        "Аргумент sin(x+1) должен быть бинарной операцией x+1");
}

TEST_CASE("Парсер: квадратные и фигурные скобки работают как группирующие") {
    REQUIRE_MSG(poschitat_znachenie("[2+3]*{4-1}") == Approx(15.0),
        "Выражение [2+3]*{4-1} должно корректно парситься и вычисляться в 15");
}

TEST_CASE("Парсер: незакрытая скобка дает понятный текст ошибки") {
    std::string tekst = tekst_oshibki<ParserError>([]() {
        Parser parser("(x+1");
        (void)parser.parse();
    });

    REQUIRE_MSG(!tekst.empty(), "Для незакрытой скобки должно выбрасываться ParserError");
    REQUIRE_MSG(est_podstroka(tekst, "ожидалось ')'"), "Текст ошибки должен говорить, что ожидалась закрывающая ')'");
}

TEST_CASE("Парсер: лишний токен после выражения фиксируется") {
    std::string tekst = tekst_oshibki<ParserError>([]() {
        Parser parser("x y");
        (void)parser.parse();
    });

    REQUIRE_MSG(!tekst.empty(), "Для строки x y должен выбрасываться ParserError");
    REQUIRE_MSG(est_podstroka(tekst, "неожиданный токен"), "Текст ошибки должен сообщать о лишнем токене");
}

TEST_CASE("Парсер: функция без круглых скобок запрещена с понятной ошибкой") {
    std::string tekst = tekst_oshibki<ParserError>([]() {
        Parser parser("sin x");
        (void)parser.parse();
    });

    REQUIRE_MSG(!tekst.empty(), "Для записи sin x должен выбрасываться ParserError");
    REQUIRE_MSG(est_podstroka(tekst, "ожидалось '('"), "Текст ошибки должен объяснять, что после функции нужна '('");
}

TEST_CASE("Парсер: пустой ввод дает ошибку с объяснением") {
    std::string tekst = tekst_oshibki<ParserError>([]() {
        Parser parser("");
        (void)parser.parse();
    });

    REQUIRE_MSG(!tekst.empty(), "Для пустой строки должен выбрасываться ParserError");
    REQUIRE_MSG(est_podstroka(tekst, "ожидалось"), "Текст ошибки должен объяснять, что ожидалось в начале выражения");
}

TEST_CASE("Вычислитель: приоритет операций соблюдается") {
    REQUIRE_MSG(poschitat_znachenie("2 + 3 * 4") == Approx(14.0),
        "Выражение 2 + 3 * 4 должно давать 14, а не 20");
    REQUIRE_MSG(poschitat_znachenie("(2 + 3) * 4") == Approx(20.0),
        "Скобки в (2 + 3) * 4 должны менять порядок вычисления на 20");
}

TEST_CASE("Вычислитель: унарные операции работают корректно") {
    REQUIRE_MSG(poschitat_znachenie("-5") == Approx(-5.0),
        "Унарный минус должен менять знак числа");
    REQUIRE_MSG(poschitat_znachenie("+5") == Approx(5.0),
        "Унарный плюс не должен менять значение числа");
}

TEST_CASE("Вычислитель: тригонометрические функции дают ожидаемые значения") {
    const double pi = std::acos(-1.0);

    REQUIRE_MSG(poschitat_znachenie("sin(0)") == Approx(0.0).margin(1e-12),
        "sin(0) должен быть равен 0");
    REQUIRE_MSG(poschitat_znachenie("cos(0)") == Approx(1.0).margin(1e-12),
        "cos(0) должен быть равен 1");
    REQUIRE_MSG(poschitat_znachenie("tan(0)") == Approx(0.0).margin(1e-12),
        "tan(0) должен быть равен 0");
    REQUIRE_MSG(poschitat_znachenie("asin(1)") == Approx(pi / 2.0).epsilon(1e-12),
        "asin(1) должен быть равен pi/2");
}

TEST_CASE("Вычислитель: exp, log и sqrt считаются корректно") {
    REQUIRE_MSG(poschitat_znachenie("exp(0)") == Approx(1.0),
        "exp(0) должен быть равен 1");
    REQUIRE_MSG(poschitat_znachenie("log(exp(1))") == Approx(1.0).epsilon(1e-12),
        "log(exp(1)) должен возвращать 1");
    REQUIRE_MSG(poschitat_znachenie("sqrt(9)") == Approx(3.0),
        "sqrt(9) должен быть равен 3");
}

TEST_CASE("Вычислитель: научная запись работает во всех этапах") {
    REQUIRE_MSG(poschitat_znachenie("1e3 + 2E-1") == Approx(1000.2).epsilon(1e-12),
        "Выражение 1e3 + 2E-1 должно вычисляться как 1000.2");
}

TEST_CASE("Вычислитель: имена переменных нечувствительны к регистру во входной формуле") {
    double rez = poschitat_znachenie("X + y", {{"x", 5.0}, {"y", 2.0}});
    REQUIRE_MSG(rez == Approx(7.0), "Переменная X в формуле должна находить значение по ключу x");
}

TEST_CASE("Вычислитель: неизвестная переменная дает понятный текст ошибки") {
    std::string tekst = tekst_oshibki<VichislitError>([]() {
        (void)poschitat_znachenie("z + 1", {{"x", 1.0}});
    });

    REQUIRE_MSG(!tekst.empty(), "Для неизвестной переменной должно выбрасываться VichislitError");
    REQUIRE_MSG(est_podstroka(tekst, "неизвестная переменная"),
        "Текст ошибки должен прямо говорить, что переменная не найдена");
    REQUIRE_MSG(est_podstroka(tekst, "z"), "Текст ошибки должен содержать имя неизвестной переменной z");
}

TEST_CASE("Вычислитель: sqrt от отрицательного аргумента запрещен с ясной ошибкой") {
    std::string tekst = tekst_oshibki<VichislitError>([]() {
        (void)poschitat_znachenie("sqrt(-1)");
    });

    REQUIRE_MSG(!tekst.empty(), "Для sqrt(-1) должно выбрасываться VichislitError");
    REQUIRE_MSG(est_podstroka(tekst, "sqrt от отрицательного"),
        "Текст ошибки должен объяснять, что sqrt от отрицательного числа недопустим");
}

TEST_CASE("Производная: от константы всегда получается 0") {
    REQUIRE_MSG(poschitat_proizvodnuyu("5", "x", {{"x", 100.0}}) == Approx(0.0),
        "Производная константы по любой переменной должна быть равна нулю");
}

TEST_CASE("Производная: по своей переменной равна 1, по другой равна 0") {
    REQUIRE_MSG(poschitat_proizvodnuyu("x", "x", {{"x", 7.0}}) == Approx(1.0),
        "Производная x по x должна быть равна 1");
    REQUIRE_MSG(poschitat_proizvodnuyu("y", "x", {{"x", 3.0}, {"y", 9.0}}) == Approx(0.0),
        "Производная y по x должна быть равна 0");
}

TEST_CASE("Производная: степенная функция x^3 дает 3*x^2") {
    REQUIRE_MSG(poschitat_proizvodnuyu("x^3", "x", {{"x", 2.0}}) == Approx(12.0).epsilon(1e-12),
        "Для x^3 при x=2 производная должна быть равна 12");
}

TEST_CASE("Производная: произведение x*y по x равно y") {
    REQUIRE_MSG(poschitat_proizvodnuyu("x*y", "x", {{"x", 4.0}, {"y", 5.0}}) == Approx(5.0).epsilon(1e-12),
        "Для x*y по x при y=5 производная должна быть равна 5");
}

TEST_CASE("Производная: частное 1/x по x равно -1/x^2") {
    REQUIRE_MSG(poschitat_proizvodnuyu("1/x", "x", {{"x", 2.0}}) == Approx(-0.25).epsilon(1e-12),
        "Для 1/x при x=2 производная должна быть равна -0.25");
}

TEST_CASE("Производная: sin и cos дифференцируются корректно") {
    REQUIRE_MSG(poschitat_proizvodnuyu("sin(x)", "x", {{"x", 0.0}}) == Approx(1.0).epsilon(1e-12),
        "Производная sin(x) при x=0 должна быть равна 1");
    REQUIRE_MSG(poschitat_proizvodnuyu("cos(x)", "x", {{"x", 0.0}}) == Approx(0.0).margin(1e-12),
        "Производная cos(x) при x=0 должна быть равна 0");
}

TEST_CASE("Производная: цепное правило для sin(x^2) работает") {
    const double expected = 2.0 * std::cos(1.0);
    REQUIRE_MSG(poschitat_proizvodnuyu("sin(x^2)", "x", {{"x", 1.0}}) == Approx(expected).epsilon(1e-12),
        "Производная sin(x^2) при x=1 должна быть равна 2*cos(1)");
}

TEST_CASE("Производная: exp, log и sqrt дают ожидаемые результаты") {
    REQUIRE_MSG(poschitat_proizvodnuyu("exp(x)", "x", {{"x", 1.0}}) == Approx(std::exp(1.0)).epsilon(1e-12),
        "Производная exp(x) при x=1 должна быть равна e");
    REQUIRE_MSG(poschitat_proizvodnuyu("log(x)", "x", {{"x", 2.0}}) == Approx(0.5).epsilon(1e-12),
        "Производная log(x) при x=2 должна быть равна 0.5");
    REQUIRE_MSG(poschitat_proizvodnuyu("sqrt(x)", "x", {{"x", 4.0}}) == Approx(0.25).epsilon(1e-12),
        "Производная sqrt(x) при x=4 должна быть равна 0.25");
}

TEST_CASE("Производная: общий случай x^x обрабатывается корректно") {
    const double expected = 4.0 * (std::log(2.0) + 1.0);
    REQUIRE_MSG(poschitat_proizvodnuyu("x^x", "x", {{"x", 2.0}}) == Approx(expected).epsilon(1e-12),
        "Производная x^x при x=2 должна быть равна 4*(log(2)+1)");
}

TEST_CASE("Печать AST: число печатается в ожидаемом формате") {
    auto derevo = postroit_ast("2");
    std::string pechat = nice_AST_print(derevo.get());

    REQUIRE_MSG(pechat == "2", "Число 2 должно печататься как 2");
}

TEST_CASE("Печать AST: бинарное выражение печатается со скобками") {
    auto derevo = postroit_ast("x+1");
    std::string pechat = nice_AST_print(derevo.get());

    REQUIRE_MSG(pechat == "(x+1)", "Выражение x+1 должно печататься как (x+1)");
}

TEST_CASE("Печать AST: производная sin(x) содержит cos(x)") {
    std::string pechat = pechat_proizvodnoy("sin(x)", "x");

    REQUIRE_MSG(est_podstroka(pechat, "cos(x)"),
        "Печать производной sin(x) должна содержать подвыражение cos(x)");
}

TEST_CASE("Печать AST: неизвестный тип узла дает понятную ошибку на русском") {
    struct ChuzhoyUzel : Node {};

    std::string tekst = tekst_oshibki<std::runtime_error>([]() {
        ChuzhoyUzel uzel;
        (void)nice_AST_print(&uzel);
    });

    REQUIRE_MSG(!tekst.empty(), "Для неизвестного узла должно выбрасываться std::runtime_error");
    REQUIRE_MSG(est_podstroka(tekst, "неизвестный тип узла"),
        "Текст ошибки должен объяснять, что встретился неизвестный тип узла");
}
