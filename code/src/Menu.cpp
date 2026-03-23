#include "menu/Menu.h"
#include "parser/CSVParser.h"
#include "output/OutputWriter.h"

#include <iostream>
#include <limits>
#include <iomanip>

/**
 * @brief Constructs the menu with no data loaded.
 */
Menu::Menu() : dataLoaded_(false), resultAvailable_(false) {}

/**
 * @brief Checks if data has been loaded.
 * @return True if a dataset is currently loaded.
 */
bool Menu::ensureDataLoaded() {
    if (!dataLoaded_) {
        std::cout << "No dataset loaded. Please load a dataset first (option 1)." << std::endl;
        return false;
    }
    return true;
}

/**
 * @brief Displays the main menu with all available options.
 */
void Menu::displayMenu() {
    std::cout << "\n╔══════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║     Scientific Conference Organization Tool         ║" << std::endl;
    std::cout << "╠══════════════════════════════════════════════════════╣" << std::endl;

    if (dataLoaded_) {
        std::cout << "║  File: " << std::left << std::setw(44) << currentFile_ << " ║" << std::endl;
        std::cout << "║  Submissions: " << std::left << std::setw(5) << submissions_.size()
                  << "  Reviewers: " << std::left << std::setw(22) << reviewers_.size() << " ║" << std::endl;
        std::cout << "╠══════════════════════════════════════════════════════╣" << std::endl;
    }

    std::cout << "║  1. Load Dataset                                    ║" << std::endl;
    std::cout << "║  2. View Submissions                                ║" << std::endl;
    std::cout << "║  3. View Reviewers                                  ║" << std::endl;
    std::cout << "║  4. View Parameters                                 ║" << std::endl;
    std::cout << "║  5. View Control Settings                           ║" << std::endl;
    std::cout << "║  6. Run Assignment Solver                           ║" << std::endl;
    std::cout << "║  7. Change Assignment Mode (0-3)                    ║" << std::endl;
    std::cout << "║  8. Change Risk Analysis Level                      ║" << std::endl;
    std::cout << "║  9. Change Min Reviews Per Submission               ║" << std::endl;
    std::cout << "║ 10. Change Max Reviews Per Reviewer                 ║" << std::endl;
    std::cout << "║ 11. Export Results to File                          ║" << std::endl;
    std::cout << "║  0. Exit                                            ║" << std::endl;
    std::cout << "╚══════════════════════════════════════════════════════╝" << std::endl;
    std::cout << "Select option: ";
}

/**
 * @brief Main menu loop.
 *
 * Continuously displays menu and processes user choices until exit (0).
 */
void Menu::run() {
    int choice = -1;

    while (true) {
        displayMenu();
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number." << std::endl;
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 0:
                std::cout << "Exiting. Goodbye!" << std::endl;
                return;
            case 1: loadDataset(); break;
            case 2: showSubmissions(); break;
            case 3: showReviewers(); break;
            case 4: showParameters(); break;
            case 5: showControl(); break;
            case 6: runAssignment(); break;
            case 7: changeAssignmentMode(); break;
            case 8: changeRiskAnalysis(); break;
            case 9: changeMinReviews(); break;
            case 10: changeMaxReviews(); break;
            case 11: exportResults(); break;
            default:
                std::cout << "Invalid option. Please select 0-11." << std::endl;
        }
    }
}

/**
 * @brief Loads and parses a CSV dataset file.
 */
void Menu::loadDataset() {
    std::cout << "Enter dataset file path: ";
    std::string filename;
    std::getline(std::cin, filename);

    // Clear previous data
    submissions_.clear();
    reviewers_.clear();
    params_ = Parameters();
    control_ = Control();
    resultAvailable_ = false;

    CSVParser parser;
    if (parser.parseFile(filename, submissions_, reviewers_, params_, control_)) {
        dataLoaded_ = true;
        currentFile_ = filename;
        std::cout << "Dataset loaded successfully!" << std::endl;
        std::cout << "  Submissions: " << submissions_.size() << std::endl;
        std::cout << "  Reviewers:   " << reviewers_.size() << std::endl;
        std::cout << "  Mode:        " << control_.generateAssignments << std::endl;
        std::cout << "  Risk Level:  " << control_.riskAnalysis << std::endl;
    } else {
        dataLoaded_ = false;
        std::cout << "Failed to load dataset. Check file path and format." << std::endl;
    }
}

