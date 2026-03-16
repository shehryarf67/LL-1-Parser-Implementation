#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <string>
#include <vector>

struct ParseError {
    int line;
    int column;
    std::string expected;
    std::string found;
    std::string message;
};

class ErrorHandler {
public:
    void addError(int line, int column, const std::string &expected, const std::string &found, const std::string &message);
    int count() const;
    const std::vector<ParseError> &getErrors() const;
    std::string toString() const;
    void clear();

private:
    std::vector<ParseError> errors;
};

#endif
