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
#include "AggregatorHistory.h"
#include "aggregator.h"
#include "parsing.h"
#include "utils.h"

void Print(AggregatorHistory* history)
{
    char buf[0x100000];
    char* p=buf;
    const char* end=buf+sizeof(buf)-1;
    history->Save(p,end);
    *p='\0';
    fprintf(stderr,"%s",buf);
}


const char* AggregatorHistoryStep::type_names[AggregatorHistoryStep::n_types]={
    "Assume",
    "CloneFork",
    "DelAntigoal",
    "DelPredicate",
    "DelTree",
    "Fork",
    "Inconsistency",
    "InheritAntigoal",
    "MoveNode",
    "Rename",
    "Return",
//    "SrcLine",
    "SrcUpgrade",
    "SwapForks",
    "UniteNodes",
};

void AggregatorHistory::Init()
{
    port=0;
    n_nodes=1;
    n_forks=0;
    InitList(&steps);
    InitList(&prooflinks);
}

void AggregatorHistory::Init(IndexPort* port)
{
    Init();
    if(!port)return;
    this->port=port;

    const int src_n_vars=port->owner->src->n_vars();
    const int com_n_vars=port->owner->com_n_vars;
    Var* com_vars[com_n_vars];

    Varnamer namer;
    namer.Init();

    while(namer.n_vars<namer.n_used_vars+com_n_vars)namer.AddNumericVar();
    for(int i=0;i<com_n_vars;++i){
	com_vars[i]=namer.vars[namer.n_used_vars+i].var->AddRef();
    };
    namer.Free();
/*
    port->owner->src->pattern->ListPredicates([&](Func* func,const int* params){
	Var* var_params[func->n_params()];
	for(int i=0;i<func->n_params();++i){
	    int src_var=params[i];
	    assert(src_var>=0&&src_var<src_n_vars);
	    var_params[i]=com_vars[src_var];
	};
//Minor bug report: unused vars (port->uses_var(i)==false) should remain undefined
	if(!AddStep_SrcLine(func,func->n_params(),var_params))assert(false);
	return false;
    });
*/

    if(port->owner->src->pattern){
	AggregatorHistoryLink* link=AggregatorHistoryLink::Create(src_n_vars,-1);
	link->dst=port->owner->src->pattern;
	link->com_n_vars=link->dst_n_vars=src_n_vars;
	for(int i=0;i<src_n_vars;++i)link->srcdst_varmap[i]=i;
	for(int i=0;i<src_n_vars;++i)link->vars()[i]=com_vars[i]->AddRef();
	for(int i=0;i<src_n_vars;++i)link->defs()[i]=port->uses_var(i);
	AggregatorHistoryStep_SrcUpgrade* step=AddStep_SrcUpgrade(link);
	assert(step);
    };

    int ret_inodes[port->owner->n_branches];

    for(int ibranch=0;ibranch<port->owner->n_branches;++ibranch){
	IndexBranch* bran=&port->owner->branches[ibranch];
	AggregatorHistoryLink* link=AggregatorHistoryLink::Create(com_n_vars,0);
	assert(link);
	link->com_n_vars=com_n_vars;
	link->dst_n_vars=bran->dst_n_vars;
	link->dst=AddRef(bran->dst->pattern);
	for(int i=0;i<com_n_vars;++i){
	    link->srcdst_varmap[i]=bran->srcdst()[i];
	    link->vars()[i]=com_vars[i]->AddRef();
	};

	AggregatorHistoryStep_Assume* step=AddStep_Assume(link);
	assert(step);
	ret_inodes[ibranch]=step->new_inodes[0];
    };
    AddStep_Return(com_n_vars,com_vars,port->owner->n_branches,ret_inodes);

Print(this);ENDL

    for(int i=0;i<com_n_vars;++i)ReleaseVar(com_vars[i]);
}

void AggregatorHistory::Free()
{
    if(!steps.Empty()){
	DelStepsSince(GetAggregateByMember(AggregatorHistoryStep,from_history,steps.next));
    };
    while(!prooflinks.Empty()){
	ProofLink* pl=GetAggregateByMember(ProofLink,from_dst,prooflinks.next);
	assert(pl->dst==this);
	pl->Delete();
    };
}

void AggregatorHistory::UseFork(IndexFork* fork)
{
    assert(fork);
    for(Item* item=prooflinks.next;item!=&prooflinks;item=item->next){
	ProofLink* pl=GetAggregateByMember(ProofLink,from_dst,item);
	if(pl->src_fork==fork)return;
    };
    ProofLink* pl=(ProofLink*)malloc(sizeof(ProofLink));
    assert(pl);
    pl->src_fork=fork;
    pl->src_port=0;
    pl->dst=this;
    InitItem(&pl->from_src,&fork->prooflinks);
    InitItem(&pl->from_dst,&prooflinks);
}

void AggregatorHistory::UsePort(IndexPort* port)
{
    assert(port);
    for(Item* item=prooflinks.next;item!=&prooflinks;item=item->next){
	ProofLink* pl=GetAggregateByMember(ProofLink,from_dst,item);
	if(pl->src_port==port)return;
    };
    ProofLink* pl=(ProofLink*)malloc(sizeof(ProofLink));
    assert(pl);
    pl->src_fork=0;
    pl->src_port=port;
    pl->dst=this;
    InitItem(&pl->from_src,&port->prooflinks);
    InitItem(&pl->from_dst,&prooflinks);
}

AggregatorHistoryLink* AggregatorHistoryLink::Create(int n_vars,int inode)
{
    assert(n_vars>0&&n_vars<=max_pattern_vars);
    AggregatorHistoryLink* link=(AggregatorHistoryLink*)
	malloc(sizeof(AggregatorHistoryLink)+n_vars*(sizeof(int)+sizeof(Var*)+sizeof(bool)));
    assert(link);
    link->n_vars=n_vars;
    link->inode=inode;
    link->com_n_vars=-1;
    link->dst_n_vars=-1;
    link->dst=0;
    for(int i=0;i<n_vars;++i){
	link->srcdst_varmap[i]=-1;
	link->vars()[i]=0;
	link->defs()[i]=false;
    };
    return link;
}

