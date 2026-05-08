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
        swap(learned[0], learned.back());
        int max = 1; // index of highest decision level non UIP lit
        bt = var_level[var(learned[1])];
        for (int i = 2; i < learned.size(); ++i) {
            int lvl = var_level[var(learned[i])];
            if (lvl > bt) {
                bt = lvl;
                max = i;
            }
        }
        swap(learned[1], learned[max]);
    }

    lr = add_clause(learned);

    return bt;
}

// Unsets all assignments made after `level`
void Solver::backtrack(unsigned level) {
    if (decision_level > level) {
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
}

bool Solver::is_true(Lit l) {
    return (assign[var(l)] < 0 && sign(l)) || (assign[var(l)] > 0 && !sign(l));
}

bool Solver::is_false(Lit l) {
    return (assign[var(l)] > 0 && sign(l)) || (assign[var(l)] < 0 && !sign(l));
}

// Performs unit propogration and propogates logical consequences from decide.
CRef Solver::propogate() {
    // While we have lits in the trail that have not propogated.
    while (prop_head < trail.size()) {
        Lit p = trail[prop_head++];
        vector<CRef> &watchers = watched[toInt(p)];
        
        // Check if each clause is satisfied or not, OR is unit. 
        int wr = 0; int rd = 0; // Write pointer and read pointer basically
        while (rd < watchers.size()) {
            CRef cr = watchers[rd]; rd++;
            Clause& clause = clause_at(cr);

    if (clause.data[0] == ~p) swap(clause.data[0], clause.data[1]);
            Lit o = clause.data[0]; // If no swap data 0 was already the other

            if (is_true(o)) {
                watchers[wr] = cr;
                wr++;
                continue;
            }

            bool migrated = false;
            for (int i = 2; i < clause.data.size(); ++i) {
                    if (!is_false(clause.data[i])) {
                        swap(clause.data[1], clause.data[i]);
                        watched[toInt(~clause.data[1])].push_back(cr);
                        migrated = true;
                        break;
                    }
            }
            if (migrated) continue;

            watchers[wr] = cr;
            wr++;
            if (!is_false(o)) {
                Var v = var(o);
                assign[v] = (sign(o)) ? -1 : 1;
                trail.push_back(o);
                var_level[v] = decision_level;
                reason[v] = cr;
                auto rm = remove(uvars.begin(), uvars.end(), v);
                uvars.erase(rm);
            } else {
                while (rd < watchers.size()) { 
                    watchers[wr] = watchers[rd];
                    wr++; rd++;
                }
                watchers.resize(wr);
                return cr;
            }
        }
        watchers.resize(wr);
    }
    return CRef_Undef;
}

void Solver::attach_clause(CRef cr) {
    Clause &clause = clause_at(cr);

    // Valid state but no need to watch when unit.
    if (clause.data.size() > 1) {
        Lit p = clause.data[0]; Lit q = clause.data[1];
        watched[toInt(~p)].push_back(cr); watched[toInt(~q)].push_back(cr);
    }
}
 
// Adds a new variable to the solver, does nothing for duplicate vars.
bool Solver::new_var(Var var) {
    if (assign.size() > var)
        return false;
    int old_size = assign.size();
    watched.resize(2*(var+1));
    assign.resize(var+1, 0);
    reason.resize(var+1, CRef_Undef);
    var_level.resize(var+1, 0);
    seen.resize(var+1, false);

    for (int i = old_size; i <= var; ++i)
        uvars.push_back(i);
    sort(uvars.begin(), uvars.end());
    return true;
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

    CRef cr = { (int)clauses.size()-1 };
 
    // Just handle asserting unit clauses now.
    if (clause.size() == 1) {
        Lit p = clause[0];
        Var v = var(p);
        if (decision_level == 0 && assign[v] == 0) {
            assign[v] = sign(p) ? -1 : 1;
            trail.push_back(p);
            var_level[v] = decision_level;
            reason[v] = CRef_Undef;
            auto rm = remove(uvars.begin(), uvars.end(), v);
            uvars.erase(rm);
        } 
    } else {
        attach_clause(cr);
    }

    return cr;
}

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
            Lit uip = learned.data[0];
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

