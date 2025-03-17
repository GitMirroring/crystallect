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
#include "aggregator.h"
#include "AggregatorHistory.h"
#include "input.h"
#include "parsing.h"
#include "utils.h"

bool AggregatorNode::CanApplyPort(const int* indpat_varmap,IndexPort* port)
{
    assert(port);
    const int ind_n_vars=port->owner->src->n_vars();
    int allow_defunct_varset=(1<<ind_n_vars)-1;
    int allow_virtual_varset=(1<<ind_n_vars)-1;
    for(int ibranch=0;ibranch<port->owner->n_branches;++ibranch){
	allow_defunct_varset&=port->del_defunct_varsets()[ibranch];
	allow_virtual_varset&=port->abstract_varsets()[ibranch];
    };

    for(int ind_var=0;ind_var<ind_n_vars;++ind_var){
	int pat_var=indpat_varmap[ind_var];
	assert(pat_var>=0&&pat_var<pat_n_vars());
	AggregatorVarUpstage upstage=pat_vars[pat_var].upstage;
	if(!upstage.defined()){
	    if(0==(allow_virtual_varset&(1<<ind_var))){
		if(0==(allow_defunct_varset&(1<<ind_var))||!upstage.deletable()){
//LOG("allow_defunct_varset=%d upstage.deletable()=%d",allow_defunct_varset,upstage.deletable())ENDL
//LOG("abstracting ind_var=%d pat_var=%d nam_var=%d upstage=%d",ind_var,pat_var,pat_vars[pat_var].nam_var,upstage.stage)ENDL
		    return false;
		};
	    };
	};
    };
    return true;
}

bool AggregatorNode::CanApplyPort(const int* indpat_varmap,IndexFork* fork)
{
    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
	IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
	if(CanApplyPort(indpat_varmap,port))return true;
    };
    return false;
}

bool Aggregator::TestAntigoal(AggregatorAntigoal* anti,AggregatorHistoryLink* link)
{
    assert(link->inode==anti->node->id);

    int srcnam_varmap[link->com_n_vars];
    for(int src_var=0;src_var<link->com_n_vars;++src_var){
	Var* var=link->vars()[src_var];
	assert(var);
	int nam_var=namer.FindVar(var);
	if(nam_var<0||nam_var>=n_vars())return false;
	srcnam_varmap[src_var]=nam_var;
    };

    int lindst_varmap[link->dst_n_vars];for(int i=0;i<link->dst_n_vars;++i)lindst_varmap[i]=-1;

    for(int src_var=0;src_var<link->com_n_vars;++src_var){
	int nam_var=srcnam_varmap[src_var];
	int lin_var=link->srcdst_varmap[src_var];
	assert(lin_var>=0&&lin_var<link->dst_n_vars);
	int dst_var=anti->namdst_varmap[nam_var];
	if(dst_var<0)return false;
	assert(dst_var<anti->dst_n_vars);
	if(lindst_varmap[lin_var]==-1)lindst_varmap[lin_var]=dst_var;
	else if(lindst_varmap[lin_var]!=dst_var)return false;
    };
    bool compatible=true;
    if(link->dst)for(int lin_itab=0;lin_itab<link->dst->n_tabs&&compatible;++lin_itab){
	Pattern2Table* lin_tab=&link->dst->tabs[lin_itab];
	const int n_cols=lin_tab->n_cols;
	compatible=false;
	if(anti->dst)for(int dst_itab=0;dst_itab<anti->dst->n_tabs&&!compatible;++dst_itab){
	    Pattern2Table* dst_tab=&anti->dst->tabs[dst_itab];
	    if(dst_tab->func!=lin_tab->func)continue;
	    compatible=true;
	    for(int lin_irow=0;lin_irow<lin_tab->n_rows&&compatible;++lin_irow){
		compatible=false;
		for(int dst_irow=0;dst_irow<dst_tab->n_rows&&!compatible;++dst_irow){
		    compatible=true;
		    for(int col=0;col<n_cols&&compatible;++col){
			int lin_var=lin_tab->rows[lin_irow*n_cols+col];
			int dst_var=dst_tab->rows[dst_irow*n_cols+col];
			compatible=(dst_var==lindst_varmap[lin_var]);
		    };
		};
	    };
	};
    };
    return compatible;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_Assume* step)
{
    AggregatorHistoryLink* link=step->link;
    AggregatorNode* node=GetNodeById(link->inode);
    if(!node){LOG()return false;}
    if(GetForkById(step->new_ifork)){LOG()return false;}
    for(int ibranch=0;ibranch<2;++ibranch){
	if(GetNodeById(step->new_inodes[ibranch])){LOG()return false;}
    };

    assert(link->n_vars>=0&&link->n_vars<=max_pattern_vars);
    int comdst_varmap[link->com_n_vars];//+node->pat_n_vars()];
    int comnam_varmap[link->com_n_vars];//+node->pat_n_vars()];
    int newcom_varmap[link->com_n_vars];
    Var* new_vars[link->com_n_vars];
    int new_n_vars=0;
    for(int com_var=0;com_var<link->com_n_vars;++com_var){
	int pat_var=-1;
	int dst_var=link->srcdst_varmap[com_var];
	comdst_varmap[com_var]=dst_var;
	if(dst_var>=0){
	    assert(dst_var<link->dst_n_vars);
	}else{
	    comnam_varmap[com_var]=-1;
	    continue;
	};
	Var* var=link->vars()[com_var];
	assert(var);
	for(int i=0;i<com_var;++i)assert(link->vars()[i]!=var);
	int nam_var=namer.FindVar(var);
	if(nam_var<0||nam_var>=n_vars()){
	    nam_var=-1;
	    int new_var=new_n_vars++;
	    new_vars[new_var]=var;
	    newcom_varmap[new_var]=com_var;
	};
	comnam_varmap[com_var]=nam_var;
    };

    for(int i=0;i<new_n_vars;++i){
	int nam_var=namer.AddVar(new_vars[i]);
	int com_var=newcom_varmap[i];
	comnam_varmap[com_var]=nam_var;
//	namer.vars[nam_var].unassigned=true;
    };

    UpdateNames(true);

    for(int i=0;i<new_n_vars;++i){
	int com_var=newcom_varmap[i];
	int nam_var=comnam_varmap[com_var];
	assert(!nambirth[nam_var]);
	nambirth[nam_var]=node;
    };

    AggregatorNode* brans[2];
    AggregatorFork* fork=CreateMinimalFork(node,2,brans);
    assert(fork);
    fork->id=step->new_ifork;
    for(int ibranch=0;ibranch<2;++ibranch){
	AggregatorNode* bran=brans[ibranch];
	bran->id=step->new_inodes[ibranch];
    };

    UpgradeNodeMerging(brans[0],link->com_n_vars,comnam_varmap,link->dst_n_vars,link->srcdst_varmap,link->dst);

    AddAntigoal(brans[1],link->com_n_vars,comnam_varmap,link->dst_n_vars,link->srcdst_varmap,link->dst);

    SelectNode(node);
    selected_fork=fork;

    return true;
}


