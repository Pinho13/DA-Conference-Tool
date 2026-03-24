#include "parser/InputValidator.h"
#include <iostream>

const std::vector<std::string> &InputValidator::getErrors() const {
    return errors_;
}

void InputValidator::printErrors() const {
    if (errors_.empty()) return;

    std::cerr << "Error: Input file rejected — " << errors_.size()
              << " issue(s) found:" << std::endl;
    for (const auto &err : errors_) {
        std::cerr << "  - " << err << std::endl;
    }
}

bool InputValidator::validate(const std::vector<Submission> &submissions,
                              const std::vector<Reviewer> &reviewers,
                              const Parameters &params,
                              const Control &control) {
    errors_.clear();

    if (submissions.empty()) {
        errors_.push_back("No submissions found in the input file.");
    }
    if (reviewers.empty()) {
        errors_.push_back("No reviewers found in the input file.");
    }

    validateSubmissions(submissions);
    validateReviewers(reviewers);
    validateParameters(params);
    validateControl(control);

    return errors_.empty();
}

void InputValidator::validateSubmissions(const std::vector<Submission> &submissions) {
    for (size_t i = 0; i < submissions.size(); i++) {
        const auto &s = submissions[i];

        if (s.id <= 0) {
            errors_.push_back("Submission ID must be positive (found " +
                              std::to_string(s.id) + ").");
        }
        if (s.primaryDomain <= 0) {
            errors_.push_back("Submission " + std::to_string(s.id) +
                              " has invalid primary domain (" +
                              std::to_string(s.primaryDomain) + ").");
        }
        if (s.secondaryDomain != -1 && s.secondaryDomain <= 0) {
            errors_.push_back("Submission " + std::to_string(s.id) +
                              " has invalid secondary domain (" +
                              std::to_string(s.secondaryDomain) + ").");
        }
        if (s.secondaryDomain != -1 && s.secondaryDomain == s.primaryDomain) {
            errors_.push_back("Submission " + std::to_string(s.id) +
                              " has identical primary and secondary domains (" +
                              std::to_string(s.primaryDomain) + ").");
        }

        for (size_t j = i + 1; j < submissions.size(); j++) {
            if (s.id == submissions[j].id) {
                errors_.push_back("Duplicate submission ID " +
                                  std::to_string(s.id) + ".");
            }
        }
    }
}

void InputValidator::validateReviewers(const std::vector<Reviewer> &reviewers) {
    for (size_t i = 0; i < reviewers.size(); i++) {
        const auto &r = reviewers[i];

        if (r.id <= 0) {
            errors_.push_back("Reviewer ID must be positive (found " +
                              std::to_string(r.id) + ").");
        }
        if (r.primaryExpertise <= 0) {
            errors_.push_back("Reviewer " + std::to_string(r.id) +
                              " has invalid primary expertise (" +
                              std::to_string(r.primaryExpertise) + ").");
        }
        if (r.secondaryExpertise != -1 && r.secondaryExpertise <= 0) {
            errors_.push_back("Reviewer " + std::to_string(r.id) +
                              " has invalid secondary expertise (" +
                              std::to_string(r.secondaryExpertise) + ").");
        }
        if (r.secondaryExpertise != -1 && r.secondaryExpertise == r.primaryExpertise) {
            errors_.push_back("Reviewer " + std::to_string(r.id) +
                              " has identical primary and secondary expertise (" +
                              std::to_string(r.primaryExpertise) + ").");
        }

        for (size_t j = i + 1; j < reviewers.size(); j++) {
            if (r.id == reviewers[j].id) {
                errors_.push_back("Duplicate reviewer ID " +
                                  std::to_string(r.id) + ".");
            }
        }
    }
}

void InputValidator::validateParameters(const Parameters &params) {
    if (params.minReviewsPerSubmission <= 0) {
        errors_.push_back("MinReviewsPerSubmission must be positive (found " +
                          std::to_string(params.minReviewsPerSubmission) + ").");
    }
    if (params.maxReviewsPerReviewer <= 0) {
        errors_.push_back("MaxReviewsPerReviewer must be positive (found " +
                          std::to_string(params.maxReviewsPerReviewer) + ").");
    }
}

void InputValidator::validateControl(const Control &control) {
    if (control.generateAssignments < 0 || control.generateAssignments > 3) {
        errors_.push_back("GenerateAssignments must be 0-3 (found " +
                          std::to_string(control.generateAssignments) + ").");
    }
    if (control.riskAnalysis < 0) {
        errors_.push_back("RiskAnalysis must be non-negative (found " +
                          std::to_string(control.riskAnalysis) + ").");
    }
}
