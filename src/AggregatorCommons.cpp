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
#include "utils.h"

bool Aggregator::GatherCommonInconsistency(AggregatorFork* fork)
{
    AggregatorNode* node=fork->parent;
    assert(node);
    if(node->inconsistent)return false;

    bool inconsistent_fact=true;

    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	if(!bran->inconsistent)inconsistent_fact=false;
    };
    if(!inconsistent_fact)return false;

    SpreadInconsistency(node,!inconsistent_fact);
    return true;
}

bool Aggregator::GatherCommons(AggregatorFork* fork,bool recurse_up)
{
//LOG("GatherCommons fork->id=%d fork->parent->id=%d",fork->id,fork->parent->id)ENDL
    AggregatorNode* node=fork->parent;
    assert(node);

    if(node->inconsistent){
	return false;
    };
    if(GatherCommonInconsistency(fork)){
	if(node->inconsistent){
	    return false;
	};
    };
    const int n_branches=GetListSize(&fork->branches);
    assert(n_branches>1);

    AggregatorNode* brans[n_branches];
    Pattern2* bra_facts[n_branches];

    int _bra_parpat_varmaps[n_branches][n_vars()];
    const int* bra_parpat_varmaps[n_branches];

    int bra_pat_n_vars[n_branches];

    int _combra_varmaps[n_branches][n_vars()];
    int* combra_varmaps[n_branches];

    bool same_ret=true;
    int ret_value=-1;

    int ibranch=-1;
    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	brans[++ibranch]=bran;
	if(ibranch==0)ret_value=bran->ret_value;
	else if(ret_value!=bran->ret_value)same_ret=false;
	bra_facts[ibranch]=bran->pat;

	bra_parpat_varmaps[ibranch]=_bra_parpat_varmaps[ibranch];

	CopyArray(node->pat_n_vars(),bran->parpat_varmap,_bra_parpat_varmaps[ibranch]);

	bra_pat_n_vars[ibranch]=bran->pat_n_vars();
	combra_varmaps[ibranch]=_combra_varmaps[ibranch];
    };

    int ext_pat_n_vars=node->pat_n_vars();

    int ext_patnam_varmap[n_vars()];
    for(int i=0;i<node->pat_n_vars();++i)ext_patnam_varmap[i]=node->pat_vars[i].nam_var;


    for(int nam_var=0;nam_var<n_vars();++nam_var){
	if(node->nampat_varmap[nam_var]==-1){
	    bool common=true;
	    for(int ibranch=0;ibranch<n_branches&&common;++ibranch){
		int bra_var=brans[ibranch]->nampat_varmap[nam_var];
		common=(bra_var>=0);
		_bra_parpat_varmaps[ibranch][ext_pat_n_vars]=bra_var;
	    };
	    if(common){
		ext_patnam_varmap[ext_pat_n_vars++]=nam_var;
	    };
	};
    };


    bool updated=false;

    if(same_ret){
	if(node->ret_value!=-1){
	    assert(ret_value!=-1);
	    if(node->ret_value>=0){
		assert(ret_value==-2||ret_value==node->ret_value);
	    }else{
		assert(node->ret_value==-2);
		assert(ret_value==-2);
	    };
	}
	if(ret_value!=node->ret_value){
	    node->ret_value=ret_value;
	    updated=true;
	};
    };

    int parcom_varmap[ext_pat_n_vars];
    int com_n_vars;
    Pattern2* com_fact=CreatePattern2Common(ext_pat_n_vars,n_branches,bra_parpat_varmaps,bra_pat_n_vars,bra_facts,
					    com_n_vars,parcom_varmap,combra_varmaps);

    assert(CheckForSurjection(node->pat,parcom_varmap,com_fact));

    const int com_pat_n_vars=(com_fact?com_fact->n_vars:0);
    assert(com_n_vars>=com_pat_n_vars);
    for(int par_var=0;par_var<ext_pat_n_vars;++par_var){
	int com_var=parcom_varmap[par_var];
	assert(com_var>=0&&com_var<com_n_vars);
	if(com_var>=com_pat_n_vars){
	    assert(par_var>=node->pat_n_vars());
	    parcom_varmap[par_var]=-1;
	};
    };
    com_n_vars=com_pat_n_vars;