bool Aggregator::ApplyStep0(AggregatorHistoryStep_CloneFork* step)
{
    AggregatorFork* sel_fork=GetForkById(step->sel_ifork);
    AggregatorNode* tar_node=GetNodeById(step->tar_inode);
    if(!sel_fork||!tar_node||!IsTargetable(tar_node,sel_fork))return false;

    if(!tar_node->port){
	assert(sel_fork->abstract());
    };

    for(int i=0;i<step->n_new_nodes;++i){
	if(!GetNodeById(step->old_inode(i)))return false;
	if(GetNodeById(step->new_inode(i)))return false;
    };
    for(int i=0;i<step->n_new_forks;++i){
	if(!GetForkById(step->old_ifork(i)))return false;
	if(GetForkById(step->new_ifork(i)))return false;
    };
    //may wanna check for the proper ancestry and so on

    AggregatorFork* new_fork=CloneForkToDescendantOfParent(sel_fork,tar_node,
    [&](AggregatorNode* old_node,AggregatorNode* new_node){
	assert(new_node->id==-1&&old_node->id>=0);
	int inode=-1;
	for(int i=0;i<step->n_new_nodes;++i){
	    if(step->old_inode(i)==old_node->id){inode=i;break;};
	};
	assert(inode>=0);
	new_node->id=step->new_inode(inode);
    },[&](AggregatorFork* old_fork,AggregatorFork* new_fork){
	assert(new_fork->id==-1&&old_fork->id>=0);
	int ifork=-1;
	for(int i=0;i<step->n_new_nodes;++i){
	    if(step->old_ifork(i)==old_fork->id){ifork=i;break;};
	};
	assert(ifork>=0);
	new_fork->id=step->new_ifork(ifork);
    });

    SelectNode(tar_node);
    selected_fork=new_fork;

    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_DelAntigoal* step)
{
    AggregatorHistoryLink* link=step->link;
    assert(link);
    AggregatorNode* node=GetNodeById(link->inode);
    if(!node){LOG()return false;}

    bool updated=false;
    for(Item* item=node->antis.next;item!=&node->antis;){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	item=item->next;

	if(TestAntigoal(anti,link)){
	    anti->Delete();
	    updated=true;
	};
    };

    if(selected_node!=node)SelectNode(node);

    return updated;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_DelPredicate* step)
{
    AggregatorNode* node=GetNodeById(step->inode);
    if(!node||!node->parent){
	LOG("node=%p",node)ENDL
	return false;
    };
    if(!node->pat){LOG()return false;}
    const int n_params=step->func->n_params();
    int pat_params[n_params];
    for(int iparam=0;iparam<n_params;++iparam){
	int nam_var=namer.FindVar(step->params[iparam]);
	if(nam_var<0||nam_var>=namer.n_used_vars){
	    LOG()
	    return false;
	};
	pat_params[iparam]=node->nampat_varmap[nam_var];
    };


    int fact_itab=-1;
    int fact_irow=-1;
    Pattern2Table* fact_tab=0;
    for(int i=0;i<node->pat->n_tabs;++i){
	if(node->pat->tabs[i].func==step->func){
	    fact_itab=i;
	    fact_tab=&node->pat->tabs[fact_itab];
	};
    };
    if(fact_itab<0){
	LOG()
	return false;
    };
    for(int i=0;i<fact_tab->n_rows&&fact_irow<0;++i){
	bool compatible=true;
	for(int col=0;col<n_params&&compatible;++col)compatible=(fact_tab->rows[i*n_params+col]==pat_params[col]);
	if(compatible)fact_irow=i;
    };
    if(fact_irow<0){
	LOG()
	return false;
    };

    if(node->parent&&node->parent->pat){
	for(int itab=0;itab<node->parent->pat->n_tabs;++itab){
	    Pattern2Table* parf_tab=&node->parent->pat->tabs[itab];
	    if(parf_tab->func!=step->func)continue;
	    for(int irow=0;irow<parf_tab->n_rows;++irow){
		bool compatible=true;
		for(int col=0;col<n_params&&compatible;++col){
		    int par_var=parf_tab->rows[irow*n_params+col];
		    assert(par_var>=0&&par_var<node->parent->pat_n_vars());
		    int pat_var=node->parpat_varmap[par_var];
		    compatible=(pat_var==pat_params[col]);
		};
		if(compatible){
		    LOG("Predicate present in parent fact");ENDL
		    return false;
		};
	    };
	};
    };

    RemovePredicate1(node,fact_itab,fact_irow);

    if(selected_node!=node)SelectNode(node);
    ReleaseUnusedVars();

    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_DelTree* step)
{
    if(step->inode>=0){
	AggregatorNode* node=GetNodeById(step->inode);
	if(!node){
	    LOG()
	    return false;
	};
	if(!node->inconsistent){
	    LOG()
	    return false;
	};

	AggregatorFork* fork=node->parent_fork;
	selected_node=0;
	selected_fork=0;
	selected_line=-1;

	if(node==dst){
	    assert(dst!=src);
	    assert(!"Not implemented");//Not sure what to do about this case
	    DeleteTree(dst);
	    dst=CreateChild(src,src->pat,GetIdentityVarmap());
	    selected_node=dst;
	}else{
	    assert(node!=src);
	    assert(fork);

	    FreeItem(&node->from_parent_fork);
	    node->parent_fork=0;
	    DeleteTree(node);
	    if(fork->branches.Empty()){
		selected_node=fork->parent;
		fork->Delete();
	    }else if(fork->branches.next==fork->branches.prev){
		node=MergeSingleBranchIntoParent(fork);
		if(node->parent_fork)GatherCommons(node->parent_fork);
		selected_node=node;
	    }else{
		selected_fork=fork;
		selected_node=fork->parent;
		GatherCommons(fork);
	    };
	};
    }else{
	AggregatorFork* fork=GetForkById(step->ifork);
	if(!fork){
	    LOG()
	    return false;
	};
	AggregatorNode* pnode=fork->parent;
	while(!fork->branches.Empty()){
	    AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,fork->branches.next);
	    DeleteTree(bran);
	};
	fork->Delete();
	SelectNode(pnode);
    };
    ReleaseUnusedVars();
    return true;
}