/**
 * @brief Shows all submissions in a formatted table.
 */
void Menu::showSubmissions() {
    if (!ensureDataLoaded()) return;

    std::cout << "\n--- Submissions (" << submissions_.size() << " total) ---" << std::endl;
    std::cout << std::left << std::setw(6) << "ID"
              << std::setw(40) << "Title"
              << std::setw(25) << "Authors"
              << std::setw(30) << "Email"
              << std::setw(8) << "Primary"
              << "Secondary" << std::endl;
    std::cout << std::string(115, '-') << std::endl;

    for (const auto &s : submissions_) {
        std::cout << std::left << std::setw(6) << s.id
                  << std::setw(40) << s.title.substr(0, 38)
                  << std::setw(25) << s.authors.substr(0, 23)
                  << std::setw(30) << s.email.substr(0, 28)
                  << std::setw(8) << s.primaryDomain;
        if (s.secondaryDomain != -1)
            std::cout << s.secondaryDomain;
        else
            std::cout << "-";
        std::cout << std::endl;
    }
}

/**
 * @brief Shows all reviewers in a formatted table.
 */
void Menu::showReviewers() {
    if (!ensureDataLoaded()) return;

    std::cout << "\n--- Reviewers (" << reviewers_.size() << " total) ---" << std::endl;
    std::cout << std::left << std::setw(6) << "ID"
              << std::setw(30) << "Name"
              << std::setw(35) << "Email"
              << std::setw(10) << "Primary"
              << "Secondary" << std::endl;
    std::cout << std::string(90, '-') << std::endl;

    for (const auto &r : reviewers_) {
        std::cout << std::left << std::setw(6) << r.id
                  << std::setw(30) << r.name.substr(0, 28)
                  << std::setw(35) << r.email.substr(0, 33)
                  << std::setw(10) << r.primaryExpertise;
        if (r.secondaryExpertise != -1)
            std::cout << r.secondaryExpertise;
        else
            std::cout << "-";
        std::cout << std::endl;
    }
}

/**
 * @brief Shows current parameter settings.
 */
void Menu::showParameters() {
    if (!ensureDataLoaded()) return;

    std::cout << "\n--- Parameters ---" << std::endl;
    std::cout << "  MinReviewsPerSubmission:    " << params_.minReviewsPerSubmission << std::endl;
    std::cout << "  MaxReviewsPerReviewer:      " << params_.maxReviewsPerReviewer << std::endl;
    std::cout << "  PrimaryReviewerExpertise:   " << params_.primaryReviewerExpertise << std::endl;
    std::cout << "  SecondaryReviewerExpertise:  " << params_.secondaryReviewerExpertise << std::endl;
    std::cout << "  PrimarySubmissionDomain:    " << params_.primarySubmissionDomain << std::endl;
    std::cout << "  SecondarySubmissionDomain:   " << params_.secondarySubmissionDomain << std::endl;
}

/**
 * @brief Shows current control settings.
 */
void Menu::showControl() {
    if (!ensureDataLoaded()) return;

    std::cout << "\n--- Control Settings ---" << std::endl;
    std::cout << "  GenerateAssignments: " << control_.generateAssignments;
    switch (control_.generateAssignments) {
        case 0: std::cout << " (compute but do not report)"; break;
        case 1: std::cout << " (primary domains only)"; break;
        case 2: std::cout << " (primary+secondary submission, primary reviewer)"; break;
        case 3: std::cout << " (all primary+secondary domains)"; break;
    }
    std::cout << std::endl;
    std::cout << "  RiskAnalysis:        " << control_.riskAnalysis;
    if (control_.riskAnalysis == 0) std::cout << " (disabled)";
    else if (control_.riskAnalysis == 1) std::cout << " (single reviewer failure)";
    else std::cout << " (K=" << control_.riskAnalysis << " reviewer failures)";
    std::cout << std::endl;
    std::cout << "  OutputFileName:      " << control_.outputFileName << std::endl;
}

/**
 * @brief Runs the assignment solver and displays results.
 */
