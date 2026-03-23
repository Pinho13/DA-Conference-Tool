#ifndef OUTPUTWRITER_H
#define OUTPUTWRITER_H

/**
 * @file OutputWriter.h
 * @brief Defines the OutputWriter class for writing assignment results to CSV files.
 *
 * Outputs follow the format specified in the project description:
 *   - Assignment section: #SubmissionId,ReviewerId,Match
 *   - Dual view section: #ReviewerId,SubmissionId,Match
 *   - Total count: #Total: N
 *   - Missing reviews (if any): #SubmissionId,Domain,MissingReviews
 *   - Risk analysis (if enabled): #Risk Analysis: M followed by risky reviewer IDs
 */

#include "solver/AssignmentSolver.h"
#include "models/ConferenceData.h"
#include <string>
#include <ostream>

/**
 * @brief Writes assignment results to output files and streams.
 *
 * Handles all output formatting including sorted assignment listings,
 * dual-view (by submission and by reviewer), missing review reports,
 * and risk analysis results.
 */
class OutputWriter {
public:
    /**
     * @brief Writes the full assignment result to a file.
     *
     * Creates or overwrites the file at the given path with the formatted
     * assignment output.
     *
     * @param filename Path to the output file.
     * @param result The assignment result to write.
     * @param control Control settings (determines what sections to include).
     * @return True if the file was written successfully, false on I/O error.
     * @complexity O(A * log(A)) where A is the number of assignments (due to sorting).
     */
    static bool writeToFile(const std::string &filename,
                            const AssignmentResult &result,
                            const Control &control);

    /**
     * @brief Writes the full assignment result to an output stream.
     *
     * @param out The output stream to write to.
     * @param result The assignment result to write.
     * @param control Control settings.
     * @complexity O(A * log(A)).
     */
    static void writeToStream(std::ostream &out,
                              const AssignmentResult &result,
                              const Control &control);

    /**
     * @brief Prints the assignment result to stdout for interactive display.
     *
     * @param result The assignment result to display.
     * @param control Control settings.
     */
    static void printToConsole(const AssignmentResult &result,
                               const Control &control);
};

#endif /* OUTPUTWRITER_H */