AggregatorFork* Aggregator::CreateMinimalFork(AggregatorNode* node,int n_branches,AggregatorNode** ret_brans)
{
    AggregatorFork* agfork=CreateAggregatorFork(node);
    for(int ibranch=0;ibranch<n_branches;++ibranch){
	AggregatorNode* bran=CreateChild(node,node->pat,GetIdentityVarmap());
	ret_brans[ibranch]=bran;
	bran->parent_fork=agfork;
	InitItem(&bran->from_parent_fork,&agfork->branches);
    };
    return agfork;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_Fork* step)
{
    const int n_branches=step->fork->n_branches;
    AggregatorNode* node=GetNodeById(step->inode);

    if(!node){LOG()return false;}
    if(step->port&&!node->port){LOG()return false;}
    if(step->single_ibranch<0){
	if(GetForkById(step->new_ifork)){
	    LOG()
	    return false;
	};
	for(int i=0;i<step->fork->n_branches;++i){
	    if(GetNodeById(step->new_inodes[i])){
		LOG()
		return false;
	    };
	};
    };

    const int ind_n_vars=step->fork->src->n_vars();
    const int com_n_vars=step->fork->com_n_vars;
    int compat_varmap[com_n_vars];
    int comnam_varmap[com_n_vars];

    for(int ind_var=0;ind_var<ind_n_vars;++ind_var){
	Var* var=step->com_vars()[ind_var];
	assert(var);
	int nam_var=namer.FindVar(var);
	if(nam_var<0||nam_var>=n_vars()){
	    LOG()
	    return false;
	};
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var<0){
	    LOG()
	    return false;
	};
	comnam_varmap[ind_var]=nam_var;
	compat_varmap[ind_var]=pat_var;
    };
    for(int com_var=ind_n_vars;com_var<com_n_vars;++com_var){
	compat_varmap[com_var]=-1;
	Var* var=step->com_vars()[com_var];
	assert(var);
	for(int i=0;i<com_var;++i)if(var==step->com_vars()[i]){
	    LOG();
	    return false;
	};
	int nam_var=namer.FindVar(var);
	if(nam_var>=0&&nam_var<n_vars()){
	    LOG("Var already in use (nam_var=%d): %s",nam_var,var->name)ENDL
	    return false;
	};
	if(nam_var>=n_vars())namer.DeleteVar(nam_var);
    };

    if(step->fork->src->pattern&&step->fork->src->pattern->ListPredicates([&](Func* func,const int* ind_params){
	const int n_params=func->n_params();
	int pat_params[n_params];
	for(int i=0;i<n_params;++i)pat_params[i]=compat_varmap[ind_params[i]];
	return !node->pat||!node->pat->FindPredicate(func,pat_params);
    })){
	LOG()
	return false;
    }

    if(step->port&&!node->CanApplyPort(compat_varmap,step->port)){
	LOG()return false;
    };

    for(int com_var=ind_n_vars;com_var<com_n_vars;++com_var){
	Var* var=step->com_vars()[com_var];
	assert(var);
	int nam_var=namer.AddVar(var);
	assert(nam_var>=0&&nam_var<namer.n_used_vars);
	nambirth[nam_var]=0;
	comnam_varmap[com_var]=nam_var;
    };
    UpdateNames(true);
    Index2* index=step->fork->src;
    IndexFork* fork=step->fork;

    bool abstract=!step->port;


    int branchset=(step->single_ibranch<0?(1<<n_branches)-1:1<<step->single_ibranch);


    AggregatorFork* agfork=0;
    AggregatorNode* brans[n_branches];

    AggregatorVarStage abs_stage,def_stage,del_stage;
    abs_stage.InitFree();
    def_stage.InitDefined(step->id);
    del_stage.InitDeleted(step->id);

    int midnam_varmap[fork->mid_n_vars];
    for(int i=0;i<fork->mid_n_vars;++i){
	midnam_varmap[i]=-1;
    };

    for(int com_var=0;com_var<com_n_vars;++com_var){
	int mid_var=fork->srcmid()[com_var];
	assert(mid_var>=0&&mid_var<fork->mid_n_vars);
	int nam_var=comnam_varmap[com_var];
	int& res_nam=midnam_varmap[mid_var];
	if(CompareNamPriorities(nam_var,res_nam)>0)res_nam=nam_var;
	if(com_var<ind_n_vars){
	    assert(nambirth[nam_var]);
	}else{
	    assert(!nambirth[nam_var]);
	    nambirth[nam_var]=node;
	};
    };
    UpgradeNodeMerging(node,
		       com_n_vars,comnam_varmap,fork->mid_n_vars,fork->srcmid(),fork->mid_pat,
		       nullptr,[&](int i){return midnam_varmap[i];},[&](int i){return abs_stage;});
    AggregatorPortFork* port_step=0;
    if(!abstract){
	port_step=CreatePortFork(node->port,step->port,branchset);
	assert(port_step);

	for(int com_var=0;com_var<com_n_vars;++com_var){
	    int nam_var=comnam_varmap[com_var];
	    assert(nam_var>=0&&nam_var<n_vars());
	    int pat_var=node->nampat_varmap[nam_var];
	    if(pat_var>=0){
		assert(pat_var<node->pat_n_vars());
//AggregatorNodeVar* anv=&node->pat_vars[pat_var];
		AggregatorPortNodeVar* pnv=node->pat_vars[pat_var].port_var;
		assert(pnv);
//LOG("com_var=%d, pnv->definer.var=%s",com_var,pnv->definer.var&&pnv->definer.var->nam_var>=0?namer.vars[pnv->definer.var->nam_var].var->name:0)ENDL
		if(step->port->uses_var(com_var)){
//LOG("com_var=%d anv->nam_var=%d %s anv->stage.stage=%d",com_var,anv->nam_var,namer.vars[anv->nam_var].var->name,anv->stage.stage)ENDL
		    port_step->com_vars()[com_var].Init(pnv);
		};
	    }else{
		assert(step->single_ibranch<0);
	    };
	};
    };

    if(step->single_ibranch<0){
	agfork=CreateMinimalFork(node,n_branches,brans);
	agfork->id=step->new_ifork;
	for(int ibranch=0;ibranch<n_branches;++ibranch){
	    AggregatorNode* bran=brans[ibranch];
	    bran->id=step->new_inodes[ibranch];

	    if(port_step){
//		SetNodePort(bran,CreatePort());
		CreatePortFromParent(bran);

		AggregatorPortFork::Branch* port_bran=&port_step->branches[ibranch];
		port_bran->dst=bran->port;
		InitItem(&port_bran->from_dst,&bran->port->forks_as_dst);
	    };
	};
    }else{
	for(int i=0;i<n_branches;++i)brans[i]=(step->single_ibranch==i?node:0);
	if(port_step){
	    AggregatorPortFork::Branch* port_bran=&port_step->branches[step->single_ibranch];
	    port_bran->dst=node->port;
	    InitItem(&port_bran->from_dst,&node->port->forks_as_dst);
	};
    };
    for(int ibranch=0;ibranch<n_branches;++ibranch){
	AggregatorNode* bran=brans[ibranch];
	if(!bran)continue;
	AggregatorPortFork::Branch* port_bran=(port_step?&port_step->branches[ibranch]:0);

	int dst_n_vars=fork->branches[ibranch].dst_n_vars;
	int dstnam_varmap[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstnam_varmap[i]=-1;
	bool dstuse[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstuse[i]=false;

	for(int com_var=0;com_var<com_n_vars;++com_var){
	    int dst_var=fork->srcdst(ibranch)[com_var];
	    int nam_var=comnam_varmap[com_var];
	    if(dst_var>=0){
		if(!nambirth[nam_var])nambirth[nam_var]=bran;
		dstnam_varmap[dst_var]=nam_var;
	    };
	};

	AggregatorVarStage dst_stages[dst_n_vars];
	for(int i=0;i<dst_n_vars;++i)dst_stages[i].InitFree();
	if(!abstract){
	    for(int src_var=0;src_var<fork->com_n_vars;++src_var){
		if(0==((step->port->abstract_varsets()[ibranch])&(1<<src_var))){
		    int dst_var=fork->srcdst(ibranch)[src_var];
		    dstuse[dst_var]=true;
		    if(dst_var>=0){
			dst_stages[dst_var]=def_stage;
		    };
		};
	    };
	    for(int src_var=0;src_var<fork->com_n_vars;++src_var){
		if((step->port->del_defined_varsets[ibranch])&(1<<src_var)){
		    int dst_var=fork->srcdst(ibranch)[src_var];
		    if(dst_var>=0){
			dst_stages[dst_var]=del_stage;
		    };
		};
	    };
	};

	UpgradeNodeMerging(bran,
			   fork->mid_n_vars,midnam_varmap,dst_n_vars,fork->middst(ibranch),fork->branches[ibranch].dst->pattern,
			   nullptr,nullptr,[&](int i){return dst_stages[i];});

	if(port_bran){
	    assert(bran->port);
	    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
		int nam_var=dstnam_varmap[dst_var];
		int pat_var=bran->nampat_varmap[nam_var];
		assert(pat_var>=0&&pat_var<bran->pat_n_vars());
//		AggregatorNodeVar* anv=&bran->pat_vars[pat_var];
		AggregatorPortNodeVar* port_node_var=bran->pat_vars[pat_var].port_var;
		assert(port_node_var);
		if(dstuse[dst_var]){
//LOG("ibranch=%d dst_var=%d anv->nam_var=%d %s anv->stage.stage=%d",ibranch,dst_var,anv->nam_var,namer.vars[anv->nam_var].var->name,anv->stage.stage)ENDL
		    port_bran->dst_vars[dst_var].Init(port_node_var);
		};
	    };
	};
    };
    if(agfork)GatherCommons(agfork);
    else if(node->parent_fork)GatherCommons(node->parent_fork);

    ReleaseUnusedVars();

    SelectNode(node);
    if(agfork)selected_fork=agfork;

    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_Inconsistency* step)
{
    AggregatorNode* node=GetNodeById(step->inode);
    if(!node){
	LOG()
	return false;
    };
    if(node->inconsistent){
	LOG()
	return false;
    };
    const int ind_n_vars=step->fork->src->n_vars();
    int indpat_varmap[ind_n_vars];
    int _dstpat_varmap[2][step->fork->com_n_vars];
    int* dstpat_varmap[2]={_dstpat_varmap[0],_dstpat_varmap[1]};

    for(int ind_var=0;ind_var<ind_n_vars;++ind_var){
	Var* var=step->ind_vars[ind_var];
	assert(var);
	int nam_var=namer.FindVar(var);
	if(nam_var<0||nam_var>=n_vars()){LOG()return false;}
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var<0||pat_var>=node->pat_n_vars()){LOG()return false;}
	indpat_varmap[ind_var]=pat_var;
    };

    bool match=true;
    if(step->fork->src->pattern)step->fork->src->pattern->ListPredicates([&](Func* func,const int* ind_params){
	int params[func->n_params()];
	for(int i=0;i<func->n_params();++i){
	    params[i]=indpat_varmap[ind_params[i]];
	};
	if(!node->pat||!node->pat->FindPredicate(func,params)){
	    match=false;
	    return true;
	}else{
	    return false;
	};
    });
    if(!match){
	LOG()
	return false;
    };
    for(int side=0;side<2;++side){
	int ibranch=step->ibranches[side];
	for(int ind_var=0;ind_var<ind_n_vars;++ind_var){
	    int dst_var=step->fork->srcdst(ibranch)[ind_var];
	    if(step->ind_vars[ind_var]!=step->dst_vars[side][dst_var]){
		LOG()
		return false;
	    };
	};
	IndexBranch* bran=&step->fork->branches[ibranch];

	for(int dst_var=0;dst_var<bran->dst_n_vars;++dst_var){
	    Var* var=step->dst_vars[side][dst_var];
	    assert(var);
	    int nam_var=namer.FindVar(var);
	    if(nam_var<0||nam_var>=n_vars()){LOG("var=%s,nam_var=%d",var->name,nam_var)ENDL;return false;}
	    int pat_var=node->nampat_varmap[nam_var];
	    if(pat_var<0||pat_var>=node->pat_n_vars()){LOG("pat_var=%d",pat_var)ENDL;return false;}
	    dstpat_varmap[side][dst_var]=pat_var;
	};

	if(bran->dst->pattern)bran->dst->pattern->ListPredicates([&](Func* func,const int* dst_params){
	    int params[bran->dst_n_vars];
	    for(int i=0;i<bran->dst_n_vars;++i)params[i]=dstpat_varmap[side][dst_params[i]];
	    if(!node->pat||!node->pat->FindPredicate(func,params)){
		match=false;
		return true;
	    }else{
		return false;
	    };
	});
	if(!match){
	    LOG()
	    return false;
	};
    };

    SpreadInconsistency(node,false);
    SelectNode(node);

    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_InheritAntigoal* step)
{
    AggregatorHistoryLink* link=step->link;
    assert(link);
    AggregatorNode* par_node=GetNodeById(link->inode);
    if(!par_node){LOG()return false;}
    AggregatorNode* chi_node=GetNodeById(step->chi_inode);
    if(!chi_node){LOG()return false;}
    AggregatorNode* p;
    for(p=chi_node->parent;p&&p!=par_node;p=p->parent);
    if(!p)return false;

    int srcnam_varmap[link->com_n_vars];
    for(int src_var=0;src_var<link->com_n_vars;++src_var){
	int nam_var=namer.FindVar(link->vars()[src_var]);
	if(nam_var<0||nam_var>=n_vars()){LOG()return false;}
	srcnam_varmap[src_var]=nam_var;
    };

    SelectNode(par_node);

    bool updated=false;
    for(Item* item=par_node->antis.next;item!=&par_node->antis;item=item->next){
	AggregatorAntigoal* par_anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	if(TestAntigoal(par_anti,link)){
	    selected_anti=par_anti;
	    if(AddAntigoal(chi_node,par_anti))updated=true;
	};
    };

    return updated;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_MoveNode* step)
{
    AggregatorNode* sel_node=GetNodeById(step->sel_inode);
    AggregatorFork* tar_fork=GetForkById(step->tar_ifork);
    if(!IsTargetable(tar_fork,sel_node))return false;
    MoveNodeToAncestorFork(sel_node,tar_fork);
    SelectNode(sel_node);
    return true;
}

