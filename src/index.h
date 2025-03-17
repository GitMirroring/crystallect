/*
# Copyright (C) 2025 Yaroslav Granowski
#
# This file is part of Crystallect.
# Crystallect is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published
# by the Free Software Foundation, either version 3 of the License,
# or (at your option) any later version.
# Crystallect is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty
# of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
# See the GNU General Public License for more details.
# You should have received a copy of the GNU General Public License along
# with Crystallect. If not, see <https://www.gnu.org/licenses/>.
*/
#ifndef Graniar_Crystallect_Index_H
#define Graniar_Crystallect_Index_H
#include "input.h"
#include "Item.h"
#include "pattern2.h"

static const int max_n_branches=sizeof(int)*8-1;

struct AggregatorHistory;
struct Base;
struct Index2;
struct IndexFork;
struct IndexPort;

struct Index2{
    Item from_base;
    Base* base;

    Pattern2* pattern;
    PermutationGroup var_automorphisms;

    Item forks;
    Item brans;

    int id;

    int ref_count;

    int n_vars()const{return pattern?pattern->n_vars:0;}
    int n_tabs()const{return pattern?pattern->n_tabs:0;}
    int n_rows()const{return pattern?pattern->n_rows():0;}
    void Init(Pattern2*);
};

struct Base{
    Index2* root;
    Item all_indexes;
    void Init();
    void Free();

//    Index2* GetIndex(Pattern2*,Pattern2Link* &);
    Index2* GetIndex(Pattern2*,int* patind_varmap);
    Index2* CreateIndex(Pattern2*);
//    Index2* FindIndex(Pattern2*,Pattern2Link* &);
    Index2* FindIndex(Pattern2*,int* patind_varmap);
    Index2* GetIndexById(int id);
    IndexFork* GetForkById(int id);
    IndexPort* FindPort(const char* name,const char* end_name);

};

extern Base main_base;



void Released(Index2* index);
void Release(Index2* &index);
inline Index2* AddRef(Index2* index){if(index)++index->ref_count;return index;}

void Delete(Index2* index);


struct IndexBranch{
    Item from_dst;
    Index2* dst;
    int ibranch;
    int dst_n_vars;
    int* srcdst();
};

struct IndexBranchPermutation{
    IndexFork* fork;
    Item from_fork;
    Item var_perms;
    int perm[];
    int Convert(int branchset);
    int ConvertInv(int branchset);
};

struct IndexVarPermutation{
    IndexBranchPermutation* fork_bp;
    Item from_fork_bp;
    int perm[];
};

struct IndexFork{
    Index2* src;
    Item from_src;
    Item branch_perms;
    Item ports;
    Item prooflinks;
    int n_branches;
    int com_n_vars;
    int mid_n_vars;
    int mid_pat_n_vars(){return mid_pat?mid_pat->n_vars:0;}
    int ref_count;
    int id;

    Pattern2* mid_pat;

    IndexBranch branches[];
    int n_vars(){return src->n_vars();}
    bool ListPermutations(std::function<bool(IndexVarPermutation*)>);
    bool CreatesNewVars(int ibranch);
    int* srcdst(int ibranch);
    int* srcmid();
    int* middst(int ibranch);

    IndexVarPermutation* identity();
    IndexVarPermutation* GetVarPermutation(const int* var_perm);

};

struct IndexPort{
    Item from_owner;
    Item prooflinks;
    IndexFork* owner;
    InputCode* axiom;
    AggregatorHistory* proof;
    char* name;//(){return (char*)(del_defined_varsets+3*owner->n_branches);}
    int del_defined_varsets[];
    int* del_defunct_varsets(){return del_defined_varsets+owner->n_branches;}
    int* abstract_varsets(){return del_defined_varsets+2*owner->n_branches;}
    bool uses_var(int com_var);
    bool abstract_dst(int ibranch,int dst_var);
    void Delete();
    bool Rename(const char* p,const char* end);
};

struct ProofLink{
    Item from_src;
    Item from_dst;
    IndexFork* src_fork;
    IndexPort* src_port;
    AggregatorHistory* dst;
    void Delete();
};

//bool CheckSrcPermutationInvariance(Index2* src,int n_branches,Index2** dst,const int** srcdst);


//IndexFork* CreateFork(Index2* src,int n_branches,Index2** dst,const int** srcdst);
IndexFork* CreateFork(Index2* src,int n_branches,int com_n_vars,const int* dst_n_vars,const int** comdst,Index2** dst);
void DeleteFork(IndexFork* fork);
IndexPort* CreatePort(IndexFork*,const char* p_name,const char* end_name);

void Release(IndexFork* &fork);
inline IndexFork* AddRef(IndexFork* fork){if(fork)++fork->ref_count;return fork;}

bool SaveFork(char* &p,const char* end,IndexFork* fork);
IndexFork* LoadFork(const char* &p,const char* end,Item* new_indexes);

bool SaveAxioms(char* &p,const char* end,Base*);
bool LoadAxioms(const char* &p,const char* end,Base*);

#endif
