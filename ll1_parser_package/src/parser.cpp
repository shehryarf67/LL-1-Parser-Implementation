#include "parser.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
const std::string EPSILON = "epsilon";
const int MAX_PARSE_STEPS = 10000;
}

std::string ParseTable::joinProduction(const std::vector<std::string> &rhs) {
    std::ostringstream output;
    for (std::size_t i = 0; i < rhs.size(); ++i) {
        output << rhs[i];
        if (i + 1 < rhs.size()) {
            output << ' ';
        }
    }
    return output.str();
}

void ParseTable::build(const Grammar &grammar, const FirstFollow &firstFollow) {
    table.clear();
    conflictMessages.clear();
    ll1 = true;

    terminals.assign(grammar.getTerminalSet().begin(), grammar.getTerminalSet().end());
    std::sort(terminals.begin(), terminals.end());
    terminals.push_back("$");
    nonTerminals = grammar.getNonTerminalOrder();

    for (const std::string &lhs : grammar.getNonTerminalOrder()) {
        for (const auto &rhs : grammar.getProductions().at(lhs)) {
            std::set<std::string> first = firstFollow.firstOfSequence(rhs);

            for (const std::string &token : first) {
                if (token == EPSILON) {
                    continue;
                }
                auto &cell = table[lhs][token];
                if (!cell.empty() && cell != rhs) {
                    ll1 = false;
                    conflictMessages.push_back("Conflict at M[" + lhs + ", " + token + "]: " + joinProduction(cell) + " vs " + joinProduction(rhs));
                } else {
                    cell = rhs;
                }
            }

            if (first.find(EPSILON) != first.end()) {
                for (const std::string &followToken : firstFollow.getFollowSets().at(lhs)) {
                    auto &cell = table[lhs][followToken];
                    if (!cell.empty() && cell != rhs) {
                        ll1 = false;
                        conflictMessages.push_back("Conflict at M[" + lhs + ", " + followToken + "]: " + joinProduction(cell) + " vs " + joinProduction(rhs));
                    } else {
                        cell = rhs;
                    }
                }
            }
        }
    }
}

bool ParseTable::isLL1() const {
    return ll1;
}

bool ParseTable::hasEntry(const std::string &nonTerminal, const std::string &terminal) const {
    auto rowIt = table.find(nonTerminal);
    if (rowIt == table.end()) {
        return false;
    }
    auto cellIt = rowIt->second.find(terminal);
    return cellIt != rowIt->second.end() && !cellIt->second.empty();
}

const std::vector<std::string> &ParseTable::getEntry(const std::string &nonTerminal, const std::string &terminal) const {
    return table.at(nonTerminal).at(terminal);
}

std::vector<std::string> ParseTable::expectedTokensFor(const std::string &nonTerminal) const {
    std::vector<std::string> expected;
    auto rowIt = table.find(nonTerminal);
    if (rowIt == table.end()) {
        return expected;
    }
    for (const auto &entry : rowIt->second) {
        if (!entry.second.empty()) {
            expected.push_back(entry.first);
        }
    }
    std::sort(expected.begin(), expected.end());
    return expected;
}

std::string ParseTable::toString() const {
    std::vector<std::string> headers = terminals;
    std::ostringstream output;

    output << "LL(1) Parsing Table\n";
    output << "===================\n";
    output << "Status: " << (ll1 ? "Grammar is LL(1)" : "Grammar is NOT LL(1)") << "\n\n";

    if (!conflictMessages.empty()) {
        output << "Conflicts\n---------\n";
        for (const std::string &message : conflictMessages) {
            output << message << '\n';
        }
        output << '\n';
    }

    const int firstColWidth = 18;
    const int colWidth = 22;
    output << std::left << std::setw(firstColWidth) << "NonTerminal";
    for (const std::string &terminal : headers) {
        output << std::left << std::setw(colWidth) << terminal;
    }
    output << '\n';

    output << std::string(firstColWidth + colWidth * static_cast<int>(headers.size()), '-') << '\n';

    for (const std::string &nonTerminal : nonTerminals) {
        output << std::left << std::setw(firstColWidth) << nonTerminal;
        for (const std::string &terminal : headers) {
            std::string value;
            if (hasEntry(nonTerminal, terminal)) {
                value = nonTerminal + " -> " + joinProduction(getEntry(nonTerminal, terminal));
            } else {
                value = "-";
            }
            if (static_cast<int>(value.size()) > colWidth - 1) {
                value = value.substr(0, static_cast<std::size_t>(colWidth - 4)) + "...";
            }
            output << std::left << std::setw(colWidth) << value;
        }
        output << '\n';
    }

    return output.str();
}

void ParseTable::writeToFile(const std::string &path) const {
    std::ofstream output(path);
    output << toString();
}

Parser::Parser(const Grammar &grammar, const FirstFollow &firstFollow, const ParseTable &parseTable)
    : grammar(grammar), firstFollow(firstFollow), parseTable(parseTable) {}