bool Aggregator::CanUnref(AggregatorNode* node,int nam_var)
{
    assert(nam_var>=0&&nam_var<n_vars());

    AggregatorNode* top_user=0;//to include ancestor antigoals
    for(AggregatorNode* p=node;p;p=p->parent){
	if(p->UsesNamVar(nam_var))top_user=p;
    };

    if(top_user){
	node=top_user;
    }else{
	AggregatorNode* p=node;
	while(p->level>nambirth[nam_var]->level)p=p->parent;
	if(p!=nambirth[nam_var])node=nambirth[nam_var];
    };
    if(node==src)return false;

    return !ListTree(node,[&](AggregatorNode* cnode){
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var<0)return false;
	bool has_aliases=false;
	for(int i=0;i<n_vars()&&!has_aliases;++i)has_aliases=(i!=nam_var&&node->nampat_varmap[i]==pat_var);
	if(!has_aliases)return true;

	for(Item* item=cnode->antis.next;item!=&cnode->antis;item=item->next){
	    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	    int dst_var=anti->namdst_varmap[nam_var];
	    if(dst_var>=0){
		has_aliases=false;
		for(int i=0;i<n_vars()&&!has_aliases;++i)has_aliases=(i!=nam_var&&anti->namdst_varmap[i]==dst_var);
		if(!has_aliases)return true;
	    };
	};
	return false;
    },nullptr,true);
}