//LOG("parcom_varmap=")PrintVarmap(ext_pat_n_vars,parcom_varmap);ENDL
//LOG("ext_patnam_varmap=")PrintVarmap(ext_pat_n_vars,ext_patnam_varmap);ENDL


    int addnam_defs[n_vars()];
    int addnam_n_defs=0;


    if(com_fact){

//#warning "Something wrong with comnam_varmap"
//	int comnam_varmap[com_n_vars];
	AggregatorVarStage com_stages[com_n_vars];

	bool updef_coms[com_n_vars];
	for(int com_var=0;com_var<com_n_vars;++com_var){
//	    int& com_nam=comnam_varmap[com_var];
	    AggregatorVarStage& com_stage=com_stages[com_var];
//	    com_nam=-1;
	    updef_coms[com_var]=true;
	    for(int ibranch=0;ibranch<n_branches;++ibranch){
		AggregatorNode* bran=brans[ibranch];
		int bra_var=combra_varmaps[ibranch][com_var];
		assert(bra_var>=0&&bra_var<bra_pat_n_vars[ibranch]);
		int nam_var=bran->pat_vars[bra_var].nam_var;
		assert(nam_var>=0&&nam_var<n_vars());
//		if(CompareNamPriorities(nam_var,com_nam)>0)com_nam=nam_var;
		AggregatorNodeVar* bnv=&bran->pat_vars[bra_var];
		if(ibranch==0)com_stage=bnv->stage;
		else com_stage=com_stage|bnv->stage;
		if(!bnv->stage.deletable())updef_coms[com_var]=false;
	    };
//	    assert(com_nam>=0);
	};
	if(!fork->abstract()){
	    for(int pat_var=0;pat_var<ext_pat_n_vars;++pat_var){
		int com_var=parcom_varmap[pat_var];
		if(com_var==-1)continue;
		assert(com_var>=0&&com_var<com_n_vars);
		int nam_var=ext_patnam_varmap[pat_var];
		assert(nam_var>=0&&nam_var<n_vars());

		if(pat_var<node->pat_n_vars()&&node->pat_vars[pat_var].stage.deletable()){
		    updef_coms[com_var]=false;
		};
	    };

	    for(int pat_var=0;pat_var<ext_pat_n_vars;++pat_var){
		int com_var=parcom_varmap[pat_var];
		int nam_var=ext_patnam_varmap[pat_var];
		if(updef_coms[com_var]){
		    addnam_defs[addnam_n_defs++]=nam_var;
		};
	    };

	};


	if(UpgradeNodeMerging(node,ext_pat_n_vars,ext_patnam_varmap,com_n_vars,parcom_varmap,com_fact,
			      nullptr,nullptr,[&](int i){return com_stages[i];}))
	{
	    updated=true;
	};


	Release(com_fact);
    };


    if(!updated&&addnam_n_defs==0){
	return false;
    };

    if(addnam_n_defs>0){
	int addpat0_defs[addnam_n_defs];
	UpdateVarmap(addnam_n_defs,addnam_defs,addpat0_defs,n_vars(),node->pat_n_vars(),node->nampat_varmap,false);
	int addpat_defs[addnam_n_defs];
	int addpat_n_defs=SortTinyArray(addnam_n_defs,addpat0_defs,addpat_defs);
	AggregatorPortUpdef* updef=CreatePortUpdef(fork,addpat_n_defs,addpat_defs);
	assert(updef);
	updef->Validate();
    };

    if(recurse_up&&node->parent_fork){
	GatherCommons(node->parent_fork);
    };
    return true;
}