std::vector<std::string> Parser::tokenizeInputLine(const std::string &line) {
    std::istringstream input(line);
    std::vector<std::string> tokens;
    std::string token;
    while (input >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string Parser::joinTokens(const std::vector<std::string> &tokens, std::size_t startIndex) {
    std::ostringstream output;
    for (std::size_t i = startIndex; i < tokens.size(); ++i) {
        output << tokens[i];
        if (i + 1 < tokens.size()) {
            output << ' ';
        }
    }
    return output.str();
}

std::string Parser::joinStrings(const std::vector<std::string> &items, const std::string &separator) {
    std::ostringstream output;
    for (std::size_t i = 0; i < items.size(); ++i) {
        output << items[i];
        if (i + 1 < items.size()) {
            output << separator;
        }
    }
    return output.str();
}

ParseResult Parser::parseLine(const std::string &line, int lineNumber) const {
    ParseResult result;
    if (!parseTable.isLL1()) {
        result.traceLines.push_back("Parsing skipped because the transformed grammar is not LL(1).");
        return result;
    }

    std::vector<std::string> inputTokens = tokenizeInputLine(line);
    inputTokens.push_back("$");

    ErrorHandler errorHandler;
    ParserStack stack;
    TreeNode *root = createNode(grammar.getStartSymbol());
    result.parseTreeRoot = root;

    stack.push({"$", nullptr});
    stack.push({grammar.getStartSymbol(), root});

    std::size_t inputIndex = 0;
    int step = 1;

    while (!stack.isEmpty() && step <= MAX_PARSE_STEPS) {
        const std::string stackText = stack.toString();
        const std::string remainingInput = joinTokens(inputTokens, inputIndex);
        const StackItem current = stack.top();
        const std::string X = current.symbol;
        const std::string a = inputTokens[inputIndex];
        std::ostringstream action;

        if (X == "$" && a == "$") {
            action << "Accept";
            std::ostringstream trace;
            trace << std::setw(4) << step << " | " << stackText << " | " << remainingInput << " | " << action.str();
            result.traceLines.push_back(trace.str());
            result.accepted = (errorHandler.count() == 0);
            break;
        }

        if (grammar.isTerminal(X) || X == "$") {
            if (X == a) {
                stack.pop();
                ++inputIndex;
                action << "Match " << a;
            } else {
                errorHandler.addError(lineNumber, static_cast<int>(inputIndex) + 1, X, a,
                                      "Missing or mismatched terminal");
                stack.pop();
                action << "ERROR: expected " << X << ", found " << a << ". Pop " << X << " from stack for recovery";
            }
        } else {
            if (parseTable.hasEntry(X, a)) {
                const std::vector<std::string> &rhs = parseTable.getEntry(X, a);
                stack.pop();
                action << X << " -> " << ParseTable::joinProduction(rhs);

                std::vector<TreeNode *> children;
                for (const std::string &symbol : rhs) {
                    TreeNode *child = createNode(symbol);
                    current.node->children.push_back(child);
                    children.push_back(child);
                }

                if (!(rhs.size() == 1 && rhs[0] == EPSILON)) {
                    for (int i = static_cast<int>(rhs.size()) - 1; i >= 0; --i) {
                        stack.push({rhs[static_cast<std::size_t>(i)], children[static_cast<std::size_t>(i)]});
                    }
                }
            } else {
                std::vector<std::string> expected = parseTable.expectedTokensFor(X);
                const std::string expectedText = expected.empty() ? "no valid lookahead" : joinStrings(expected, ", ");
                errorHandler.addError(lineNumber, static_cast<int>(inputIndex) + 1, expectedText, a,
                                      "Empty parsing table entry for " + X);

                const auto &follow = firstFollow.getFollowSets().at(X);
                if (follow.find(a) != follow.end() || a == "$") {
                    stack.pop();
                    action << "ERROR: no rule for M[" << X << ", " << a << "]. Synchronize by popping " << X;
                } else {
                    ++inputIndex;
                    action << "ERROR: unexpected token " << a << ". Skip input token for panic-mode recovery";
                    if (inputIndex >= inputTokens.size()) {
                        inputTokens.push_back("$");
                    }
                }
            }
        }

        std::ostringstream trace;
        trace << std::setw(4) << step << " | " << stackText << " | " << remainingInput << " | " << action.str();
        result.traceLines.push_back(trace.str());
        ++step;
    }

    if (step > MAX_PARSE_STEPS) {
        errorHandler.addError(lineNumber, static_cast<int>(inputIndex) + 1, "termination", "loop",
                              "Parser stopped after exceeding the maximum number of steps");
    }

    result.errorCount = errorHandler.count();
    result.errorSummary = errorHandler.toString();

    if (!result.accepted && result.errorCount == 0) {
        result.errorSummary = "Parsing ended without full acceptance. Check the trace for recovery behavior.\n";
    }

    return result;
}
