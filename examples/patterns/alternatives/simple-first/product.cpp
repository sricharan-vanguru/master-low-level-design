#include "product.hpp"

std::string names(const std::vector<Product>& products) {
    std::string joined;
    for (const Product& product : products) {
        if (!joined.empty()) {
            joined += ", ";
        }
        joined += product.name;
    }
    return joined;
}
