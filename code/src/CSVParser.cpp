#include "parser/CSVParser.h"

#include <fstream>
#include <sstream>
#include <iostream>

std::string CSVParser::trim(const std::string &s) {
    std::size_t start = s.find_first_not_of(" \t\r\n");
    std::size_t end = s.find_last_not_of(" \t\r\n");
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

/**
 * @brief Strips surrounding double quotes from a string.
 * @param s The input string.
 * @return The string with leading/trailing quotes removed.
 */
static std::string stripQuotes(const std::string &s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

/**
 * @brief Removes inline comments (everything after '#') from a data line.
 *
 * Respects quoted strings so that '#' inside quotes is not treated as a comment.
 *
 * @param line The input line.
 * @return The line with inline comments removed.
 */
static std::string stripInlineComment(const std::string &line) {
    bool inQuotes = false;
    for (std::size_t i = 0; i < line.size(); i++) {
        if (line[i] == '"') inQuotes = !inQuotes;
        if (line[i] == '#' && !inQuotes) {
            return line.substr(0, i);
        }
    }
    return line;
}

std::vector<std::string> CSVParser::splitCSVLine(const std::string &line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;

    while (std::getline(ss, token, ',')) {
        token = trim(token);
        token = stripQuotes(token);
        tokens.push_back(token);
    }

    return tokens;
}

CSVParser::Section CSVParser::detectSection(const std::string &line) {
    if (line == "#Submissions") return SUBMISSIONS;
    if (line == "#Reviewers") return REVIEWERS;
    if (line == "#Parameters") return PARAMETERS;
    if (line == "#Control") return CONTROL;

    return NONE;
}

void CSVParser::parseLine(const std::vector<std::string> &tokens, Section section,
                          std::vector<Submission> &submissions, std::vector<Reviewer> &reviewers,
                          Parameters &params, Control &control) {
    switch (section) {
        case SUBMISSIONS:
            if (tokens.size() >= 5) {
                Submission s;
                s.id = std::stoi(tokens[0]);
                s.title = tokens[1];
                s.authors = tokens[2];
                s.email = tokens[3];
                s.primaryDomain = std::stoi(tokens[4]);
                s.secondaryDomain = (tokens.size() > 5 && !tokens[5].empty()) ? std::stoi(tokens[5]) : -1;
                submissions.push_back(s);
            }
            break;

        case REVIEWERS:
            if (tokens.size() >= 4) {
                Reviewer r;
                r.id = std::stoi(tokens[0]);
                r.name = tokens[1];
                r.email = tokens[2];
                r.primaryExpertise = std::stoi(tokens[3]);
                r.secondaryExpertise = (tokens.size() > 4 && !tokens[4].empty()) ? std::stoi(tokens[4]) : -1;
                reviewers.push_back(r);
            }
            break;

        case PARAMETERS:
            if (tokens.size() >= 2) {
                std::string key = tokens[0];
                std::string value = tokens[1];
                if (key == "MinReviewsPerSubmission") params.minReviewsPerSubmission = std::stoi(value);
                else if (key == "MaxReviewsPerReviewer") params.maxReviewsPerReviewer = std::stoi(value);
                else if (key == "PrimaryReviewerExpertise") params.primaryReviewerExpertise = std::stoi(value);
                else if (key == "SecondaryReviewerExpertise") params.secondaryReviewerExpertise = std::stoi(value);
                else if (key == "PrimarySubmissionDomain") params.primarySubmissionDomain = std::stoi(value);
                else if (key == "SecondarySubmissionDomain") params.secondarySubmissionDomain = std::stoi(value);
            }
            break;

        case CONTROL:
            if (tokens.size() >= 2) {
                std::string key = tokens[0];
                std::string value = tokens[1];
                if (key == "GenerateAssignments") control.generateAssignments = std::stoi(value);
                else if (key == "RiskAnalysis") control.riskAnalysis = std::stoi(value);
                else if (key == "OutputFileName") control.outputFileName = value;
            }
            break;

        default:
            break;
    }
}

bool CSVParser::parseFile(const std::string &filename, std::vector<Submission> &submissions,
                          std::vector<Reviewer> &reviewers, Parameters &params, Control &control)
{
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file '" << filename << "'." << std::endl;
        return false;
    }

    Section section = NONE;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        lineNumber++;
        line = trim(line);
        if (line.empty()) continue;

        // Lines starting with '#' are section headers or comments
        if (line[0] == '#') {
            CSVParser::Section newSection = detectSection(line);
            section = (newSection == NONE) ? section : newSection;
            continue;
        }

        // Strip inline comments from data lines
        line = stripInlineComment(line);
        line = trim(line);
        if (line.empty()) continue;

        try {
            std::vector<std::string> tokens = splitCSVLine(line);
            parseLine(tokens, section, submissions, reviewers, params, control);
        } catch (const std::exception &e) {
            std::cerr << "Warning: Failed to parse line " << lineNumber
                      << ": " << e.what() << std::endl;
        }
    }

    file.close();

    // Validate: check for duplicate submission IDs
    for (size_t i = 0; i < submissions.size(); i++) {
        for (size_t j = i + 1; j < submissions.size(); j++) {
            if (submissions[i].id == submissions[j].id) {
                std::cerr << "Error: Duplicate submission ID " << submissions[i].id << std::endl;
                return false;
            }
        }
    }

    // Validate: check for duplicate reviewer IDs
    for (size_t i = 0; i < reviewers.size(); i++) {
        for (size_t j = i + 1; j < reviewers.size(); j++) {
            if (reviewers[i].id == reviewers[j].id) {
                std::cerr << "Error: Duplicate reviewer ID " << reviewers[i].id << std::endl;
                return false;
            }
        }
    }

    // Validate: check parameter values
    if (params.minReviewsPerSubmission <= 0) {
        std::cerr << "Error: MinReviewsPerSubmission must be positive." << std::endl;
        return false;
    }
    if (params.maxReviewsPerReviewer <= 0) {
        std::cerr << "Error: MaxReviewsPerReviewer must be positive." << std::endl;
        return false;
    }

    return true;
}
