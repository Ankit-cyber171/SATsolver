#include "solver.h"
#include <sstream>
#include <map>

int get_literal_value(Literal L, const std::vector<int>& assignments) {
    int var = std::abs(L);
    int assignment = assignments[var];
    if (assignment == 0) return 0;

    bool lit_is_true = (L > 0 && assignment == 1) || (L < 0 && assignment == -1);
    return lit_is_true ? 1 : -1;
}

CDCL_Solver::CDCL_Solver(int num_vars)
    : num_variables_(num_vars), decision_level_(0) {
    assignments_.resize(num_vars + 1, 0); 
    antecedent_.resize(num_vars + 1, 0); 
    
    watched_literals_.resize(num_vars * 2 + 1); 
    
    level_to_trail_index_.push_back(0); 
}

void CDCL_Solver::add_clause(const Clause& clause) {
    clauses_.push_back(clause);
}

void CDCL_Solver::setup_watches(int clause_idx) {
    Clause& c = clauses_[clause_idx];
    if (c.size() >= 2) {
        watched_literals_[literal_to_watch_index(c[0])].push_back(clause_idx);
        watched_literals_[literal_to_watch_index(c[1])].push_back(clause_idx);
    } else if (c.size() == 1) {
        watched_literals_[literal_to_watch_index(c[0])].push_back(clause_idx);
    }
}

void CDCL_Solver::assign_literal(Literal literal, int antecedent_clause_idx) {
    int var = std::abs(literal);
    assignments_[var] = (literal > 0) ? 1 : -1;
    trail_.push_back(literal);
    antecedent_[var] = antecedent_clause_idx;
}

void CDCL_Solver::backjump(int level) {
    if (level < 0 || level >= decision_level_) return;

    int trail_idx_to_revert = level_to_trail_index_[level];

    for (size_t i = trail_.size(); i > trail_idx_to_revert; --i) {
        Literal lit = trail_[i - 1];
        int var = std::abs(lit);
        assignments_[var] = 0;
        antecedent_[var] = 0;
    }
    trail_.resize(trail_idx_to_revert);
    
    decision_level_ = level;
    level_to_trail_index_.resize(level + 1);
}

Literal CDCL_Solver::decide() {
    for (int var = 1; var <= num_variables_; ++var) {
        if (assignments_[var] == 0) {
            decision_level_++;
            level_to_trail_index_.push_back(trail_.size());
            return var; 
        }
    }
    return 0;
}

int CDCL_Solver::unit_propagation() {
    int trail_check_index = level_to_trail_index_.back();
    
    while (trail_check_index < trail_.size()) {
        Literal p = trail_[trail_check_index++];
        Literal not_p = -p;

        size_t watch_index = literal_to_watch_index(not_p);
        std::vector<int>& clauses_to_check = watched_literals_[watch_index];

        int dest_idx = 0; 

        for (int i = 0; i < clauses_to_check.size(); ++i) {
            int clause_idx = clauses_to_check[i];
            Clause& clause = clauses_[clause_idx];

            if (clause[1] == not_p) {
                std::swap(clause[0], clause[1]);
            }

            if (get_literal_value(clause[1], assignments_) == 1) {
                clauses_to_check[dest_idx++] = clause_idx;
                continue;
            }

            Literal k = 0;
            size_t new_watch_idx = 0;
            for (size_t j = 2; j < clause.size(); ++j) {
                if (get_literal_value(clause[j], assignments_) != -1) {
                    k = clause[j];
                    new_watch_idx = j;
                    break;
                }
            }

            if (k != 0) {
                std::swap(clause[1], clause[new_watch_idx]); 
                std::swap(clause[0], clause[1]); 

                watched_literals_[literal_to_watch_index(k)].push_back(clause_idx);
                
            } else {
                if (get_literal_value(clause[1], assignments_) == 0) {
                    assign_literal(clause[1], clause_idx + 1);
                } 
                else if (get_literal_value(clause[1], assignments_) == -1) {
                    clauses_to_check[dest_idx++] = clause_idx;
                    return clause_idx + 1;
                }
                
                clauses_to_check[dest_idx++] = clause_idx;
            }
        }
        clauses_to_check.resize(dest_idx); 
    }

    return 0;
}

