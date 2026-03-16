#ifndef GRAMMAR_H
#define GRAMMAR_H

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Production {
    std::string lhs;
    std::vector<std::string> rhs;
};

class Grammar {
public:
    bool loadFromFile(const std::string &path, std::string &errorMessage);

    void leftFactor();
    void removeLeftRecursion();
    void recalculateTerminals();

    bool isNonTerminal(const std::string &symbol) const;
    bool isTerminal(const std::string &symbol) const;

    const std::vector<std::string> &getNonTerminalOrder() const;
    const std::unordered_set<std::string> &getTerminalSet() const;
    const std::unordered_map<std::string, std::vector<std::vector<std::string>>> &getProductions() const;
    const std::string &getStartSymbol() const;

    std::string toString() const;
    void writeToFile(const std::string &path) const;

private:
    std::unordered_map<std::string, std::vector<std::vector<std::string>>> productions;
    std::vector<std::string> nonTerminalOrder;
    std::unordered_set<std::string> nonTerminalSet;
    std::unordered_set<std::string> terminalSet;
    std::string startSymbol;

    static std::string trim(const std::string &text);
    static std::vector<std::string> splitAlternatives(const std::string &rhsText);
    static std::vector<std::string> splitTokens(const std::string &text);
    static std::size_t commonPrefixLength(const std::vector<std::string> &a, const std::vector<std::string> &b);
    static bool startsWithUppercase(const std::string &symbol);
    static bool isEpsilonSymbol(const std::string &symbol);

    std::string makeUniquePrimeName(const std::string &base) const;
    bool leftFactorOne(std::string nonTerminal);
    bool eliminateDirectLeftRecursion(const std::string &nonTerminal, std::size_t insertPosition);
};

#endif
