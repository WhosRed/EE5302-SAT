/*===========================================================================*\
| File Name: solver.h                                                         |
|-----------------------------------------------------------------------------|
| Header file for the solver itself, contains solver class def and class      |
| methods.                                                                    |
|                                                                             |
\*===========================================================================*/

/*-={Includes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=*/

#include "types.h"

using namespace std;

/*-={Classes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

class Solver {
    public:
        
        // Constructor && Deconstructor
        Solver();
        ~Solver();

        // Helper functions
        bool decide(); 
        bool migrate(CRef cr);
        void attach_clause(CRef cr);
        vector<Lit> calc_reason(Lit p);
        void scan(const vector<Lit>& clause, vector<Lit>& learned);
        int analyze(CRef cr, CRef &lr);
        void backtrack(unsigned level);
        bool is_true(Lit l);
        bool is_false(Lit l);
        CRef propogate(); 

        // Core API
        bool new_var(Var var); 
        CRef add_clause(vector<Lit> clause); 
        bool solve(); 
        void trace();

        // Debug Functions
        void dump_clause(const Clause& c);
        void dump_clause(CRef cr);
        void dump_clauses();
        void dump_state();

        Clause& clause_at(CRef cr) { return clauses[cr.i]; }

    protected:

        int decision_level;        // Current decision level, incrimented by 
                                   // decide().

        int prop_head;             // Tracks index of trail that has been 
                                   // propogated to.

        vector<Clause> clauses;    // Contains a list of clauses in the solver
                                   
        vector<Clause> learnts;    // Contains a list of learned clauses 
                                   
        vector<Lit> literals;      // Contains a list of literals in the solver

        vector<Var> uvars;         // Tracks unassigned variables, essentially
                                   // the complement of trail. 

        vector<Lit> trail;         // Stack containing assigned variables in
                                   // the order they were assigned. Stores vars
                                   // as lits to retain assignment information.

        vector<int> trail_lim;     // Companion vector for trail denoting the
                                   // decision level of a segment.

        vector<int> assign;        // Companion array for both uvars and
                                   // trail. Contains the actual assignment
                                   // information. -1 at index 3 indicates var 
                                   // 3 has been assigned to false.

        vector<CRef> reason;       // Var indexed list containing the clause 
                                   // that forced the assignment

        vector<int> var_level;     // Var indexed list containing the decision 
                                   // level a var was assigned at. 

        vector<bool> seen;         // Only relevant in analyze, kept as a class
                                   // field for the sake of size management.

        int counter;               // Only relevant in analyze. Kept as a class 
                                   // variable for function decomp.
        
        // Watched literal table. 
        vector<vector<CRef>> watched; 
};