int CDCL_Solver::analyze_conflict(int conflict_clause_idx, Clause& learned_clause) {
    Clause& conflict_clause = clauses_[conflict_clause_idx - 1]; 
    
    std::map<Literal, bool> learned_set;
    
    std::vector<bool> in_analyzed_vars(num_variables_ + 1, false);
    
    int literal_count = 0; 
    
    int clause_to_analyze_idx = conflict_clause_idx;

    for (Literal lit : conflict_clause) {
        if (get_literal_value(lit, assignments_) == -1) {
            learned_set[-lit] = true; 
            int var = std::abs(lit);
            if (antecedent_[var] != 0) {
                if (!in_analyzed_vars[var]) {
                    in_analyzed_vars[var] = true;
                    literal_count++;
                }
            }
        }
    }
    
    int trail_ptr = trail_.size() - 1;
    Literal last_assigned_lit = 0;

    while (literal_count > 1) {
        last_assigned_lit = trail_[trail_ptr--];
        int var = std::abs(last_assigned_lit);
        
        if (!in_analyzed_vars[var]) continue; 
        
        literal_count--; 
        in_analyzed_vars[var] = false;

        int antecedent_idx = antecedent_[var];
        if (antecedent_idx == 0) continue;

        Clause& antecedent_clause = clauses_[antecedent_idx - 1];

        for (Literal p : antecedent_clause) {
            if (p != last_assigned_lit) {
                Literal complement = -p;
                int p_var = std::abs(p);
                if (learned_set.find(complement) == learned_set.end()) {
                    learned_set[complement] = true;
                    
                    if (get_literal_value(complement, assignments_) == 0) continue;
                    
                    if (antecedent_[p_var] != 0 && !in_analyzed_vars[p_var]) {
                        in_analyzed_vars[p_var] = true;
                        literal_count++;
                    }
                }
            }
        }
    }
    
    int backtrack_level = 0;
    int first_level_lit = 0;
    
    for (auto const& [lit, _] : learned_set) {
        learned_clause.push_back(lit);
        
        int var = std::abs(lit);
        
        int assignment_level = 0;
        for (int level = 1; level <= decision_level_; ++level) {
            int start_idx = level_to_trail_index_[level];
            int end_idx = (level + 1 <= decision_level_) ? level_to_trail_index_[level + 1] : trail_.size();
            
            for (int i = start_idx; i < end_idx; ++i) {
                if (std::abs(trail_[i]) == var) {
                    assignment_level = level;
                    break;
                }
            }
            if (assignment_level != 0) break;
        }

        if (assignment_level > 0 && assignment_level < decision_level_) {
            backtrack_level = std::max(backtrack_level, assignment_level);
        } else if (assignment_level == decision_level_) {
            first_level_lit = lit;
        }
    }

    std::sort(learned_clause.begin(), learned_clause.end(), [this, first_level_lit](Literal a, Literal b) {
        if (a == first_level_lit) return true;
        if (b == first_level_lit) return false;
        
        int a_var = std::abs(a);
        int b_var = std::abs(b);
        
        int a_level = 0;
        int b_level = 0;
        
        for (int level = 1; level <= decision_level_; ++level) {
            int start_idx = level_to_trail_index_[level];
            int end_idx = (level + 1 <= decision_level_) ? level_to_trail_index_[level + 1] : trail_.size();
            for (int i = start_idx; i < end_idx; ++i) {
                if (std::abs(trail_[i]) == a_var) a_level = level;
                if (std::abs(trail_[i]) == b_var) b_level = level;
            }
        }
        
        return a_level > b_level;
    });
    
    if (learned_clause.empty()) return 0;
    
    clauses_.push_back(learned_clause);
    setup_watches(clauses_.size() - 1);

    return backtrack_level;
}

CDCL_Solver::Result CDCL_Solver::solve() {
    for (size_t i = 0; i < clauses_.size(); ++i) {
        setup_watches(i);
    }
    
    int conflict_idx = unit_propagation();
    if (conflict_idx != 0) {
        std::cout << "Initial formula is UNSATISFIABLE (Conflict at level 0).\n";
        return Result::UNSATISFIABLE;
    }

    while (true) {
        Literal decision_literal = decide();

        if (decision_literal == 0) {
            return Result::SATISFIABLE;
        }

        assign_literal(decision_literal, 0);

        while ( (conflict_idx = unit_propagation()) != 0 ) {
            
            if (decision_level_ == 0) {
                return Result::UNSATISFIABLE;
            }

            Clause learned_clause;
            int backjump_level = analyze_conflict(conflict_idx, learned_clause);
            
            backjump(backjump_level);
            
            if (!learned_clause.empty()) {
                assign_literal(learned_clause[0], clauses_.size());
            }
        }
    }
}
