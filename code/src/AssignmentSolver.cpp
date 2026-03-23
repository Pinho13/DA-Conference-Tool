#include "solver/AssignmentSolver.h"

#include <algorithm>
#include <iostream>

/**
 * @brief Constructs the AssignmentSolver with references to parsed data.
 * @complexity O(1) — stores references only.
 */
AssignmentSolver::AssignmentSolver(const std::vector<Submission> &submissions,
                                   const std::vector<Reviewer> &reviewers,
                                   const Parameters &params,
                                   const Control &control)
    : submissions_(submissions), reviewers_(reviewers),
      params_(params), control_(control),
      sourceNode_(0), sinkNode_(0) {}

/**
 * @brief Checks if a submission-reviewer pair can be matched under a given mode.
 *
 * Mode 0/1: Only primary submission domain vs primary reviewer expertise.
 * Mode 2: Primary + secondary submission domains vs primary reviewer expertise.
 * Mode 3: Primary + secondary of both submissions and reviewers.
 *
 * @complexity O(1) — at most 4 comparisons.
 */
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

/**
 * @brief Builds the flow network for the review assignment problem.
 *
 * Network structure:
 *   - Node 0: Super Source
 *   - Nodes 1..S: Submission nodes (S = number of submissions)
 *   - Nodes S+1..S+R: Reviewer nodes (R = number of reviewers)
 *   - Node S+R+1: Super Sink
 *
 * Edges:
 *   - Source -> Submission_i: capacity = MinReviewsPerSubmission
 *   - Submission_i -> Reviewer_j: capacity = 1 (if domains match)
 *   - Reviewer_j -> Sink: capacity = MaxReviewsPerReviewer
 *
 * @complexity O(S * R) for the matching loop, O(V) for vertex creation.
 */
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

/**
 * @brief Extracts review assignments from edges with positive flow.
 *
 * Iterates over all submission nodes' outgoing edges to reviewer nodes.
 * An edge with flow >= 1 indicates an assignment.
 * Results are sorted by (submissionId, reviewerId).
 *
 * @return Sorted vector of assignments.
 * @complexity O(S * R + A * log(A)) where A is the number of assignments.
 */
std::vector<Assignment> AssignmentSolver::extractAssignments() {
    std::vector<Assignment> assignments;

    int S = static_cast<int>(submissions_.size());

    for (int i = 0; i < S; i++) {
        auto subVertex = flowGraph_.findVertex(submissionNodes_[i]);
        if (subVertex == nullptr) continue;

        for (auto edge : subVertex->getAdj()) {
            // Only consider forward edges to reviewer nodes (capacity > 0, flow > 0)
            if (edge->getWeight() > 0 && edge->getFlow() > 0) {
                int destNode = edge->getDest()->getInfo();
                auto it = matchDomains_.find({submissionNodes_[i], destNode});
                if (it != matchDomains_.end()) {
                    Assignment a;
                    a.submissionId = submissions_[i].id;
                    // Find reviewer index from node ID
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

    // Sort by submissionId, then reviewerId
    std::sort(assignments.begin(), assignments.end(),
              [](const Assignment &a, const Assignment &b) {
                  if (a.submissionId != b.submissionId) return a.submissionId < b.submissionId;
                  return a.reviewerId < b.reviewerId;
              });

    return assignments;
}

/**
 * @brief Computes which submissions did not receive enough reviews.
 *
 * For each submission, checks the actual flow from the source edge
 * and compares against MinReviewsPerSubmission.
 *
 * @param maxFlow Total flow achieved (unused, kept for interface consistency).
 * @return Sorted vector of MissingReview structs for under-reviewed submissions.
 * @complexity O(S * E_s) where E_s is average edges per submission node.
 */
std::vector<MissingReview> AssignmentSolver::computeMissingReviews(double /*maxFlow*/) {
    std::vector<MissingReview> missing;
    int S = static_cast<int>(submissions_.size());

    for (int i = 0; i < S; i++) {
        auto subVertex = flowGraph_.findVertex(submissionNodes_[i]);
        if (subVertex == nullptr) continue;

        // Count actual reviews assigned to this submission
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

    // Sort by submissionId
    std::sort(missing.begin(), missing.end(),
              [](const MissingReview &a, const MissingReview &b) {
                  return a.submissionId < b.submissionId;
              });

    return missing;
}

/**
 * @brief Risk analysis: identifies reviewers whose absence breaks feasibility.
 *
 * For each reviewer, temporarily disables them by setting their edge to
 * the sink to capacity 0. Then re-runs Edmonds-Karp. If the max-flow
 * drops below the required total, that reviewer is flagged as risky.
 *
 * Only runs when the base assignment is fully feasible.
 *
 * @return Sorted vector of risky reviewer IDs.
 * @complexity O(R * V * E^2) — one full Edmonds-Karp per reviewer.
 */
std::vector<int> AssignmentSolver::performRiskAnalysis() {
    std::vector<int> riskyReviewers;

    int S = static_cast<int>(submissions_.size());
    int R = static_cast<int>(reviewers_.size());
    double requiredFlow = static_cast<double>(S * params_.minReviewsPerSubmission);

    for (int j = 0; j < R; j++) {
        auto revVertex = flowGraph_.findVertex(reviewerNodes_[j]);
        if (revVertex == nullptr) continue;

        // Find the forward edge from this reviewer to the sink
        Edge<int>* sinkEdge = nullptr;
        for (auto edge : revVertex->getAdj()) {
            if (edge->getDest()->getInfo() == sinkNode_ && edge->getWeight() > 0) {
                sinkEdge = edge;
                break;
            }
        }

        if (sinkEdge == nullptr) continue;

        // Rebuild network without this reviewer's capacity
        Graph<int> testGraph;
        testGraph.addVertex(sourceNode_);
        testGraph.addVertex(sinkNode_);
        for (int i = 0; i < S; i++) testGraph.addVertex(submissionNodes_[i]);
        for (int k = 0; k < R; k++) testGraph.addVertex(reviewerNodes_[k]);

        // Re-add source->submission edges
        for (int i = 0; i < S; i++) {
            testGraph.addFlowEdge(sourceNode_, submissionNodes_[i],
                                  params_.minReviewsPerSubmission);
        }

        // Re-add submission->reviewer edges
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

        // Re-add reviewer->sink edges (with reviewer j having 0 capacity)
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

/**
 * @brief Main solve method: builds network, runs max-flow, extracts results.
 *
 * @return Complete AssignmentResult with assignments, missing reviews, and risk analysis.
 * @complexity O(V * E^2) for base solve + O(R * V * E^2) if risk analysis is enabled.
 */
AssignmentResult AssignmentSolver::solve() {
    AssignmentResult result;
    result.riskLevel = control_.riskAnalysis;

    // Build the flow network
    buildFlowNetwork();

    // Run Edmonds-Karp max-flow
    double maxFlow = flowGraph_.edmondsKarp(sourceNode_, sinkNode_);

    // Extract assignments
    result.assignments = extractAssignments();
    result.totalAssignments = static_cast<int>(result.assignments.size());

    // Compute required flow
    double requiredFlow = static_cast<double>(
        static_cast<int>(submissions_.size()) * params_.minReviewsPerSubmission);
    result.feasible = (maxFlow >= requiredFlow);

    // Compute missing reviews (if any)
    result.missingReviews = computeMissingReviews(maxFlow);

    // Perform risk analysis if requested
    if (control_.riskAnalysis >= 1) {
        if (result.feasible) {
            result.riskyReviewers = performRiskAnalysis();
        }
        // If not feasible, risk analysis returns empty list
    }

    return result;
}
