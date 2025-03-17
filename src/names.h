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
#ifndef Graniar_Crystallect_Names_H
#define Graniar_Crystallect_Names_H
#include "assert.h"
#include "Item.h"
#include <functional>

static const int max_pattern_vars=256;
static const int max_pattern_preds=256;
static const int max_pattern_funcs=256;
static const int max_table_rows=256;
static const int max_func_params=16;

struct Func;

struct NamedObject{
    enum{
	Var,Func,Fork,FuncDefdep
    };
    int type;
    char* name;
};

struct Var:NamedObject,Item{
    int ref_count;
    Var* AddRef(){if(this)++ref_count;return this;}
};

struct FuncDefdep:NamedObject{//undef of any in dst_varset leads to undef of all in src_varset like in lt(src0)=dst0
    ::Func* func;
    Item from_func;
    int src_varset;
    int dst_varset;
    bool Print(char* &p,const char* end);
    void Delete();
};

struct Func:NamedObject,Item{
    int argc;
    bool ret;
    int id;
    Item defdeps;
    int n_params()const{return argc+(ret?1:0);}
    static int count;
};

void AddFuncDefdep(Func* func,const int* params);//params: 0=const,1=in,2=out

extern Item funcs;
extern Item vars;
extern int total_n_funcs;

void EnsureNamesInited();

Func* GetFunc(const char* p,const char* end,int argc,bool ret);
Func* FindFunc(const char* p,const char* end);
Func* GetFunc(int id);
Var* GetVar(const char* p,const char* end);


Var* ParseVar(const char* &p,const char* end);
Var* ParseVarText(const char* &p,const char* end);

bool PrintVar(Var*,char*& p,const char* end);
bool PrintPredicate(char* &p,const char* end,Func* func,Var** params);
bool PrintPredicate(char* &p,const char* end,Func* func,const int* params);
bool PrintPredicate(char* &p,const char* end,Func* func,const int* params,std::function<bool(char*&,const char*,int)> cbPrintVar);
bool PrintEquation(char* &p,const char* end,int eq_size,Var** eq);
bool PrintEquation(char* &p,const char* end,int eq_size,const int* eq);
bool PrintEquation(char* &p,const char* end,int eq_size,const int* eq,std::function<bool(char*&,const char*,int)> cbPrintVar);

bool ParsePredicate(const char* &p,const char* end,Func* &func,Var** params,int max_params=max_func_params,bool allow_nulls=false);
bool ParsePredicate(const char* &p,const char* end,Func* &func,int* params,int max_params=max_func_params);
bool ParsePredicate(const char* &p,const char* end,Func* &func,int* params,std::function<int(const char*&,const char*)> cbParseVar);
bool ParseEquation(const char* &p,const char* end,int& eq_size,Var** eq);//eq_size on input is max_size
bool ParseEquation(const char* &p,const char* end,int& eq_size,int* eq);//eq_size on input is max_size
bool ParseEquation(const char* &p,const char* end,int& eq_size,int* eq,std::function<int(const char*&,const char*)> cbParseVar);


bool PrintVarmap(char* &p,const char* end,int n_vars,Var** vars,bool allow_nulls=false);
bool ParseVarmap(const char* &p,const char* end,int& n_vars,Var** vars,int min_n_vars=0);
bool ParseSizedVarmap(const char* &p,const char* end,int n_vars,Var** vars);

void ReleaseVar(Var* var);

inline void SoftReleaseVar(Var* var)
{
    assert(var->ref_count>1);
    --var->ref_count;
}

//void PrintPredicate(Func* func,Var** params);
//void PrintEquation(int eq_size,Var** eq);

const int* GetIdentityVarmap();

inline const int* GetIdentityVarmap()
{
    static int varmap[max_pattern_vars];
    static bool inited=false;
    if(!inited){
	inited=true;
	for(int i=0;i<max_pattern_vars;++i)varmap[i]=i;
    };
    return varmap;
}

#endif