void Aggregator::Unref(AggregatorNode* node,int nam_var)
{
    assert(nam_var>=0&&nam_var<n_vars());
    AggregatorPortVar* pv=namer.vars[nam_var].port_var;
    bool changed_priority=false;
    int pat_var=node->nampat_varmap[nam_var];
    if(pat_var>=0){
	assert(pat_var<node->pat_n_vars());
	if(node->pat_vars[pat_var].nam_var==nam_var){
	    node->pat_vars[pat_var].nam_var=-1;
	    changed_priority=true;
	};
	node->nampat_varmap[nam_var]=-1;
    };
    for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	anti->namdst_varmap[nam_var]=-1;
	InitDstVarmaps(anti);
    };
    if(changed_priority)UpdateNamPriorities(node);
}

void Aggregator::Rename(AggregatorNode* node,int old_nam,int new_nam)
{
    assert(old_nam>=0&&old_nam<n_vars());
    assert(new_nam>=0&&new_nam<n_vars());
    assert(old_nam!=new_nam);
    assert(node->nampat_varmap[new_nam]==-1);
    int pat_var=node->nampat_varmap[old_nam];

    if(pat_var>=0){
	assert(pat_var<node->pat_n_vars());
	node->nampat_varmap[new_nam]=pat_var;
	node->nampat_varmap[old_nam]=-1;
	int best_nam=new_nam;
	for(int i=0;i<n_vars();++i)if(node->nampat_varmap[i]==pat_var&&CompareNamPriorities(i,best_nam)>0)best_nam=i;
	node->pat_vars[pat_var].nam_var=best_nam;
    };

    for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	int& old_dst=anti->namdst_varmap[old_nam];
	int& new_dst=anti->namdst_varmap[new_nam];
	new_dst=old_dst;
	old_dst=-1;
	InitDstVarmaps(anti);
    };
}

