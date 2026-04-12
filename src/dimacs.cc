/*===========================================================================*\
| DIMACS CNF Parser. Converts CNF File/Stdin Input To Clause Vector.          |
\*===========================================================================*/

#include <iostream>
#include <fstream>
#include <string>

// #include "types.h"

using namespace std;

string cnf_format = "cnf";

// Splits input string into a string vector by whitespace.
static vector<string> tokenize(string str) 
{
    vector<string> tokens = vector<string>();

    int start = 0;
    int end;

    for (end = 0; end < str.length(); ++end) {
        char curr = str.at(end);
        if (curr == ' ' || curr == '\n' || curr == '\t') {
            tokens.push_back(str.substr(start, end-start));
            start = end++;
            start++;
        }
    }

    tokens.push_back(str.substr(start, end-start));

    return tokens;
}

// Converts string to integer form.
static int parse_int(string str)
{
    size_t size = str.size();
    int sum = 0;
    int mult = 1;

    for (int i = size-1; i >= 0; --i) {
        char curr = str.at(i);
        if (i == 0 && str.at(i) == '-') {
            sum *= -1;
        } else if (curr > '9' || curr < '0') {
            cerr << "parse_int Error: Unexpected Character: " << curr << "\n";
            exit(3);
        } else {
            int curr = str.at(i)-48;
            sum += curr*mult;
            mult *= 10;
        }
    }
    return sum;
}

// Parse DNF input.
static vector<vector<Lit>> parse(ifstream &input)
{
    int is_cnf = 0;
    int num_clauses = 0;
    int num_vars = 0;
    int clause_cnt = 0;
    
    vector<vector<Lit>> clauses;

    for (string line; getline(input, line);)
    {
        // Comment, do nothing.
        if (line[0] == 'c') {

        // CNF format indicator, extract num vars and clauses. 
        } else if (line[0] == 'p') {
            vector<string> contents = tokenize(line);

            if (contents.size() > 4) {
                cerr << "Error: Malformed DIMACS CNF Indicator.\n";
                exit(1);
            }

            if (cnf_format.compare(contents.at(1)) == 1) {
                cout << "Error: Malformed DIMACS CNF Indicator.\n";
                exit(1);
            } else {
                num_clauses = parse_int(contents.at(3));
                num_vars = parse_int(contents.at(2));
                is_cnf = 1;
            }

        // CNF Format Recognized, parse clauses.
        } else if (is_cnf) {
            if (clause_cnt == num_clauses) {
                return clauses;
            }

            vector<string> contents = tokenize(line);
            int new_clause = 1;

            for (int i = 0; i < contents.size(); ++i) {
                int curr = parse_int(contents.at(i));
                if (new_clause) {
                    vector<Lit> clause;
                    clauses.push_back(clause);
                    new_clause = 0;
                }

                if (curr == 0) {
                    clause_cnt++;
                    new_clause = 1;
                } else {
                    clauses.at(clause_cnt).push_back(mkLit(abs(curr), (curr > 0) ? false : true));
                }
            }

        // Clause encountered before CNF recognized, thats not right...
        } else {
            cout << "Error: Malformed DIMACS CNF. Clause Before Indicator?.\n";
            exit(0);
        }
    }

    cout << "Unable To Parse CNF\n";
    exit(0);
}

