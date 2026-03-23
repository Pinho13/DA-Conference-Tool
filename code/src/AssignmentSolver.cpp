#include "solver/AssignmentSolver.h"

#include <algorithm>
#include <iostream>

AssignmentSolver::AssignmentSolver(const std::vector<Submission> &submissions,
                                   const std::vector<Reviewer> &reviewers,
                                   const Parameters &params,
                                   const Control &control)
    : submissions_(submissions), reviewers_(reviewers),
      params_(params), control_(control),
      sourceNode_(0), sinkNode_(0) {}

bool AssignmentSolver::canMatch(const Submission &sub, const Reviewer &rev,
                                 int mode, int &matchDomain) {
    // Collect submission domains to check (ordered by priority)
    std::vector<int> subDomains;
    subDomains.push_back(sub.primaryDomain);
    if ((mode == 2 || mode == 3) && sub.secondaryDomain != -1) {
        subDomains.push_back(sub.secondaryDomain);
    }

    // Collect reviewer expertise to check (ordered by priority)
    std::vector<int> revExpertise;
    revExpertise.push_back(rev.primaryExpertise);
    if (mode == 3 && rev.secondaryExpertise != -1) {
        revExpertise.push_back(rev.secondaryExpertise);
    }

    // Find first matching domain (primary takes precedence)
    for (int sd : subDomains) {
        for (int re : revExpertise) {
            if (sd == re) {
                matchDomain = sd;
                return true;
            }
        }
    }

    return false;
}

void AssignmentSolver::buildFlowNetwork() {
    int S = static_cast<int>(submissions_.size());
    int R = static_cast<int>(reviewers_.size());

    sourceNode_ = 0;
    sinkNode_ = S + R + 1;

    // Clear previous state
    matchDomains_.clear();
    submissionNodes_.clear();
    reviewerNodes_.clear();

    // Create all vertices
    flowGraph_ = Graph<int>();
    flowGraph_.addVertex(sourceNode_);
    flowGraph_.addVertex(sinkNode_);

    submissionNodes_.resize(S);
    for (int i = 0; i < S; i++) {
        submissionNodes_[i] = i + 1;
        flowGraph_.addVertex(submissionNodes_[i]);
    }

    reviewerNodes_.resize(R);
    for (int j = 0; j < R; j++) {
        reviewerNodes_[j] = S + 1 + j;
        flowGraph_.addVertex(reviewerNodes_[j]);
    }

    // Determine effective mode (mode 0 behaves like mode 1 for computation)
    int effectiveMode = control_.generateAssignments;
    if (effectiveMode == 0) effectiveMode = 1;

    // Add edges: Source -> Submissions
    for (int i = 0; i < S; i++) {
        flowGraph_.addFlowEdge(sourceNode_, submissionNodes_[i],
                               params_.minReviewsPerSubmission);
    }

    // Add edges: Submissions -> Reviewers (based on domain matching)
    for (int i = 0; i < S; i++) {
        for (int j = 0; j < R; j++) {
            int matchDomain = -1;
            if (canMatch(submissions_[i], reviewers_[j], effectiveMode, matchDomain)) {
                flowGraph_.addFlowEdge(submissionNodes_[i], reviewerNodes_[j], 1);
                matchDomains_[{submissionNodes_[i], reviewerNodes_[j]}] = matchDomain;
            }
        }
    }

    // Add edges: Reviewers -> Sink
    for (int j = 0; j < R; j++) {
        flowGraph_.addFlowEdge(reviewerNodes_[j], sinkNode_,
                               params_.maxReviewsPerReviewer);
    }
}

std::vector<Assignment> AssignmentSolver::extractAssignments() {
    std::vector<Assignment> assignments;

    int S = static_cast<int>(submissions_.size());

    for (int i = 0; i < S; i++) {
        auto subVertex = flowGraph_.findVertex(submissionNodes_[i]);
        if (subVertex == nullptr) continue;

        for (auto edge : subVertex->getAdj()) {
            if (edge->getWeight() > 0 && edge->getFlow() > 0) {
                int destNode = edge->getDest()->getInfo();
                auto it = matchDomains_.find({submissionNodes_[i], destNode});
                if (it != matchDomains_.end()) {
                    Assignment a;
                    a.submissionId = submissions_[i].id;
                    int revIdx = destNode - S - 1;
                    if (revIdx >= 0 && revIdx < static_cast<int>(reviewers_.size())) {
                        a.reviewerId = reviewers_[revIdx].id;
                        a.matchDomain = it->second;
                        assignments.push_back(a);
                    }
                }
            }
        }
    }

    std::sort(assignments.begin(), assignments.end(),
              [](const Assignment &a, const Assignment &b) {
                  if (a.submissionId != b.submissionId) return a.submissionId < b.submissionId;
                  return a.reviewerId < b.reviewerId;
              });

    return assignments;
}

