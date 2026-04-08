#pragma once

#include <string>
#include <memory> //

struct Node {
    virtual ~Node() {};
};

struct Number : Node{
    double znach;
    Number(double new_znach) 
    : znach(new_znach) {}
};

struct Peremen : Node{
    std::string name;
    Peremen(const std::string& new_name)
    : name (new_name) {}
};

struct BinarnOper : Node {
    char operation;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
    BinarnOper(char new_operation, std::unique_ptr<Node> new_left, std::unique_ptr<Node> new_right)
    : operation(new_operation), left(std::move(new_left)), right(std::move(new_right)) {}
};

struct UnarnOper : Node {
    char operation;
    std::unique_ptr<Node> one;
    UnarnOper(char new_operation, std::unique_ptr<Node> new_one)
    : operation(new_operation), one(std::move(new_one)) {};
};

struct Function : Node {
    std::string name;
    std::unique_ptr<Node> argum;
    Function(std::string new_name, std::unique_ptr<Node> new_argum)
    : name(new_name), argum(std::move(new_argum)) {};
};