void Aggregator::Alias(AggregatorNode* node,int old_nam,int new_nam)//Obsolete by UpgradeNodeMerging(2,{old_nam,new_nam},1,{0},0)?
{
    assert(old_nam>=0&&old_nam<n_vars());
    assert(new_nam>=0&&new_nam<n_vars());
    assert(old_nam!=new_nam);
    assert(node->nampat_varmap[new_nam]==-1);
    int pat_var=node->nampat_varmap[old_nam];

    if(pat_var>=0){
	assert(pat_var<node->pat_n_vars());
	node->nampat_varmap[new_nam]=pat_var;
	int best_nam=new_nam;
	for(int i=0;i<n_vars();++i)if(node->nampat_varmap[i]==pat_var&&CompareNamPriorities(i,best_nam)>0)best_nam=i;
	node->pat_vars[pat_var].nam_var=best_nam;
    };

    for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	int& old_dst=anti->namdst_varmap[old_nam];
	int& new_dst=anti->namdst_varmap[new_nam];
	assert(new_dst==-1);
	new_dst=old_dst;
	InitDstVarmaps(anti);
    };
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_Rename* step)
{
    AggregatorNode* node=GetNodeById(step->inode);
    assert(node);

    assert(step->old_var);
    int old_nam=namer.FindVar(step->old_var);
    if(old_nam<0||old_nam>=n_vars()){LOG()return false;}
    assert(nambirth[old_nam]);

    AggregatorNode* old_assigner=0;
    AggregatorNode* old_top_user=0;//to include ancestor antigoals
    for(AggregatorNode* p=node;p;p=p->parent){
	int pat_var=p->nampat_varmap[old_nam];
	if(pat_var>=0){
	    assert(pat_var<p->pat_n_vars());
	    if(p->pat_vars[pat_var].stage.stage!=0)old_assigner=p;
	    old_top_user=p;
	}else{
	    if(p->UsesNamVar(old_nam))old_top_user=p;
	};
    };

    if(old_top_user){
	if(!(step->new_var&&step->alias)){
	    node=old_top_user;
	};
    }else{
	AggregatorNode* p=node;
	while(p->level>nambirth[old_nam]->level)p=p->parent;
	if(p!=nambirth[old_nam])node=nambirth[old_nam];
    };


    if(!step->new_var){
	if(!CanUnref(node,old_nam)){LOG()return false;}
	if(node==nambirth[old_nam])namer.vars[old_nam].keep_soft=false;

	ListTree(node,[&](AggregatorNode* cnode){
	    Unref(cnode,old_nam);
	    return false;
	},nullptr,true);
	ReleaseUnusedVars();
	return true;
    };


    assert(step->old_var!=step->new_var);
    int new_nam=namer.FindVar(step->new_var);

    if(new_nam>=0&&new_nam<n_vars()){
	assert(nambirth[new_nam]);

	auto f=[&](AggregatorNode* cnode){
	    if(step->alias){
		int pat_var=cnode->nampat_varmap[new_nam];
		return pat_var>=0&&cnode->pat_vars[pat_var].stage.stage!=0;
	    }else{
		return cnode->UsesNamVar(new_nam);
	    };
	};

	if(ListTree(node,f,nullptr,true)){LOG()return false;}

//	if(TreeUsesNamVar(node,new_nam)){LOG()return false;}
	AggregatorFork* exclude_fork=0;
	for(AggregatorNode* pnode=node;pnode->parent_fork;pnode=pnode->parent){
	    if(f(pnode)){LOG()return false;}
	    for(Item* item=pnode->forks.next;item!=&pnode->forks;item=item->next){
		AggregatorFork* sibfork=GetAggregateByMember(AggregatorFork,from_parent,item);
		if(sibfork==exclude_fork)continue;
		if(ListTree(sibfork,f,nullptr)){LOG()return false;}
	    };
	    exclude_fork=pnode->parent_fork;
	};
	AggregatorNode* p_old=node;
	AggregatorNode* p_new=nambirth[new_nam];
	while(p_old!=p_new){
	    if(p_old->level>=p_new->level)p_old=p_old->parent;
	    if(p_new->level>p_old->level)p_new=p_new->parent;
	    assert(p_old&&p_new);
	};
	if(p_new!=nambirth[new_nam]){
	    nambirth[new_nam]=p_new;
	    ListTree(nambirth[new_nam],[&](AggregatorNode* cnode){
		UpdateNamPriorities(cnode);
		return false;
	    },nullptr,true);
	};
    }else{
	if(new_nam>=n_vars())namer.DeleteVar(new_nam);

	if(!step->alias&&node==nambirth[old_nam]){
	    ReleaseVar(namer.vars[old_nam].var);

	    namer.vars[old_nam].var=step->new_var->AddRef();
	    return true;
	};
	new_nam=namer.AddVar(step->new_var);
	namer.vars[new_nam].port_var=0;
	if(step->alias)namer.vars[new_nam].keep_soft=true;

	UpdateNames(true);
	assert(new_nam>=0&&new_nam<n_vars());
	assert(!nambirth[new_nam]);
	nambirth[new_nam]=node;
    };
    if(!step->alias){
	ListTree(node,[&](AggregatorNode* cnode){Rename(cnode,old_nam,new_nam);return false;},nullptr,true);
    }else{
	int srcnam[2]={old_nam,new_nam};
	int srcdst[2]={0,0};
	UpgradeNodeMerging(node,2,srcnam,1,srcdst,0);
    };

    if(node->parent_fork){
	GatherCommons(node->parent_fork);
    };
    ReleaseUnusedVars();
    SelectNode(node->parent?node:0);
    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_Return* step)
{
    assert(step->n_branches>0&&step->com_n_vars>0);
    if(ret_com_n_vars!=-1||ret_n_branches!=-1||ret_comnam_varmap){LOG()return false;}
    if(history->port&&(step->com_n_vars!=history->port->owner->com_n_vars||step->n_branches!=history->port->owner->n_branches)){LOG()return false;}
    AggregatorNode* ret_nodes[step->n_branches];
    int new_ret_comnam_varmap[step->com_n_vars];
    for(int i=0;i<step->n_branches;++i){
	for(int j=0;j<i;++j)if(step->inodes()[i]==step->inodes()[j]){LOG()return false;}
	ret_nodes[i]=GetNodeById(step->inodes()[i]);
	if(!ret_nodes[i]){LOG()return false;}
	assert(ret_nodes[i]->ret_value==-1);
    };
    for(int i=0;i<step->com_n_vars;++i){
	int nam_var=namer.FindVar(step->vars[i]);
	if(nam_var<0||nam_var>=n_vars()){LOG()return false;}
	for(int j=0;j<i;++j)if(new_ret_comnam_varmap[j]==nam_var){LOG()return false;}
	new_ret_comnam_varmap[i]=nam_var;
	AggregatorPortVar* pv=namer.vars[nam_var].port_var;
	if(pv){
	    assert(pv->com_var==-1);
	    pv->com_var=i;
	};
    };

    ret_com_n_vars=step->com_n_vars;
    ret_n_branches=step->n_branches;
    ret_comnam_varmap=(int*)malloc(sizeof(int)*ret_com_n_vars);
    assert(ret_comnam_varmap);
    for(int i=0;i<ret_com_n_vars;++i)ret_comnam_varmap[i]=new_ret_comnam_varmap[i];

    for(int i=0;i<ret_n_branches;++i){
	ListTree(ret_nodes[i],[&](AggregatorNode* cnode){
	    assert(cnode->ret_value==-1);
	    cnode->ret_value=i;
	    return false;
	},nullptr,true);
    };
    SelectNode(dst);
    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_SrcLine* step)
{
    assert(step->n_params>0&&(!step->func||step->func&&step->n_params==step->func->n_params()));

    int nam_params[step->n_params];

    for(int i=0;i<step->n_params;++i){
	assert(step->params[i]);
	nam_params[i]=namer.FindVar(step->params[i]);
	if(nam_params[i]>=0&&nam_params[i]<namer.n_used_vars){
	    int pat_var=src->nampat_varmap[nam_params[i]];
	    if(pat_var<0){
		LOG("Var is used outside src: %s",step->params[i]->name);
		return false;
	    };
	}else{
	    nam_params[i]=-1;
	    if(!step->func){
		LOG("Equating unused var: %s",step->params[i]->name);
		return false;
	    };
	    bool has=false;
	    for(int j=0;j<i&&!has;++j)has=(step->params[j]==step->params[i]);
	};
    };
    if(step->func){
	for(int i=0;i<step->n_params;++i){
	    if(nam_params[i]<0){
		nam_params[i]=namer.FindVar(step->params[i]);
		if(nam_params[i]<0||nam_params[i]>=n_vars()){
		    nam_params[i]=namer.AddVar(step->params[i]);
		    ObtainNamedPortVar(nam_params[i]);
		};
	    };
	};
	UpdateNames(true);
	for(int i=0;i<step->n_params;++i){
	    int nam_var=nam_params[i];
	    assert(nam_var>=0&&nam_var<n_vars());
	    assert(!nambirth[nam_var]||nambirth[nam_var]==src);
	    nambirth[nam_var]=src;
	};

	Pattern2* pat=CreatePattern2([&](std::function<void(Func*,const int*)> cb){
	    cb(step->func,GetIdentityVarmap());
	});
	AggregatorVarStage def_stage;
	def_stage.InitDefined(step->id);
	UpgradeNodeMerging(src,step->n_params,nam_params,step->n_params,GetIdentityVarmap(),pat,
			   nullptr,[&](int i){return nam_params[i];},[&](int){return def_stage;});
	Release(pat);

    }else{
	int zeros[step->n_params];for(int i=0;i<step->n_params;++i)zeros[i]=0;

	UpgradeNodeMerging(src,step->n_params,nam_params,1,zeros,0);
	ReleaseUnusedVars();
    };
    UpdateUpstages(src);
    SelectNode(0);
    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_SrcUpgrade* step)
{
    AggregatorHistoryLink* link=step->link;
    assert(src);

    assert(link->n_vars>=0&&link->n_vars<=max_pattern_vars);
    int comdst_varmap[link->com_n_vars];
    int comnam_varmap[link->com_n_vars];
    int newcom_varmap[link->com_n_vars];
    Var* new_vars[link->com_n_vars];
    int new_n_vars=0;
    for(int com_var=0;com_var<link->com_n_vars;++com_var){
	int pat_var=-1;
	int dst_var=link->srcdst_varmap[com_var];
	comdst_varmap[com_var]=dst_var;
	if(dst_var>=0){
	    assert(dst_var<link->dst_n_vars);
	}else{
	    comnam_varmap[com_var]=-1;
	    continue;
	};
	Var* var=link->vars()[com_var];
	assert(var);
	for(int i=0;i<com_var;++i)assert(link->vars()[i]!=var);
	int nam_var=namer.FindVar(var);
	if(nam_var<0||nam_var>=n_vars()){
	    nam_var=-1;
	    int new_var=new_n_vars++;
	    new_vars[new_var]=var;
	    newcom_varmap[new_var]=com_var;
	}else{
	    assert(nambirth[nam_var]);
	    if(nambirth[nam_var]!=src){LOG()return false;};
	};
	comnam_varmap[com_var]=nam_var;
    };

    for(int i=0;i<new_n_vars;++i){
	int nam_var=namer.AddVar(new_vars[i]);
	int com_var=newcom_varmap[i];
	comnam_varmap[com_var]=nam_var;
	ObtainNamedPortVar(nam_var);
    };

    UpdateNames(true);

    for(int i=0;i<new_n_vars;++i){
	int com_var=newcom_varmap[i];
	int nam_var=comnam_varmap[com_var];
	assert(!nambirth[nam_var]);
	nambirth[nam_var]=src;
    };

    AggregatorVarStage abs_stage,def_stage;
    abs_stage.InitFree();
    def_stage.InitDefined(step->id);
    UpgradeNodeMerging(src,link->com_n_vars,comnam_varmap,link->dst_n_vars,link->srcdst_varmap,link->dst,
			   nullptr,nullptr,[&](int i){return link->defs()[i]?def_stage:abs_stage;});
    SelectNode(0);
    return true;
}


