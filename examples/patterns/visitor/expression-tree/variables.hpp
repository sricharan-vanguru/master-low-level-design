#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>

// The values of the variables when an expression is evaluated.
using Variables = std::map<std::string, double, std::less<>>;
using Names = std::set<std::string, std::less<>>;
