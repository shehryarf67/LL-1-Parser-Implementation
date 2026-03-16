#ifndef PARSER_H
#define PARSER_H

#include "error_handler.h"
#include "first_follow.h"
#include "grammar.h"
#include "stack.h"
#include "tree.h"

#include <map>
#include <string>
#include <vector>

class ParseTable {
public:
    void build(const Grammar &grammar, const FirstFollow &firstFollow);

    bool isLL1() const;
    bool hasEntry(const std::string &nonTerminal, const std::string &terminal) const;
    const std::vector<std::string> &getEntry(const std::string &nonTerminal, const std::string &terminal) const;
    std::vector<std::string> expectedTokensFor(const std::string &nonTerminal) const;
    std::string toString() const;
    void writeToFile(const std::string &path) const;
    static std::string joinProduction(const std::vector<std::string> &rhs);

private:
    std::map<std::string, std::map<std::string, std::vector<std::string>>> table;
    std::vector<std::string> terminals;
    std::vector<std::string> nonTerminals;
    bool ll1 = true;
    std::vector<std::string> conflictMessages;

};

struct ParseResult {
    bool accepted = false;
    int errorCount = 0;
    std::vector<std::string> traceLines;
    std::string errorSummary;
    TreeNode *parseTreeRoot = nullptr;
};

class Parser {
public:
    Parser(const Grammar &grammar, const FirstFollow &firstFollow, const ParseTable &parseTable);
    ParseResult parseLine(const std::string &line, int lineNumber) const;

private:
    const Grammar &grammar;
    const FirstFollow &firstFollow;
    const ParseTable &parseTable;

    static std::vector<std::string> tokenizeInputLine(const std::string &line);
    static std::string joinTokens(const std::vector<std::string> &tokens, std::size_t startIndex);
    static std::string joinStrings(const std::vector<std::string> &items, const std::string &separator);
};

#endif
