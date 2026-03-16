#include "first_follow.h"

#include <fstream>
#include <sstream>

namespace {
const std::string EPSILON = "epsilon";
}

FirstFollow::FirstFollow(const Grammar &grammar) : grammar(grammar) {}

void FirstFollow::compute() {
    computeFirstSets();
    computeFollowSets();
}

const std::map<std::string, std::set<std::string>> &FirstFollow::getFirstSets() const {
    return firstSets;
}

const std::map<std::string, std::set<std::string>> &FirstFollow::getFollowSets() const {
    return followSets;
}

std::set<std::string> FirstFollow::firstOfSequence(const std::vector<std::string> &sequence) const {
    std::set<std::string> result;
    if (sequence.empty()) {
        result.insert(EPSILON);
        return result;
    }

    bool allNullable = true;
    for (const std::string &symbol : sequence) {
        if (symbol == EPSILON) {
            result.insert(EPSILON);
            break;
        }

        if (grammar.isTerminal(symbol)) {
            result.insert(symbol);
            allNullable = false;
            break;
        }

        const auto it = firstSets.find(symbol);
        if (it != firstSets.end()) {
            for (const std::string &item : it->second) {
                if (item != EPSILON) {
                    result.insert(item);
                }
            }
            if (it->second.find(EPSILON) == it->second.end()) {
                allNullable = false;
                break;
            }
        } else {
            allNullable = false;
            break;
        }
    }

    if (allNullable) {
        result.insert(EPSILON);
    }
    return result;
}

void FirstFollow::computeFirstSets() {
    firstSets.clear();
    for (const std::string &nt : grammar.getNonTerminalOrder()) {
        firstSets[nt] = {};
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (const std::string &lhs : grammar.getNonTerminalOrder()) {
            const auto &rules = grammar.getProductions().at(lhs);
            for (const auto &rhs : rules) {
                std::set<std::string> firstSeq = firstOfSequence(rhs);
                for (const std::string &item : firstSeq) {
                    if (firstSets[lhs].insert(item).second) {
                        changed = true;
                    }
                }
            }
        }
    }
}

void FirstFollow::computeFollowSets() {
    followSets.clear();
    for (const std::string &nt : grammar.getNonTerminalOrder()) {
        followSets[nt] = {};
    }
    followSets[grammar.getStartSymbol()].insert("$");

    bool changed = true;
    while (changed) {
        changed = false;
        for (const std::string &lhs : grammar.getNonTerminalOrder()) {
            const auto &rules = grammar.getProductions().at(lhs);
            for (const auto &rhs : rules) {
                for (std::size_t i = 0; i < rhs.size(); ++i) {
                    const std::string &symbol = rhs[i];
                    if (!grammar.isNonTerminal(symbol)) {
                        continue;
                    }

                    std::vector<std::string> suffix(rhs.begin() + static_cast<long>(i) + 1, rhs.end());
                    std::set<std::string> suffixFirst = firstOfSequence(suffix);

                    for (const std::string &item : suffixFirst) {
                        if (item != EPSILON) {
                            if (followSets[symbol].insert(item).second) {
                                changed = true;
                            }
                        }
                    }

                    if (suffix.empty() || suffixFirst.find(EPSILON) != suffixFirst.end()) {
                        for (const std::string &item : followSets[lhs]) {
                            if (followSets[symbol].insert(item).second) {
                                changed = true;
                            }
                        }
                    }
                }
            }
        }
    }
}

std::string FirstFollow::joinSet(const std::set<std::string> &items) {
    std::ostringstream output;
    output << "{ ";
    bool first = true;
    for (const std::string &item : items) {
        if (!first) {
            output << ", ";
        }
        output << item;
        first = false;
    }
    output << " }";
    return output.str();
}

std::string FirstFollow::toString() const {
    std::ostringstream output;
    output << "FIRST Sets\n";
    output << "==========\n";
    for (const std::string &nt : grammar.getNonTerminalOrder()) {
        output << "FIRST(" << nt << ") = " << joinSet(firstSets.at(nt)) << '\n';
    }
    output << '\n';
    output << "FOLLOW Sets\n";
    output << "===========\n";
    for (const std::string &nt : grammar.getNonTerminalOrder()) {
        output << "FOLLOW(" << nt << ") = " << joinSet(followSets.at(nt)) << '\n';
    }
    return output.str();
}

void FirstFollow::writeToFile(const std::string &path) const {
    std::ofstream output(path);
    output << toString();
}
