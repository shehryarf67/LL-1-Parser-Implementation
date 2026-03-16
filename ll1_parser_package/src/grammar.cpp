#include "grammar.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
const std::string EPSILON = "epsilon";
}

std::string Grammar::trim(const std::string &text) {
    const std::string whitespace = " \t\r\n";
    const auto start = text.find_first_not_of(whitespace);
    if (start == std::string::npos) {
        return "";
    }
    const auto end = text.find_last_not_of(whitespace);
    return text.substr(start, end - start + 1);
}

std::vector<std::string> Grammar::splitAlternatives(const std::string &rhsText) {
    std::vector<std::string> result;
    std::string current;
    for (char ch : rhsText) {
        if (ch == '|') {
            result.push_back(trim(current));
            current.clear();
        } else {
            current += ch;
        }
    }
    result.push_back(trim(current));
    return result;
}

std::vector<std::string> Grammar::splitTokens(const std::string &text) {
    std::istringstream input(text);
    std::vector<std::string> tokens;
    std::string token;
    while (input >> token) {
        if (token == "@") {
            token = EPSILON;
        }
        tokens.push_back(token);
    }
    if (tokens.empty()) {
        tokens.push_back(EPSILON);
    }
    return tokens;
}

bool Grammar::startsWithUppercase(const std::string &symbol) {
    return !symbol.empty() && symbol[0] >= 'A' && symbol[0] <= 'Z';
}

bool Grammar::isEpsilonSymbol(const std::string &symbol) {
    return symbol == EPSILON || symbol == "@";
}

std::size_t Grammar::commonPrefixLength(const std::vector<std::string> &a, const std::vector<std::string> &b) {
    const std::size_t limit = std::min(a.size(), b.size());
    std::size_t index = 0;
    while (index < limit && a[index] == b[index]) {
        ++index;
    }
    return index;
}

bool Grammar::loadFromFile(const std::string &path, std::string &errorMessage) {
    productions.clear();
    nonTerminalOrder.clear();
    nonTerminalSet.clear();
    terminalSet.clear();
    startSymbol.clear();

    std::ifstream file(path);
    if (!file) {
        errorMessage = "Could not open grammar file: " + path;
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        line = trim(line);
        if (line.empty()) {
            continue;
        }

        const auto arrowPos = line.find("->");
        if (arrowPos == std::string::npos) {
            errorMessage = "Invalid grammar format on line " + std::to_string(lineNumber) + ": missing '->'";
            return false;
        }

        std::string lhs = trim(line.substr(0, arrowPos));
        std::string rhs = trim(line.substr(arrowPos + 2));

        if (!startsWithUppercase(lhs) || lhs.size() < 2) {
            errorMessage = "Invalid non-terminal '" + lhs + "' on line " + std::to_string(lineNumber) + ". Use multi-character names starting with uppercase.";
            return false;
        }

        if (nonTerminalSet.insert(lhs).second) {
            nonTerminalOrder.push_back(lhs);
            if (startSymbol.empty()) {
                startSymbol = lhs;
            }
        }

        for (const std::string &altText : splitAlternatives(rhs)) {
            std::vector<std::string> rhsTokens = splitTokens(altText);
            if (rhsTokens.size() > 1) {
                rhsTokens.erase(std::remove_if(rhsTokens.begin(), rhsTokens.end(), [](const std::string &sym) {
                    return isEpsilonSymbol(sym);
                }), rhsTokens.end());
                if (rhsTokens.empty()) {
                    rhsTokens.push_back(EPSILON);
                }
            }
            productions[lhs].push_back(rhsTokens);
        }
    }

    if (productions.empty()) {
        errorMessage = "Grammar file is empty.";
        return false;
    }

    recalculateTerminals();
    return true;
}

void Grammar::recalculateTerminals() {
    terminalSet.clear();

    for (const std::string &nonTerminal : nonTerminalOrder) {
        for (const auto &rhs : productions[nonTerminal]) {
            for (const std::string &symbol : rhs) {
                if (isEpsilonSymbol(symbol)) {
                    continue;
                }
                if (nonTerminalSet.find(symbol) == nonTerminalSet.end()) {
                    terminalSet.insert(symbol);
                }
            }
        }
    }
}

bool Grammar::isNonTerminal(const std::string &symbol) const {
    return nonTerminalSet.find(symbol) != nonTerminalSet.end();
}

bool Grammar::isTerminal(const std::string &symbol) const {
    return !isEpsilonSymbol(symbol) && !isNonTerminal(symbol);
}

const std::vector<std::string> &Grammar::getNonTerminalOrder() const {
    return nonTerminalOrder;
}

const std::unordered_set<std::string> &Grammar::getTerminalSet() const {
    return terminalSet;
}

const std::unordered_map<std::string, std::vector<std::vector<std::string>>> &Grammar::getProductions() const {
    return productions;
}

const std::string &Grammar::getStartSymbol() const {
    return startSymbol;
}

std::string Grammar::makeUniquePrimeName(const std::string &base) const {
    std::string candidate = base + "Prime";
    int suffix = 2;
    while (nonTerminalSet.find(candidate) != nonTerminalSet.end()) {
        candidate = base + "Prime" + std::to_string(suffix++);
    }
    return candidate;
}

