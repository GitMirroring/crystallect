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
#include <stdio.h>
#include <string.h>

#include "assert.h"
#include "parsing.h"
#include "varnamer.h"
#include "utils.h"

void Varnamer::Init()
{
    n_vars=0;
    n_used_vars=0;
    old_n_used_vars=0;
//    next_uid=0;
}

void Varnamer::Free()
{
    for(int i=0;i<n_vars;++i)ReleaseVar(vars[i].var);
}

void Varnamer::ReleaseUnusedVars()
{
    assert(n_used_vars>=0&&n_vars<=max_pattern_vars);
    while(n_vars>n_used_vars)ReleaseVar(vars[--n_vars].var);
}


void Varnamer::ReleaseUnusedVar(int ivar)
{
    assert(ivar>=n_used_vars&&ivar<n_vars);
    assert(!vars[ivar].port_var);
    ReleaseVar(vars[ivar].var);
    --n_vars;
    while(ivar<n_vars){
	vars[ivar]=vars[ivar+1];
	++ivar;
    };
}

void Varnamer::ReleaseUnusedVars(std::function<bool(int)> varset)
{
    ReleaseUnusedVars();
    int step_varmap[n_used_vars];
    int shift=0;
    for(int ivar=0;ivar<n_used_vars;++ivar){
	if(varset(ivar)){
	    step_varmap[ivar]=-1;
	    ++shift;
if(vars[ivar].port_var){
//LOG("ivar=%d name=%s",ivar,vars[ivar].var->name)ENDL
};
//	    assert(!vars[ivar].port_var);
	    ReleaseVar(vars[ivar].var);
	}else{
	    step_varmap[ivar]=ivar-shift;
	    vars[ivar-shift]=vars[ivar];
	};
    };
    for(int i=0;i<old_n_used_vars;++i){
	int ivar=oldnew_varmap[i];
	if(ivar>=0&&ivar<n_used_vars){
	    oldnew_varmap[i]=step_varmap[ivar];
	};
    };
    n_used_vars-=shift;
    n_vars=n_used_vars;
}

void Varnamer::DeleteVar(int ivar)
{
    assert(ivar>=0&&ivar<n_vars);
    ReleaseVar(vars[ivar].var);
    --n_vars;
    if(ivar<n_used_vars)--n_used_vars;
    for(int i=ivar;i<n_vars;++i)vars[i]=vars[i+1];

    for(int old_ivar=0;old_ivar<old_n_used_vars;++old_ivar){
	int new_ivar=oldnew_varmap[old_ivar];
	if(new_ivar==ivar){
	    oldnew_varmap[old_ivar]=-1;
	}else if(new_ivar>ivar){
	    --oldnew_varmap[old_ivar];
	};
    };
}


Var* Varnamer::GetNewNumericVar()
{
    bool used[max_pattern_vars];
    for(int i=0;i<max_pattern_vars;++i)used[i]=false;
    for(int ivar=0;ivar<n_vars;++ivar){
	Var* var=vars[ivar].var;
	if(!var)continue;//for internal calls
	const char* p=var->name;
	assert(p);
	const char* end=p+strlen(p);
	uint32_t n;
	if(Parse_uint32(p,end,&n)&&p==end){
	    if(n<max_pattern_vars)used[n]=true;
	};
    };
    int id=0;
    while(used[id]){
	assert(id<max_pattern_vars);
	++id;
    };
    char name[16];snprintf(name,sizeof(name),"%d",id);
    return GetVar(name,name+strlen(name));
}

void Varnamer::AddNumericVar()
{
    assert(n_vars<max_pattern_vars);
    VarInfo* vi=&vars[n_vars];
    vi->var=GetNewNumericVar();
    ++n_vars;
}

int Varnamer::FindVar(Var* var)
{
    for(int i=0;i<n_vars;++i){
	if(vars[i].var==var)return i;
    };
    return -1;
}

void Varnamer::AddVar(Var* var,int pos)
{
    assert(pos>=0&&pos<=n_used_vars);
    assert(n_vars<max_pattern_vars);
    assert(n_used_vars<=n_vars);

    int ivar=FindVar(var);
    assert(ivar<0||ivar>=pos);
    if(ivar>=0){
	if(ivar==pos){
	    if(ivar==n_used_vars){
		vars[ivar].port_var=0;
		vars[ivar].keep_soft=false;
		++n_used_vars;
	    };
	    assert(ivar<n_used_vars);
	    return;
	};
//its buggy here, avoid using
	assert(!"Need refactoring");
	MoveVar(ivar,pos);
	if(ivar>=n_used_vars){
	    vars[ivar].port_var=0;
	    while(n_vars<n_used_vars)AddNumericVar();
	};
    }else{
	for(int i=n_vars;i>pos;--i){
	    vars[i]=vars[i-1];
	};
	vars[pos].var=var->AddRef();
	vars[pos].port_var=0;
	vars[pos].keep_soft=false;

	++n_vars;
	++n_used_vars;
	for(int i=0;i<old_n_used_vars;++i){
	    if(oldnew_varmap[i]>=pos)++oldnew_varmap[i];
	};
    };
}

int Varnamer::AddVar(Var* var)
{
    int pos=n_used_vars;
    AddVar(var,pos);
    return pos;
}

void Varnamer::MoveVar(int old_pos,int new_pos)
{
    assert(old_pos>=0&&old_pos<n_vars&&new_pos>=0&&new_pos<n_vars);
    assert(old_pos>=new_pos);
    if(old_pos==new_pos)return;
    VarInfo vi=vars[old_pos];
    for(int i=old_pos;i>new_pos;--i){
	vars[i]=vars[i-1];
    };
    vars[new_pos]=vi;
    for(int i=0;i<old_n_used_vars;++i){
	int v=oldnew_varmap[i];
	if(v==old_pos)oldnew_varmap[i]=new_pos;
	else if(v>=new_pos&&v<old_pos)++oldnew_varmap[i];
    };
}

int Varnamer::UseVar()
{
    assert(n_used_vars<max_pattern_vars&&n_vars>=n_used_vars);
    while(n_vars==n_used_vars)AddNumericVar();
    vars[n_used_vars].port_var=0;
    vars[n_used_vars].keep_soft=false;
    return n_used_vars++;
}

void Varnamer::Update()
{
    old_n_used_vars=n_used_vars;
    for(int i=0;i<n_used_vars;++i)oldnew_varmap[i]=i;
}

void Varnamer::PrintVars()
{
    fprintf(stderr,"{");
    for(int i=0;i<n_vars;++i){
	fprintf(stderr,"%s%d:%s",i==n_used_vars?";":(i>0?",":""),i,vars[i].var?vars[i].var->name:0);
    };
    fprintf(stderr,"}");
}
