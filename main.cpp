#include "solver.h"
#include <iostream>
#include <vector>

void print_model(const std::vector<int>& assignments) {
    std::cout << "Model (Assignments):" << std::endl;
    for (size_t i = 1; i < assignments.size(); ++i) {
        std::cout << "  Variable " << i << ": ";
        if (assignments[i] == 1) {
            std::cout << "True (" << i << ")";
        } else if (assignments[i] == -1) {
            std::cout << "False (" << -i << ")";
        } else {
            std::cout << "Unassigned"; 
        }
        std::cout << std::endl;
    }
}

int main() {
    int num_vars = 3; 
    CDCL_Solver solver(num_vars);

    solver.add_clause({1, 2}); 
    
    solver.add_clause({-1, 3}); 
    
    solver.add_clause({-2, -3});
    
    solver.add_clause({1, -3});
    
    std::cout << "--- CDCL SAT Solver Initialized ---\n";
    std::cout << "Formula with " << num_vars << " variables loaded.\n\n";

    CDCL_Solver::Result result = solver.solve();

    std::cout << "\n--- Solver Result ---\n";
    if (result == CDCL_Solver::Result::SATISFIABLE) {
        std::cout << "Result: SATISFIABLE\n";
        print_model(solver.get_assignments());
    } else if (result == CDCL_Solver::Result::UNSATISFIABLE) {
        std::cout << "Result: UNSATISFIABLE\n";
    } else {
        std::cout << "Result: UNKNOWN\n";
    }
    
    std::cout << "\n--- UNSATISFIABLE Test (v4 and -v4) ---\n";
    CDCL_Solver unsat_solver(1);
    unsat_solver.add_clause({1});
    unsat_solver.add_clause({-1});
    
    CDCL_Solver::Result unsat_result = unsat_solver.solve();
    if (unsat_result == CDCL_Solver::Result::UNSATISFIABLE) {
        std::cout << "Result: UNSATISFIABLE (Correct)\n";
    } else {
        std::cout << "Result: " << (unsat_result == CDCL_Solver::Result::SATISFIABLE ? "SATISFIABLE" : "UNKNOWN") << " (Incorrect)\n";
    }

    return 0;
}