AggregatorHistoryLink* AggregatorHistoryLink::Create(int inode,const char* &p,const char* end)
{
    const int max_n_vars=sizeof(int)*8-1;

    Var* vars[max_n_vars];
    bool defs[max_n_vars];
    int srcdst_varmap[max_n_vars];
    int dst_n_vars;

    const char* p1=p;

    int n_vars=0;
    int dst_pat_n_vars;
    bool valid=true;
    Pattern2* dst=CreatePattern2([&](std::function<void(Func*,const int*)> cbPredicate){
	while(n_vars>0)ReleaseVar(vars[--n_vars]);
	if(!ParseLink(p1,end,max_n_vars,dst_pat_n_vars,dst_n_vars,srcdst_varmap,[&](const char* &p,const char* end){
	    const char* p1=p;
	    bool def=!ParseChar(p1,end,'?');
	    Var* var=ParseVarText(p1,end);
	    if(!var)return -1;
	    int ivar=0;
	    for(ivar=0;ivar<n_vars&&vars[ivar]!=var;++ivar);
	    if(ivar==n_vars){
		if(n_vars>=max_n_vars){LOG()ReleaseVar(var);return -1;}
		vars[n_vars]=var;
		defs[n_vars]=def;
		++n_vars;
	    }else{
		ReleaseVar(var);
		if(def!=defs[ivar])return -1;
	    };
	    p=p1;
	    return ivar;
	},cbPredicate))valid=false;
    });
    AggregatorHistoryLink* link=0;
    if(valid){
	link=Create(n_vars,inode);
	assert(link);
	link->com_n_vars=n_vars;
	link->dst_n_vars=dst_n_vars;
	if(dst_pat_n_vars<1){
	    Release(dst);
	    link->dst=0;
	}else{
	    assert(dst->n_vars==dst_pat_n_vars);
	    link->dst=dst;
	};
	for(int i=0;i<n_vars;++i){
	    link->vars()[i]=vars[i];
	    link->defs()[i]=defs[i];
	    link->srcdst_varmap[i]=srcdst_varmap[i];
	};
	p=p1;
    }else{
	for(int i=0;i<n_vars;++i)ReleaseVar(vars[i]);
    };
    return link;
}

void AggregatorHistoryLink::Delete()
{
    for(int i=0;i<n_vars;++i)ReleaseVar(vars()[i]);
    free(this);
}

