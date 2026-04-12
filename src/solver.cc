/*===========================================================================*\
| File Name: solver.cc                                                        |
|-----------------------------------------------------------------------------|
| Method implementations for Solver.                                          |
|                                                                             |
\*===========================================================================*/

/*-={Includes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=*/

#include <iostream>
#include "solver.h"

using namespace std;

/*-={Static Methods}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=*/

// Wrapper for rand that constrains it to generate a value between 0 and range.
// Make sure to set a seed with srand(time({})) before calling.
static unsigned bounded_rand(unsigned range)
{
    for (unsigned x, r;;)
        if (x = rand(), r = x % range, x - r <= -range)
            return r;
}

/*-={Constructor}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

Solver::Solver() {
    decision_level = 0;
    prop_head = 0;
    assign.push_back(0); // for var indexing alignment
    srand(time(nullptr));
}

Solver::~Solver() {
    clauses.clear();
    literals.clear();
    uvars.clear();

    trail.clear();
    trail_lvl.clear();
    assign.clear();
}


/*-={Class Methods}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
 
// Picks a variable and an assignment. 
bool Solver::decide() {
    if (uvars.size() == 0) // All variables are assigned, exit.
        return false;

    // Pick random index
    unsigned r = bounded_rand(uvars.size());

    // Remove variable from unused
    Var v = uvars[r];
    auto rm = remove(uvars.begin(), uvars.end(), v);
    uvars.erase(rm);

    bool sign = bounded_rand(2);

    // Add var to trail, assign random polarity.
    assign[v] = (sign) ? -1 : 1;
    trail_lvl.push_back(trail.size());
    trail.push_back(mkLit(v, sign));
    decision_level++;

    return true; 
}

// Unsets all assignments made after `level`
void Solver::backtrack(unsigned level) {
    while (trail_lvl[level] < trail.size()) {
        Lit l = trail.back(); 
        uvars.push_back(var(l));
        assign[var(l)] = 0;
        trail.pop_back();
    }

    trail_lvl.resize(level);
    decision_level = level;
    prop_head = trail.size();
}

// Unsets the previous assignment, and flips it. Returns false if conflict
// remains unsolved.
bool Solver::resolve_conflicts() {
    if (decision_level == 0)
        return false;

    Lit decision = trail[trail_lvl[decision_level-1]];
    backtrack(decision_level-1);
    assign[var(decision)] = sign(~decision) ? -1 : 1;
    trail.push_back(~decision);

    return propogate();
}

// Performs unit propogration and propogates logical consequences from decide.
bool Solver::propogate() {
    // While we have lits in the trail that have not propogated.
    while (prop_head < trail.size()) {
        Lit p = trail[prop_head++];

        // Check if each clause is satisfied or not, OR is unit. 
        for (auto& clause : clauses) {
            int unassigned = 0;
            Lit last_unassigned;
            bool satisfied = false;

            // loop over clauses lits.
            for (auto& lit: clause.data) {
                Var v = var(lit);
                // if lit is unassigned, mark as such. 
                if (assign[v] == 0) {
                    last_unassigned = lit;
                    unassigned++;
                // if lit is assigned, see if it satsifies the clause
                } else {
                    if (sign(lit) ^ (assign[v] == 1)) { 
                        satisfied = true; 
                        break; 
                    }
                }
            }

            // Clause is satisfied.
            if (satisfied) continue;
            // Clause is not satisfied, and all lits are assigned. Conflict
            if (unassigned == 0) return false;
            // Clause is not satisfied, but there is an unassigned lit. Unit. 
            if (unassigned == 1) {
                Var v = var(last_unassigned);
                assign[v] = (sign(last_unassigned)) ? -1 : 1;
                trail.push_back(last_unassigned);
                auto rm = remove(uvars.begin(), uvars.end(), v);
                uvars.erase(rm);
            }
        }
    }
    return true;
}

// Adds a new variable to the solver, does nothing for duplicate vars.
bool Solver::new_var(Var var) {
    if (find(uvars.begin(), uvars.end(), var) == uvars.end()) {
        uvars.push_back(var);
        sort(uvars.begin(), uvars.end());
        assign.push_back(0);
        return true;
    } else 
        return false;
}

// Adds a clause to the solver.
bool Solver::add_clause(vector<Lit> clause) {
    if (clause.size() == 0)
        return false;

    Clause c = Clause(clause);

    // Add any new variables to solver.
    for (auto &lit : clause) {
        new_var(var(lit));
    }

    clauses.push_back(c);

    return true;
}

// Iteratively attempt to find a mapping such that all clauses evaluate to true
// else return false.
bool Solver::solve() {
    for (;;) {
        if (!decide())
            break;
        while (!propogate()) {
            if (!resolve_conflicts()) 
                return false;
        }
    }
    return true;
}

// Trace through assignmnent that satisfies the problem
void Solver::trace() {
    vector<Lit> tmp;
    vector<Var> vars;
    vector<bool> assigns;

    // Copy trail
    for (auto &lit: trail) {
        tmp.push_back(lit);
    }

    // Sort trail copy
    sort(tmp.begin(), tmp.end());

    // Extract var and assignment information in order
    for (auto &lit: tmp) {
        vars.push_back(var(lit));
        assigns.push_back(sign(lit));
    }

    cout << "(";
    for (int i = 0; i < vars.size(); ++i) {
        cout << vars[i] << ": "; 
        if (assigns[i]) cout << "true";
        else cout << "false";
        if (i < vars.size()-1) cout << ", ";
    }

    cout << ")/n";
}

