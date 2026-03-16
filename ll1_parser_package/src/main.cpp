#include "first_follow.h"
#include "grammar.h"
#include "parser.h"
#include "tree.h"

#include <cerrno>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

struct InputRun {
    std::string label;
    std::string filePath;
};

static char preferredSep() {
#ifdef _WIN32
    return '\\';
#else
    return '/';
#endif
}

std::string normalizePath(std::string path) {
    for (size_t i = 0; i < path.size(); ++i) {
        if (path[i] == '/' || path[i] == '\\') {
            path[i] = preferredSep();
        }
    }
    return path;
}

std::string joinPath(const std::string &a, const std::string &b) {
    if (a.empty()) return normalizePath(b);
    if (b.empty()) return normalizePath(a);
    std::string left = normalizePath(a);
    std::string right = normalizePath(b);
    char sep = preferredSep();
    if (left[left.size() - 1] == sep) return left + right;
    return left + sep + right;
}

std::string baseName(const std::string &path) {
    size_t pos = path.find_last_of("/\\");
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
}

std::string extensionOf(const std::string &path) {
    std::string name = baseName(path);
    size_t pos = name.find_last_of('.');
    if (pos == std::string::npos) return "";
    return name.substr(pos);
}

std::string stemOf(const std::string &path) {
    std::string name = baseName(path);
    size_t pos = name.find_last_of('.');
    if (pos == std::string::npos) return name;
    return name.substr(0, pos);
}

bool fileExists(const std::string &path) {
    std::ifstream input(path.c_str());
    return input.good();
}

bool directoryExists(const std::string &path) {
    struct stat info;
    if (stat(path.c_str(), &info) != 0) return false;
    return (info.st_mode & S_IFDIR) != 0;
}

bool createSingleDirectory(const std::string &path) {
    if (path.empty() || directoryExists(path)) return true;
#ifdef _WIN32
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
#else
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
#endif
}

bool createDirectories(const std::string &path) {
    if (path.empty()) return true;
    std::string normalized = normalizePath(path);
    std::string current;

    size_t start = 0;
#ifdef _WIN32
    if (normalized.size() >= 2 && normalized[1] == ':') {
        current = normalized.substr(0, 2);
        start = 2;
    }
#endif
    if (!normalized.empty() && (normalized[0] == '/' || normalized[0] == '\\')) {
        current += preferredSep();
        start = 1;
    }

    size_t i = start;
    while (i <= normalized.size()) {
        size_t pos = normalized.find_first_of("/\\", i);
        std::string part;
        if (pos == std::string::npos) {
            part = normalized.substr(i);
            i = normalized.size() + 1;
        } else {
            part = normalized.substr(i, pos - i);
            i = pos + 1;
        }

        if (part.empty()) continue;
        if (!current.empty() && current[current.size() - 1] != preferredSep() && current[current.size() - 1] != ':') {
            current += preferredSep();
        }
        current += part;
        if (!createSingleDirectory(current)) return false;
    }
    return true;
}

std::vector<std::string> listRegularFiles(const std::string &directory) {
    std::vector<std::string> files;
#ifdef _WIN32
    std::string pattern = joinPath(directory, "*");
    WIN32_FIND_DATAA data;
    HANDLE hFind = FindFirstFileA(pattern.c_str(), &data);
    if (hFind == INVALID_HANDLE_VALUE) return files;
    do {
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            files.push_back(joinPath(directory, data.cFileName));
        }
    } while (FindNextFileA(hFind, &data) != 0);
    FindClose(hFind);
#else
    DIR *dir = opendir(directory.c_str());
    if (!dir) return files;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        std::string full = joinPath(directory, name);
        struct stat info;
        if (stat(full.c_str(), &info) == 0 && (info.st_mode & S_IFREG)) {
            files.push_back(full);
        }
    }
    closedir(dir);
#endif
    return files;
}

void writeText(const std::string &path, const std::string &text) {
    std::ofstream output(path.c_str());
    output << text;
}

std::vector<InputRun> findInputFilesForGrammar(const std::string &inputDir, const std::string &stem) {
    std::vector<InputRun> files;
    const std::vector<std::pair<std::string, std::string> > patterns = {
        std::make_pair(std::string("valid"), stem + "_valid.txt"),
        std::make_pair(std::string("errors"), stem + "_errors.txt"),
        std::make_pair(std::string("edge_cases"), stem + "_edge_cases.txt")
    };

    for (size_t i = 0; i < patterns.size(); ++i) {
        std::string candidate = joinPath(inputDir, patterns[i].second);
        if (fileExists(candidate)) {
            InputRun run;
            run.label = patterns[i].first;
            run.filePath = candidate;
            files.push_back(run);
        }
    }
    return files;
}