void Menu::runAssignment() {
    if (!ensureDataLoaded()) return;

    std::cout << "\nRunning assignment solver..." << std::endl;
    std::cout << "  Mode: " << control_.generateAssignments << std::endl;
    std::cout << "  Min Reviews: " << params_.minReviewsPerSubmission << std::endl;
    std::cout << "  Max Reviews: " << params_.maxReviewsPerReviewer << std::endl;
    std::cout << "  Risk Level:  " << control_.riskAnalysis << std::endl;

    AssignmentSolver solver(submissions_, reviewers_, params_, control_);
    lastResult_ = solver.solve();
    resultAvailable_ = true;

    // Display results (mode 0 suppresses assignment output)
    if (control_.generateAssignments != 0) {
        OutputWriter::printToConsole(lastResult_, control_);
    } else {
        std::cout << "\nAssignment computed (mode 0 - not reported)." << std::endl;
        std::cout << "Total assignments: " << lastResult_.totalAssignments << std::endl;
        if (lastResult_.feasible) {
            std::cout << "Status: FEASIBLE" << std::endl;
        } else {
            std::cout << "Status: INFEASIBLE" << std::endl;
        }
    }
}

/**
 * @brief Changes the GenerateAssignments mode.
 */
void Menu::changeAssignmentMode() {
    if (!ensureDataLoaded()) return;

    std::cout << "\nCurrent mode: " << control_.generateAssignments << std::endl;
    std::cout << "  0: Compute but do not report" << std::endl;
    std::cout << "  1: Primary domains only" << std::endl;
    std::cout << "  2: Primary+Secondary submission, Primary reviewer" << std::endl;
    std::cout << "  3: All Primary+Secondary domains" << std::endl;
    std::cout << "Enter new mode (0-3): ";

    int mode;
    if (std::cin >> mode && mode >= 0 && mode <= 3) {
        control_.generateAssignments = mode;
        resultAvailable_ = false;
        std::cout << "Assignment mode changed to " << mode << "." << std::endl;
    } else {
        std::cout << "Invalid mode." << std::endl;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/**
 * @brief Changes the RiskAnalysis level.
 */
void Menu::changeRiskAnalysis() {
    if (!ensureDataLoaded()) return;

    std::cout << "\nCurrent risk level: " << control_.riskAnalysis << std::endl;
    std::cout << "  0: No risk analysis" << std::endl;
    std::cout << "  1: Single reviewer failure" << std::endl;
    std::cout << "  K: K simultaneous reviewer failures" << std::endl;
    std::cout << "Enter new risk level: ";

    int level;
    if (std::cin >> level && level >= 0) {
        control_.riskAnalysis = level;
        resultAvailable_ = false;
        std::cout << "Risk analysis level changed to " << level << "." << std::endl;
    } else {
        std::cout << "Invalid level." << std::endl;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/**
 * @brief Changes MinReviewsPerSubmission.
 */
void Menu::changeMinReviews() {
    if (!ensureDataLoaded()) return;

    std::cout << "Current MinReviewsPerSubmission: " << params_.minReviewsPerSubmission << std::endl;
    std::cout << "Enter new value: ";

    int val;
    if (std::cin >> val && val > 0) {
        params_.minReviewsPerSubmission = val;
        resultAvailable_ = false;
        std::cout << "MinReviewsPerSubmission changed to " << val << "." << std::endl;
    } else {
        std::cout << "Invalid value (must be positive)." << std::endl;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/**
 * @brief Changes MaxReviewsPerReviewer.
 */
void Menu::changeMaxReviews() {
    if (!ensureDataLoaded()) return;

    std::cout << "Current MaxReviewsPerReviewer: " << params_.maxReviewsPerReviewer << std::endl;
    std::cout << "Enter new value: ";

    int val;
    if (std::cin >> val && val > 0) {
        params_.maxReviewsPerReviewer = val;
        resultAvailable_ = false;
        std::cout << "MaxReviewsPerReviewer changed to " << val << "." << std::endl;
    } else {
        std::cout << "Invalid value (must be positive)." << std::endl;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/**
 * @brief Exports the last result to a file.
 */
void Menu::exportResults() {
    if (!ensureDataLoaded()) return;
    if (!resultAvailable_) {
        std::cout << "No results available. Run the assignment solver first (option 6)." << std::endl;
        return;
    }

    std::string filename = control_.outputFileName;
    std::cout << "Export to file [" << filename << "]: ";
    std::string input;
    std::getline(std::cin, input);
    if (!input.empty()) {
        filename = input;
    }

    if (OutputWriter::writeToFile(filename, lastResult_, control_)) {
        std::cout << "Results exported to '" << filename << "'." << std::endl;
    }
}
