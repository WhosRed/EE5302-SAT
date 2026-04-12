#include "solver.h"
#include "dimacs.cc"

int main(int argc, char *argv[])
{
    Solver solver = Solver();

    ifstream cnf (argv[1]);

    vector<vector<Lit>> clauses = parse(cnf);

    // DEBUG
    // for (int i = 0; i < clauses.size(); ++i) {
    //     cout << "(";
    //     vector<Lit> curr = clauses.at(i);
    //     for (int j = 0; j < curr.size(); ++j) {
    //         cout << toInt(curr.at(j));
    //         if (j < curr.size()-1) cout << "+";
    //     }
    //     cout << ")\n";
    // }
            
    cnf.close();

    for (int i = 0; i < clauses.size(); ++i) {
        solver.add_clause(clauses.at(i));
    }

    bool is_sat = solver.solve();

    if (is_sat) {
        cout << "SAT: ";
        solver.trace();
    } else 
        cout << "UNSAT\n";

    return 0;
}

