#include <iostream>

#include "pathfinding/math_utils.h"

int main() {
    const int a = 2;
    const int b = 3;
    std::cout << a << " + " << b << " = " << pathfinding::add(a, b) << '\n';
    return 0;
}
