#include "output/OutputWriter.h"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <vector>

void OutputWriter::writeToStream(std::ostream &out,
                                  const AssignmentResult &result,
                                  const Control &control) {
    // Section 1: Assignments by Submission
    out << "#SubmissionId,ReviewerId,Match" << std::endl;
    for (const auto &a : result.assignments) {
        out << a.submissionId << ", " << a.reviewerId << ", " << a.matchDomain << std::endl;
    }

    // Section 2: Assignments by Reviewer (dual view)
    struct RevAssignment {
        int reviewerId;
        int submissionId;
        int matchDomain;
    };

    std::vector<RevAssignment> revAssignments;
    for (const auto &a : result.assignments) {
        revAssignments.push_back({a.reviewerId, a.submissionId, a.matchDomain});
    }

    std::sort(revAssignments.begin(), revAssignments.end(),
              [](const RevAssignment &a, const RevAssignment &b) {
                  if (a.reviewerId != b.reviewerId) return a.reviewerId < b.reviewerId;
                  return a.submissionId < b.submissionId;
              });

    out << "#ReviewerId,SubmissionId,Match" << std::endl;
    for (const auto &ra : revAssignments) {
        out << ra.reviewerId << ", " << ra.submissionId << ", " << ra.matchDomain << std::endl;
    }

    // Section 3: Total
    out << "#Total: " << result.totalAssignments << std::endl;

    // Section 4: Missing Reviews
    if (!result.missingReviews.empty()) {
        out << "#SubmissionId,Domain,MissingReviews" << std::endl;
        for (const auto &mr : result.missingReviews) {
            out << mr.submissionId << ", " << mr.domain << ", " << mr.missingCount << std::endl;
        }
    }

    // Section 5: Risk Analysis
    if (control.riskAnalysis >= 1) {
        out << "#Risk Analysis: " << control.riskAnalysis << std::endl;
        if (!result.riskyReviewers.empty()) {
            for (size_t i = 0; i < result.riskyReviewers.size(); i++) {
                if (i > 0) out << ", ";
                out << result.riskyReviewers[i];
            }
            out << std::endl;
        } else {
            out << std::endl;
        }
    }
}

bool OutputWriter::writeToFile(const std::string &filename,
                                const AssignmentResult &result,
                                const Control &control) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open output file '" << filename << "'." << std::endl;
        return false;
    }

    writeToStream(file, result, control);
    file.close();
    return true;
}

void OutputWriter::printToConsole(const AssignmentResult &result,
                                   const Control &control) {
    std::cout << "\n========== Assignment Results ==========" << std::endl;

    if (result.feasible) {
        std::cout << "Status: FEASIBLE - All submissions meet minimum review requirements."
                  << std::endl;
    } else {
        std::cout << "Status: INFEASIBLE - Some submissions cannot meet minimum reviews."
                  << std::endl;
    }

    std::cout << std::endl;
    writeToStream(std::cout, result, control);
    std::cout << "========================================" << std::endl;
}
