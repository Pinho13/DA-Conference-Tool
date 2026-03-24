/**
 * @file main.cpp
 * @brief Entry point for the Scientific Conference Organization Tool.
 *
 * Supports two modes of operation:
 *   - **Batch mode**: `./conferenceTool -b input.csv output.csv`
 *     Parses the input file, runs the assignment solver, and writes results
 *     to the output file. Errors are directed to stderr.
 *
 *   - **Interactive mode**: `./conferenceTool`
 *     Launches a command-line menu for loading datasets, viewing data,
 *     running assignments, performing risk analysis, and exporting results.
 *
 * @complexity Batch mode: O(V * E^2) for assignment + O(R * V * E^2) with risk analysis.
 */

#include <iostream>
#include <string>
#include <vector>
#include "parser/CSVParser.h"
#include "parser/InputValidator.h"
#include "models/ConferenceData.h"
#include "solver/AssignmentSolver.h"
#include "output/OutputWriter.h"
#include "menu/Menu.h"

/**
 * @brief Runs the tool in batch mode.
 *
 * Parses command-line arguments, loads the input CSV, runs the solver,
 * and writes results to the output file. Returns non-zero on error.
 *
 * @param inputFile Path to the input CSV file.
 * @param outputFile Path to the output CSV file.
 * @return 0 on success, 1 on error.
 */
int runBatchMode(const std::string &inputFile, const std::string &outputFile) {
    // Parse input file
    std::vector<Submission> submissions;
    std::vector<Reviewer> reviewers;
    Parameters params;
    Control control;

    CSVParser parser;
    if (!parser.parseFile(inputFile, submissions, reviewers, params, control)) {
        std::cerr << "Error: Failed to parse input file '" << inputFile << "'." << std::endl;
        return 1;
    }

    // Validate parsed data
    InputValidator validator;
    if (!validator.validate(submissions, reviewers, params, control)) {
        validator.printErrors();
        return 1;
    }

    // Override output filename with command-line argument
    control.outputFileName = outputFile;

    // Run the assignment solver
    AssignmentSolver solver(submissions, reviewers, params, control);
    AssignmentResult result = solver.solve();

    // Write output
    if (!OutputWriter::writeToFile(outputFile, result, control)) {
        std::cerr << "Error: Failed to write output file '" << outputFile << "'." << std::endl;
        return 1;
    }

    // Print summary to stdout
    std::cout << "Assignment completed." << std::endl;
    std::cout << "  Input:       " << inputFile << std::endl;
    std::cout << "  Output:      " << outputFile << std::endl;
    std::cout << "  Submissions: " << submissions.size() << std::endl;
    std::cout << "  Reviewers:   " << reviewers.size() << std::endl;
    std::cout << "  Assignments: " << result.totalAssignments << std::endl;
    std::cout << "  Feasible:    " << (result.feasible ? "Yes" : "No") << std::endl;

    if (!result.missingReviews.empty()) {
        std::cout << "  Under-reviewed submissions: " << result.missingReviews.size() << std::endl;
    }

    if (control.riskAnalysis >= 1) {
        std::cout << "  Risky reviewers: ";
        if (result.riskyReviewers.empty()) {
            std::cout << "None" << std::endl;
        } else {
            for (size_t i = 0; i < result.riskyReviewers.size(); i++) {
                if (i > 0) std::cout << ", ";
                std::cout << result.riskyReviewers[i];
            }
            std::cout << std::endl;
        }
    }

    return 0;
}

/**
 * @brief Prints usage information.
 * @param progName The program name (argv[0]).
 */
void printUsage(const std::string &progName) {
    std::cerr << "Usage:" << std::endl;
    std::cerr << "  " << progName << "                    (interactive mode)" << std::endl;
    std::cerr << "  " << progName << " -b input.csv output.csv  (batch mode)" << std::endl;
}

/**
 * @brief Main entry point.
 *
 * Parses command-line arguments to determine mode of operation.
 * No arguments: interactive menu mode.
 * `-b input.csv output.csv`: batch mode.
 */
int main(int argc, char *argv[]) {
    if (argc == 1) {
        // Interactive mode
        Menu menu;
        menu.run();
        return 0;
    }

    if (argc == 4 && std::string(argv[1]) == "-b") {
        // Batch mode
        return runBatchMode(argv[2], argv[3]);
    }

    // Invalid arguments
    printUsage(argv[0]);
    return 1;
}
