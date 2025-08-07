#include "Colour.h"
#include <utility>

Colour::Colour() = default;
Colour::Colour(int r, int g, int b) : red(r), green(g), blue(b) {}
Colour::Colour(std::string n, int r, int g, int b) :
        name(std::move(n)),
        red(r), green(g), blue(b) {}

uint32_t Colour::Value() const {
    return (255 << 24) + ((uint32_t)(red * brightness) << 16) + ((uint32_t)(green * brightness) << 8) + (uint32_t)(blue * brightness);
}

std::ostream &operator<<(std::ostream &os, const Colour &colour) {
    os << colour.name << " ["
       << colour.red << ", "
       << colour.green << ", "
       << colour.blue << "]";
    return os;
}
