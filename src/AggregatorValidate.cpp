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

void Aggregator::Validate()
{
//LOG("Aggregator::Validate()")ENDL
//namer.PrintVars();ENDL
//PrintTree(dst);ENDL
//const int monitor_nam_var=1;
//if(n_vars()>monitor_nam_var)PrintVarStages(monitor_nam_var);

    assert(src&&src->level==0&&!src->parent&&!src->parent_fork&&src->forks.Empty());
    assert(dst&&dst->parent==src&&!dst->parent_fork);
    assert(n_vars()>=0&&n_vars()<max_pattern_vars);
    bool valid_selected_node=(selected_node?false:true);

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	AggregatorPortVar* pv=namer.vars[nam_var].port_var;
	if(pv){
	    assert(pv->nam_var==nam_var);
	    if(pv->com_var!=-1){
		assert(pv->com_var>=0&&pv->com_var<ret_com_n_vars&&ret_comnam_varmap&&ret_comnam_varmap[pv->com_var]==nam_var);
	    };
	};
    };
    for(int com_var=0;com_var<ret_com_n_vars;++com_var){
	assert(ret_comnam_varmap);
	int nam_var=ret_comnam_varmap[com_var];
	assert(nam_var>=0&&nam_var<n_vars());
	AggregatorPortVar* pv=namer.vars[nam_var].port_var;
	if(pv){
	    assert(pv->com_var==com_var);
	};
    };


    for(Item* item=port_vars.next;item!=&port_vars;item=item->next){
	AggregatorPortVar* pv=GetAggregateByMember(AggregatorPortVar,from_aggregator,item);
	if(pv->nam_var!=-1){
	    assert(pv->nam_var>=0&&pv->nam_var<n_vars());
	    assert(namer.vars[pv->nam_var].port_var==pv);
	};
	if(pv->com_var!=-1){
	    assert(pv->com_var>=0&&pv->com_var<ret_com_n_vars);
	    assert(ret_comnam_varmap&&pv->nam_var==ret_comnam_varmap[pv->com_var]);
	};
	for(Item* item=pv->def_links.next;item!=&pv->def_links;item=item->next){
	    AggregatorPortVarlink* link=GetAggregateByMember(AggregatorPortVarlink,from_var,item);
	    assert(link->var==pv);
	};
    };



    for(Item* item=port_steps.next;item!=&port_steps;item=item->next){
	AggregatorPortStep* port_step=GetAggregateByMember(AggregatorPortStep,from_aggregator,item);
	if(port_step->type==AggregatorPortStep::typeFork){
	    AggregatorPortFork* port_fork=(AggregatorPortFork*)(port_step);
	    port_fork->Validate();
	}else if(port_step->type==AggregatorPortStep::typeUpdef){
	    AggregatorPortUpdef* port_updef=(AggregatorPortUpdef*)(port_step);
	    port_updef->Validate();
	};
    };

    std::function<void(AggregatorNode*)> f=[&](AggregatorNode* node){
	assert(node);
//LOG("node->id=%d",node->id)ENDL
	assert(node->AggregatorPaintable::type==AggregatorPaintable::Node);
	assert(node->level==0||node->parent&&node->level==node->parent->level+1);

	if(node==selected_node)valid_selected_node=true;

	assert(node->pat_n_vars()>=0&&node->pat_n_vars()<=n_vars());
	for(int nam_var=0;nam_var<n_vars();++nam_var){
	    int pat_var=node->nampat_varmap[nam_var];
	    if(pat_var>=0){
		AggregatorNode* bp=nambirth[nam_var];
if(!bp||bp->level>node->level){
LOG("node->id=%d,bp=%p,nam_var=%d",node->id,bp,nam_var)ENDL
};
		assert(bp&&bp->level<=node->level);
		AggregatorNode* p=node;
		while(p->level>bp->level)p=p->parent;
if(p!=bp){
LOG("node->id=%d,bp->id=%d,nam_var=%d",node->id,bp->id,nam_var)ENDL
};
		assert(p==bp);

	    };
	    if(pat_var>=0){
		assert(pat_var<node->pat_n_vars());
		int nam1=node->pat_vars[pat_var].nam_var;
		assert(nam1>=0&&nam1<n_vars());
		assert(CompareNamPriorities(nam_var,nam1)<=0);
	    }else{
		assert(pat_var==-1);
	    };
	};
	for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	    AggregatorNodeVar* anv=&node->pat_vars[pat_var];
if(!(anv->upstage>=anv->stage)){
LOG("stage %d vs %d",anv->upstage.stage,anv->stage.stage)ENDL
LOG("node->id=%d",node->id)ENDL
LOG("nam_var=%d \"%s\"",anv->nam_var,namer.vars[anv->nam_var].var->name)ENDL
PrintVarStages(anv->nam_var,node);
};
	    assert(anv->upstage>=anv->stage);

	    if(anv->port_var){
		assert(node->port);
		assert(anv->port_var->owner==node->port);
		assert(anv->port_var->owner_pat_var==pat_var);
		if(anv->stage.deletable()){
		    assert(anv->port_var->definer.var);
		};
	    }else{
		assert(!node->port);
	    };

	};

	if(node->port){
	    assert(node->port->anode==node);
	    for(Item* item=node->port->vars.next;item!=&node->port->vars;item=item->next){
		AggregatorPortNodeVar* pnv=GetAggregateByMember(AggregatorPortNodeVar,from_owner,item);
		assert(pnv->owner==node->port);
		if(pnv->owner_pat_var!=-1){
		    assert(pnv->owner_pat_var>=0&&pnv->owner_pat_var<node->pat_n_vars());
		    assert(node->pat_vars[pnv->owner_pat_var].port_var==pnv);
		};
	    };
	};

	for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	    assert(anti->dst_n_vars>=anti->dst_pat_n_vars()&&anti->dst_n_vars<max_pattern_vars);
	    bool refs[anti->dst_n_vars];for(int i=0;i<anti->dst_n_vars;++i)refs[i]=false;
	    for(int nam_var=0;nam_var<n_vars();++nam_var){
		int pat_var=node->nampat_varmap[nam_var];
		int dst_var=anti->namdst_varmap[nam_var];

		if(dst_var!=-1){
		    assert(dst_var>=0&&dst_var<anti->dst_n_vars);
		    refs[dst_var]=true;
		    int nam1=anti->dstnam_varmap[dst_var];
		    assert(nam1>=0&&nam1<n_vars());
		    assert(CompareNamPriorities(nam_var,nam1)<=0);
		    if(pat_var!=-1){
			assert(pat_var>=0&&pat_var<node->pat_n_vars());
if(!(anti->patdst_varmap[pat_var]==dst_var)){
LOG("node->id=%d nam_var=%d",node->id,nam_var)ENDL
LOG("node->nampat_varmap=")PrintVarmap(n_vars(),node->nampat_varmap);ENDL
LOG("anti->namdst_varmap=")PrintVarmap(n_vars(),anti->namdst_varmap);ENDL
LOG("anti->patdst_varmap=")PrintVarmap(node->pat_n_vars(),anti->patdst_varmap);ENDL
};
			assert(anti->patdst_varmap[pat_var]==dst_var);
		    };
		}else{
if(pat_var!=-1){
LOG("node->id=%d,nam_var=%d,pat_var=%d,dst_var=%d",node->id,nam_var,pat_var,dst_var)ENDL
LOG("anti->namdst_varmap=")PrintVarmap(n_vars(),anti->namdst_varmap);ENDL
LOG("node->nampat_varmap=")PrintVarmap(n_vars(),node->nampat_varmap);ENDL
LOG("anti->patdst_varmap=")PrintVarmap(node->pat_n_vars(),anti->patdst_varmap);ENDL
}
		    assert(pat_var==-1);
		};

	    };
	    for(int i=0;i<anti->dst_n_vars;++i)assert(refs[i]);
	};

	if(node->parent){
	    assert(node->parent->ret_value==-1||node->parent->ret_value==node->ret_value||node->ret_value==-2);

	    for(int nam_var=0;nam_var<n_vars();++nam_var){
		int par_var=node->parent->nampat_varmap[nam_var];
		int pat_var=node->nampat_varmap[nam_var];
		if(par_var!=-1){
		    assert(par_var>=0&&par_var<node->parent->pat_n_vars());
if(!(pat_var==node->parpat_varmap[par_var])){
LOG("node->id=%d",node->id)
LOG("nam_var=%d \"%s\"",nam_var,namer.vars[nam_var].var->name)ENDL
};
		    assert(pat_var==node->parpat_varmap[par_var]);
		};
	    };

	    for(int par_var=0;par_var<node->parent->pat_n_vars();++par_var){
		int pat_var=node->parpat_varmap[par_var];
		assert(pat_var>=0&&pat_var<node->pat_n_vars());

		AggregatorNodeVar* parent_anv=&node->parent->pat_vars[par_var];
		AggregatorNodeVar* anv=&node->pat_vars[pat_var];


		int par_nam=parent_anv->nam_var;
		int pat_nam=anv->nam_var;
if(!(pat_nam==par_nam||CompareNamPriorities(pat_nam,par_nam)>0)){
LOG("node->id=%d",node->id)ENDL
LOG("par_nam=%d \"%s\"",par_nam,namer.vars[par_nam].var->name)ENDL
LOG("pat_nam=%d \"%s\"",pat_nam,namer.vars[pat_nam].var->name)ENDL
};
		assert(pat_nam==par_nam||CompareNamPriorities(pat_nam,par_nam)>0);


if(!(parent_anv->stage.stage==0||parent_anv->stage<=anv->stage)){
LOG("node->id=%d, node->parent->id=%d",node->id,node->parent->id)ENDL
LOG("pat_nam=%d \"%s\"",pat_nam,namer.vars[pat_nam].var->name)ENDL
LOG("stage %d vs %d",parent_anv->stage.stage,anv->stage.stage)ENDL
LOG("lastuse %d vs %d",parent_anv->stage.lastuse_step,anv->stage.lastuse_step)ENDL
};
		assert(parent_anv->stage.stage==0||parent_anv->stage<=anv->stage);
		if(node->parent_fork){
if(!(parent_anv->upstage.stage==0||anv->upstage<=parent_anv->upstage)){
LOG("pat_nam=%d \"%s\"",pat_nam,namer.vars[pat_nam].var->name)ENDL
LOG("node->id=%d,pat_var=%d,pat_nam=%d",node->id,pat_var,pat_nam)ENDL
LOG("stage %d vs %d",parent_anv->upstage.stage,anv->upstage.stage)ENDL
};
		    assert(parent_anv->upstage.stage==0||anv->upstage<=parent_anv->upstage);
		};
	    };
	    assert(CheckForSurjection(node->parent->pat,node->parpat_varmap,node->pat));
	};

	//...
	for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	    AggregatorFork* af=GetAggregateByMember(AggregatorFork,from_parent,item);
	    assert(af->AggregatorPaintable::type==AggregatorPaintable::Fork);

	    af->abstract();

	    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
		AggregatorNodeVar* anv=&node->pat_vars[pat_var];

if(!(anv->upstage.stage==0||af->tmp_upstages[pat_var]<=anv->upstage)){
int nam_var=node->pat_vars[pat_var].nam_var;
LOG("node->id=%d, pat_var=%d nam_var=%d '%s' af=%p",node->id,pat_var,nam_var,namer.vars[nam_var].var->name,af)ENDL
};
		assert(anv->upstage.stage==0||af->tmp_upstages[pat_var]<=anv->upstage);
	    };

	    for(Item* item=af->branches.next;item!=&af->branches;item=item->next){
		AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
		assert(bran->parent==node);
		assert(bran->parent_fork==af);

		f(bran);
	    };
	};

	ValidateMatches(node);

    };
    f(src);
    f(dst);

if(!valid_selected_node){
PrintTreeBrief(dst);
LOG("Invalid selected_node=%p",selected_node)ENDL
LOG("Invalid selected_node->id=%d",selected_node->id)ENDL
};

    assert(valid_selected_node);

    for(int i=0;i<n_vars();++i){
	if(!nambirth[i]){
	    LOG("Unreferenced var: %s",namer.vars[i].var->name)ENDL
	};
	assert(nambirth[i]);
    };
}
