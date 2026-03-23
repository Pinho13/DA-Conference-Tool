#ifndef ASSIGNMENTSOLVER_H
#define ASSIGNMENTSOLVER_H

/**
 * @file AssignmentSolver.h
 * @brief Defines the AssignmentSolver class for solving the conference review assignment problem.
 *
 * This class builds a flow network from parsed conference data (submissions, reviewers,
 * parameters, and control settings), runs the Edmonds-Karp max-flow algorithm to compute
 * optimal reviewer assignments, and performs risk analysis to identify critical reviewers.
 *
 * The flow network is structured as follows:
 *   - Super Source (node 0) -> Submission nodes: capacity = MinReviewsPerSubmission
 *   - Submission nodes -> Reviewer nodes: capacity = 1 (if expertise matches domain)
 *   - Reviewer nodes -> Super Sink (last node): capacity = MaxReviewsPerReviewer
 *
 * The GenerateAssignments mode controls domain matching:
 *   - Mode 0/1: Primary submission domain <-> Primary reviewer expertise only
 *   - Mode 2: Primary + Secondary submission domains <-> Primary reviewer expertise
 *   - Mode 3: Primary + Secondary domains of both submissions and reviewers
 */

#include "models/ConferenceData.h"
#include "Graph.h"
#include <vector>
#include <map>
#include <utility>

/**
 * @brief Represents a single review assignment (submission -> reviewer).
 */
struct Assignment {
    int submissionId;   ///< ID of the assigned submission
    int reviewerId;     ///< ID of the assigned reviewer
    int matchDomain;    ///< The domain number where submission and reviewer matched
};

/**
 * @brief Represents a submission that could not meet its minimum review requirement.
 */
struct MissingReview {
    int submissionId;   ///< ID of the under-reviewed submission
    int domain;         ///< The domain expertise still required
    int missingCount;   ///< Number of additional reviews needed
};

/**
 * @brief Aggregated result of the assignment solver.
 */
struct AssignmentResult {
    std::vector<Assignment> assignments;        ///< List of all successful assignments
    std::vector<MissingReview> missingReviews;  ///< List of under-reviewed submissions
    int totalAssignments;                       ///< Total number of assignments made
    bool feasible;                              ///< Whether all submissions met minimum reviews
    std::vector<int> riskyReviewers;            ///< IDs of reviewers whose absence breaks feasibility
    int riskLevel;                              ///< The risk analysis parameter used (0, 1, or K)
};

/**
 * @brief Solves the conference review assignment problem using maximum flow.
 *
 * Uses the Edmonds-Karp algorithm on a flow network to optimally assign
 * reviewers to paper submissions based on domain expertise matching.
 * Also supports risk analysis to identify critical reviewers.
 */
class AssignmentSolver {
public:
    /**
     * @brief Constructs the solver with parsed conference data.
     *
     * @param submissions Vector of paper submissions.
     * @param reviewers Vector of available reviewers.
     * @param params Problem parameters (min reviews, max reviews, etc.).
     * @param control Control settings (assignment mode, risk analysis level).
     */
    AssignmentSolver(const std::vector<Submission> &submissions,
                     const std::vector<Reviewer> &reviewers,
                     const Parameters &params,
                     const Control &control);

    /**
     * @brief Runs the full assignment solver pipeline.
     *
     * Builds the flow network, runs max-flow, extracts assignments,
     * computes missing reviews, and performs risk analysis if requested.
     *
     * @return AssignmentResult containing all results.
     * @complexity O(R * V * E^2) when risk analysis is enabled (R = reviewers),
     *             O(V * E^2) otherwise, where V and E are the flow graph vertices and edges.
     */
    AssignmentResult solve();

private:
    const std::vector<Submission> &submissions_;
    const std::vector<Reviewer> &reviewers_;
    const Parameters &params_;
    const Control &control_;

    /// Flow network graph (nodes encoded as integers)
    Graph<int> flowGraph_;

    /// Node ID constants
    int sourceNode_;
    int sinkNode_;

    /// Mapping from submission index to flow graph node ID
    std::vector<int> submissionNodes_;

    /// Mapping from reviewer index to flow graph node ID
    std::vector<int> reviewerNodes_;

    /// Maps (submissionNodeId, reviewerNodeId) -> matched domain number
    std::map<std::pair<int,int>, int> matchDomains_;

    /**
     * @brief Builds the flow network graph from parsed conference data.
     *
     * Creates source, submission, reviewer, and sink nodes, then adds
     * flow edges based on domain/expertise matching rules determined
     * by the GenerateAssignments mode.
     *
     * @complexity O(S * R) where S = submissions, R = reviewers.
     */
    void buildFlowNetwork();

    /**
     * @brief Determines if a submission and reviewer can be matched.
     *
     * Checks whether any domain of the submission matches any expertise
     * of the reviewer, based on the current GenerateAssignments mode.
     * Primary domains/expertise are checked first for priority.
     *
     * @param sub The submission to check.
     * @param rev The reviewer to check.
     * @param mode The GenerateAssignments mode (0-3).
     * @param matchDomain Output: the domain number where the match occurred.
     * @return True if the pair can be matched, false otherwise.
     * @complexity O(1) — at most 4 comparisons.
     */
    static bool canMatch(const Submission &sub, const Reviewer &rev,
                         int mode, int &matchDomain);

    /**
     * @brief Extracts assignments from the flow network after max-flow.
     *
     * Scans all edges from submission nodes to reviewer nodes, and
     * collects those with flow = 1 as assignments.
     *
     * @return Sorted vector of Assignment structs.
     * @complexity O(S * R) in the worst case.
     */
    std::vector<Assignment> extractAssignments();

    /**
     * @brief Computes which submissions are under-reviewed.
     *
     * For each submission, checks the total flow from source and
     * compares against MinReviewsPerSubmission.
     *
     * @param maxFlow The total max-flow value achieved.
     * @return Sorted vector of MissingReview structs.
     * @complexity O(S * E_s) where E_s is avg edges per submission.
     */
    std::vector<MissingReview> computeMissingReviews(double maxFlow);

    /**
     * @brief Performs risk analysis to identify critical reviewers.
     *
     * For risk level K=1: for each reviewer, temporarily removes them
     * (sets their sink-edge capacity to 0), re-runs max-flow, and checks
     * if the assignment remains feasible. Reviewers whose removal causes
     * infeasibility are flagged as risky.
     *
     * Only performed when the base assignment is feasible.
     *
     * @return Sorted vector of risky reviewer IDs.
     * @complexity O(R * V * E^2) — R max-flow computations.
     */
    std::vector<int> performRiskAnalysis();
};

#endif /* ASSIGNMENTSOLVER_H */
