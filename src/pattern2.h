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
#ifndef Graniar_Crystallect_Pattern2_H
#define Graniar_Crystallect_Pattern2_H
#include <functional>
#include "names.h"
#include "PermutationGroup.h"


struct Pattern2Table{
    Func* func;
    int n_cols;
    int n_rows;
    int* rows;
    bool FindRow(const int* row);
};

struct Pattern2{
    int ref_count;
    int n_vars;
    int n_tabs;
    Pattern2Table tabs[];
    bool FindPredicate(Func*,const int*);
    bool ListPredicates(std::function<bool(Func*,const int*)>);
    int n_rows()const;
};


struct Permutator{
    int n_vars;
    int data[2][max_pattern_vars];
    Permutator(int n_vars);
    Permutator(const Permutator&);
    bool Add(int v0,int v1);
};


bool CheckForSurjection(Pattern2* src,const int* srcdst,Pattern2* dst);
bool CheckForRowEquations(Pattern2* pattern,const int* varmap);

Pattern2* Clone(Pattern2*);

Pattern2* CreatePattern2Begin(int n_vars,int n_tabs,Func** tab_funcs,const int* tab_n_rows);
Pattern2* CreatePattern2Complete(Pattern2*);

Pattern2* CreatePattern2(Pattern2* parent,int n_vars,const int* varmap,Func* func,const int* params);

Pattern2* CreatePattern2(Pattern2* src,int* srcdst,int& n_new_vars,std::function<bool(std::function<bool(Func*,int,const int*)>)>);
Pattern2* CreatePattern2(std::function<void(std::function<void(Func*,const int*)>)>);

Pattern2* CreatePattern2SplitVar(Pattern2* parent,int ivar,int n_new_vars);
Pattern2* CreatePattern2RemoveRow(Pattern2* parent,int itab,int irow,int* parret_varmap);


//Uses all vars of lt, but only patterned ones of rt
Pattern2* CreatePattern2Merge(int par_n_vars,const int* parlt,int lt_n_vars,Pattern2* lt_pat,//lt_n_vars>=lt_pat->n_vars
					     const int* parrt,int rt_n_vars,Pattern2* rt_pat,
			      int* parres,int* ltres,int* rtres,int& res_n_vars);


Pattern2* CreatePattern2Merge(int par_n_vars,const int* parlt,int lt_nam_n_vars,int lt_his_n_vars,Pattern2* lt_pat,//lt_n_vars>=lt_pat->n_vars
					     const int* parrt,int rt_nam_n_vars,int rt_his_n_vars,Pattern2* rt_pat,
			      int* parres,int* ltres,int* rtres,int& res_nam_n_vars,int& res_his_n_vars);


Pattern2* CreatePattern2Common(int com_n_vars,int n_pats,const int** compat_varmaps,Pattern2** pats,int* comres_varmap);

Pattern2* CreatePattern2Common(int par_n_vars,int n_branches,const int** parbra_varmaps,const int* bra_n_vars,Pattern2** bra_pats,
			       int& res_n_vars,int* parres_varmap,int** resbra_varmaps);



bool TestLink(Pattern2* src,const int* varmap,Pattern2* dst);


void Release(Pattern2* &pattern);

inline Pattern2* AddRef(Pattern2* pattern){if(pattern)++pattern->ref_count;return pattern;}



bool MatchSubpattern(Pattern2* key,Pattern2* pattern,int* keypat_varmap,std::function<bool(const int* keypat_varmap)>);


bool Compare(Pattern2*,Pattern2*);
bool CompareTabs(Pattern2*,Pattern2*);

void Print(Pattern2*);

bool SavePattern2(char* &p,const char* end,Pattern2*);
Pattern2* LoadPattern2(const char* &p,const char* end);

void InitAutomorphisms(PermutationGroup* var_automorphisms,Pattern2* pattern);

inline int Pattern2::n_rows()const
{
    if(!this)return 0;
    int res=0;
    for(int itab=0;itab<n_tabs;++itab)res+=tabs[itab].n_rows;
    return res;
}

bool ParseLink(const char* &p,const char* end,int src_n_vars,int max_com_n_vars,
	       int& com_n_vars,int& dst_pat_n_vars,int& dst_n_vars,int* comdst_varmap,//varmap[unref]=-1
	       std::function<int(const char*&,const char*)> cbParseVar,
	       std::function<void(Func*,const int*)> cbPredicate);//called when n_vars and varmap already initialized

//bool ParseLink(const char* &p,const char* end,int src_n_vars,int& dst_pat_n_vars,int& dst_n_vars,int* srcdst_varmap,
//	       std::function<int(const char*&,const char*)> cbParseVar,
//	       std::function<void(Func*,const int*)> cbPredicate);

bool ParseLink(const char* &p,const char* end,Pattern2* src,int max_com_n_vars,
	       int& com_n_vars,int& dst_n_vars,int* comdst_varmap,Pattern2* &dst,//varmap[unref]=-1
	       std::function<int(const char*&,const char*)> cbParseVar);

//bool ParseLink(const char* &p,const char* end,Pattern2* src,
//	       int& dst_n_vars,int* srcdst_varmap,Pattern2* &dst,
//	       std::function<int(const char*&,const char*)> cbParseVar);


bool PrintLink(char* &p,const char* end,int src_n_vars,int dst_n_vars,const int* srcdst_varmap,Pattern2* dst,
	       std::function<bool(char*&,const char*,int)> cbPrintVar);

#endif
