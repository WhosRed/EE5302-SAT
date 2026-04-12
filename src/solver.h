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

/*-={Includes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=*/

#define MAX_VARS 75 // This algorithm can't handle anything bigger. 

/*-={Classes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

// She gon' get fat asf.
class Solver {
    public:
        
        // Constructor && Deconstructor
        Solver();
        ~Solver();

        // Helper functions
        bool decide(); 
        bool resolve_conflicts(); 
        bool update_imps(); 
        bool update_vars();
        void backtrack(unsigned level);
        bool propogate(); 

        // Core API
        bool new_var(Var var); 
        bool add_clause(vector<Lit> clause); 
        bool solve(); 
        void trace();

    protected:

        int decision_level;        // Current decision level, incrimented by 
                                   // decide().

        int prop_head;             // Tracks index of trail that has been 
                                   // propogated to.

        vector<Clause> clauses;    // Contains a list of clauses in the solver
                                   
        vector<Lit> literals;      // Contains a list of literals in the solver

        vector<Var> uvars;         // Tracks unassigned variables, essentially
                                   // the complement of trail. 

        vector<Lit> trail;         // Stack containing assigned variables in
                                   // the order they were assigned. Stores vars
                                   // as lits to retain assignment information.

        vector<int> trail_lvl;     // Companion vector for trail denoting the
                                   // decision level of a segment.

        vector<int> assign;        // Companion array for both uvars and
                                   // trail. Contains the actual assignment
                                   // information. -1 at index 3 indicates var 
                                   // 3 has been assigned to false.

};

