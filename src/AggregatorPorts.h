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
#ifndef Graniar_Crystallect_AggregatorPorts_H
#define Graniar_Crystallect_AggregatorPorts_H
#include "index.h"

struct AggregatorNode;
struct AggregatorPortNode;
struct AggregatorPortNodeVar;
struct AggregatorPortFork;
struct AggregatorPortFunc;
struct AggregatorPortVar;

struct AggregatorPortNode{
    int id;
    AggregatorNode* anode;
    Item from_aggregator;
    Item forks_as_src;
    Item forks_as_dst;
    Item updefs_as_parent;
    Item updefs_as_child;
    Item funcs_as_src;
    AggregatorPortFunc* func_as_dst;

    Item vars;

//    void Delete();
    AggregatorPortNodeVar* CreateVar();
};

struct AggregatorPortVarlink{
    Item from_var;
    AggregatorPortVar* var;
    void Init(AggregatorPortVar* =0);
    void Free();
};

struct AggregatorPortNodeVarlink{
    Item from_var;
    AggregatorPortNodeVar* var;
    void Init(AggregatorPortNodeVar* =0);
    void Free();
};

struct AggregatorPortStep{
    Item from_aggregator;
    int type;
    enum{typeFork,typeUpdef};
};

struct AggregatorPortFork:AggregatorPortStep{
    IndexPort* port;
    Item from_src;
    AggregatorPortNode* src;
    struct Branch{
	int ibranch;
	Item from_dst;
	AggregatorPortNode* dst;
        AggregatorPortNodeVarlink* dst_vars;
    };
    Branch branches[];
    int n_branches(){return port->owner->n_branches;}
    AggregatorPortNodeVarlink* com_vars(){return (AggregatorPortNodeVarlink*)(void*)(branches+port->owner->n_branches);}
//    void Delete();
    void Validate();
};


struct AggregatorPortUpdef:AggregatorPortStep{
    Item from_parent;
    AggregatorPortNode* parent;
    int n_branches;
    int n_vars;
    struct Branch{
	Item from_child;
	AggregatorPortNode* child;
	int ibranch;
    };
    Branch branches[];
    AggregatorPortNodeVarlink* parent_varset(){return (AggregatorPortNodeVarlink*)(void*)(branches+n_branches);}
    AggregatorPortNodeVarlink* child_varset(int ibranch){return parent_varset()+(ibranch+1)*n_vars;}
    void Delete();
    void Validate();
};


struct AggregatorPortFunc{
    AggregatorPortNode* dst;
    int argc;
    bool conj;
    struct Arg{
	AggregatorPortNode* src;
	Item from_src;
	int iarg;
    };
    Arg argv[];
    void Delete();
};

struct AggregatorPortVar{
    Item from_aggregator;
    Item from_pnode;
    Item def_links;
    int nam_var;
    int com_var;
    int id;//inside PrintCode only
    void Delete();
//    void Join(AggregatorPortVar*);
};

struct AggregatorPortNodeVar{
    Item from_owner;
    Item links;
//    Item root_vars;
    AggregatorPortVarlink definer;
    AggregatorPortNode* owner;
    int owner_pat_var;

    void Hide(bool del=true);
    void Delete();
};


bool PrintCodeH(char* &p,const char* end,Base* base);
bool PrintCodeC(char* &p,const char* end,Base* base);

#endif