AggregatorHistoryStep_Assume* AggregatorHistory::AddStep_Assume(AggregatorHistoryLink* link)
{
    assert(link->inode>=0&&link->inode<n_nodes);
    assert(link->n_vars>0&&link->n_vars<=max_pattern_vars);
    assert(link->dst_n_vars>=(link->dst?link->dst->n_vars:1)&&link->dst_n_vars<=max_pattern_vars);

    AggregatorHistoryStep_Assume* step=(AggregatorHistoryStep_Assume*)malloc(sizeof(AggregatorHistoryStep_Assume));
    assert(step);
    step->type=AggregatorHistoryStep::typeAssume;
    step->new_ifork=n_forks++;
    step->new_inodes[0]=n_nodes++;
    step->new_inodes[1]=n_nodes++;
    step->link=link;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_CloneFork* AggregatorHistory::AddStep_CloneFork(int sel_ifork,int tar_inode,int n_new_nodes,int n_new_forks)
{
    assert(sel_ifork>=0&&sel_ifork<n_forks);
    assert(tar_inode>=0&&tar_inode<n_nodes);
    assert(n_new_nodes>=1&&n_new_nodes<0x1000000);
    assert(n_new_forks>=0&&n_new_nodes<0x1000000);

    AggregatorHistoryStep_CloneFork* step=(AggregatorHistoryStep_CloneFork*)
	malloc(sizeof(AggregatorHistoryStep_CloneFork)+sizeof(int)*(n_new_nodes+n_new_forks)*2);
    assert(step);
    step->type=AggregatorHistoryStep::typeCloneFork;
    step->sel_ifork=sel_ifork;
    step->tar_inode=tar_inode;
    step->n_new_nodes=n_new_nodes;
    step->n_new_forks=n_new_forks;
    for(int i=0;i<n_new_nodes;++i){
	step->old_inode(i)=-1;
	step->new_inode(i)=n_nodes++;
    };
    for(int i=0;i<n_new_forks;++i){
	step->old_ifork(i)=-1;
	step->new_ifork(i)=n_forks++;
    };

    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_DelAntigoal* AggregatorHistory::AddStep_DelAntigoal(AggregatorHistoryLink* link)
{
    assert(link->inode>=0&&link->inode<n_nodes);
    assert(link->n_vars>0&&link->n_vars<=max_pattern_vars);
    assert(link->dst_n_vars>=(link->dst?link->dst->n_vars:1)&&link->dst_n_vars<=max_pattern_vars);

    AggregatorHistoryStep_DelAntigoal* step=(AggregatorHistoryStep_DelAntigoal*)malloc(sizeof(AggregatorHistoryStep_DelAntigoal));
    assert(step);
    step->type=AggregatorHistoryStep::typeDelAntigoal;
    step->link=link;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_DelPredicate* AggregatorHistory::AddStep_DelPredicate(int inode,Func* func,Var** params)
{
    assert(inode>=0&&inode<n_nodes);
    assert(func);
    AggregatorHistoryStep_DelPredicate* step=(AggregatorHistoryStep_DelPredicate*)
	malloc(sizeof(AggregatorHistoryStep_DelPredicate)+sizeof(Var*)*func->n_params());
    assert(step);
    step->type=AggregatorHistoryStep::typeDelPredicate;
    step->inode=inode;
    step->func=func;
    for(int i=0;i<func->n_params();++i){
	step->params[i]=params[i]->AddRef();
    };
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_DelTree* AggregatorHistory::AddStep_DelTree(int inode,int ifork)
{
    assert(inode==-1&&ifork>=0&&ifork<n_forks||ifork==-1&&inode>=0&&inode<n_nodes);
    AggregatorHistoryStep_DelTree* step=(AggregatorHistoryStep_DelTree*)malloc(sizeof(AggregatorHistoryStep_DelTree));
    assert(step);
    step->type=AggregatorHistoryStep::typeDelTree;
    step->inode=inode;
    step->ifork=ifork;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_Fork* AggregatorHistoryStep_Fork::Create(IndexFork* fork,int single_ibranch)
{
    assert(fork->n_branches>1&&single_ibranch<0||single_ibranch>=0&&single_ibranch<fork->n_branches);
    const int ind_n_vars=fork->src->n_vars();
    int total_pvars=fork->com_n_vars;
    for(int i=0;i<fork->n_branches;++i){
	if(single_ibranch<0||single_ibranch==i)total_pvars+=fork->branches[i].dst_n_vars;
    };

    AggregatorHistoryStep_Fork* step=(AggregatorHistoryStep_Fork*)
	malloc(sizeof(AggregatorHistoryStep_Fork)+sizeof(int)*fork->n_branches
	      +sizeof(Var**)*(1+fork->n_branches)+sizeof(Var*)*total_pvars);
    assert(step);
    InitList(&step->from_history);
    step->type=AggregatorHistoryStep::typeFork;
    step->inode=-1;
    step->fork=fork;
    step->port=0;
    step->single_ibranch=single_ibranch;
    step->new_ifork=-1;
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	step->new_inodes[ibranch]=-1;
    };

    Var*** ppvars=(Var***)(void*)(step->new_inodes+fork->n_branches);
    Var** pvars=(Var**)(void*)(ppvars+(1+fork->n_branches));
    ppvars[0]=pvars;
    pvars+=fork->com_n_vars;
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	if(single_ibranch<0||ibranch==single_ibranch){
	    const int dst_n_vars=fork->branches[ibranch].dst_n_vars;
	    ppvars[1+ibranch]=pvars;
	    pvars+=dst_n_vars;
	}else{
	    ppvars[1+ibranch]=0;
	};
    };
    return step;
}


AggregatorHistoryStep_Fork* AggregatorHistory::AddStep_Fork(int inode,IndexFork* fork,int single_ibranch,Var** com_vars,IndexPort* port)
{
    assert(fork);
    assert(!port||port->owner==fork);
    assert(fork->n_branches>1&&single_ibranch<0||single_ibranch>=0&&single_ibranch<fork->n_branches);
    assert(inode>=0&&inode<n_nodes);

    const int ind_n_vars=fork->src->n_vars();

    Var* used_vars[fork->n_branches*fork->com_n_vars];
    int n_used_vars=0;

    for(int i=0;i<ind_n_vars;++i){
	assert(com_vars[i]);
    };
    for(int i=ind_n_vars;i<fork->com_n_vars;++i){
	assert(com_vars);
	for(int j=0;j<i;++j)assert(com_vars[i]!=com_vars[j]);
    };

    AggregatorHistoryStep_Fork* step=AggregatorHistoryStep_Fork::Create(fork,single_ibranch);
    assert(step);
    step->inode=inode;
    step->new_ifork=(single_ibranch<0?n_forks++:-1);
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	step->new_inodes[ibranch]=(single_ibranch<0?n_nodes++:(ibranch==single_ibranch?inode:-1));
    };
    for(int i=0;i<fork->com_n_vars;++i){
	step->com_vars()[i]=com_vars[i]->AddRef();
    };
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    if(port)UsePort(port);
    else UseFork(fork);
    return step;
}

AggregatorHistoryStep_Inconsistency* AggregatorHistory::AddStep_Inconsistency(int inode,IndexFork* fork,int ibranch0,int ibranch1)
{
    assert(fork);
    assert(inode>=0&&inode<n_nodes);
    assert(ibranch0>=0&&ibranch0<fork->n_branches);
    assert(ibranch1>=0&&ibranch1<fork->n_branches&&ibranch0!=ibranch1);
    const int ind_n_vars=fork->src->n_vars();
    const int dst_n_vars0=fork->branches[ibranch0].dst_n_vars;
    const int dst_n_vars1=fork->branches[ibranch1].dst_n_vars;
    AggregatorHistoryStep_Inconsistency* step=(AggregatorHistoryStep_Inconsistency*)
	malloc(sizeof(AggregatorHistoryStep_Inconsistency)+sizeof(Var)*(ind_n_vars+dst_n_vars0+dst_n_vars1));
    assert(step);
    step->type=AggregatorHistoryStep::typeInconsistency;
    step->inode=inode;
    step->fork=fork;
    step->ibranches[0]=ibranch0;
    step->ibranches[1]=ibranch1;
    step->dst_vars[0]=step->ind_vars+ind_n_vars;
    step->dst_vars[1]=step->dst_vars[0]+dst_n_vars0;
    for(int i=0;i<ind_n_vars;++i)step->ind_vars[i]=0;
    for(int i=0;i<dst_n_vars0;++i)step->dst_vars[0][i]=0;
    for(int i=0;i<dst_n_vars1;++i)step->dst_vars[1][i]=0;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    UseFork(fork);
    return step;
}

AggregatorHistoryStep_InheritAntigoal* AggregatorHistory::AddStep_InheritAntigoal(AggregatorHistoryLink* link,int chi_inode)
{
    assert(link->inode>=0&&link->inode<n_nodes);
    assert(chi_inode>=0&&chi_inode<n_nodes&&chi_inode!=link->inode);
    assert(link->n_vars>0&&link->n_vars<=max_pattern_vars);
    assert(link->dst_n_vars>=(link->dst?link->dst->n_vars:1)&&link->dst_n_vars<=max_pattern_vars);

    AggregatorHistoryStep_InheritAntigoal* step=(AggregatorHistoryStep_InheritAntigoal*)malloc(sizeof(AggregatorHistoryStep_InheritAntigoal));
    assert(step);
    step->type=AggregatorHistoryStep::typeInheritAntigoal;
    step->link=link;
    step->chi_inode=chi_inode;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_MoveNode* AggregatorHistory::AddStep_MoveNode(int sel_inode,int tar_ifork)
{
    assert(sel_inode>=0&&sel_inode<n_nodes);
    assert(tar_ifork>=0&&tar_ifork<n_forks);

    AggregatorHistoryStep_MoveNode* step=(AggregatorHistoryStep_MoveNode*)malloc(sizeof(AggregatorHistoryStep_MoveNode));
    assert(step);
    step->type=AggregatorHistoryStep::typeMoveNode;
    step->sel_inode=sel_inode;
    step->tar_ifork=tar_ifork;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_Rename* AggregatorHistory::AddStep_Rename(int inode,Var* old_var,Var* new_var,bool alias)
{
    if(old_var==new_var)return 0;
    assert(old_var);
    assert(inode>=0&&inode<n_nodes);
    AggregatorHistoryStep_Rename* step=(AggregatorHistoryStep_Rename*)malloc(sizeof(AggregatorHistoryStep_Rename));
    assert(step);
    step->type=AggregatorHistoryStep::typeRename;
    step->inode=inode;
    step->old_var=old_var->AddRef();
    step->new_var=(new_var?new_var->AddRef():0);
    step->alias=alias;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_Return* AggregatorHistory::AddStep_Return(int com_n_vars,Var** vars,int n_branches,const int* inodes)
{
    assert(com_n_vars>0&&com_n_vars<max_pattern_vars);
    assert(n_branches>0&&n_branches<max_n_branches);
    AggregatorHistoryStep_Return* step=(AggregatorHistoryStep_Return*)
	malloc(sizeof(AggregatorHistoryStep_Return)+sizeof(Var*)*com_n_vars+sizeof(int)*n_branches);
    assert(step);
    step->type=AggregatorHistoryStep::typeReturn;
    step->com_n_vars=com_n_vars;
    step->n_branches=n_branches;
    for(int i=0;i<com_n_vars;++i){
	step->vars[i]=vars[i]->AddRef();
    };
    for(int i=0;i<n_branches;++i){
	for(int j=0;j<i;++j)assert(inodes[i]!=inodes[j]);
	assert(inodes[i]>=0&&inodes[i]<n_nodes);
	step->inodes()[i]=inodes[i];
    };
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

/*
AggregatorHistoryStep_SrcLine* AggregatorHistory::AddStep_SrcLine(Func* func,int n_params,Var** params)
{
    if(!func){
	if(n_params<2)return 0;
	for(int i=0;i<n_params;++i)for(int j=0;j<i;++j)if(params[i]==params[j])return 0;
    };

    assert(func&&n_params==func->n_params()||!func&&n_params<=max_func_params);
    AggregatorHistoryStep_SrcLine* step=(AggregatorHistoryStep_SrcLine*)
	malloc(sizeof(AggregatorHistoryStep_SrcLine)+(sizeof(Var*)+sizeof(bool))*n_params);
    assert(step);
    step->type=AggregatorHistoryStep::typeSrcLine;
    step->func=func;
    step->n_params=n_params;
    for(int i=0;i<n_params;++i){
	assert(params[i]);
	step->params[i]=params[i]->AddRef();
	step->defs()[i]=true;
    };
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}
*/

AggregatorHistoryStep_SrcUpgrade* AggregatorHistory::AddStep_SrcUpgrade(AggregatorHistoryLink* link)
{
    assert(link->inode==-1);
    assert(link->n_vars>0&&link->n_vars<=max_pattern_vars);
    assert(link->dst_n_vars>=(link->dst?link->dst->n_vars:1)&&link->dst_n_vars<=max_pattern_vars);

    AggregatorHistoryStep_SrcUpgrade* step=(AggregatorHistoryStep_SrcUpgrade*)malloc(sizeof(AggregatorHistoryStep_SrcUpgrade));
    assert(step);
    step->type=AggregatorHistoryStep::typeSrcUpgrade;
    step->link=link;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}


AggregatorHistoryStep_SwapForks* AggregatorHistory::AddStep_SwapForks(int sel_ifork,int tar_ifork)
{
    assert(sel_ifork>=0&&sel_ifork<n_forks);
    assert(tar_ifork>=0&&tar_ifork<n_forks);
    assert(sel_ifork!=tar_ifork);

    AggregatorHistoryStep_SwapForks* step=(AggregatorHistoryStep_SwapForks*)malloc(sizeof(AggregatorHistoryStep_SwapForks));
    assert(step);
    step->type=AggregatorHistoryStep::typeSwapForks;
    step->sel_ifork=sel_ifork;
    step->tar_ifork=tar_ifork;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}

AggregatorHistoryStep_UniteNodes* AggregatorHistory::AddStep_UniteNodes(int sel_inode,int tar_inode)
{
    assert(sel_inode>=0&&sel_inode<n_nodes);
    assert(tar_inode>=0&&tar_inode<n_nodes);
    assert(sel_inode!=tar_inode);

    AggregatorHistoryStep_UniteNodes* step=(AggregatorHistoryStep_UniteNodes*)malloc(sizeof(AggregatorHistoryStep_UniteNodes));
    assert(step);
    step->type=AggregatorHistoryStep::typeUniteNodes;
    step->sel_inode=sel_inode;
    step->tar_inode=tar_inode;
    step->new_inode=n_nodes++;
    step->new_ifork=n_forks++;
    step->id=GetListSize(&steps);
    InitItem(&step->from_history,&steps);
    return step;
}


void AggregatorHistory::DelStepsSince(AggregatorHistoryStep* step)
{
    Item* next=step->from_history.next;
    if(next!=&steps)DelStepsSince(GetAggregateByMember(AggregatorHistoryStep,from_history,next));
    FreeItem(&step->from_history);
    switch(step->type){
    case AggregatorHistoryStep::typeAssume:{
	AggregatorHistoryStep_Assume* tstep=(AggregatorHistoryStep_Assume*)step;
	tstep->link->Delete();
	break;
      }
    case AggregatorHistoryStep::typeDelAntigoal:{
	AggregatorHistoryStep_DelAntigoal* tstep=(AggregatorHistoryStep_DelAntigoal*)step;
	tstep->link->Delete();
	break;
      }
    case AggregatorHistoryStep::typeDelPredicate:{
	AggregatorHistoryStep_DelPredicate* tstep=(AggregatorHistoryStep_DelPredicate*)step;
	for(int i=0;i<tstep->func->n_params();++i)ReleaseVar(tstep->params[i]);
	break;
      }
    case AggregatorHistoryStep::typeFork:{
	AggregatorHistoryStep_Fork* tstep=(AggregatorHistoryStep_Fork*)step;
	for(int i=0;i<tstep->fork->com_n_vars;++i)ReleaseVar(tstep->com_vars()[i]);
	break;
      }
    case AggregatorHistoryStep::typeInconsistency:{
	AggregatorHistoryStep_Inconsistency* tstep=(AggregatorHistoryStep_Inconsistency*)step;
	for(int ind_var=0;ind_var<tstep->fork->src->n_vars();++ind_var){
	    ReleaseVar(tstep->ind_vars[ind_var]);
	};
	for(int side=0;side<2;++side){
	    int ibranch=tstep->ibranches[side];
	    assert(ibranch>=0&&ibranch<tstep->fork->n_branches);
	    const int dst_n_vars=tstep->fork->branches[ibranch].dst_n_vars;
	    for(int i=0;i<dst_n_vars;++i){
		ReleaseVar(tstep->dst_vars[side][i]);
	    };
	};
	break;
      }
    case AggregatorHistoryStep::typeInheritAntigoal:{
	AggregatorHistoryStep_InheritAntigoal* tstep=(AggregatorHistoryStep_InheritAntigoal*)step;
	tstep->link->Delete();
	break;
      }
    case AggregatorHistoryStep::typeRename:{
	AggregatorHistoryStep_Rename* tstep=(AggregatorHistoryStep_Rename*)step;
	ReleaseVar(tstep->old_var);
	ReleaseVar(tstep->new_var);
	break;
      }
    case AggregatorHistoryStep::typeReturn:{
	AggregatorHistoryStep_Return* tstep=(AggregatorHistoryStep_Return*)step;
	for(int i=0;i<tstep->com_n_vars;++i)ReleaseVar(tstep->vars[i]);
	break;
      }
/*
    case AggregatorHistoryStep::typeSrcLine:{
	AggregatorHistoryStep_SrcLine* tstep=(AggregatorHistoryStep_SrcLine*)step;
	for(int i=0;i<tstep->n_params;++i)ReleaseVar(tstep->params[i]);
	break;
      }
*/
    case AggregatorHistoryStep::typeSrcUpgrade:{
	AggregatorHistoryStep_SrcUpgrade* tstep=(AggregatorHistoryStep_SrcUpgrade*)step;
	tstep->link->Delete();
	break;
      }
    };

    free(step);
}


bool AggregatorHistory::Save(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"<AggregatorHistory"))return false;
    if(port){
	if(!PrintString(p1,end," port="))return false;
	if(!PrintString(p1,end,port->name))return false;
    };
    if(!PrintString(p1,end,">\n"))return false;
    for(Item* item=steps.next;item!=&steps;item=item->next){
	AggregatorHistoryStep* step=GetAggregateByMember(AggregatorHistoryStep,from_history,item);
	if(!PrintString(p1,end,"    <"))return false;
	assert(step->type>=0&&step->type<AggregatorHistoryStep::n_types);
	if(!PrintString(p1,end,AggregatorHistoryStep::type_names[step->type]))return false;
	if(!PrintString(p1,end," id="))return false;
	if(!Print_int32_Base10(p1,end,step->id))return false;
	if(!PrintString(p1,end," "))return false;
	switch(step->type){
	case AggregatorHistoryStep::typeAssume:{
	    AggregatorHistoryStep_Assume* tstep=(AggregatorHistoryStep_Assume*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->link->inode))return false;
	    if(!PrintString(p1,end," new_fork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->new_ifork))return false;
	    if(!PrintString(p1,end," new_nodes="))return false;
	    if(!SaveVarmap(p1,end,2,tstep->new_inodes))return false;
//	    if(!PrintString(p1,end," n_vars="))return false;
//	    if(!Print_int32_Base10(p1,end,tstep->link->n_vars))return false;
	    if(!PrintString(p1,end," "))return false;
	    if(!PrintLink(p1,end,tstep->link->n_vars,tstep->link->dst_n_vars,tstep->link->srcdst_varmap,tstep->link->dst,
		[&](char* &p,const char* end,int ivar)
	    {
		assert(ivar>=0&&ivar<tstep->link->n_vars);
		Var* var=tstep->link->vars()[ivar];
		assert(var);
		return PrintString(p,end,var->name);
	    }))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeCloneFork:{
	    AggregatorHistoryStep_CloneFork* tstep=(AggregatorHistoryStep_CloneFork*)step;
	    if(!PrintString(p1,end,"sel_fork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->sel_ifork))return false;
	    if(!PrintString(p1,end," tar_node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->tar_inode))return false;
	    if(!PrintString(p1,end," n_new_nodes="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->n_new_nodes))return false;
	    if(!PrintString(p1,end," n_new_forks="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->n_new_forks))return false;
	    if(!PrintString(p1,end," oldnew_pairs="))return false;
	    if(!SaveVarmap(p1,end,2*(tstep->n_new_nodes+tstep->n_new_forks),tstep->oldnew_pairs))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeDelAntigoal:{
	    AggregatorHistoryStep_DelAntigoal* tstep=(AggregatorHistoryStep_DelAntigoal*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->link->inode))return false;
	    if(!PrintString(p1,end," "))return false;
	    if(!PrintLink(p1,end,tstep->link->n_vars,tstep->link->dst_n_vars,tstep->link->srcdst_varmap,tstep->link->dst,
		[&](char* &p,const char* end,int ivar)
	    {
		assert(ivar>=0&&ivar<tstep->link->n_vars);
		Var* var=tstep->link->vars()[ivar];
		assert(var);
		return PrintString(p,end,var->name);
	    }))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeDelPredicate:{
	    AggregatorHistoryStep_DelPredicate* tstep=(AggregatorHistoryStep_DelPredicate*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->inode))return false;
	    if(!PrintString(p1,end," "))return false;
	    if(!PrintPredicate(p1,end,tstep->func,tstep->params))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeDelTree:{
	    AggregatorHistoryStep_DelTree* tstep=(AggregatorHistoryStep_DelTree*)step;
	    if(tstep->inode>=0){
		if(!PrintString(p1,end,"node="))return false;
		if(!Print_int32_Base10(p1,end,tstep->inode))return false;
	    }else{
		if(!PrintString(p1,end,"fork="))return false;
		if(!Print_int32_Base10(p1,end,tstep->ifork))return false;
	    }
	    break;
	  }
	case AggregatorHistoryStep::typeFork:{
	    AggregatorHistoryStep_Fork* tstep=(AggregatorHistoryStep_Fork*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->inode))return false;
	    if(!PrintString(p1,end," infork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->fork->id))return false;
	    if(tstep->port){
		if(!PrintString(p1,end," port="))return false;
		if(!PrintString(p1,end,tstep->port->name))return false;
	    };

	    if(tstep->single_ibranch>=0){
		if(!PrintString(p1,end," branch="))return false;
		if(!Print_int32_Base10(p1,end,tstep->single_ibranch))return false;
	    }else{
		if(!PrintString(p1,end," new_fork="))return false;
		if(!Print_int32_Base10(p1,end,tstep->new_ifork))return false;
		if(!PrintString(p1,end," new_nodes="))return false;
		if(!SaveVarmap(p1,end,tstep->fork->n_branches,tstep->new_inodes))return false;
	    };

	    if(!PrintString(p1,end," com_vars="))return false;
	    if(!PrintVarmap(p1,end,tstep->fork->com_n_vars,tstep->com_vars()))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeInconsistency:{
	    AggregatorHistoryStep_Inconsistency* tstep=(AggregatorHistoryStep_Inconsistency*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->inode))return false;
	    if(!PrintString(p1,end," infork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->fork->id))return false;
	    if(!PrintString(p1,end," branches="))return false;
	    if(!SaveVarmap(p1,end,2,tstep->ibranches))return false;
//	    if(!PrintString(p1,end," goal_only="))return false;
//	    if(!SaveVarmap(p1,end,3,tstep->goal_only))return false;
	    if(!PrintString(p1,end," ind_vars="))return false;
	    if(!PrintVarmap(p1,end,tstep->fork->src->n_vars(),tstep->ind_vars))return false;
	    if(!PrintString(p1,end," dst_vars={"))return false;
	    if(!PrintVarmap(p1,end,tstep->fork->branches[tstep->ibranches[0]].dst_n_vars,tstep->dst_vars[0]))return false;
	    if(!PrintString(p1,end,","))return false;
	    if(!PrintVarmap(p1,end,tstep->fork->branches[tstep->ibranches[1]].dst_n_vars,tstep->dst_vars[1]))return false;
	    if(!PrintString(p1,end,"}"))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeInheritAntigoal:{
	    AggregatorHistoryStep_InheritAntigoal* tstep=(AggregatorHistoryStep_InheritAntigoal*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->link->inode))return false;
	    if(!PrintString(p1,end," "))return false;
	    if(!PrintString(p1,end,"acceptor="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->chi_inode))return false;
	    if(!PrintString(p1,end," "))return false;
	    if(!PrintLink(p1,end,tstep->link->n_vars,tstep->link->dst_n_vars,tstep->link->srcdst_varmap,tstep->link->dst,
		[&](char* &p,const char* end,int ivar)
	    {
		assert(ivar>=0&&ivar<tstep->link->n_vars);
		Var* var=tstep->link->vars()[ivar];
		assert(var);
		return PrintString(p,end,var->name);
	    }))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeMoveNode:{
	    AggregatorHistoryStep_MoveNode* tstep=(AggregatorHistoryStep_MoveNode*)step;
	    if(!PrintString(p1,end,"sel_node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->sel_inode))return false;
	    if(!PrintString(p1,end," tar_fork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->tar_ifork))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeRename:{
	    AggregatorHistoryStep_Rename* tstep=(AggregatorHistoryStep_Rename*)step;
	    if(!PrintString(p1,end,"node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->inode))return false;
	    if(!PrintString(p1,end," old="))return false;
	    if(!PrintString(p1,end,tstep->old_var->name))return false;
	    if(tstep->new_var){
		if(!PrintString(p1,end," new="))return false;
		if(!PrintString(p1,end,tstep->new_var->name))return false;
		if(tstep->alias&&!PrintString(p1,end," alias"))return false;
	    }else{
		if(!PrintString(p1,end," unref"))return false;
	    };

//	    Var* eq[2]={tstep->old_var,tstep->new_var};
//	    if(!PrintEquation(p1,end,2,eq))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeReturn:{
	    AggregatorHistoryStep_Return* tstep=(AggregatorHistoryStep_Return*)step;
	    if(!PrintString(p1,end,"vars="))return false;
	    if(!PrintVarmap(p1,end,tstep->com_n_vars,tstep->vars))return false;
	    if(!PrintString(p1,end," nodes="))return false;
	    if(!SaveVarmap(p1,end,tstep->n_branches,tstep->inodes()))return false;
	    break;
	  }
/*
	case AggregatorHistoryStep::typeSrcLine:{
	    AggregatorHistoryStep_SrcLine* tstep=(AggregatorHistoryStep_SrcLine*)step;
	    if(tstep->func){
		if(!PrintPredicate(p1,end,tstep->func,tstep->params))return false;
	    }else{
		if(!PrintEquation(p1,end,tstep->n_params,tstep->params))return false;
	    };
	    break;
	  }
*/
	case AggregatorHistoryStep::typeSrcUpgrade:{
	    AggregatorHistoryStep_SrcUpgrade* tstep=(AggregatorHistoryStep_SrcUpgrade*)step;
	    if(!PrintLink(p1,end,tstep->link->n_vars,tstep->link->dst_n_vars,tstep->link->srcdst_varmap,tstep->link->dst,
		[&](char* &p,const char* end,int ivar)
	    {
		assert(ivar>=0&&ivar<tstep->link->n_vars);
		Var* var=tstep->link->vars()[ivar];
		assert(var);
		char* p1=p;
		if(!tstep->link->defs()[ivar]&&!PrintChar(p1,end,'?'))return false;
		if(!PrintString(p1,end,var->name))return false;
		p=p1;
		return true;
	    }))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeSwapForks:{
	    AggregatorHistoryStep_SwapForks* tstep=(AggregatorHistoryStep_SwapForks*)step;
	    if(!PrintString(p1,end,"sel_fork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->sel_ifork))return false;
	    if(!PrintString(p1,end," tar_fork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->tar_ifork))return false;
	    break;
	  }
	case AggregatorHistoryStep::typeUniteNodes:{
	    AggregatorHistoryStep_UniteNodes* tstep=(AggregatorHistoryStep_UniteNodes*)step;
	    if(!PrintString(p1,end,"sel_node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->sel_inode))return false;
	    if(!PrintString(p1,end," tar_node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->tar_inode))return false;
	    if(!PrintString(p1,end," new_node="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->new_inode))return false;
	    if(!PrintString(p1,end," new_fork="))return false;
	    if(!Print_int32_Base10(p1,end,tstep->new_ifork))return false;
	    break;
	  }
	default:
	    assert(!"Unexpected type");
	};
	if(!PrintString(p1,end,">\n"))return false;
    };
    if(!PrintString(p1,end,"</AggregatorHistory>\n"))return false;
    p=p1;
    return true;
}

bool AggregatorHistory::Load(const char* &p,const char* end,Base* base)
{
    const char* p1=p;
    if(!ParseString(p1,end,"<AggregatorHistory"))return false;
    port=0;
    if(ParseSpace(p1,end)&&ParseString(p1,end,"port=")){
	const char* p_name=p1;
	if(!ParseName(p1,end))return assert(false);
	port=base->FindPort(p_name,p1);
	assert(port&&!port->proof);
	port->proof=this;
/*
	uint32_t owner_id;
	if(!Parse_uint32_Base10(p1,end,&owner_id))return false;
	owner=base->GetForkById(owner_id);
	assert(owner&&!owner->aggregator);
	owner->aggregator=this;
*/
    };
    ParseSpace(p1,end);
    if(!ParseString(p1,end,">"))assert(false);
int istep=-1;
    while(true){
	ParseSpace(p1,end);
	if(!ParseString(p1,end,"<"))assert(false);
	if(ParseString(p1,end,"/AggregatorHistory>"))break;
	int type=-1;
	for(int i=0;i<AggregatorHistoryStep::n_types;++i)if(ParseString(p1,end,AggregatorHistoryStep::type_names[i])){
	    type=i;
	    break;
	};
	assert(type>=0);
	if(!ParseSpace(p1,end))assert(false);
	if(ParseString(p1,end,"id=")){
	    uint32_t id;
	    if(!Parse_uint32_Base10(p1,end,&id))assert(false);
	    ParseSpace(p1,end);
	    istep=id;
	}else{;
	    ++istep;
	};
	switch(type){
	case AggregatorHistoryStep::typeAssume:{
//	    uint32_t inode,new_ifork,n_vars;
	    uint32_t inode,new_ifork;
	    int new_inodes[2];
	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    ParseSpace(p1,end);
	    if(inode>=n_nodes)return assert(false);
	    if(!ParseString(p1,end,"new_fork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&new_ifork))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"new_nodes="))return assert(false);
	    if(!LoadSizedVarmap(p1,end,2,new_inodes))return assert(false);
	    ParseSpace(p1,end);
	    if(new_ifork>=0x1000000||new_inodes[0]>=0x1000000||new_inodes[1]>=0x1000000)return false;
//	    if(!ParseString(p1,end,"n_vars="))return assert(false);
//	    if(!Parse_uint32_Base10(p1,end,&n_vars))return assert(false);
//	    ParseSpace(p1,end);
//	    if(n_vars>max_pattern_vars)return assert(false);
	    AggregatorHistoryLink* link=AggregatorHistoryLink::Create(inode,p1,end);
	    if(!link)return assert(false);

	    AggregatorHistoryStep_Assume* step=(AggregatorHistoryStep_Assume*)malloc(sizeof(AggregatorHistoryStep_Assume));
	    assert(step);
	    step->type=AggregatorHistoryStep::typeAssume;
	    step->link=link;
	    step->new_ifork=new_ifork;
	    step->new_inodes[0]=new_inodes[0];
	    step->new_inodes[1]=new_inodes[1];

//	    int new_n_vars=0;
//	    int dst_pat_n_vars;

	    if(n_forks<=step->new_ifork)n_forks=step->new_ifork+1;
	    for(int i=0;i<2;++i)if(n_nodes<=step->new_inodes[i])n_nodes=step->new_inodes[i]+1;

	    step->id=GetListSize(&steps);
	    InitItem(&step->from_history,&steps);

	    break;
	  }
	case AggregatorHistoryStep::typeCloneFork:{
	    uint32_t sel_fork,tar_node,n_new_nodes,n_new_forks;
	    if(!ParseString(p1,end,"sel_fork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&sel_fork))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"tar_node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&tar_node))return assert(false);
	    if(n_forks<=sel_fork||n_nodes<=tar_node)return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"n_new_nodes="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&n_new_nodes))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"n_new_forks="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&n_new_forks))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"oldnew_pairs="))return assert(false);
	    if(n_new_nodes>=0x1000000||n_new_forks>=0x1000000)return assert(false);

	    int old_n_nodes=n_nodes;
	    int old_n_forks=n_forks;

	    AggregatorHistoryStep_CloneFork* step=AddStep_CloneFork(sel_fork,tar_node,n_new_nodes,n_new_forks);
	    if(!step)return assert(false);
	    if(!LoadSizedVarmap(p1,end,2*(step->n_new_nodes+step->n_new_forks),step->oldnew_pairs))return false;
	    for(int i=0;i<step->n_new_nodes;++i){
		assert(step->old_inode(i)>=0&&step->old_inode(i)<old_n_nodes);
		int& n=step->new_inode(i);
		assert(n>=old_n_nodes&&n<0x1000000);
		if(n>=n_nodes)n_nodes=n+1;
	    };
	    for(int i=0;i<step->n_new_forks;++i){
		assert(step->old_ifork(i)>=0&&step->old_ifork(i)<old_n_forks);
		int& n=step->new_ifork(i);
		assert(n>=old_n_forks&&n<0x1000000);
		if(n>=n_forks)n_forks=n+1;
	    };
	    break;
	  }
	case AggregatorHistoryStep::typeDelAntigoal:{
	    uint32_t inode;
	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    ParseSpace(p1,end);
	    if(inode>=n_nodes)return assert(false);
	    AggregatorHistoryLink* link=AggregatorHistoryLink::Create(inode,p1,end);
	    if(!link)return assert(false);
	    if(!AddStep_DelAntigoal(link))return assert(false);
	    break;
	  }
	case AggregatorHistoryStep::typeDelPredicate:{
	    uint32_t inode;
	    Var* params[max_func_params];
	    Func* func;

	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    if(inode>=0x1000000)return assert(false);
	    if(n_nodes<=inode)return assert(false);
	    ParseSpace(p1,end);
	    if(!ParsePredicate(p1,end,func,params,max_func_params))return assert(false);
	    if(!AddStep_DelPredicate(inode,func,params))return assert(false);

	    break;
	  }
	case AggregatorHistoryStep::typeDelTree:{
	    int inode=-1,ifork=-1;
	    uint32_t n;
	    if(ParseString(p1,end,"node=")){
		if(!Parse_uint32_Base10(p1,end,&n))return assert(false);
		inode=n;
		if(inode<0||inode>=n_nodes)return assert(false);
	    }else{
		if(!ParseString(p1,end,"fork="))return assert(false);
		if(!Parse_uint32_Base10(p1,end,&n))return assert(false);
		ifork=n;
		if(ifork<0||ifork>=n_forks)return assert(false);
	    };
	    if(!AddStep_DelTree(inode,ifork))return assert(false);
	    break;
	  }
	case AggregatorHistoryStep::typeFork:{
	    uint32_t inode,infork;

	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"infork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&infork))return assert(false);
	    ParseSpace(p1,end);
	    const char *p_name=0, *end_name=0;
	    if(ParseString(p1,end,"port=")){
		p_name=p1;
		if(!ParseName(p1,end))return assert(false);
		end_name=p1;
		ParseSpace(p1,end);
	    };

	    IndexFork* fork=base->GetForkById(infork);
	    if(!fork)return assert(false);
	    IndexPort* port=0;
	    if(p_name){
		port=base->FindPort(p_name,end_name);
		if(!port||port->owner!=fork)return assert(false);
	    };

	    int single_ibranch=-1;

	    if(ParseString(p1,end,"branch=")){
		uint32_t n;
		if(!Parse_uint32_Base10(p1,end,&n))return assert(false);
		if(n>=fork->n_branches)return assert(false);
		single_ibranch=n;
	    };

	    AggregatorHistoryStep_Fork* step=AggregatorHistoryStep_Fork::Create(fork,single_ibranch);
	    assert(step);
	    step->port=port;
	    step->inode=inode;
	    if(n_nodes<=step->inode)return assert(false);

	    if(single_ibranch==-1){
		if(!ParseString(p1,end,"new_fork="))return assert(false);
		uint32_t n;
		if(!Parse_uint32_Base10(p1,end,&n))return assert(false);
		step->new_ifork=n;
		if(step->new_ifork>=0x1000000)return assert(false);
		if(n_forks<=step->new_ifork)n_forks=step->new_ifork+1;
		ParseSpace(p1,end);
		if(!ParseString(p1,end,"new_nodes="))return assert(false);
		if(!LoadSizedVarmap(p1,end,fork->n_branches,step->new_inodes))return assert(false);
		for(int i=0;i<fork->n_branches;++i){
		    if(step->new_inodes[i]<0||step->new_inodes[i]==step->inode)return assert(false);
		    for(int j=0;j<i;++j)if(step->new_inodes[i]==step->new_inodes[j])return assert(false);
		    if(step->new_ifork>=0x1000000)return assert(false);
		    if(n_nodes<=step->new_inodes[i])n_nodes=step->new_inodes[i]+1;
		};
	    };
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"com_vars="))return assert(false);
	    if(!ParseSizedVarmap(p1,end,fork->com_n_vars,step->com_vars()))return assert(false);

	    step->id=GetListSize(&steps);
	    InitItem(&step->from_history,&steps);

	    if(port)UsePort(port);
	    else UseFork(fork);

	    break;
	  }
	case AggregatorHistoryStep::typeInconsistency:{
	    uint32_t inode,infork;
	    int ibranches[2];

	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"infork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&infork))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"branches="))return assert(false);
	    if(!LoadSizedVarmap(p1,end,2,ibranches))return assert(false);
	    ParseSpace(p1,end);

	    IndexFork* fork=base->GetForkById(infork);
	    if(!fork)return assert(false);

	    AggregatorHistoryStep_Inconsistency* step=AddStep_Inconsistency(inode,fork,ibranches[0],ibranches[1]);
	    if(!step)return assert(false);

	    if(ParseString(p1,end,"goal_only=")){//obsolete
		bool goal_only[3];
		if(!LoadSizedVarmap(p1,end,3,goal_only))return assert(false);
		ParseSpace(p1,end);
	    };
	    if(!ParseString(p1,end,"ind_vars="))return assert(false);
	    if(!ParseSizedVarmap(p1,end,fork->src->n_vars(),step->ind_vars))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"dst_vars={"))return assert(false);
	    if(!ParseSizedVarmap(p1,end,fork->branches[step->ibranches[0]].dst_n_vars,step->dst_vars[0]))return assert(false);
	    if(!ParseString(p1,end,","))return assert(false);
	    if(!ParseSizedVarmap(p1,end,fork->branches[step->ibranches[1]].dst_n_vars,step->dst_vars[1]))return assert(false);
	    if(!ParseString(p1,end,"}"))return assert(false);

	    break;
	  }
	case AggregatorHistoryStep::typeInheritAntigoal:{
	    uint32_t inode,chi_inode;
	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"acceptor="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&chi_inode))return assert(false);
	    ParseSpace(p1,end);
	    if(inode>=n_nodes)return assert(false);
	    if(chi_inode>=n_nodes||chi_inode==inode)return assert(false);
	    AggregatorHistoryLink* link=AggregatorHistoryLink::Create(inode,p1,end);
	    if(!link)return assert(false);
	    if(!AddStep_InheritAntigoal(link,chi_inode))return assert(false);
	    break;
	  }
	case AggregatorHistoryStep::typeMoveNode:{
	    uint32_t sel_node,tar_fork;
	    if(!ParseString(p1,end,"sel_node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&sel_node))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"tar_fork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&tar_fork))return assert(false);
	    if(n_nodes<=sel_node||n_forks<=tar_fork)return assert(false);
	    if(!AddStep_MoveNode(sel_node,tar_fork))return assert(false);
	    break;
	  }
	case AggregatorHistoryStep::typeRename:{
	    uint32_t inode,n;
	    if(!ParseString(p1,end,"node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&inode))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"old="))return assert(false);
	    const char* p0=p1;
	    if(!ParseName(p1,end)&&!Parse_uint32_Base10(p1,end,&n))return assert(false);
	    Var* old_var=GetVar(p0,p1);
	    ParseSpace(p1,end);
	    Var* new_var=0;
	    bool alias=false;
	    if(!ParseString(p1,end,"unref")){
		if(!ParseString(p1,end,"new="))return assert(false);
		p0=p1;
		if(!ParseName(p1,end)&&!Parse_uint32_Base10(p1,end,&n))return assert(false);
		new_var=GetVar(p0,p1);
		alias=ParseSpace(p1,end)&&ParseString(p1,end,"alias");
	    };
	    if(!AddStep_Rename(inode,old_var,new_var,alias))return assert(false);
	    ReleaseVar(old_var);
	    if(new_var)ReleaseVar(new_var);
	    break;
	  }
	case AggregatorHistoryStep::typeReturn:{
	    Var* vars[max_pattern_vars];
	    int inodes[max_n_branches];
	    int n_vars=max_pattern_vars;
	    int n_branches=max_n_branches;
	    if(!ParseString(p1,end,"vars="))return assert(false);
	    if(!ParseVarmap(p1,end,n_vars,vars,1))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"nodes="))return assert(false);
	    if(!LoadVarmap(p1,end,n_branches,inodes))return assert(false);
	    if(!AddStep_Return(n_vars,vars,n_branches,inodes))return assert(false);
	    for(int i=0;i<n_vars;++i)ReleaseVar(vars[i]);
	    break;
	  }
/*
	case AggregatorHistoryStep::typeSrcLine:{
	    Var* params[max_func_params];
	    Func* func;
	    int eq_size=max_func_params;
	    int n_params;
	    if(ParsePredicate(p1,end,func,params,max_func_params)){
		n_params=func->n_params();
	    }else if(ParseEquation(p1,end,eq_size,params)){
		func=0;
		n_params=eq_size;
	    }else{
		return assert(false);
	    };
	    if(!AddStep_SrcLine(func,n_params,params))return assert(false);
	    for(int i=0;i<n_params;++i)ReleaseVar(params[i]);
	    break;
	  }
*/
	case AggregatorHistoryStep::typeSrcUpgrade:{
	    AggregatorHistoryLink* link=AggregatorHistoryLink::Create(-1,p1,end);
	    if(!link)return assert(false);

	    AggregatorHistoryStep_SrcUpgrade* step=(AggregatorHistoryStep_SrcUpgrade*)malloc(sizeof(AggregatorHistoryStep_SrcUpgrade));
	    assert(step);
	    step->type=AggregatorHistoryStep::typeSrcUpgrade;
	    step->link=link;

	    step->id=GetListSize(&steps);
	    InitItem(&step->from_history,&steps);

	    break;
	  }
	case AggregatorHistoryStep::typeSwapForks:{
	    uint32_t sel_fork,tar_fork;
	    if(!ParseString(p1,end,"sel_fork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&sel_fork))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"tar_fork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&tar_fork))return assert(false);
	    if(n_forks<=sel_fork||n_forks<=tar_fork)return assert(false);
	    if(!AddStep_SwapForks(sel_fork,tar_fork))return assert(false);
	    break;
	  }
	case AggregatorHistoryStep::typeUniteNodes:{
	    uint32_t sel_node,tar_node,new_node,new_fork;
	    if(!ParseString(p1,end,"sel_node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&sel_node))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"tar_node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&tar_node))return assert(false);
	    if(n_nodes<=sel_node||n_nodes<=tar_node)return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"new_node="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&new_node))return assert(false);
	    ParseSpace(p1,end);
	    if(!ParseString(p1,end,"new_fork="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&new_fork))return assert(false);
	    AggregatorHistoryStep_UniteNodes* step=(AggregatorHistoryStep_UniteNodes*)malloc(sizeof(AggregatorHistoryStep_UniteNodes));
	    assert(step);
	    step->type=AggregatorHistoryStep::typeUniteNodes;
	    step->sel_inode=sel_node;
	    step->tar_inode=tar_node;
	    step->new_inode=new_node;
	    step->new_ifork=new_fork;
	    if(step->new_inode>=0x1000000||step->new_ifork>=0x1000000)return assert(false);
	    if(n_nodes<=step->new_inode)n_nodes=step->new_inode+1;
	    if(n_forks<=step->new_ifork)n_forks=step->new_ifork+1;
	    step->id=GetListSize(&steps);
	    InitItem(&step->from_history,&steps);
	    break;
	  }
	default:
	    assert(!"Not implemented yet");
	};
	ParseSpace(p1,end);
	if(!ParseString(p1,end,">"))return assert(false);
    };
    p=p1;
    istep=0;
    return true;
}
