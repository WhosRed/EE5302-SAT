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
    trail_lim.clear();
    assign.clear();
    reason.clear();
    var_level.clear();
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
    trail_lim.push_back(trail.size());
    trail.push_back(mkLit(v, sign));
    decision_level++;
    reason[v] = CRef_Undef;
    var_level[v] = decision_level;

    return true; 
}

vector<Lit> Solver::calc_reason(Lit p) {
    vector<Lit> r;
    Var v = var(p);
    CRef cr = reason[v];

    if (cr == CRef_Undef)
        return r;

    Clause& clause = clauses[cr.i];

    for (auto &lit : clause.data) {
        if (lit != p) 
            r.push_back(lit);
    }

    return r;
}


void Solver::scan(const vector<Lit>& clause, vector<Lit>& learned) {
    for (auto &lit : clause) {
        Var v = var(lit);
        if (seen[v]) continue;
        int lvl = var_level[v];
        seen[v] = true;
        if (lvl == decision_level) 
            counter++;
        else if (lvl > 0) 
            learned.push_back(lit);       
    }
}

// When a conflict occurs, 
int Solver::analyze(CRef cr, CRef &lr) {
    // Fuh.
    if (decision_level == 0)
        return -1;

    // reset vals
    counter = 0;
    for (int i = 0; i < seen.size(); ++i) 
        seen[i] = false;

    Clause& clause = clauses[cr.i];
    vector<Lit> learned;

    scan(clause.data, learned);
    
    Lit curr;
    Var v;
    vector<Lit> r;
    int trail_i = trail.size()-1;

    for (;;) {
        curr = trail[trail_i];
        v = var(curr);

        if (!seen[v]) {
            trail_i--;
            continue;
        }

        seen[v] = false;
        counter--;
        trail_i--;

        if (counter == 0) {
            learned.push_back(~curr);
            break;
        }

        if (reason[v] != CRef_Undef) {
            r = calc_reason(curr);
        }

        scan(r, learned);
    }

    int bt = 0;
    if (learned.size() > 1) {
        for (int i = 0; i+1 < learned.size(); ++i) {
            Lit lit = learned[i];
            Var v = var(lit);
            int lvl = var_level[v];
            bt = (bt < lvl) ? lvl : bt;
        }
    }

    lr = add_clause(learned);

    return bt;
}

// Unsets all assignments made after `level`
void Solver::backtrack(unsigned level) {
    while (trail_lim[level] < trail.size()) {
        Lit l = trail.back(); Var v = var(l);
        uvars.push_back(v);
        assign[v] = 0;
        var_level[v] = 0;
        reason[v] = CRef_Undef;
        trail.pop_back();
    }

    trail_lim.resize(level);
    decision_level = level;
    prop_head = trail.size();
}

// Unsets the previous assignment, and flips it. Returns false if conflict
// remains unsolved.
bool Solver::resolve_conflicts() {
    if (decision_level == 0)
        return false;

    Lit decision = trail[trail_lim[decision_level-1]];
    backtrack(decision_level-1);
    assign[var(decision)] = sign(~decision) ? -1 : 1;
    trail.push_back(~decision);

    return (propogate() == CRef_Undef);
}

// Performs unit propogration and propogates logical consequences from decide.
CRef Solver::propogate() {
    // While we have lits in the trail that have not propogated.
    while (prop_head < trail.size()) {
        Lit p = trail[prop_head++];

        // Check if each clause is satisfied or not, OR is unit. 
        for (int i = 0; i < clauses.size(); ++i) {
            CRef cr = CRef{ i };
            Clause& clause = clause_at(cr);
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
            if (unassigned == 0) return cr;
            // Clause is not satisfied, but there is an unassigned lit. Unit. 
            if (unassigned == 1) {
                Var v = var(last_unassigned);
                assign[v] = (sign(last_unassigned)) ? -1 : 1;
                trail.push_back(last_unassigned);
                var_level[v] = decision_level;
                reason[v] = cr;
                auto rm = remove(uvars.begin(), uvars.end(), v);
                uvars.erase(rm);
            }
        }
    }

    return CRef_Undef;
}
 
// Adds a new variable to the solver, does nothing for duplicate vars.
bool Solver::new_var(Var var) {
    if (find(uvars.begin(), uvars.end(), var) != uvars.end())
        return false;
    else {
        uvars.push_back(var);
        sort(uvars.begin(), uvars.end());

        if (var >= assign.size()) {
            assign.resize(var+1, 0);
            reason.resize(var+1, CRef_Undef);
            var_level.resize(var+1, 0);
            seen.resize(var+1, false);
        }

        return true;
    }
}

// Adds a clause to the solver.
CRef Solver::add_clause(vector<Lit> clause) {
    if (clause.size() == 0)
        return CRef_Undef;

    Clause c = Clause(clause);

    // Add any new variables to solver.
    for (auto &lit : clause) {
        new_var(var(lit));
    }

    clauses.push_back(c);

    return { (int)clauses.size()-1 };
}

// Iteratively attempt to find a mapping such that all clauses evaluate to true
// else return false.
// bool Solver::solve() {
//     for (;;) {
//         if (!decide())
//             break;
//         while (propogate() != CRef_Undef) {
//             if (!resolve_conflicts()) 
//                 return false;
//         }
//     }
//     return true;
// }

bool Solver::solve() {
    for (;;) {
        if (!decide())
            break;
        
        for (;;) {
            CRef cr = propogate();
            if (cr == CRef_Undef) break;
            if (decision_level == 0) return false;

            CRef lr = CRef_Undef;
            int bt = analyze(cr, lr);

            backtrack(bt);

            Clause &learned = clause_at(lr);
            Lit uip = learned.data.back();
            Var uip_v = var(uip);
            
            trail.push_back(uip);
            var_level[uip_v] = bt;
            reason[uip_v] = lr;
            assign[uip_v] = (sign(uip)) ? -1 : 1;

            // TODO: Remove uvars maybe...
            auto rm = remove(uvars.begin(), uvars.end(), uip_v);
            uvars.erase(rm);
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
        if (assigns[i]) cout << "false";
        else cout << "true";
        if (i < vars.size()-1) cout << ", ";
    }

    cout << ")/n";

    tmp.clear();
}

void Solver::dump_clause(const Clause& c) {
    int s;
    Var v;

    cout << "(";
    for (int i = 0; i < c.data.size(); ++i) {
        Lit lit = c.data[i];
        if (sign(lit)) 
            cout << "~";
        cout << var(lit);
        if (i < c.data.size()-1)
            cout << "+";
    }
    cout << ")\n";
}

void Solver::dump_clause(CRef cr) {
    dump_clause(clause_at(cr));
}

void Solver::dump_clauses() {
    for (auto &clause : clauses) {
        dump_clause(clause);
    }
}

void Solver::dump_state() {

}

