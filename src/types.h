/*===========================================================================*\
| File Name: types.h                                                          |
|-----------------------------------------------------------------------------|
| Header file containing solver data types:                                   |
| - Var: No abstraction here, variables are just ints.                        |
| - Lit: Literal abstraction, variables are endoded as 2x for the positive    |
| state, and 2x+1 for the negative state.                                     |
| - Clause: Clause's are represented with a class containing a list of lits   |
| and thats about it for now...                                               |
|                                                                             |
| Includes inlines for working with lits.                                     |
|                                                                             |
\*===========================================================================*/

/*-={Includes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=*/

#include <stdint.h>
#include <inttypes.h>
#include <limits.h>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <vector>
#include <queue>

using namespace std;

/*-={Typedefs}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=*/

typedef int Var;

/*-={Structs}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

struct CRef {
    int i;
    bool operator == (CRef cr) const { return i == cr.i; }
    bool operator != (CRef cr) const { return i != cr.i; }
};
constexpr CRef CRef_Undef = { INT_MAX };

struct Lit {
    Var x; 
    
    friend Lit mklit(Var v, bool sign);

    bool operator == (Lit p) const { return x == p.x; }
    bool operator != (Lit p) const { return x != p.x; }
    bool operator <  (Lit p) const { return x < p.x;  } // '<' makes p, ~p adjacent in the ordering.
};

/*-={Inlines}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

inline  Lit  mkLit     (Var v, bool sign)   { Lit p; p.x = v + v + (int)sign; return p; }
inline  Lit  operator ~(Lit p)              { Lit q; q.x = p.x ^ 1; return q; }
inline  Lit  operator ^(Lit p, bool b)      { Lit q; q.x = p.x ^ (unsigned int)b; return q; }
inline  bool sign      (Lit p)              { return p.x & 1; }
inline  int  var       (Lit p)              { return p.x >> 1; }
inline  int  toInt     (Var v)              { return v; }
inline  int  toInt     (Lit p)              { return p.x; }
inline  Lit  toLit     (int i)              { Lit p; p.x = i; return p; }

/*-={Classes}=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

class Clause {

    public:

    // Constructor
    Clause(const vector<Lit> lits) {
        size = lits.size();

        for (int i = 0; i < lits.size(); ++i) 
            data.push_back(lits.at(i));
    }

    unsigned size;            // Number of literals
    vector<Lit> data;         // Literals themselves, hardcopy.
};

