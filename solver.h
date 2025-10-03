#ifndef CDCL_SOLVER_H
#define CDCL_SOLVER_H

#include <vector>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <numeric>

using Literal = int;
using Clause = std::vector<Literal>;
using Formula = std::vector<Clause>;

class CDCL_Solver {
public:
    enum class Result { SATISFIABLE, UNSATISFIABLE, UNKNOWN };

    CDCL_Solver(int num_vars);

    void add_clause(const Clause& clause);

    Result solve();

    const std::vector<int>& get_assignments() const { return assignments_; }

private:
    int num_variables_;
    Formula clauses_;

    std::vector<int> assignments_; 

    std::vector<Literal> trail_; 

    int decision_level_;

    std::vector<int> level_to_trail_index_; 

    std::vector<int> antecedent_; 

    std::vector<std::vector<int>> watched_literals_; 
    
    size_t literal_to_watch_index(Literal L) const {
        if (L > 0) return L;
        return num_variables_ + std::abs(L);
    }
    
    void assign_literal(Literal literal, int antecedent_clause_idx);

    void backjump(int level);

    int unit_propagation();

    Literal decide();

    int analyze_conflict(int conflict_clause_idx, Clause& learned_clause);

    void setup_watches(int clause_idx);
};

#endif // CDCL_SOLVER_H