bool Aggregator::ApplyStep0(AggregatorHistoryStep_SwapForks* step)
{
    AggregatorFork* sel_fork=GetForkById(step->sel_ifork);
    AggregatorFork* tar_fork=GetForkById(step->tar_ifork);
    if(!sel_fork||!tar_fork||sel_fork->parent!=tar_fork->parent||sel_fork==tar_fork)return false;

    Item tmp;
    InitItem(&tmp,&sel_fork->from_parent);
    FreeItem(&sel_fork->from_parent);
    InitItem(&sel_fork->from_parent,&tar_fork->from_parent);
    FreeItem(&tar_fork->from_parent);
    InitItem(&tar_fork->from_parent,&tmp);
    FreeItem(&tmp);

    SelectNode(sel_fork->parent);
    selected_fork=sel_fork;
    return true;
}

bool Aggregator::ApplyStep0(AggregatorHistoryStep_UniteNodes* step)
{
    AggregatorNode* sel_node=GetNodeById(step->sel_inode);
    AggregatorNode* tar_node=GetNodeById(step->tar_inode);
    if(!sel_node||!tar_node||!IsTargetable(tar_node,sel_node))return false;
    if(GetNodeById(step->new_inode)||GetForkById(step->new_ifork))return false;

    AggregatorNode* new_node;
    AggregatorFork* new_fork;

    if(sel_node->parent_fork==tar_node->parent_fork){
	new_node=UniteNodes(sel_node,tar_node);
	assert(new_node);
	assert(GetListSize(&new_node->forks)==1);
	new_fork=GetAggregateByMember(AggregatorFork,from_parent,new_node->forks.next);
    }else{
	new_node=UniteNodeWithAncestorExclusion(sel_node,tar_node);
	assert(new_node);
	new_fork=new_node->parent_fork;
	assert(new_fork);
    };
    assert(new_node->id==-1&&new_fork->id==-1);
    new_node->id=step->new_inode;
    new_fork->id=step->new_ifork;

    SelectNode(new_node);
    selected_fork=new_fork;

    return true;
}


