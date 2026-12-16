#pragma once

#include <stdexcept>
#include <string>

struct Location {
    int line = 1;
    int column = 1;
};

class CompileError : public std::runtime_error {
public:
    Location location;
    CompileError(Location where, const std::string& message)
        : std::runtime_error(message), location(where) {
    }
};
