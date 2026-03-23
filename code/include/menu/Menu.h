#ifndef MENU_H
#define MENU_H

/**
 * @file Menu.h
 * @brief Defines the interactive command-line Menu for the Conference Tool.
 *
 * Provides a user-friendly interface to load datasets, view submissions/reviewers,
 * run the assignment solver, perform risk analysis, and export results.
 */

#include "models/ConferenceData.h"
#include "solver/AssignmentSolver.h"
#include <vector>
#include <string>

/**
 * @brief Interactive command-line menu for the Conference Review Assignment Tool.
 *
 * Exposes all implemented functionalities through a numbered menu system.
 * Supports loading CSV files, viewing data, running assignments with different
 * modes, performing risk analysis, and exporting results.
 */
class Menu {
public:
    /**
     * @brief Constructs the menu (no data loaded initially).
     */
    Menu();

    /**
     * @brief Runs the main menu loop until the user chooses to exit.
     */
    void run();

private:
    std::vector<Submission> submissions_;
    std::vector<Reviewer> reviewers_;
    Parameters params_;
    Control control_;
    bool dataLoaded_;               ///< Whether a dataset has been loaded
    std::string currentFile_;       ///< Path to the currently loaded file
    AssignmentResult lastResult_;   ///< Result from the last solver run
    bool resultAvailable_;          ///< Whether a result is available

    /**
     * @brief Displays the main menu options.
     */
    void displayMenu();

    /**
     * @brief Loads and parses a CSV dataset file.
     */
    void loadDataset();

    /**
     * @brief Displays all loaded submissions.
     */
    void showSubmissions();

    /**
     * @brief Displays all loaded reviewers.
     */
    void showReviewers();

    /**
     * @brief Displays current parameter settings.
     */
    void showParameters();

    /**
     * @brief Displays current control settings.
     */
    void showControl();

    /**
     * @brief Runs the assignment solver with current settings.
     */
    void runAssignment();

    /**
     * @brief Allows the user to change the GenerateAssignments mode.
     */
    void changeAssignmentMode();

    /**
     * @brief Allows the user to change the RiskAnalysis level.
     */
    void changeRiskAnalysis();

    /**
     * @brief Allows the user to change MinReviewsPerSubmission.
     */
    void changeMinReviews();

    /**
     * @brief Allows the user to change MaxReviewsPerReviewer.
     */
    void changeMaxReviews();

    /**
     * @brief Exports the last result to a CSV file.
     */
    void exportResults();

    /**
     * @brief Checks if data is loaded and prints an error if not.
     * @return True if data is loaded.
     */
    bool ensureDataLoaded();
};

#endif /* MENU_H */