bool Aggregator::ApplyStep(AggregatorHistoryStep* step)
{
int istep=0;
for(Item* item=history->steps.next;item!=&history->steps&&item!=&step->from_history;item=item->next)++istep;
LOG("****************************** Aggregator::ApplyStep %d %s",istep,AggregatorHistoryStep::type_names[step->type])ENDL
//Print(history);
//PrintTree(dst);

    if(step->from_history.prev!=&history->steps){
	AggregatorHistoryStep* prev_step=GetAggregateByMember(AggregatorHistoryStep,from_history,step->from_history.prev);
    };

    bool res;

    switch(step->type){
    case AggregatorHistoryStep::typeAssume:
	res=ApplyStep0((AggregatorHistoryStep_Assume*)step);
	break;
    case AggregatorHistoryStep::typeCloneFork:
	res=ApplyStep0((AggregatorHistoryStep_CloneFork*)step);
	break;
    case AggregatorHistoryStep::typeDelAntigoal:
	res=ApplyStep0((AggregatorHistoryStep_DelAntigoal*)step);
	break;
    case AggregatorHistoryStep::typeDelPredicate:
	res=ApplyStep0((AggregatorHistoryStep_DelPredicate*)step);
	break;
    case AggregatorHistoryStep::typeDelTree:
	res=ApplyStep0((AggregatorHistoryStep_DelTree*)step);
	break;
    case AggregatorHistoryStep::typeFork:
	res=ApplyStep0((AggregatorHistoryStep_Fork*)step);
	break;
    case AggregatorHistoryStep::typeInconsistency:
	res=ApplyStep0((AggregatorHistoryStep_Inconsistency*)step);
	break;
    case AggregatorHistoryStep::typeInheritAntigoal:
	res=ApplyStep0((AggregatorHistoryStep_InheritAntigoal*)step);
	break;
    case AggregatorHistoryStep::typeMoveNode:
	res=ApplyStep0((AggregatorHistoryStep_MoveNode*)step);
	break;
    case AggregatorHistoryStep::typeRename:
	res=ApplyStep0((AggregatorHistoryStep_Rename*)step);
	break;
    case AggregatorHistoryStep::typeReturn:
	res=ApplyStep0((AggregatorHistoryStep_Return*)step);
	break;
//    case AggregatorHistoryStep::typeSrcLine:
//	res=ApplyStep0((AggregatorHistoryStep_SrcLine*)step);
//	break;
    case AggregatorHistoryStep::typeSrcUpgrade:
	res=ApplyStep0((AggregatorHistoryStep_SrcUpgrade*)step);
	break;
    case AggregatorHistoryStep::typeSwapForks:
	res=ApplyStep0((AggregatorHistoryStep_SwapForks*)step);
	break;
    case AggregatorHistoryStep::typeUniteNodes:
	res=ApplyStep0((AggregatorHistoryStep_UniteNodes*)step);
	break;
    default:
	res=assert(false);
    };

    if(res){
	UpdateUpstages();
	Validate();
    };
    return res;
}

bool Aggregator::Undo()
{
    assert(history);

    Item* item=(undo?undo->from_history.prev:history->steps.prev);
    if(item==&history->steps)return false;
    AggregatorHistoryStep* next_undo=0;
    for(Item* item=(undo?undo->from_history.prev:history->steps.prev);item!=&history->steps;item=item->prev){
	AggregatorHistoryStep* step=GetAggregateByMember(AggregatorHistoryStep,from_history,item);
//	if(step->type!=AggregatorHistoryStep::typeInconsistency){
	    next_undo=step;
	    break;
//	};
    };
    assert(next_undo);

    int since=-1;
    int until=0;
    for(Item* item=history->steps.next;item!=&history->steps;item=item->next){
	if(next_undo&&item==&next_undo->from_history)since=until;
	if(undo&&item==&undo->from_history)break;
	++until;
    };
    LOG("Undo steps from %d to %d",since,until-1)ENDL
    Print(history);
    Base* base=this->base;
    AggregatorHistory* history=this->history;
    this->history=0;
    Free();
    Init(base,history,next_undo);

    return true;
}

bool Aggregator::Redo()
{
    if(!undo)return false;
    int istep=0;
    for(Item* item=history->steps.next;item!=&history->steps;item=item->next){
	if(item==&undo->from_history)break;
	++istep;
    };
    Print(history);
    FreePaintTree();

    while(undo){
	LOG("Redo step %d",istep++)ENDL
	if(!ApplyStep(undo)){
	    assert(!"Can't apply step from undo.");
	};
	Item* next=undo->from_history.next;
	undo=(next==&history->steps?0:GetAggregateByMember(AggregatorHistoryStep,from_history,next));
	break;
//	if(!undo||undo->type!=AggregatorHistoryStep::typeInconsistency)break;
    };
    InitMatches();
    InitPaintTree();
    return true;
}
