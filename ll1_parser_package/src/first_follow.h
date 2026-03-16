#ifndef FIRST_FOLLOW_H
#define FIRST_FOLLOW_H

#include "grammar.h"

#include <map>
#include <set>
#include <string>
#include <vector>

class FirstFollow {
public:
    explicit FirstFollow(const Grammar &grammar);

    void compute();

    const std::map<std::string, std::set<std::string>> &getFirstSets() const;
    const std::map<std::string, std::set<std::string>> &getFollowSets() const;
    std::set<std::string> firstOfSequence(const std::vector<std::string> &sequence) const;

    std::string toString() const;
    void writeToFile(const std::string &path) const;

private:
    const Grammar &grammar;
    std::map<std::string, std::set<std::string>> firstSets;
    std::map<std::string, std::set<std::string>> followSets;

    void computeFirstSets();
    void computeFollowSets();
    static std::string joinSet(const std::set<std::string> &items);
};

#endif
