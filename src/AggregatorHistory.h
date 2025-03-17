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
#ifndef Graniar_Crystallect_AggregatorHistory_H
#define Graniar_Crystallect_AggregatorHistory_H
#include "assert.h"
#include "names.h"
#include "index.h"
#include "Item.h"

struct Aggregator;

struct AggregatorHistoryStep{
    Item from_history;
    enum{
	typeAssume,
	typeCloneFork,
	typeDelAntigoal,
	typeDelPredicate,
	typeDelTree,
	typeFork,
	typeInconsistency,
	typeInheritAntigoal,
	typeMoveNode,
	typeRename,
	typeReturn,
//	typeSrcLine,
	typeSrcUpgrade,
	typeSwapForks,
	typeUniteNodes,
	n_types
    };
    int type;
    int id;
    static const char* type_names[n_types];
};

struct AggregatorHistoryLink{
    int inode;
    int n_vars;
    int com_n_vars;
    int dst_n_vars;
    Pattern2* dst;
    int srcdst_varmap[];
    Var** vars(){return (Var**)(void*)(srcdst_varmap+n_vars);}
    bool* defs(){return (bool*)(void*)(vars()+n_vars);}
    static AggregatorHistoryLink* Create(int n_vars,int inode);
//    static AggregatorHistoryLink* Create(int n_vars,int inode,const char* &p,const char* end);
    static AggregatorHistoryLink* Create(int inode,const char* &p,const char* end);
    void Delete();
};

struct AggregatorHistoryStep_Assume:AggregatorHistoryStep{
    AggregatorHistoryLink* link;
    int new_ifork;
    int new_inodes[2];
    static AggregatorHistoryStep_Assume* Create(int n_vars,int inode);
};

struct AggregatorHistoryStep_CloneFork:AggregatorHistoryStep{
    int sel_ifork;
    int tar_inode;
    int n_new_nodes;
    int n_new_forks;

    int oldnew_pairs[];

    int& old_inode(int i){assert(i>=0&&i<n_new_nodes);return oldnew_pairs[i*2];}
    int& new_inode(int i){assert(i>=0&&i<n_new_nodes);return oldnew_pairs[i*2+1];}
    int& old_ifork(int i){assert(i>=0&&i<n_new_forks);return oldnew_pairs[(i+n_new_nodes)*2];}
    int& new_ifork(int i){assert(i>=0&&i<n_new_forks);return oldnew_pairs[(i+n_new_nodes)*2+1];}
};

struct AggregatorHistoryStep_DelAntigoal:AggregatorHistoryStep{
    AggregatorHistoryLink* link;
};

struct AggregatorHistoryStep_DelTree:AggregatorHistoryStep{
    int inode;
    int ifork;
};

struct AggregatorHistoryStep_DelPredicate:AggregatorHistoryStep{
    int inode;
    Func* func;
    Var* params[];
};

struct AggregatorHistoryStep_Fork:AggregatorHistoryStep{
    int inode;
    IndexFork* fork;
    IndexPort* port;
    int single_ibranch;
    int new_ifork;
    int new_inodes[];
    Var** com_vars(){return *(Var***)(void*)(new_inodes+fork->n_branches);}
    static AggregatorHistoryStep_Fork* Create(IndexFork*,int single_ibranch);
};

struct AggregatorHistoryStep_Inconsistency:AggregatorHistoryStep{
    int inode;
    IndexFork* fork;
    int ibranches[2];
    Var** dst_vars[2];
    Var* ind_vars[];
};

struct AggregatorHistoryStep_InheritAntigoal:AggregatorHistoryStep{
    AggregatorHistoryLink* link;
    int chi_inode;
};

struct AggregatorHistoryStep_MoveNode:AggregatorHistoryStep{
    int sel_inode;
    int tar_ifork;
};

struct AggregatorHistoryStep_Rename:AggregatorHistoryStep{
    Var* old_var;
    Var* new_var;
    int inode;
    bool alias;
};

struct AggregatorHistoryStep_Return:AggregatorHistoryStep{
    int com_n_vars;
    int n_branches;
    Var* vars[];
    int* inodes(){return (int*)(void*)(vars+com_n_vars);}
};

struct AggregatorHistoryStep_SrcLine:AggregatorHistoryStep{
    Func* func;
    int n_params;
    Var* params[];
    bool* defs(){return (bool*)(void*)(params+n_params);}
};

struct AggregatorHistoryStep_SrcUpgrade:AggregatorHistoryStep{
    AggregatorHistoryLink* link;
};

//struct AggregatorHistoryStep_SrcVars:AggregatorHistoryStep{//Obsolete
//    int n_vars;
//    Var* vars[];
//};

struct AggregatorHistoryStep_SwapForks:AggregatorHistoryStep{
    int sel_ifork;
    int tar_ifork;
};

struct AggregatorHistoryStep_UniteNodes:AggregatorHistoryStep{
    int sel_inode;
    int tar_inode;
    int new_inode;
    int new_ifork;
};

struct AggregatorHistory{
    IndexPort* port;
    Aggregator* aggregator;

    int n_nodes;
    int n_forks;
    Item steps;
    Item prooflinks;

    void Init();
    void Init(IndexPort*);
    void Free();
    bool Save(char* &p,const char* end);
    bool Load(const char* &p,const char* end,Base* base);
    void DelStepsSince(AggregatorHistoryStep*);

    void UseFork(IndexFork*);
    void UsePort(IndexPort*);

    AggregatorHistoryStep_Assume* AddStep_Assume(AggregatorHistoryLink*);
    AggregatorHistoryStep_CloneFork* AddStep_CloneFork(int sel_ifork,int tar_inode,int n_new_nodes,int n_new_forks);
    AggregatorHistoryStep_DelAntigoal* AddStep_DelAntigoal(AggregatorHistoryLink*);
    AggregatorHistoryStep_DelPredicate* AddStep_DelPredicate(int inode,Func*,Var** params);
    AggregatorHistoryStep_DelTree* AddStep_DelTree(int inode,int ifork);
    AggregatorHistoryStep_Fork* AddStep_Fork(int inode,IndexFork*,int single_ibranch,Var** com_vars,IndexPort*);
    AggregatorHistoryStep_Inconsistency* AddStep_Inconsistency(int inode,IndexFork*,int ibranch0,int ibranch1);
    AggregatorHistoryStep_InheritAntigoal* AddStep_InheritAntigoal(AggregatorHistoryLink*,int chi_inode);
    AggregatorHistoryStep_MoveNode* AddStep_MoveNode(int sel_inode,int tar_ifork);
    AggregatorHistoryStep_Rename* AddStep_Rename(int inode,Var*,Var*,bool alias);
    AggregatorHistoryStep_Return* AddStep_Return(int com_n_vars,Var** vars,int n_branches,const int* inodes);
//    AggregatorHistoryStep_SrcLine* AddStep_SrcLine(Func*,int,Var**);
    AggregatorHistoryStep_SrcUpgrade* AddStep_SrcUpgrade(AggregatorHistoryLink*);
    AggregatorHistoryStep_SwapForks* AddStep_SwapForks(int sel_ifork,int tar_ifork);
    AggregatorHistoryStep_UniteNodes* AddStep_UniteNodes(int sel_inode,int tar_inode);
};

void Print(AggregatorHistory*);

#endif