bool Grammar::leftFactorOne(std::string nonTerminal) {
    auto &alternatives = productions[nonTerminal];
    if (alternatives.size() < 2) {
        return false;
    }

    std::size_t bestLen = 0;
    std::vector<std::string> bestPrefix;

    for (std::size_t i = 0; i < alternatives.size(); ++i) {
        for (std::size_t j = i + 1; j < alternatives.size(); ++j) {
            std::size_t len = commonPrefixLength(alternatives[i], alternatives[j]);
            if (len > bestLen) {
                bestLen = len;
                bestPrefix.assign(alternatives[i].begin(), alternatives[i].begin() + static_cast<long>(len));
            }
        }
    }

    if (bestLen == 0) {
        return false;
    }

    std::vector<std::vector<std::string>> grouped;
    std::vector<std::vector<std::string>> remaining;

    for (const auto &rhs : alternatives) {
        if (rhs.size() >= bestLen && std::equal(bestPrefix.begin(), bestPrefix.end(), rhs.begin())) {
            grouped.push_back(rhs);
        } else {
            remaining.push_back(rhs);
        }
    }

    if (grouped.size() < 2) {
        return false;
    }

    const std::string newNonTerminal = makeUniquePrimeName(nonTerminal);
    nonTerminalSet.insert(newNonTerminal);
    auto insertPos = std::find(nonTerminalOrder.begin(), nonTerminalOrder.end(), nonTerminal);
    nonTerminalOrder.insert(insertPos + 1, newNonTerminal);

    std::vector<std::vector<std::string>> newAlternatives;
    std::vector<std::string> combined = bestPrefix;
    combined.push_back(newNonTerminal);
    newAlternatives.push_back(combined);

    for (const auto &rhs : remaining) {
        newAlternatives.push_back(rhs);
    }

    productions[nonTerminal] = newAlternatives;

    std::vector<std::vector<std::string>> suffixAlternatives;
    for (const auto &rhs : grouped) {
        std::vector<std::string> suffix(rhs.begin() + static_cast<long>(bestLen), rhs.end());
        if (suffix.empty()) {
            suffix.push_back(EPSILON);
        }
        suffixAlternatives.push_back(suffix);
    }
    productions[newNonTerminal] = suffixAlternatives;
    return true;
}

void Grammar::leftFactor() {
    bool changed = true;
    while (changed) {
        changed = false;
        for (std::size_t i = 0; i < nonTerminalOrder.size(); ++i) {
            while (leftFactorOne(nonTerminalOrder[i])) {
                changed = true;
            }
        }
    }
    recalculateTerminals();
}

bool Grammar::eliminateDirectLeftRecursion(const std::string &nonTerminal, std::size_t insertPosition) {
    const auto currentAlternatives = productions[nonTerminal];
    std::vector<std::vector<std::string>> recursive;
    std::vector<std::vector<std::string>> nonRecursive;

    for (const auto &rhs : currentAlternatives) {
        if (!rhs.empty() && rhs[0] == nonTerminal) {
            recursive.emplace_back(rhs.begin() + 1, rhs.end());
        } else {
            nonRecursive.push_back(rhs);
        }
    }

    if (recursive.empty()) {
        return false;
    }

    const std::string prime = makeUniquePrimeName(nonTerminal);
    nonTerminalSet.insert(prime);
    nonTerminalOrder.insert(nonTerminalOrder.begin() + static_cast<long>(insertPosition) + 1, prime);

    std::vector<std::vector<std::string>> newNonTerminalAlts;
    if (nonRecursive.empty()) {
        newNonTerminalAlts.push_back({prime});
    } else {
        for (auto rhs : nonRecursive) {
            if (rhs.size() == 1 && isEpsilonSymbol(rhs[0])) {
                rhs = {prime};
            } else {
                rhs.push_back(prime);
            }
            newNonTerminalAlts.push_back(rhs);
        }
    }

    std::vector<std::vector<std::string>> newPrimeAlts;
    for (auto rhs : recursive) {
        rhs.push_back(prime);
        newPrimeAlts.push_back(rhs);
    }
    newPrimeAlts.push_back({EPSILON});

    productions[nonTerminal] = newNonTerminalAlts;
    productions[prime] = newPrimeAlts;
    return true;
}

void Grammar::removeLeftRecursion() {
    for (std::size_t i = 0; i < nonTerminalOrder.size(); ++i) {
        const std::string ai = nonTerminalOrder[i];

        for (std::size_t j = 0; j < i; ++j) {
            const std::string aj = nonTerminalOrder[j];
            std::vector<std::vector<std::string>> updated;

            for (const auto &rhs : productions[ai]) {
                if (!rhs.empty() && rhs[0] == aj) {
                    const auto suffixBegin = rhs.begin() + 1;
                    for (const auto &delta : productions[aj]) {
                        std::vector<std::string> replacement;
                        if (!(delta.size() == 1 && isEpsilonSymbol(delta[0]))) {
                            replacement.insert(replacement.end(), delta.begin(), delta.end());
                        }
                        replacement.insert(replacement.end(), suffixBegin, rhs.end());
                        if (replacement.empty()) {
                            replacement.push_back(EPSILON);
                        }
                        updated.push_back(replacement);
                    }
                } else {
                    updated.push_back(rhs);
                }
            }
            productions[ai] = updated;
        }

        eliminateDirectLeftRecursion(ai, i);
    }

    recalculateTerminals();
}

std::string Grammar::toString() const {
    std::ostringstream output;
    for (const std::string &nonTerminal : nonTerminalOrder) {
        auto it = productions.find(nonTerminal);
        if (it == productions.end()) {
            continue;
        }

        output << nonTerminal << " -> ";
        for (std::size_t i = 0; i < it->second.size(); ++i) {
            const auto &rhs = it->second[i];
            for (std::size_t j = 0; j < rhs.size(); ++j) {
                output << rhs[j];
                if (j + 1 < rhs.size()) {
                    output << ' ';
                }
            }
            if (i + 1 < it->second.size()) {
                output << " | ";
            }
        }
        output << '\n';
    }
    return output.str();
}

void Grammar::writeToFile(const std::string &path) const {
    std::ofstream output(path);
    output << toString();
}