bool processGrammar(const std::string &grammarFile, const std::vector<InputRun> &inputs, const std::string &outputDir) {
    Grammar grammar;
    std::string errorMessage;
    if (!grammar.loadFromFile(grammarFile, errorMessage)) {
        std::cerr << errorMessage << '\n';
        return false;
    }

    Grammar transformed = grammar;
    transformed.leftFactor();
    transformed.removeLeftRecursion();
    transformed.recalculateTerminals();

    if (!createDirectories(outputDir)) {
        std::cerr << "Failed to create output directory: " << outputDir << '\n';
        return false;
    }
    transformed.writeToFile(joinPath(outputDir, "grammar_transformed.txt"));

    FirstFollow firstFollow(transformed);
    firstFollow.compute();
    firstFollow.writeToFile(joinPath(outputDir, "first_follow_sets.txt"));

    ParseTable parseTable;
    parseTable.build(transformed, firstFollow);
    parseTable.writeToFile(joinPath(outputDir, "parsing_table.txt"));

    std::ostringstream summary;
    summary << "Original Grammar\n================\n" << grammar.toString() << '\n';
    summary << "Transformed Grammar\n===================\n" << transformed.toString() << '\n';
    summary << firstFollow.toString() << "\n\n";
    summary << parseTable.toString() << '\n';
    writeText(joinPath(outputDir, "summary.txt"), summary.str());

    if (!parseTable.isLL1()) {
        writeText(joinPath(outputDir, "parse_trees.txt"), "Parsing skipped because the transformed grammar is not LL(1).\n");
        for (size_t i = 0; i < inputs.size(); ++i) {
            writeText(joinPath(outputDir, "parsing_trace_" + inputs[i].label + ".txt"),
                      "Parsing skipped because the transformed grammar is not LL(1).\n");
        }
        return true;
    }

    Parser parser(transformed, firstFollow, parseTable);
    std::ostringstream parseTrees;

    for (size_t i = 0; i < inputs.size(); ++i) {
        std::ifstream inFile(inputs[i].filePath.c_str());
        std::ostringstream traceText;
        traceText << "Input File: " << baseName(inputs[i].filePath) << "\n";
        traceText << "============================================================\n\n";

        std::string line;
        int lineNumber = 0;
        while (std::getline(inFile, line)) {
            ++lineNumber;
            ParseResult result = parser.parseLine(line, lineNumber);

            traceText << "Line " << lineNumber << ": " << (line.empty() ? "<empty>" : line) << "\n";
            traceText << "Step | Stack | Input | Action\n";
            traceText << "------------------------------------------------------------\n";
            for (size_t j = 0; j < result.traceLines.size(); ++j) {
                traceText << result.traceLines[j] << '\n';
            }
            traceText << "Result: " << (result.accepted ? "Accepted" : "Rejected")
                      << " with " << result.errorCount << " error(s).\n";
            if (!result.errorSummary.empty()) {
                traceText << result.errorSummary;
            }
            traceText << "\n";

            if (result.accepted && result.parseTreeRoot != NULL) {
                parseTrees << "Input File: " << baseName(inputs[i].filePath) << " | Line " << lineNumber << "\n";
                parseTrees << "Input: " << (line.empty() ? "<empty>" : line) << "\n";
                parseTrees << renderTree(result.parseTreeRoot) << "\n";
            }

            delete result.parseTreeRoot;
        }

        writeText(joinPath(outputDir, "parsing_trace_" + inputs[i].label + ".txt"), traceText.str());
    }

    if (parseTrees.str().empty()) {
        parseTrees << "No accepted strings were found, so no parse trees were generated.\n";
    }
    writeText(joinPath(outputDir, "parse_trees.txt"), parseTrees.str());
    return true;
}

int main(int argc, char *argv[]) {
    if (argc == 1) {
        std::string root = ".";
        std::string inputDir = joinPath(root, "input");
        std::string outputRoot = joinPath(root, "output");

        if (!directoryExists(inputDir)) {
            std::cerr << "Input directory not found: " << inputDir << '\n';
            return 1;
        }

        std::vector<std::string> files = listRegularFiles(inputDir);
        bool anyProcessed = false;
        for (size_t i = 0; i < files.size(); ++i) {
            std::string file = files[i];
            std::string stem = stemOf(file);
            if (extensionOf(file) == ".txt" && stem.find("grammar") == 0 && stem.find('_') == std::string::npos) {
                std::vector<InputRun> inputs = findInputFilesForGrammar(inputDir, stem);
                std::string grammarOutputDir = joinPath(outputRoot, stem);
                std::cout << "Processing " << baseName(file) << "...\n";
                if (processGrammar(file, inputs, grammarOutputDir)) {
                    anyProcessed = true;
                }
            }
        }

        if (!anyProcessed) {
            std::cerr << "No grammar files found in input/.\n";
            return 1;
        }

        std::cout << "Done. Check the output/ directory for generated files.\n";
        return 0;
    }

    if (argc < 3) {
        std::cerr << "Usage:\n"
                  << "  ./ll1_parser                      # process all sample grammars in input/\n"
                  << "  ./ll1_parser <grammar> <input> [output_dir]\n";
        return 1;
    }

    std::string grammarFile = argv[1];
    std::string inputFile = argv[2];
    std::string outputDir = (argc >= 4) ? argv[3] : joinPath("output", stemOf(grammarFile));

    std::vector<InputRun> inputs;
    InputRun run;
    run.label = stemOf(inputFile);
    run.filePath = inputFile;
    inputs.push_back(run);

    if (!processGrammar(grammarFile, inputs, outputDir)) {
        return 1;
    }

    std::cout << "Done. Check " << outputDir << " for generated files.\n";
    return 0;
}