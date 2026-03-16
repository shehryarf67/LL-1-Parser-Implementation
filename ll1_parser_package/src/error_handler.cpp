#include "error_handler.h"

#include <sstream>

void ErrorHandler::addError(int line, int column, const std::string &expected, const std::string &found, const std::string &message) {
    errors.push_back({line, column, expected, found, message});
}

int ErrorHandler::count() const {
    return static_cast<int>(errors.size());
}

const std::vector<ParseError> &ErrorHandler::getErrors() const {
    return errors;
}

std::string ErrorHandler::toString() const {
    std::ostringstream output;
    for (const ParseError &error : errors) {
        output << "Line " << error.line << ", position " << error.column << ": " << error.message
               << " | expected: " << error.expected
               << " | found: " << error.found << '\n';
    }
    return output.str();
}

void ErrorHandler::clear() {
    errors.clear();
}