std::vector<MissingReview> AssignmentSolver::computeMissingReviews(double /*maxFlow*/) {
    std::vector<MissingReview> missing;
    int S = static_cast<int>(submissions_.size());

    for (int i = 0; i < S; i++) {
        auto subVertex = flowGraph_.findVertex(submissionNodes_[i]);
        if (subVertex == nullptr) continue;

        int reviewsGot = 0;
        for (auto edge : subVertex->getAdj()) {
            if (edge->getWeight() > 0 && edge->getFlow() > 0) {
                int destNode = edge->getDest()->getInfo();
                if (matchDomains_.find({submissionNodes_[i], destNode}) != matchDomains_.end()) {
                    reviewsGot += static_cast<int>(edge->getFlow());
                }
            }
        }

        int needed = params_.minReviewsPerSubmission - reviewsGot;
        if (needed > 0) {
            MissingReview mr;
            mr.submissionId = submissions_[i].id;
            mr.domain = submissions_[i].primaryDomain;
            mr.missingCount = needed;
            missing.push_back(mr);
        }
    }

    std::sort(missing.begin(), missing.end(),
              [](const MissingReview &a, const MissingReview &b) {
                  return a.submissionId < b.submissionId;
              });

    return missing;
}

std::vector<int> AssignmentSolver::performRiskAnalysis() {
    std::vector<int> riskyReviewers;

    int S = static_cast<int>(submissions_.size());
    int R = static_cast<int>(reviewers_.size());
    double requiredFlow = static_cast<double>(S * params_.minReviewsPerSubmission);

    for (int j = 0; j < R; j++) {
        // Rebuild network without this reviewer's capacity
        Graph<int> testGraph;
        testGraph.addVertex(sourceNode_);
        testGraph.addVertex(sinkNode_);
        for (int i = 0; i < S; i++) testGraph.addVertex(submissionNodes_[i]);
        for (int k = 0; k < R; k++) testGraph.addVertex(reviewerNodes_[k]);

        for (int i = 0; i < S; i++) {
            testGraph.addFlowEdge(sourceNode_, submissionNodes_[i],
                                  params_.minReviewsPerSubmission);
        }

        int effectiveMode = control_.generateAssignments;
        if (effectiveMode == 0) effectiveMode = 1;

        for (int i = 0; i < S; i++) {
            for (int k = 0; k < R; k++) {
                int matchDomain = -1;
                if (canMatch(submissions_[i], reviewers_[k], effectiveMode, matchDomain)) {
                    testGraph.addFlowEdge(submissionNodes_[i], reviewerNodes_[k], 1);
                }
            }
        }

        for (int k = 0; k < R; k++) {
            double cap = (k == j) ? 0.0 : static_cast<double>(params_.maxReviewsPerReviewer);
            testGraph.addFlowEdge(reviewerNodes_[k], sinkNode_, cap);
        }

        double testFlow = testGraph.edmondsKarp(sourceNode_, sinkNode_);

        if (testFlow < requiredFlow) {
            riskyReviewers.push_back(reviewers_[j].id);
        }
    }

    std::sort(riskyReviewers.begin(), riskyReviewers.end());
    return riskyReviewers;
}

AssignmentResult AssignmentSolver::solve() {
    AssignmentResult result;
    result.riskLevel = control_.riskAnalysis;

    buildFlowNetwork();

    double maxFlow = flowGraph_.edmondsKarp(sourceNode_, sinkNode_);

    result.assignments = extractAssignments();
    result.totalAssignments = static_cast<int>(result.assignments.size());

    double requiredFlow = static_cast<double>(
        static_cast<int>(submissions_.size()) * params_.minReviewsPerSubmission);
    result.feasible = (maxFlow >= requiredFlow);

    result.missingReviews = computeMissingReviews(maxFlow);

    if (control_.riskAnalysis >= 1) {
        if (result.feasible) {
            result.riskyReviewers = performRiskAnalysis();
        }
    }

    return result;
}
