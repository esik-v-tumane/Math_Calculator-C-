#pragma once

#include <memory>
#include <string>
#include "parser/usel.hpp"

std::unique_ptr<Node> proizvodnaya(const Node* node, const std::string& peremen);
