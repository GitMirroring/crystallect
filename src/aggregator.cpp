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

bool AggregatorNode::UsesNamVar(int nam_var)
{
    assert(nam_var>=0&&nam_var<max_pattern_vars);
    if(nampat_varmap[nam_var]>=0)return true;
    for(Item* item=antis.next;item!=&antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	if(anti->namdst_varmap[nam_var]>=0)return true;
    };
    return false;
}

bool Aggregator::TreeUsesNamVar(AggregatorNode* node,int nam_var)
{
    if(node->UsesNamVar(nam_var))return true;
    for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	if(TreeUsesNamVar(fork,nam_var))return true;
    };
    return false;
}

bool Aggregator::TreeUsesNamVar(AggregatorFork* fork,int nam_var)
{
    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	if(TreeUsesNamVar(node,nam_var))return true;
    };
    return false;
}

bool AggregatorFork::abstract()const
{
    bool has_abstract=!parent->port;
    bool has_portable=false;
AggregatorNode* tmp_node;
    for(Item* item=branches.next;item!=&branches;item=item->next){
	AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	if(node->inconsistent)continue;
	if(node->port){
if(has_abstract){
LOG("fork->id=%d node->id=%d",id,node->id)ENDL
};
	    assert(!has_abstract);
	    has_portable=true;
tmp_node=node;
	}else{
if(has_portable){
LOG("fork->id=%d node->id=%d tmp_node->id=%d tmp_node->port=%p",id,node->id,tmp_node->id,tmp_node->port)ENDL
};
	    assert(!has_portable);
	    has_abstract=true;
	};
    };
    return has_abstract;
}

void AggregatorAntigoal::Delete()
{
//LOG("AggregatorAntigoal::Delete this=%p",this)ENDL
    if(paint){
	assert(paint->user_data==(AggregatorPaintable*)this);
	paint->user_data=0;
    };
    Release(dst);
    FreeItem(&from_node);
    free(this);
}

void Aggregator::CreatePortFromParent(AggregatorNode* node)
{
//LOG("CreatePortFromParent(node->id=%d)",node->id)ENDL
    assert(!node->port&&node->parent&&(node->parent==src||node->parent->port));

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var>=0)ObtainNamedPortVar(nam_var);
    };

    node->port=CreatePort();
    node->port->anode=node;

    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	AggregatorNodeVar* anv=&node->pat_vars[pat_var];
	AggregatorPortNodeVar* &pnv=anv->port_var;
	assert(!anv->port_var);
	anv->port_var=node->port->CreateVar();
	anv->port_var->owner_pat_var=pat_var;
    };

    if(node->parent->port)for(int par_var=0;par_var<node->parent->pat_n_vars();++par_var){
	AggregatorNodeVar* parent_anv=&node->parent->pat_vars[par_var];
	if(!parent_anv->stage.deletable())continue;

	int pat_var=node->parpat_varmap[par_var];
	assert(pat_var>=0&&pat_var<node->pat_n_vars());
	AggregatorNodeVar* anv=&node->pat_vars[pat_var];
	if(!anv->stage.deletable())continue;

	AggregatorPortNodeVar* parent_pnv=parent_anv->port_var;
	assert(parent_pnv);

	if(parent_pnv->definer.var){
	    if(!anv->port_var){
		anv->port_var=node->port->CreateVar();
		anv->port_var->owner_pat_var=pat_var;
	    };
	    AggregatorPortNodeVar* pnv=anv->port_var;
	    if(!pnv->definer.var||CompareNamPriorities(parent_pnv->definer.var->nam_var,pnv->definer.var->nam_var)>0){
		pnv->definer.Free();
		pnv->definer.Init(parent_pnv->definer.var);
	    };
	};
    };

    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	AggregatorNodeVar* anv=&node->pat_vars[pat_var];
	AggregatorPortNodeVar* &pnv=anv->port_var;

	if(!anv->port_var){
	    anv->port_var=node->port->CreateVar();
	    anv->port_var->owner_pat_var=pat_var;
	};

	if(anv->stage.deletable()&&!anv->port_var->definer.var){
	    anv->port_var->definer.Init(ObtainNamedPortVar(anv->nam_var));
	};
    };

}


void Aggregator::JoinPortFromParent(AggregatorNode* node)
{
    AggregatorNode* pnode=node->parent;
    assert(pnode);
    AggregatorPortNode* pport=pnode->port;
    assert(pport&&pport->anode==pnode);

    if(!node->port){
	node->port=pport;
	pport->anode=node;
	pnode->port=0;
    }else{
	HidePort(pport,false);
    };
    AggregatorPortNode* port=node->port;

    for(Item* item=pport->vars.next;item!=&pport->vars;){
	AggregatorPortNodeVar* pnv=GetAggregateByMember(AggregatorPortNodeVar,from_owner,item);
	item=item->next;
	assert(pnv->owner==pport);
	int par_var=pnv->owner_pat_var;
	if(par_var>=0){
	    assert(par_var<pnode->pat_n_vars());
	    int pat_var=node->parpat_varmap[par_var];
	    assert(pat_var>=0&&pat_var<node->pat_n_vars());
	    AggregatorNodeVar* anv=&node->pat_vars[pat_var];
	    if(!anv->port_var){
		anv->port_var=pnv;
		pnv->owner_pat_var=pat_var;
		if(pnv->owner!=port){
		    pnv->owner=port;
		    FreeItem(&pnv->from_owner);
		    InitItem(&pnv->from_owner,&port->vars);
		};
	    }else{
		Join(pnv,anv->port_var);
	    };
	};
    };
    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	AggregatorNodeVar* anv=&node->pat_vars[pat_var];
	if(anv->port_var)continue;
	anv->port_var=port->CreateVar();
	anv->port_var->owner_pat_var=pat_var;
	if(anv->stage.deletable()&&anv->nam_var>=0){//or maybe create port_var only for deletable?
	    anv->port_var->definer.Init(ObtainNamedPortVar(anv->nam_var));
	};
    };

    if(port!=pport){
//	HidePort(pport,false);
	while(!pport->vars.Empty()){
	    AggregatorPortNodeVar* pnv=GetAggregateByMember(AggregatorPortNodeVar,from_owner,pport->vars.next);
	    assert(pnv->owner==pport);
	    assert(pnv->owner_pat_var==-1);
	    assert(pnv->definer.var);//otherwise should be deleted after hiding
	    for(Item* item=port->vars.next;item!=&port->vars;item=item->next){
		AggregatorPortNodeVar* pnv1=GetAggregateByMember(AggregatorPortNodeVar,from_owner,item);
		if(pnv1->definer.var==pnv->definer.var){
		    Join(pnv,pnv1);
		    pnv=0;
		    break;
		};
	    };
	    if(pnv){
		pnv->owner=port;
		FreeItem(&pnv->from_owner);
		InitItem(&pnv->from_owner,&port->vars);
	    };
	};
	JoinWithoutVars(pport,port);
    };
}


void Aggregator::SpreadInconsistency(AggregatorNode* node,bool goal_only,bool origin)
{
//LOG("SpreadInconsistency(node->id=%d)",node->id)ENDL
    assert(!goal_only);
    ClearMatches(node);
    node->inconsistent=true;
    node->matches_inited=true;

    ListChilds(node,[&](AggregatorNode* cnode){
	if(!cnode->inconsistent)SpreadInconsistency(cnode,false,false);
	return false;
    });
    if(node->port){
	AggregatorPortNode* port=node->port;
	HidePort(port,false);
	DeletePort(port);
    };
    if(origin&&node->parent_fork){
	GatherCommonInconsistency(node->parent_fork);
    };
}

void Aggregator::PrintTree(AggregatorNode* node,int level)
{
    for(int i=0;i<level;++i)fprintf(stderr,"    ");
    if(!node){
	fprintf(stderr,"<null>\n");return;
    };
    fprintf(stderr,"<node=%p id=%d level=%d port=%p",node,node->id,node->level,node->port);
    if(node->inconsistent)fprintf(stderr," inconsistent");
    if(node->parent){
	fprintf(stderr," parpat=");
	PrintVarmap(node->parent->pat_n_vars(),node->parpat_varmap);
    };

    fprintf(stderr," nampat=");PrintVarmap(n_vars(),node->nampat_varmap);

    int stages[node->pat_n_vars()];
    int patnam[node->pat_n_vars()];
    for(int i=0;i<node->pat_n_vars();++i){
	stages[i]=node->pat_vars[i].stage.stage;
	patnam[i]=node->pat_vars[i].nam_var;
    };

    fprintf(stderr," patnam=");PrintVarmap(node->pat_n_vars(),patnam);
    fprintf(stderr," pat_stages=");PrintVarmap(node->pat_n_vars(),stages);ENDL

    fprintf(stderr," pat=%p[%d]=",node->pat,node->pat?node->pat->ref_count:0);Print(node->pat);
    fprintf(stderr,">\n");
    for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	for(int i=0;i<level+1;++i)fprintf(stderr,"    ");
	fprintf(stderr,"<fork id=%d %p>\n",fork->id,fork);
	for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	    AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    PrintTree(bran,level+2);
	};
    };
}
void Aggregator::PrintTreeBrief(AggregatorNode* node,int level)
{
    for(int i=0;i<level;++i)fprintf(stderr,"    ");
    if(!node){
	fprintf(stderr,"<null>\n");return;
    };
    fprintf(stderr,"id=%d %s\n",node->id,node==selected_node?"selected":"");
    for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);
//	for(int i=0;i<level+1;++i)fprintf(stderr,"    ");
//	fprintf(stderr,"<fork %p>\n",fork);
	for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	    AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    PrintTreeBrief(bran,level+1);
	};
    };
}



AggregatorNode* CreateAggregatorNode(Pattern2* pat,Base* base,int n_vars)
{
    int pat_n_vars=(pat?pat->n_vars:0);
    assert(n_vars>=pat_n_vars);
    assert(n_vars<=max_pattern_vars);

    AggregatorNode* ap=(AggregatorNode*)malloc(sizeof(AggregatorNode));
    assert(ap);
    ap->type=AggregatorPaintable::Node;
    ap->pat=AddRef(pat);

    ap->parent=0;
    ap->parent_fork=0;
    InitList(&ap->from_parent_fork);
    InitList(&ap->forks);
    InitList(&ap->antis);
    InitList(&ap->cofuncs);
    InitList(&ap->coninds);
    ap->matches_inited=false;
    ap->flag=false;
    ap->level=0;
    for(int i=0;i<n_vars;++i){
	ap->nampat_varmap[i]=-1;
    };
    for(int i=0;i<pat_n_vars;++i){
	ap->pat_vars[i]=AggregatorNodeVar();
    };
    ap->patdeps=AggregatorPatDeps::Create(pat);

    ap->paint=0;
    ap->flag=false;

    ap->port=0;

    ap->inconsistent=false;

    ap->selected_coline=0;
    ap->selected_line=-1;
    ap->id=-1;
    ap->ret_value=-1;

    return ap;
}

void Aggregator::Init(Base* base,AggregatorHistory* history,AggregatorHistoryStep* undo)
{
    assert(base&&history);
    assert(!history->port||history->port->owner->src->base==base);
    InitList(&port_vars);
    InitList(&port_steps);
    InitList(&port_nodes);
    this->base=base;
    namer.Init();
    src=CreateAggregatorNode(0,base,0);
    dst=CreateChild(src,0,0);
    dst->id=0;
    CreatePortFromParent(dst);

    ret_com_n_vars=-1;
    ret_n_branches=-1;
    ret_comnam_varmap=0;


    input=false;
    selected_node=dst;
    selected_fork=0;
    selected_line=-1;
    selected_anti=0;
    return_fork=0;
    matches_inited=false;

    paint.Init();
    paint.n_colors=AggregatorColorCount;
    paint.colors=Aggregator_colors;

    paint_conseqs.Init();
    paint_conseqs.n_colors=AggregatorColorCount;
    paint_conseqs.colors=Aggregator_colors;

    this->history=history;
    assert(!history->aggregator||history->aggregator==this);
    history->aggregator=this;
    this->undo=0;
    int last_selected_inode=-1;
    for(Item* item=history->steps.next;item!=&history->steps;item=item->next){
	AggregatorHistoryStep* step=GetAggregateByMember(AggregatorHistoryStep,from_history,item);
	if(step==undo){
	    this->undo=undo;
	    break;
	};
	if(!ApplyStep(step))assert(0);
//	last_selected_inode=step->last_selected_inode;
	Validate();
    };
//    if(last_selected_inode>=0){
//	AggregatorNode* node=GetNodeById(last_selected_inode);
//	if(node)selected_node=node;
//    };
    assert(this->undo==undo);
    InitMatches();
    Validate();
    InitPaintTree();
}

void Aggregator::Init(Base* base,IndexPort* port)
{
    assert(base);
    assert(!port||port->owner->src->base==base);

    AggregatorHistory* history=0;

    if(port&&port->proof){
	history=port->proof;
	if(history->aggregator&&history->aggregator!=this){
	    assert(!"Not implemented yet");
	};
    }else{
	history=(AggregatorHistory*)malloc(sizeof(AggregatorHistory));
	assert(history);
	history->Init(port);
	if(port)port->proof=history;
    };
    Init(base,history,0);
}

void AggregatorNode::Delete()
{
    if(!this)return;
    assert(!port);

    assert(!matches_inited);
    assert(forks.Empty());

    while(!antis.Empty()){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,antis.next);
	anti->Delete();
    };

    assert(coninds.Empty());
    assert(cofuncs.Empty());
    if(parent_fork){
	FreeItem(&from_parent_fork);
	parent_fork=0;
    };
    Release(pat);
    ::Delete(paint);

/*
    for(int i=0;i<max_pattern_vars;++i){
	if(namdeps[i]){
	    free(namdeps[i]);
	    namdeps[i]=0;
	};
    };
*/

    free(this);
}

void AggregatorFork::Delete()
{
    assert(branches.Empty());
    FreeItem(&from_parent);
    ::Delete(paint);
    free(this);
}

void Aggregator::DeleteTree(AggregatorNode* &_ap,bool origin)
{
    if(!_ap)return;
    AggregatorNode* ap=_ap;
    _ap=0;
    if(selected_node==ap){
	selected_node=0;
	selected_fork=0;
	selected_line=-1;
    };
    if(ap==src)assert(!dst);

    while(!ap->forks.Empty()){
	AggregatorFork* af=GetAggregateByMember(AggregatorFork,from_parent,ap->forks.next);
	while(!af->branches.Empty()){
	    AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,af->branches.next);
	    assert(bran->parent_fork==af);
	    DeleteTree(bran,false);
	};
	af->Delete();
    };
    if(ap->port){
	HidePort(ap->port);
    };

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	if(nambirth[nam_var]==ap){
	    AggregatorPortVar* &port_var=namer.vars[nam_var].port_var;
	    if(port_var)port_var=0;
	    nambirth[nam_var]=0;
	};
    };

//    AggregatorNode* pnode=ap->parent;
    ClearMatches(ap);
    ap->Delete();
//    if(origin&&pnode){
//	RemoveUnusedVars(pnode);
//    };

}

void Aggregator::Clear()
{
    FreePaintTree();
    DeleteTree(dst);
    DeleteTree(src);
    selected_node=0;
    selected_fork=0;
    selected_line=-1;
    return_fork=0;
    if(ret_comnam_varmap){
	free(ret_comnam_varmap);
	ret_comnam_varmap=0;
    };
    namer.Free();
    namer.Init();
    ClearPorts();
    ret_com_n_vars=-1;
    ret_n_branches=-1;
}

void Aggregator::Free()
{
    Clear();
    FreePaintTree();
    if(history){
	assert(history->aggregator==this);
	if(history->port){
	    history->aggregator=0;
	}else{
	    history->Free();
	    free(history);
	};
    };
}


AggregatorFork* CreateAggregatorFork(AggregatorNode* node)
{
    AggregatorFork* agfork=(AggregatorFork*)malloc(sizeof(AggregatorFork));

    assert(agfork);
    agfork->type=AggregatorPaintable::Fork;
    agfork->parent=node;
    InitItem(&agfork->from_parent,&node->forks);

    InitList(&agfork->branches);

    agfork->paint=0;
    agfork->flag=false;
    agfork->id=-1;

    return agfork;
}

int Aggregator::CompareNamPriorities(int nam_var0,int nam_var1)
{
    if(nam_var0==-1||nam_var1==-1)return nam_var0-nam_var1;
    assert(nam_var0>=0&&nam_var0<n_vars());
    assert(nam_var1>=0&&nam_var1<n_vars());

    int cmp=GetNamLevel(nam_var1)-GetNamLevel(nam_var0);
    if(cmp!=0)return cmp;

    return nam_var1-nam_var0;
}

AggregatorNode* Aggregator::CreateChild(AggregatorNode* parent,Pattern2* chi_pat,const int* parchi_varmap)
{
    assert(parent);
    const int pat_n_vars=(chi_pat?chi_pat->n_vars:0);
    assert(n_vars()>=pat_n_vars&&n_vars()<=max_pattern_vars);
    assert(pat_n_vars==0||parchi_varmap);

    for(int par_var=0;par_var<parent->pat_n_vars();++par_var){
	int chi_var=parchi_varmap[par_var];
	assert(chi_var>=0&&chi_var<pat_n_vars);
    };

    assert(!parent->pat||chi_pat&&CheckForSurjection(parent->pat,parchi_varmap,chi_pat));

    AggregatorNode* chi=::CreateAggregatorNode(chi_pat,base,n_vars());

    chi->parent=parent;
    chi->level=parent->level+1;

    for(int par_var=0;par_var<parent->pat_n_vars();++par_var){
	int chi_var=parchi_varmap[par_var];
	assert(chi_var>=0&&chi_var<chi->pat_n_vars());
	chi->parpat_varmap[par_var]=chi_var;

	chi->pat_vars[chi_var]=ConjugateNodeVars(chi->pat_vars[chi_var],parent->pat_vars[par_var]);
	chi->pat_vars[chi_var].port_var=0;
	chi->pat_vars[chi_var].upstage.Init(chi->pat_vars[chi_var].stage);

	if(parent->patdeps->patdeps[par_var]){
	    for(int pd_var=0;pd_var<parent->pat_n_vars();++pd_var){
		int cd_var=parchi_varmap[pd_var];
		assert(cd_var>=0&&cd_var<chi->pat_n_vars());
		if(parent->patdeps->patdeps[par_var][cd_var]){
		    chi->patdeps->SetPatDep(chi_var,cd_var);
		};
	    };
	};
    };

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int par_var=parent->nampat_varmap[nam_var];
	int chi_var=-1;
	if(par_var>=0){
	    assert(par_var<parent->pat_n_vars());
	    chi_var=parchi_varmap[par_var];
	};
	chi->nampat_varmap[nam_var]=chi_var;
    };

    chi->ret_value=parent->ret_value;

    return chi;
}

void Aggregator::UpdateNamPriorities(AggregatorNode* node)
{
    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var)node->pat_vars[pat_var].nam_var=-1;
    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var<0)continue;
	assert(pat_var<node->pat_n_vars());
	if(CompareNamPriorities(nam_var,node->pat_vars[pat_var].nam_var)>0){
	    node->pat_vars[pat_var].nam_var=nam_var;
	};
    };
    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	assert(node->pat_vars[pat_var].nam_var>=0);
    };
    UpdateDstVarmaps(node);
}

void Aggregator::InitDstVarmaps(AggregatorAntigoal* anti)
{
    for(int i=0;i<anti->dst_n_vars;++i)anti->dstnam_varmap[i]=-1;
    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int dst_var=anti->namdst_varmap[nam_var];
	if(dst_var!=-1){
	    assert(dst_var>=0&&dst_var<anti->dst_n_vars);
	    int& nam_res=anti->dstnam_varmap[dst_var];
	    if(CompareNamPriorities(nam_var,nam_res)>0)nam_res=nam_var;
	};
    };

    for(int i=0;i<anti->dst_n_vars;++i)assert(anti->dstnam_varmap[i]>=0);
}


void Aggregator::UpdateDstVarmaps(AggregatorNode* node)
{
//    InitPatVarmaps(node);
    for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	InitDstVarmaps(anti);
    };
}


bool Aggregator::AddAntigoal(AggregatorNode* node,
			     int src_n_vars,const int* srcnam_varmap,int dst_n_vars,const int* srcdst_varmap,Pattern2* dst)
{
//... Should merge and cut dst first

    assert(!node->inconsistent);

    assert(dst_n_vars>=(dst?dst->n_vars:0)&&dst_n_vars<=max_pattern_vars);

    int srcpat_varmap[src_n_vars];
    UpdateVarmap(src_n_vars,srcnam_varmap,srcpat_varmap,n_vars(),node->pat_n_vars(),node->nampat_varmap,true);


    int srcres_varmap[src_n_vars];
    int patres_varmap[node->pat_n_vars()];
    int dstres_varmap[dst_n_vars];

    int res_n_vars=MergeVarmaps(src_n_vars,srcpat_varmap,srcdst_varmap,
				node->pat_n_vars(),node->pat_n_vars(),dst_n_vars,dst_n_vars,
				srcres_varmap,patres_varmap,dstres_varmap);
    int resnew_varmap[res_n_vars];for(int i=0;i<res_n_vars;++i)resnew_varmap[i]=-1;

    int new_n_vars=0;

    Pattern2* res_pat=0;
    if(dst)res_pat=CreatePattern2([&](std::function<void(Func*,const int*)> cb){
	dst->ListPredicates([&](Func* func,const int* dst_params){
	    const int n_params=func->n_params();
	    int res_params[n_params];
	    for(int i=0;i<n_params;++i)res_params[i]=dstres_varmap[dst_params[i]];
	    bool has=false;
	    if(node->pat)for(int itab=0;itab<node->pat->n_tabs&&!has;++itab){
		Pattern2Table* tab=&node->pat->tabs[itab];
		if(tab->func!=func)continue;
		for(int irow=0;irow<tab->n_rows&&!has;++irow){
		    has=true;
		    for(int col=0;col<n_params&&has;++col){
			int pat_var=tab->rows[irow*n_params+col];
			assert(pat_var>=0&&pat_var<node->pat_n_vars());
			has=(res_params[col]==patres_varmap[pat_var]);
		    };
		};
	    };
	    if(!has){
		int new_params[n_params];
		for(int i=0;i<n_params;++i){
		    int res_var=res_params[i];
		    int& new_var=resnew_varmap[res_var];
		    if(new_var==-1)new_var=new_n_vars++;
		    new_params[i]=new_var;
		};
		cb(func,new_params);
	    };
	    return false;
	});
    });
    if(res_pat){
	assert(new_n_vars==res_pat->n_vars);
    }else{
	if(IsPermutation(node->pat_n_vars(),patres_varmap)){
	    SpreadInconsistency(node,false,true);
	    return true;
	};
    };


    for(int res_var=0;res_var<res_n_vars;++res_var){
	if(resnew_varmap[res_var]<0)resnew_varmap[res_var]=new_n_vars++;
    };
    assert(new_n_vars==res_n_vars);

    AggregatorAntigoal* anti=(AggregatorAntigoal*)malloc(sizeof(AggregatorAntigoal));
    assert(anti);
    anti->type=AggregatorPaintable::Antigoal;
    anti->paint=0;
    anti->node=node;
    anti->inconsistent=true;
    anti->dst=res_pat;
    anti->dst_n_vars=res_n_vars;
    for(int i=0;i<anti->dst_n_vars;++i)anti->dstnam_varmap[i]=-1;

    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	int dst_var=patres_varmap[pat_var];
	if(dst_var<0){
	    dst_var=res_n_vars++;
	    resnew_varmap[dst_var]=dst_var;
	}else{
	    dst_var=resnew_varmap[dst_var];
	};
	anti->patdst_varmap[pat_var]=dst_var;
    };

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	anti->namdst_varmap[nam_var]=-1;
    };

    for(int src_var=0;src_var<src_n_vars;++src_var){
	int res_var=srcres_varmap[src_var];
	if(res_var<0)continue;
	assert(res_var<res_n_vars);
	int new_var=resnew_varmap[res_var];
	assert(new_var>=0&&new_var<res_n_vars);

	int nam_var=srcnam_varmap[src_var];
	assert(nam_var>=0&&nam_var<n_vars());
	assert(anti->namdst_varmap[nam_var]==-1||anti->namdst_varmap[nam_var]==new_var);
	anti->namdst_varmap[nam_var]=new_var;
    };

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int pat_var=node->nampat_varmap[nam_var];
	int& dst_var=anti->namdst_varmap[nam_var];

	if(pat_var>=0){
	    assert(pat_var<node->pat_n_vars());
	    if(dst_var<0)dst_var=anti->patdst_varmap[pat_var];
	    assert(dst_var==anti->patdst_varmap[pat_var]);
	}else if(dst_var==-1)continue;
	assert(dst_var>=0&&dst_var<anti->dst_n_vars);
    };

    InitDstVarmaps(anti);

    InitItem(&anti->from_node,&node->antis);


    return true;
}

bool Aggregator::AddAntigoal(AggregatorNode* chi_node,AggregatorAntigoal* par_anti)
{
    AggregatorNode* par_node=par_anti->node;
    assert(par_node!=chi_node);

    return AddAntigoal(chi_node,n_vars(),GetIdentityVarmap(),par_anti->dst_n_vars,par_anti->namdst_varmap,par_anti->dst);
}


AggregatorHistoryLink* Aggregator::CreateLink(AggregatorAntigoal* anti)
{
    AggregatorNode* node=anti->node;
    int dstpat_dups[anti->dst_n_vars];for(int i=0;i<anti->dst_n_vars;++i)dstpat_dups[i]=0;
    int dst_n_vars=anti->dst_pat_n_vars();
    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	int dst_var=anti->patdst_varmap[pat_var];
	if(dst_var>=0&&dst_var<anti->dst_n_vars){
	    ++dstpat_dups[dst_var];
	    if(dstpat_dups[dst_var]>1&&dst_var>=dst_n_vars)dst_n_vars=dst_var+1;
	};
    };

    int srcnam_varmap[n_vars()];
    int src_n_vars=0;
    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int dst_var=anti->namdst_varmap[nam_var];
	if(dst_var<0||dst_var>=dst_n_vars)continue;
	int pat_var=node->nampat_varmap[nam_var];
	int src_var=src_n_vars++;
	srcnam_varmap[src_var]=nam_var;
    };

    AggregatorHistoryLink* link=AggregatorHistoryLink::Create(src_n_vars,node->id);
    assert(link);
    link->com_n_vars=src_n_vars;
    link->dst_n_vars=dst_n_vars;
    link->dst=AddRef(anti->dst);
    for(int src_var=0;src_var<src_n_vars;++src_var){
	int nam_var=srcnam_varmap[src_var];
	link->srcdst_varmap[src_var]=anti->namdst_varmap[nam_var];
	link->vars()[src_var]=namer.vars[nam_var].var->AddRef();
    };
    return link;
}


bool Aggregator::Enter(const char* text)
{
LOG("Aggregator::Enter: %s",text)ENDL;

    ClearHistoryTail();

    assert(paint.selected()&&paint.selected()->input);

    AggregatorNode* node=0;

    if(paint.selected()->parent!=&paint.root){
	if(paint.selected()->parent){
	    AggregatorPaintable* ap=(AggregatorPaintable*)paint.selected()->parent->user_data;
	    assert(ap->type==AggregatorPaintable::Node);
	    node=(AggregatorNode*)ap;
	    assert(node!=src);
	};
    };

    const char* p=text;
    const char* end=text+strlen(p);
    ParseSpace(p,end);

    const char* p1=p;

    bool rename=false;
    bool alias=false;
    bool unref=false;
    if(ParseString(p1,end,"rename"))rename=true;
    else if(ParseString(p1,end,"alias"))rename=alias=true;
    else if(ParseString(p1,end,"unref"))rename=unref=true;
    if(rename&&ParseSpace(p1,end)){
	Var* var_params[2];
	uint32_t n;
	const char* p0=p1;
	if(!ParseName(p1,end)&&!Parse_uint32_Base10(p1,end,&n))return false;
	var_params[0]=GetVar(p0,p1);
	assert(var_params[0]);
	ParseSpace(p1,end);
	var_params[1]=0;
	int n_params=1;
	if(!unref){
	    if(!ParseChar(p1,end,'=')){ReleaseVar(var_params[0]);return false;};
	    ParseSpace(p1,end);
	    p0=p1;
	    if(!ParseName(p1,end)&&!Parse_uint32_Base10(p1,end,&n)){ReleaseVar(var_params[0]);return false;}
	    var_params[1]=GetVar(p0,p1);
	    assert(var_params[1]);
	    ParseSpace(p1,end);
	    n_params=2;
	};
//	if(!ParseEquation(p1,end,n_params,var_params))return false;
//	ParseSpace(p1,end);
//	if(p1==end&&n_params==2){
	bool valid=(p1==end);
	int old_nam=namer.FindVar(var_params[0]);
	if(valid){
	    if(old_nam<0||old_nam>=n_vars()){LOG("Unknown var")valid=false;}
	}
	if(valid){
	    if(unref&&!CanUnref(node?node:dst,old_nam)){LOG("Can't unref")valid=false;}
	};
	if(valid){
	    AggregatorHistoryStep* step=history->AddStep_Rename(node?node->id:dst->id,var_params[0],var_params[1],alias);
	    if(step){
		if(ApplyStep(step)){
		    FreePaintTree();
		    InitMatches();
		    InitPaintTree();
		    Validate();
		    input=false;
		    for(int i=0;i<n_params;++i)ReleaseVar(var_params[i]);
		    return true;
		}else{
		    history->DelStepsSince(step);
		};
	    };
	};
	for(int i=0;i<n_params;++i)ReleaseVar(var_params[i]);
	return false;
    };

    p1=p;
    if(node){
	if(!ParseString(p1,end,"assume")||!ParseSpace(p1,end))return false;
    };
    AggregatorHistoryLink* link=AggregatorHistoryLink::Create(node?node->id:-1,p1,end);
    if(link){
	if(p1!=end){
	    link->Delete();
	    LOG()return false;
	};

	AggregatorHistoryStep* step=(node?history->AddStep_Assume(link):(AggregatorHistoryStep*)history->AddStep_SrcUpgrade(link));
	assert(step);
	if(!ApplyStep(step))assert(0);
	ReleaseUnusedVars();
	FreePaintTree();
	InitMatches();
	Validate();
	InitPaintTree();
	input=false;
	return true;
    };

/*
    if(node&&ParseString(p1,end,"assume")&&ParseSpace(p1,end)){
	AggregatorHistoryLink* link=AggregatorHistoryLink::Create(node->id,p1,end);
	if(link){

	    AggregatorHistoryStep* step=history->AddStep_Assume(link);
	    assert(step);

	    if(!ApplyStep(step))assert(0);
	    FreePaintTree();
	    InitMatches();
	    Validate();
	    InitPaintTree();
	    input=false;
	    return true;
	};
	//...
	return false;
    };
*/

/*
    Func* func;
    Var* var_params[max_func_params];
    int n_params=max_func_params;

    if(ParsePredicate(p,end,func,var_params,max_func_params)){
	n_params=func->n_params();
    }else if(ParseEquation(p,end,n_params,var_params)){
	func=0;
	for(int i=0;i<n_params;){
	    bool has=false;
	    for(int j=0;j<i&&!has;++j)has=(var_params[i]==var_params[j]);
	    if(has){
		ReleaseVar(var_params[i]);
		var_params[i]=var_params[--n_params];
	    }else{
		++i;
	    };
	};
	if(n_params==1){
	    ReleaseVar(var_params[0]);
	    return false;
	};
    }else{
	return false;
    };

    ParseSpace(p,end);

    bool valid=(p==end);

    AggregatorHistoryStep* step=0;
    if(node){
//	assert(!"Goals are deprecated");
    }else{
	step=history->AddStep_SrcLine(func,n_params,var_params);
    };
    for(int i=0;i<n_params;++i)ReleaseVar(var_params[i]);
    if(step){
	if(ApplyStep(step)){
	    ReleaseUnusedVars();
	    assert(dst);
	    FreePaintTree();
	    InitMatches();
	    if(!selected_node)SelectNode(dst);
	    Validate();
	    InitPaintTree();
	    input=false;
	    return true;
	}else{
	    history->DelStepsSince(step);
	};
    };
*/
    return false;
}


void Aggregator::Apply(AggregatorNode* node,AggregatorMatch* match,IndexPort* port)
{
    const int n_branches=match->n_branches();
    Index2* index=match->conind->index;
    IndexFork* fork=match->fork;

    assert(!port||port->owner==match->fork);

    const int ind_n_vars=fork->src->n_vars();

    Var* com_vars[fork->com_n_vars];
    for(int ind_var=0;ind_var<ind_n_vars;++ind_var){
	int pat_var=match->conind->indpat_varmap[ind_var];
	assert(pat_var>=0&&pat_var<node->pat_n_vars());
	int nam_var=node->pat_vars[pat_var].nam_var;
//	int nam_var=match->conind->indnam_varmap[ind_var];
	assert(nam_var>=0&&nam_var<namer.n_used_vars);
	com_vars[ind_var]=namer.vars[nam_var].var->AddRef();
    };
    while(namer.n_vars<=namer.n_used_vars+(fork->com_n_vars-ind_n_vars))namer.AddNumericVar();
    for(int inew=0;inew<fork->com_n_vars-ind_n_vars;++inew){
	com_vars[ind_n_vars+inew]=namer.vars[namer.n_used_vars+inew].var;
    };

    int single_ibranch=0;
    if(fork->n_branches>1){
	single_ibranch=-1;
	for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	    AggregatorMatch::Branch* bran=&match->branches[ibranch];
	    if(bran->cases.Empty())continue;
	    if(single_ibranch>=0){assert(!"Applying inconsistent");return;}
	    single_ibranch=ibranch;
	};
    };

//    int single_ibranch=(match->ibranch>=0?match->ibranch:(fork->n_branches==1?0:-1));

    ClearHistoryTail();
    AggregatorHistoryStep_Fork* step=history->AddStep_Fork(node->id,fork,single_ibranch,com_vars,port);
    if(step){
	step->port=port;
	FreePaintTree();
	node->selected_coline=0;
	if(!ApplyStep(step)){
LOG("ApplyStep %d failed!",step->id);
assert(0);
	    history->DelStepsSince(step);
	};
	InitMatches();
	InitPaintTree();
	Validate();
    };
}

void Aggregator::ApplyInconsistency(AggregatorNode* node,AggregatorMatchCase* mc0,AggregatorMatchCase* mc1)
{
    assert(mc0->match==mc1->match&&mc0->ibranch!=mc1->ibranch);
    AggregatorMatch* match=mc0->match;

    ClearHistoryTail();
    AggregatorHistoryStep_Inconsistency* step=history->AddStep_Inconsistency(node->id,match->fork,mc0->ibranch,mc1->ibranch);
    assert(step);
    for(int ind_var=0;ind_var<match->fork->src->n_vars();++ind_var){
	int pat_var=match->conind->indpat_varmap[ind_var];
	assert(pat_var>=0&&pat_var<node->pat_n_vars());
	int nam_var=node->pat_vars[pat_var].nam_var;
	assert(nam_var>=0&&nam_var<n_vars());
	step->ind_vars[ind_var]=namer.vars[nam_var].var->AddRef();
    };
    for(int side=0;side<2;++side){
	AggregatorMatchCase* mc=(side?mc1:mc0);
	assert(step->ibranches[side]==mc->ibranch);
	int dst_n_vars=match->fork->branches[mc->ibranch].dst_n_vars;
	for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	    int pat_var=mc->dstpat_varmap[dst_var];
	    assert(pat_var>=0&&pat_var<node->pat_n_vars());
	    int nam_var=node->pat_vars[pat_var].nam_var;
	    assert(nam_var>=0&&nam_var<n_vars());
	    step->dst_vars[side][dst_var]=namer.vars[nam_var].var->AddRef();
	};
    };
    FreePaintTree();
    if(!ApplyStep(step)){
	history->DelStepsSince(step);
    };
    InitMatches();
    InitPaintTree();
    Validate();
}

void Aggregator::RemovePredicate0(AggregatorNode* node,int fact_itab,int fact_irow)
{//should allow parent have deleting predicate and associated names

    assert(node->pat&&fact_itab>=0&&fact_itab<node->pat->n_tabs);
    assert(fact_irow>=0&&fact_irow<node->pat->tabs[fact_itab].n_rows);

    int fact_oldnew_varmap[node->pat_n_vars()];

    Pattern2* new_fact=CreatePattern2RemoveRow(node->pat,fact_itab,fact_irow,fact_oldnew_varmap);

    Pattern2* old_fact=node->pat;
    Pattern2Table* old_fact_tab=&old_fact->tabs[fact_itab];
    const int* old_fact_row=0;
    Pattern2Table* new_fact_tab=0;

    Func* func=old_fact_tab->func;
    const int n_cols=func->n_params();

    old_fact_row=old_fact_tab->rows+fact_irow*old_fact_tab->n_cols;
    if(new_fact)for(int itab=0;itab<new_fact->n_tabs;++itab){
	Pattern2Table* tab=&new_fact->tabs[itab];
	if(tab->func==func)new_fact_tab=tab;
    };

    ListChilds(node,[&](AggregatorNode* cnode){

	int chi_fact_row[n_cols];

	for(int col=0;col<n_cols;++col){
	    int old_pat=old_fact_row[col];
	    int chi_pat=cnode->parpat_varmap[old_pat];
	    assert(chi_pat>=0&&chi_pat<cnode->pat_n_vars());
	    chi_fact_row[col]=chi_pat;
	};

	int chi_fact_itab=-1,chi_fact_irow=-1;

	Pattern2Table* chi_fact_tab=0;

	assert(cnode->pat);

	for(int itab=0;itab<cnode->pat->n_tabs;++itab){
	    Pattern2Table* tab=&cnode->pat->tabs[itab];
	    if(tab->func!=func)continue;
	    chi_fact_itab=itab;
	    chi_fact_tab=tab;
	    if(fact_irow>=0){
		for(int irow=0;irow<tab->n_rows;++irow){
		    bool compatible=true;
		    for(int col=0;col<n_cols&&compatible;++col){
			compatible=(chi_fact_row[col]==tab->rows[irow*n_cols+col]);
		    };
		    if(compatible){
			assert(chi_fact_irow==-1);
			chi_fact_irow=irow;
		    };
		};
	    };
	};
	assert(chi_fact_irow>=0);

	bool parpat_aliases=false;
	for(int irow=0;irow<old_fact_tab->n_rows;++irow){
	    if(irow==fact_irow)continue;
	    parpat_aliases=true;
	    for(int col=0;col<n_cols&&parpat_aliases;++col){
		int old_var=old_fact_tab->rows[irow*n_cols+col];
		int chi_var=cnode->parpat_varmap[old_var];
		parpat_aliases=(chi_var==chi_fact_row[col]);
	    };
	};

	if(parpat_aliases)chi_fact_irow=-1;

	if(chi_fact_irow>=0){
	    RemovePredicate0(cnode,chi_fact_itab,chi_fact_irow);
	};

	return false;
    });


    const int old_pat_n_vars=node->pat_n_vars();
    const int new_pat_n_vars=(new_fact?new_fact->n_vars:0);
    AggregatorPatDeps* new_patdeps=0;
    if(new_fact)new_patdeps=AggregatorPatDeps::Create(node->patdeps,fact_oldnew_varmap,new_fact);


    ClearMatches(node);

    AggregatorNodeVar new_pat_vars[new_pat_n_vars];
    for(int old_var=0;old_var<old_pat_n_vars;++old_var){
	int new_var=fact_oldnew_varmap[old_var];
	AggregatorNodeVar* anv=&node->pat_vars[old_var];
	if(new_var>=0){
	    new_pat_vars[new_var]=*anv;
	}else{
	    if(anv->port_var)anv->port_var->Hide();
	};
    };
    for(int new_var=0;new_var<new_pat_n_vars;++new_var){
	node->pat_vars[new_var]=new_pat_vars[new_var];
	if(node->pat_vars[new_var].port_var)node->pat_vars[new_var].port_var->owner_pat_var=new_var;
    };


    node->pat=new_fact;
    Release(old_fact);

    if(node->parent){
	UpdateVarmap(node->parent->pat_n_vars(),node->parpat_varmap,old_pat_n_vars,new_pat_n_vars,fact_oldnew_varmap);
    };

    UpdateVarmap(n_vars(),node->nampat_varmap,old_pat_n_vars,new_pat_n_vars,fact_oldnew_varmap);

    node->patdeps->Delete();
    node->patdeps=new_patdeps;


/*
    AggregatorNodeVar old_pat_vars[old_pat_n_vars];
    for(int old_var=0;i<old_pat_n_vars;++i){
	old_pat_vars[i]=node->pat_vars[i];
    };


    for(int old_var=0;old_var<old_pat_n_vars;++old_var){
	int new_var=fact_oldnew_varmap[old_var];
	if(new_var>=0)node->pat_vars[new_var]=old_pat_vars[old_var];
    };
*/



    for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);

	bool ant_refs[anti->dst_n_vars];for(int i=0;i<anti->dst_n_vars;++i)ant_refs[i]=(anti->dst&&i<anti->dst->n_vars);
	for(int old_var=0;old_var<old_pat_n_vars;++old_var){
	    int dst_var=anti->patdst_varmap[old_var];
	    assert(dst_var>=0&&dst_var<anti->dst_n_vars);
	    int new_var=fact_oldnew_varmap[old_var];
	    if(new_var>=0)ant_refs[dst_var]=true;
	};
	int ant_oldnew_varmap[anti->dst_n_vars];
	int ant_n_vars=0;
	for(int i=0;i<anti->dst_n_vars;++i)ant_oldnew_varmap[i]=(ant_refs[i]?ant_n_vars++:-1);

	int new_patdst[new_pat_n_vars];for(int i=0;i<new_pat_n_vars;++i)new_patdst[i]=-1;
	for(int old_var=0;old_var<old_pat_n_vars;++old_var){
	    int new_var=fact_oldnew_varmap[old_var];
	    if(new_var<0)continue;
	    assert(new_var<new_pat_n_vars);
	    int old_ant=anti->patdst_varmap[old_var];
	    new_patdst[new_var]=ant_oldnew_varmap[old_ant];
	};

	int new_namdst[n_vars()];

	UpdateVarmap(n_vars(),anti->namdst_varmap,new_namdst,anti->dst_n_vars,ant_n_vars,ant_oldnew_varmap,true);

	CopyArray(new_pat_n_vars,new_patdst,anti->patdst_varmap);
	CopyArray(n_vars(),new_namdst,anti->namdst_varmap);

	anti->dst_n_vars=ant_n_vars;

	InitDstVarmaps(anti);
    };

    ListChilds(node,[&](AggregatorNode* cnode){
	int old_parpat[old_pat_n_vars];
	for(int i=0;i<old_pat_n_vars;++i)old_parpat[i]=cnode->parpat_varmap[i];
	for(int old_var=0;old_var<old_pat_n_vars;++old_var){
	    int new_var=fact_oldnew_varmap[old_var];
	    if(new_var>=0)cnode->parpat_varmap[new_var]=old_parpat[old_var];
	};
	return false;
    });

}


void Aggregator::RemovePredicate1(AggregatorNode* node,int fact_itab,int fact_irow)
{
    RemovePredicate0(node,fact_itab,fact_irow);

//...remove unused vars in ancestors
//    ReleaseUnusedVars(); //will happen in ApplyStep after UpdateStages
//    Validate();
}

void Aggregator::RemovePredicate(AggregatorNode* node,int fact_itab,int fact_irow)
{
    assert(history);
    Var* var_params[max_func_params];
    Func* func;
    assert(node->pat&&fact_itab>=0&&fact_itab<node->pat->n_tabs);

    assert(node->pat&&fact_itab>=0&&fact_itab<node->pat->n_tabs);
    Pattern2Table* tab=&node->pat->tabs[fact_itab];
    func=tab->func;
    assert(fact_irow>=0&&fact_irow<tab->n_rows);
    for(int i=0;i<tab->n_cols;++i){
	int pat_var=tab->rows[fact_irow*tab->n_cols+i];
	int nam_var=node->pat_vars[pat_var].nam_var;
	assert(nam_var>=0&&nam_var<n_vars());
	var_params[i]=namer.vars[nam_var].var;
    };

    ClearHistoryTail();
    AggregatorHistoryStep_DelPredicate* step=history->AddStep_DelPredicate(node->id,func,var_params);
    assert(step);
    if(!ApplyStep(step))assert(false);
}

void Aggregator::UpdateNames(bool append_only)
{
    if(append_only){
	assert(namer.n_used_vars>=namer.old_n_used_vars);
	assert(IsIdentity(namer.old_n_used_vars,namer.oldnew_varmap));
	for(int i=namer.old_n_used_vars;i<namer.n_used_vars;++i)nambirth[i]=0;
	auto f=[&](AggregatorNode* node){
	    for(int i=namer.old_n_used_vars;i<namer.n_used_vars;++i){
		node->nampat_varmap[i]=-1;
		for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
		    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
		    anti->namdst_varmap[i]=-1;
		};
	    };
	    return false;
	};
	f(src);
	ListTree(dst,f,nullptr,true);
	namer.Update();
	for(int i=0;i<n_vars();++i){
	    if(namer.vars[i].port_var)namer.vars[i].port_var->nam_var=i;
	};
	return;
    };

    AggregatorNode* old_nambirth[namer.old_n_used_vars];CopyArray(namer.old_n_used_vars,nambirth,old_nambirth);
    for(int i=0;i<namer.n_used_vars;++i)nambirth[i]=0;
    for(int old_nam=0;old_nam<namer.old_n_used_vars;++old_nam){
	int new_nam=namer.oldnew_varmap[old_nam];
	if(new_nam>=0){
	    assert(new_nam<namer.n_used_vars);
	    assert(!nambirth[new_nam]||nambirth[new_nam]==old_nambirth[old_nam]);
	    nambirth[new_nam]=old_nambirth[old_nam];
	};
    };

    if(ret_comnam_varmap){
	UpdateVarmap(ret_com_n_vars,ret_comnam_varmap,namer.old_n_used_vars,namer.n_used_vars,namer.oldnew_varmap,false);
    };

    auto UpdateNamval=[&](int* namval){
	int new_namval[namer.n_used_vars];
	for(int i=0;i<n_vars();++i)new_namval[i]=-1;

	for(int old_nam=0;old_nam<namer.old_n_used_vars;++old_nam){
	    int new_nam=namer.oldnew_varmap[old_nam];
	    int old_val=namval[old_nam];
	    if(new_nam>=0){
		if(old_val>=0){
		    assert(new_namval[new_nam]==-1||new_namval[new_nam]==old_val);
		    new_namval[new_nam]=old_val;
		};
	    }else{
		assert(old_val==-1);
	    };
	};
	for(int new_nam=0;new_nam<namer.n_used_vars;++new_nam){
	    namval[new_nam]=new_namval[new_nam];
	};
    };

    auto f=[&](AggregatorNode* node){

	UpdateNamval(node->nampat_varmap);

	for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	    int& nam_var=node->pat_vars[pat_var].nam_var;
	    assert(nam_var>=0&&nam_var<namer.old_n_used_vars);
	    nam_var=namer.oldnew_varmap[nam_var];
	};

//	UpdateVarmap(node->pat_n_vars(),node->patnam_varmap,namer.old_n_used_vars,namer.n_used_vars,namer.oldnew_varmap);

	for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);

	    UpdateNamval(anti->namdst_varmap);
	    UpdateVarmap(anti->dst_n_vars,anti->dstnam_varmap,namer.old_n_used_vars,namer.n_used_vars,namer.oldnew_varmap);
	};

	ClearMatches(node);//due to AggregatorConind::indnam_varmap and etc
	return false;
    };
    f(src);
    ListTree(dst,f,nullptr,true);
    namer.Update();
    for(int i=0;i<n_vars();++i){
	if(namer.vars[i].port_var)namer.vars[i].port_var->nam_var=i;
    };
}


void Aggregator::RelevelTree(AggregatorNode* node)
{
    int level=(node->parent?node->parent->level+1:0);
    if(level!=node->level){
	node->level=level;
	ListChilds(node,[&](AggregatorNode* cnode){RelevelTree(cnode);return false;});
    };
}

AggregatorNode* Aggregator::MergeChildIntoParent(AggregatorNode* pnode,AggregatorNode* cnode,bool join)
{
//LOG("MergeChildIntoParent join=%d pnode->id=%d cnode->id=%d",join,pnode->id,cnode->id)ENDL
//LOG("pnode->port=%p cnode->port=%p",pnode->port,cnode->port)ENDL
    assert(cnode->parent==pnode);

//    assert(!cnode->parent_fork);
    AggregatorFork* agfork=cnode->parent_fork;
    assert(agfork&&agfork->parent==pnode);//must keep so that modifications to pnode can be reflected in cnode before the move

    if(join){
	if(pnode->port){
	    JoinPortFromParent(cnode);
	}else{
	    assert(!cnode->port);
	};
    };

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	if(nambirth[nam_var]==pnode){
	    nambirth[nam_var]=cnode;
	};
    };

    FreeItem(&cnode->from_parent_fork);
    cnode->parent_fork=0;
    assert(agfork->branches.Empty());
    agfork->Delete();

    cnode->parent=pnode->parent;
    if(pnode->parent_fork){
	cnode->parent_fork=pnode->parent_fork;
	InitItem(&cnode->from_parent_fork,&pnode->from_parent_fork);
	FreeItem(&pnode->from_parent_fork);
	pnode->parent_fork=0;
    };
    RelevelTree(cnode);


    int old_parpat[pnode->pat_n_vars()+cnode->pat_n_vars()];
    int old_parnam[pnode->pat_n_vars()+cnode->pat_n_vars()];

    CopyArray(pnode->pat_n_vars(),cnode->parpat_varmap,old_parpat);
    for(int i=0;i<pnode->pat_n_vars();++i)old_parnam[i]=pnode->pat_vars[i].nam_var;

    int ext_n_vars=0;
    {
	bool patrefs[cnode->pat_n_vars()];for(int i=0;i<cnode->pat_n_vars();++i)patrefs[i]=false;
	for(int par_var=0;par_var<pnode->pat_n_vars();++par_var){
	    int pat_var=cnode->parpat_varmap[par_var];
	    if(pat_var>=0&&pat_var<cnode->pat_n_vars())patrefs[pat_var]=true;
	};
	for(int pat_var=0;pat_var<cnode->pat_n_vars();++pat_var){
	    if(!patrefs[pat_var]){
		int nam_var=cnode->pat_vars[pat_var].nam_var;
		assert(nam_var>=0&&nam_var<n_vars());
		old_parpat[pnode->pat_n_vars()+ext_n_vars]=pat_var;
		old_parnam[pnode->pat_n_vars()+ext_n_vars]=nam_var;
		++ext_n_vars;
	    };
	};
    }

    if(pnode->parent){//pnode->parent==cnode->parent
	for(int i=0;i<pnode->parent->pat_n_vars();++i)cnode->parpat_varmap[i]=old_parpat[pnode->parpat_varmap[i]];
    };

    if(cnode->ret_value!=pnode->ret_value){
	assert(pnode->ret_value==-1||cnode->ret_value==-2);
	ListTree(pnode,[&](AggregatorNode* ccnode){
	    if(ccnode->ret_value==pnode->ret_value){
		ccnode->ret_value=cnode->ret_value;
	    }else{
		assert(ccnode->ret_value==-2);
	    };
	    return false;
	},nullptr,false);
    };

    while(!pnode->forks.Empty()){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,pnode->forks.next);
	FreeItem(&fork->from_parent);
	InitItem(&fork->from_parent,&cnode->forks);
	fork->parent=cnode;
	for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	    AggregatorNode* ccnode=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    ListTree(ccnode,[&](AggregatorNode* dnode){
		if(cnode->port&&dnode->port){
		    assert(dnode->port!=cnode->port);
		    if(!join){
			AggregatorPortNode* old_port=dnode->port;
			AggregatorPortNode* new_port=0;
			new_port=CreatePort();
			for(int pat_var=0;pat_var<dnode->pat_n_vars();++pat_var){
			    AggregatorNodeVar* anv=&dnode->pat_vars[pat_var];
			    AggregatorPortNodeVar* old_pnv=anv->port_var;
			    if(old_pnv){
				AggregatorPortNodeVar* new_pnv=new_port->CreateVar();
				assert(new_pnv);
				assert(old_pnv->owner_pat_var==pat_var);
				new_pnv->owner_pat_var=pat_var;
				new_pnv->definer.Init(old_pnv->definer.var);
				old_pnv->owner_pat_var=-1;
				anv->port_var=new_pnv;
			    };
			};
			new_port->anode=dnode;
			old_port->anode=0;
			dnode->port=new_port;
			AggregatorPortNode* argv[2]={cnode->port,old_port};
			CreatePortFunc(dnode->port,true,2,argv);
			HidePort(old_port,true);
		    };
		};
		if(cnode->ret_value!=-1&&cnode->ret_value!=dnode->ret_value){
		    if(dnode->ret_value==-1)dnode->ret_value=cnode->ret_value;
		    else dnode->ret_value=-2;
		};
		return false;
	    },nullptr,true);

	    UpgradeNodeMerging(ccnode,n_vars(),GetIdentityVarmap(),cnode->pat_n_vars(),cnode->nampat_varmap,cnode->pat,
			       [&](int i){return &cnode->pat_vars[i];});

	    ccnode->parent=cnode;

	    int new_parpat[cnode->pat_n_vars()];
	    assert(new_parpat);
	    for(int i=0;i<cnode->pat_n_vars();++i)new_parpat[i]=-1;
	    for(int par_var=0;par_var<pnode->pat_n_vars()+ext_n_vars;++par_var){
		int nam_var=old_parnam[par_var];
		int pat_var=old_parpat[par_var];
		assert(nam_var>=0&&nam_var<n_vars());
		assert(pat_var>=0&&pat_var<cnode->pat_n_vars());

		int chi_var=ccnode->nampat_varmap[nam_var];
		assert(chi_var>=0&&chi_var<ccnode->pat_n_vars());
		assert(new_parpat[pat_var]==-1||new_parpat[pat_var]==chi_var);
		new_parpat[pat_var]=chi_var;
	    };

	    CopyArray(cnode->pat_n_vars(),new_parpat,ccnode->parpat_varmap);
	};
    };

    assert(pnode!=src);
    if(pnode->port){
	//...
	LOG("join=%d",join)ENDL
	assert(!"Not implemented yet or refactored out?");
    };
    ClearMatches(pnode);
    pnode->Delete();
    if(pnode==dst){
	dst=cnode;
    };
    return cnode;
}

AggregatorNode* Aggregator::MergeSingleBranchIntoParent(AggregatorFork* fork)
{
    assert(1==GetListSize(&fork->branches));
    AggregatorNode* pnode=fork->parent;
    AggregatorNode* cnode=GetAggregateByMember(AggregatorNode,from_parent_fork,fork->branches.next);

    AggregatorNode* res=MergeChildIntoParent(pnode,cnode,true);
    return res;
}


bool Aggregator::DelSelected()
{
    if(!selected_node)return false;
    if(selected_fork){
	assert(selected_fork->parent==selected_node);

	assert(history&&selected_fork->id>=0);
	ClearHistoryTail();
	AggregatorHistoryStep_DelTree* step=history->AddStep_DelTree(-1,selected_fork->id);
	if(!step)return false;
	FreePaintTree();
	if(!ApplyStep(step))return assert(false);
	InitMatches();
	Validate();
	InitPaintTree();
	return true;
    };
    if(selected_anti){
	assert(selected_anti->node==selected_node);

	int patnam_dups[selected_node->pat_n_vars()];for(int i=0;i<selected_node->pat_n_vars();++i)patnam_dups[i]=0;
	for(int nam_var=0;nam_var<n_vars();++nam_var){
	    int pat_var=selected_node->nampat_varmap[nam_var];
	    if(pat_var>=0&&pat_var<selected_node->pat_n_vars())++patnam_dups[pat_var];
	};

	int src_n_vars=0;
	int dst_n_vars=selected_anti->dst_pat_n_vars();
	int srcnam_varmap[n_vars()];
	int srcdst_varmap[n_vars()];
	for(int nam_var=0;nam_var<n_vars();++nam_var){
	    int dst_var=selected_anti->namdst_varmap[nam_var];
	    if(dst_var>=0&&dst_var<selected_anti->dst_n_vars){
		int pat_var=selected_node->nampat_varmap[nam_var];
		if(dst_var<selected_anti->dst_pat_n_vars()||pat_var>=0&&pat_var<selected_node->pat_n_vars()&&patnam_dups[pat_var]>1){
		    srcnam_varmap[src_n_vars]=nam_var;
		    srcdst_varmap[src_n_vars]=dst_var;
		    ++src_n_vars;
		    if(dst_n_vars<=dst_var)dst_n_vars=dst_var+1;
		};
	    };
	};

	AggregatorHistoryLink* link=AggregatorHistoryLink::Create(src_n_vars,selected_node->id);
	link->com_n_vars=src_n_vars;
	link->dst_n_vars=dst_n_vars;
	link->dst=AddRef(selected_anti->dst);
	for(int src_var=0;src_var<src_n_vars;++src_var){
	    int nam_var;
	    link->srcdst_varmap[src_var]=srcdst_varmap[src_var];
	    link->vars()[src_var]=namer.vars[srcnam_varmap[src_var]].var->AddRef();
	};
	AggregatorHistoryStep_DelAntigoal* step=history->AddStep_DelAntigoal(link);
	assert(step);
	FreePaintTree();
	if(!ApplyStep(step))return assert(false);
	ReleaseUnusedVars();
	InitMatches();
	Validate();
	InitPaintTree();
	return true;
    };
    if(selected_line<0){
	if(!selected_node->inconsistent)return false;
	ClearHistoryTail();
	AggregatorHistoryStep_DelTree* step=history->AddStep_DelTree(selected_node->id,-1);
	if(!step)return false;
	FreePaintTree();
	if(!ApplyStep(step))return assert(false);
	InitMatches();
	Validate();
	InitPaintTree();
	return true;
    };
    int iline=-1;
    bool res=false;

    if(selected_node->inconsistent||selected_node->matches_inconsistent){
	if(++iline==selected_line)return false;
    };
//    if(selected_node->ret_value!=-1&&!(selected_node->parent&&selected_node->parent->ret_value==selected_node->ret_value)){
//	if(++iline==selected_line)return false;
//    };

    ListEquations(selected_node,[&](int n_params,const int* nam_params){
	if(++iline!=selected_line)return false;
//	FreePaintTree();
	assert(n_params>1);

//	assert(!"Not implemented");
	LOG("Equation deleting is not implemented")ENDL

//	RemoveEquation(selected_node,pat_var);
	return true;
    });
    ListPredicates(selected_node,[&](int fact_itab,int fact_irow){
	if(++iline!=selected_line)return false;
	FreePaintTree();
	RemovePredicate(selected_node,fact_itab,fact_irow);
	return res=true;
    });
    if(!res)return false;
    if(selected_line>=CountLines(selected_node,true))selected_line=CountLines(selected_node,true)-1;
    ReleaseUnusedVars();
    InitMatches();
    Validate();
    InitPaintTree();
    return true;
}

bool Aggregator::ToggleSelected()
{
    if(!selected_node||selected_fork||selected_line<0)return false;
    if(selected_node->selected_line==selected_line)selected_node->selected_line=-1;
    else selected_node->selected_line=selected_line;

    FreePaintTree();
    InitPaintTree();
    return true;
}

bool Aggregator::ListChilds(AggregatorNode* node,std::function<bool(AggregatorNode*)> callback)
{
    for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	    AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    if(callback(bran))return true;
	};
    };
    if(node==src&&src!=dst){
	if(dst&&callback(dst))return true;
    };
    return false;
}

void Aggregator::GetPatAliases(AggregatorNode* node,int* patnam_dups,int* patnam_data,int** ret_patnam_vars)
{
    for(int i=0;i<node->pat_n_vars();++i)patnam_dups[i]=0;

    int patnam_vars[node->pat_n_vars()][n_vars()];

    for(int nam_var=0;nam_var<n_vars();++nam_var){
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var<0)continue;
	assert(pat_var<node->pat_n_vars());
	if(node->parent){
	    int par_var=node->parent->nampat_varmap[nam_var];
	    if(par_var>=0){
		assert(par_var<node->parent->pat_n_vars());
		assert(node->parpat_varmap[par_var]==pat_var);
		if(node->parent->pat_vars[par_var].nam_var!=nam_var)continue;
	    };
	};
	patnam_vars[pat_var][patnam_dups[pat_var]++]=nam_var;
    };
    int* p=patnam_data;
    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	ret_patnam_vars[pat_var]=p;
	for(int i=0;i<patnam_dups[pat_var];++i){
	    *(p++)=patnam_vars[pat_var][i];
	};
    };
}

int Aggregator::ListEquations(AggregatorNode* node,std::function<bool(int n_params,const int* nam_params)> cb)
{
    int n_eqs=0;

    int patnam_dups[node->pat_n_vars()];
    int patnam_data[n_vars()];
    int* patnam_vars[node->pat_n_vars()];

    GetPatAliases(node,patnam_dups,patnam_data,patnam_vars);

    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	if(patnam_dups[pat_var]>1){
	    ++n_eqs;
	    if(cb&&cb(patnam_dups[pat_var],patnam_vars[pat_var]))return n_eqs;
	};
    };

    return n_eqs;
}

int Aggregator::ListPredicates(AggregatorNode* node,std::function<bool(int fact_itab,int fact_irow)> cb)
{
    if(node==src)return 0;//more correct would be move this to the origin of the problem
    if(!node->pat)return 0;
    int n_preds=0;

    for(int fact_itab=0;fact_itab<node->pat->n_tabs;++fact_itab){
	Pattern2Table* fact_tab=&node->pat->tabs[fact_itab];
	Pattern2Table* parf_tab=0;

	if(node->parent&&node->parent->pat)for(int itab=0;itab<node->parent->pat->n_tabs;++itab){
	    if(node->parent->pat->tabs[itab].func==fact_tab->func){
		parf_tab=&node->parent->pat->tabs[itab];
		break;
	    };
	};
	const int n_cols=fact_tab->n_cols;
	for(int fact_irow=0;fact_irow<fact_tab->n_rows;++fact_irow){

	    int parf_irow=-1;
	    if(parf_tab)for(int irow=0;irow<parf_tab->n_rows;++irow){
		bool compatible=true;
		for(int col=0;col<n_cols&&compatible;++col){
		    int par_var=parf_tab->rows[irow*n_cols+col];
		    assert(par_var>=0&&par_var<node->parent->pat_n_vars());
		    int pat_var=node->parpat_varmap[par_var];
		    compatible=(pat_var==fact_tab->rows[fact_irow*n_cols+col]);
		};
		if(compatible){
		    parf_irow=irow;
		    break;
		};
	    };
	    if(parf_irow<0){
		++n_preds;
		if(cb&&cb(fact_itab,fact_irow)){
		    return n_preds;
		};
	    };
	};
    };
    return n_preds;
}


int Aggregator::CountLines(AggregatorNode* node,bool selectable_only)
{
    return
	(node->inconsistent||node->matches_inconsistent?1:0)+
	(!selectable_only&&node->ret_value!=-1&&!(node->parent&&node->parent->ret_value!=node->ret_value)?1:0)+
	ListEquations(node,nullptr)+ListPredicates(node,nullptr);
}

bool Aggregator::_GetLine(AggregatorNode* node,int iline,std::function<bool(Func*,int,const int*)> cb)
{
    if(iline<0)return false;
    bool res=false;
    if(node->inconsistent||node->matches_inconsistent){
	if(0==iline--)return false;
    };
    if(node->ret_value!=-1&&!(node->parent&&node->parent->ret_value!=node->ret_value)){
	if(0==iline--)return false;
    };

    ListEquations(node,[&](int n_params,const int* nam_params){
	if(0==iline--){
	    res=cb(0,n_params,nam_params);
	    return true;
	};
	return false;
    });
    if(iline<0)return res;
    ListPredicates(node,[&](int fact_itab,int fact_irow){
	if(0==iline--){
	    assert(fact_itab>=0&&fact_irow>=0);
	    Pattern2Table* tab=&node->pat->tabs[fact_itab];
	    int nam_params[tab->n_cols];
	    for(int col=0;col<tab->n_cols;++col){
		int pat_var=tab->rows[tab->n_cols*fact_irow+col];
		assert(pat_var>=0&&pat_var<node->pat_n_vars());
		int nam_var=node->pat_vars[pat_var].nam_var;
		assert(nam_var>=0&&nam_var<n_vars());
		nam_params[col]=nam_var;
	    };
	    res=cb(tab->func,tab->n_cols,nam_params);
	    return true;
	};
	return false;
    });
    return res;
}


void Aggregator::SelectNode(AggregatorNode* node)
{
    selected_fork=0;
    selected_line=-1;
    selected_anti=0;
    if(node==selected_node)return;
    assert(!node||node==dst||node->parent);

    AggregatorNode* old=selected_node;
    selected_node=node;

}

void Aggregator::UpdateSelection()
{
    AggregatorNode* old_selected_node=selected_node;
    int old_selected_line=selected_line;
    PaintTreeNode* pnode=paint.selected();

    if(!pnode){
	if(src&&src==dst&&dst->forks.Empty()){
	    SelectNode(dst);
	}else{
	    SelectNode(0);
	};
	input=false;
	UpdateTargetability();
	if(selected_node!=old_selected_node){
	    UpdateConseqs();
	};
	return;
    };
    assert(pnode->selectable);
    if(pnode->input){
	input=true;
	if(pnode->parent==&paint.root){
	    SelectNode(0);
	}else{
	    assert(pnode->parent);
	    AggregatorPaintable* ap=(AggregatorPaintable*)pnode->parent->user_data;
	    assert(ap&&ap->type==AggregatorPaintable::Node);
	    SelectNode((AggregatorNode*)ap);
	};
	UpdateTargetability();
	if(selected_node!=old_selected_node){
	    UpdateConseqs();
	};
	return;
    }else{
	input=false;
    };
    int iline=-1;
    AggregatorPaintable* ap=(AggregatorPaintable*)pnode->user_data;
    if(!ap){
	assert(pnode->subs.Empty());
	PaintTreeNode* ppnode=pnode->parent;
	assert(ppnode&&ppnode->user_data);
	iline=0;
	for(Item* item=ppnode->subs.next;item!=&pnode->from_parent;item=item->next){
	    assert(item!=&ppnode->subs);
	    PaintTreeNode* pline=GetAggregateByMember(PaintTreeNode,from_parent,item);
	    if(pline->selectable&&!pline->input)++iline;
	};
	pnode=ppnode;
	ap=(AggregatorPaintable*)ppnode->user_data;
    };
    assert(ap);
    if(ap->type==AggregatorPaintable::Node){
	AggregatorNode* node=(AggregatorNode*)ap;
	assert(node->paint==pnode);
	SelectNode(node);
    }else if(ap->type==AggregatorPaintable::Antigoal){
	AggregatorAntigoal* anti=(AggregatorAntigoal*)ap;
	assert(anti->paint==pnode);
	SelectNode(anti->node);
	selected_anti=anti;
    }else{
	assert(ap->type==AggregatorPaintable::Fork);
	AggregatorFork* fork=(AggregatorFork*)ap;
	assert(fork->paint==pnode);
	SelectNode(fork->parent);
	selected_fork=fork;
    };
    selected_line=iline;
    UpdateTargetability();
    if(selected_node!=old_selected_node||selected_line!=old_selected_line){
	UpdateConseqs();
    };
}


AggregatorFork* Aggregator::MoveNodeToParentFork(AggregatorNode* node)
{
    assert(node->parent);
    AggregatorNode* pnode=node->parent;
    AggregatorFork* cfork=node->parent_fork;
    AggregatorFork* pfork=pnode->parent_fork;
    assert(pnode&&pnode->parent&&cfork&&pfork);
    assert(cfork->branches.next!=cfork->branches.prev);
    assert(node->parent_fork==cfork);

    int old_parpat[pnode->pat_n_vars()];CopyArray(pnode->pat_n_vars(),node->parpat_varmap,old_parpat);

    UpdateVarmap(pnode->parent->pat_n_vars(),pnode->parpat_varmap,node->parpat_varmap,
		 pnode->pat_n_vars(),node->pat_n_vars(),old_parpat,false);

    FreeItem(&node->from_parent_fork);
    InitItem(&node->from_parent_fork,pfork->branches.next);
    node->parent_fork=pfork;
    node->parent=pnode->parent;

    RelevelTree(node);

    const int disj_argc=GetListSize(&cfork->branches);
    if(disj_argc>1){
	AggregatorPortNode* disj_port_argv[disj_argc];

	int disj_argc=0;
	bool portable=true;
	int disj_ret_value=-1;
	for(Item* item=cfork->branches.next;item!=&cfork->branches;item=item->next){
	    AggregatorNode* sibl=GetAggregateByMember(AggregatorNode,from_parent_fork,item);

	    if(disj_argc==0)disj_ret_value=sibl->ret_value;
	    else if(disj_ret_value!=sibl->ret_value)disj_ret_value=-1;

	    if(!sibl->port)portable=false;
	    bool has=false;
	    int iarg;
	    for(iarg=0;iarg<disj_argc&&sibl->port!=disj_port_argv[iarg];++iarg);
	    if(iarg==disj_argc){
		++disj_argc;
		disj_port_argv[iarg]=sibl->port;
	    };
	};
	if(pnode->port){
	    HidePort(pnode->port);
	};
	if(portable){
	    assert(!pnode->inconsistent);
	    CreatePortFromParent(pnode);
	    CreatePortFunc(pnode->port,false,disj_argc,disj_port_argv);
	};
	if(pnode->ret_value==node->ret_value)pnode->ret_value=disj_ret_value;
	return cfork;
    }else{
	assert(disj_argc==1);

	AggregatorNode* sibl=GetAggregateByMember(AggregatorNode,from_parent_fork,cfork->branches.next);
	if(pnode->port){
	    HidePort(pnode->port);
	};

	MergeChildIntoParent(pnode,sibl,false);
	return 0;
    };
}

void Aggregator::MoveNodeToAncestorFork(AggregatorNode* sel_node,AggregatorFork* tar_fork)
{
//LOG("MoveNodeToAncestorFork")
    if(sel_node->parent_fork==tar_fork){
	if(&sel_node->from_parent_fork!=tar_fork->branches.next){
	    FreeItem(&sel_node->from_parent_fork);
	    InitItem(&sel_node->from_parent_fork,tar_fork->branches.next);
	};
    }else{
	bool namrefs[n_vars()];for(int i=0;i<n_vars();++i)namrefs[i]=0;
	ListTree(sel_node,[&](AggregatorNode* node){
	    for(int i=0;i<n_vars();++i){
		if(node->nampat_varmap[i]>=0)namrefs[i]=1;
	    };
	    return false;
	},nullptr,true);

	AggregatorNode* pnode;
	for(pnode=sel_node->parent;pnode;pnode=pnode->parent){
	    for(int nam_var=0;nam_var<n_vars();++nam_var){
		if(namrefs[nam_var]==1&&nambirth[nam_var]==pnode){
		    nambirth[nam_var]=tar_fork->parent;
		};
	    };
	    if(pnode->parent_fork==tar_fork)break;
	};
	assert(pnode);
	ListTree(pnode,[&](AggregatorNode* node){
	    UpdateNamPriorities(node);
	    return false;
	},nullptr,true);

	AggregatorFork* top_fork=MoveNodeToParentFork(sel_node);
	if(!top_fork)top_fork=sel_node->parent_fork;
	while(sel_node->parent_fork!=tar_fork){
	    MoveNodeToParentFork(sel_node);
	};
	GatherCommons(top_fork);
    };
}

AggregatorNode* Aggregator::UniteNodes(AggregatorNode* sel_node,AggregatorNode* tar_node)
{

    assert(sel_node->parent_fork&&tar_node->parent_fork==sel_node->parent_fork);
    assert(GetListSize(&sel_node->parent_fork->branches)>2);

    AggregatorFork* pfork=sel_node->parent_fork;

    AggregatorNode* pnode=pfork->parent;
    assert(pnode);

    bool abstract=pfork->abstract();

    AggregatorNode* unode=CreateChild(pnode,pnode->pat,GetIdentityVarmap());
//    for(int i=0;i<unode->pat_n_vars();++i)unode->pat_vars[i].stage.InitFree();//perhaps obsolete

    unode->parent_fork=tar_node->parent_fork;
    InitItem(&unode->from_parent_fork,&tar_node->from_parent_fork);

    AggregatorFork* ufork=CreateAggregatorFork(unode);
    FreeItem(&sel_node->from_parent_fork);
    InitItem(&sel_node->from_parent_fork,&ufork->branches);
    sel_node->parent_fork=ufork;
    sel_node->parent=unode;
    FreeItem(&tar_node->from_parent_fork);
    InitItem(&tar_node->from_parent_fork,&ufork->branches);
    tar_node->parent_fork=ufork;
    tar_node->parent=unode;

    RelevelTree(sel_node);
    RelevelTree(tar_node);

    AggregatorPortNode* port_argv[2]={sel_node->port,tar_node->port};

    assert(!unode->port);
    if(!abstract){
	CreatePortFromParent(unode);
	if(port_argv[0]&&port_argv[1]){
	    assert(port_argv[0]!=port_argv[1]);
	    CreatePortFunc(unode->port,false,2,port_argv);
	};
    };

    GatherCommons(ufork);
    ReleaseUnusedVars();
    return ufork->parent;
}


AggregatorNode* Aggregator::UniteNodeWithAncestorExclusion(AggregatorNode* sel_node,AggregatorNode* tar_node)
{
    AggregatorFork* fork=sel_node->parent_fork;
    for(fork=sel_node->parent_fork;fork&&fork->parent!=tar_node;fork=fork->parent->parent_fork);
    assert(fork);
    assert(fork!=sel_node->parent_fork||GetListSize(&fork->branches)>2);

    AggregatorFork* ufork=CreateAggregatorFork(tar_node);
    AggregatorNode* unode=CreateChild(tar_node,tar_node->pat,GetIdentityVarmap());
    unode->parent_fork=ufork;
    InitItem(&unode->from_parent_fork,&ufork->branches);
    fork->parent=unode;
    FreeItem(&fork->from_parent);
    InitItem(&fork->from_parent,&unode->forks);
    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	node->parent=unode;
	RelevelTree(node);
    };
    MoveNodeToAncestorFork(sel_node,ufork);
    GatherCommons(ufork);

    return unode;
}

AggregatorNode* Aggregator::MergeNodes(AggregatorNode* src,AggregatorNode* dst)
{
//    if(src->ret_value>=0&&dst->ret_value>=0&&src->ret_value!=dst->ret_value)assert(!"Not implemented");
    assert(!src->port||dst->port);

    AggregatorNode* res=CreateChild(dst,dst->pat,GetIdentityVarmap());
    if(src->port&&dst->port){
	CreatePortFromParent(res);
    };
    UpgradeNodeMerging(res,n_vars(),GetIdentityVarmap(),src->pat_n_vars(),src->nampat_varmap,src->pat,
		       [&](int i){return &src->pat_vars[i];});

    if(src->ret_value!=-1&&src->ret_value!=res->ret_value){
	if(res->ret_value==-1)res->ret_value=src->ret_value;
	else res->ret_value=-2;
    };

    for(Item* item=src->antis.next;item!=&src->antis;item=item->next){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	AddAntigoal(res,anti);
    };

    if(res->port){
	assert(dst->port&&dst->port!=src->port);
	AggregatorPortNode* argv[2]={src->port,dst->port};
	CreatePortFunc(res->port,true,2,argv);
    };
    return res;
}

AggregatorFork* Aggregator::CloneForkToUpgradedNode(AggregatorFork* src_fork,AggregatorNode* dst_node,
						    std::function<void(AggregatorNode*,AggregatorNode*)> cb_node,
						    std::function<void(AggregatorFork*,AggregatorFork*)> cb_fork)
{
    AggregatorFork* fork=CreateAggregatorFork(dst_node);

    for(Item* item=src_fork->branches.next;item!=&src_fork->branches;item=item->next){
	AggregatorNode* old_bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);

	AggregatorNode* new_bran=MergeNodes(old_bran,dst_node);

	new_bran->parent_fork=fork;
	InitItem(&new_bran->from_parent_fork,&fork->branches);

	for(Item* item=old_bran->forks.next;item!=&old_bran->forks;item=item->next){
	    AggregatorFork* old_subfork=GetAggregateByMember(AggregatorFork,from_parent,item);
	    AggregatorFork* new_subfork=CloneForkToUpgradedNode(old_subfork,new_bran,cb_node,cb_fork);
	    GatherCommons(new_subfork,false);
	};

	if(cb_node)cb_node(old_bran,new_bran);
    };
assert(GetListSize(&fork->branches)>1);
//    GatherCommons(fork);
    if(cb_fork)cb_fork(src_fork,fork);
    return fork;
}


AggregatorFork* Aggregator::CloneForkToDescendantOfParent(AggregatorFork* sel_fork,AggregatorNode* tar_node,
							  std::function<void(AggregatorNode*,AggregatorNode*)> cb_node,
							  std::function<void(AggregatorFork*,AggregatorFork*)> cb_fork)
{
    AggregatorNode* sel_node=sel_fork->parent;
    assert(tar_node->level>=sel_node->level);

    for(AggregatorNode* p=tar_node;p!=sel_node;p=p->parent){
	assert(p&&p->parent_fork!=sel_fork);//prevent recursive cloning
    };

    bool namref[n_vars()];for(int i=0;i<n_vars();++i)namref[i]=false;
    ListTree(sel_fork,[&](AggregatorNode* node){
	for(int nam_var=0;nam_var<n_vars();++nam_var)if(nambirth[nam_var]==node){
	    nambirth[nam_var]=sel_node;
	};
	return false;
    },nullptr);
    ListTree(sel_fork,[&](AggregatorNode* node){
	UpdateNamPriorities(node);
	return false;
    },nullptr);

    AggregatorFork* fork=CloneForkToUpgradedNode(sel_fork,tar_node,cb_node,cb_fork);
    GatherCommons(fork);
    return fork;
}


bool Aggregator::MoveSelectedToTargeted()
{
    if(paint.selected()==paint.targeted())return false;

    bool updated=false;
    ClearHistoryTail();
    if(paint.selected()&&paint.targeted()){
	AggregatorPaintable* sel=(AggregatorPaintable*)paint.selected()->user_data;
	AggregatorPaintable* tar=(AggregatorPaintable*)paint.targeted()->user_data;
	if(sel&&tar&&tar!=sel&&IsTargetable(tar,sel)){
	    assert(history);
	    FreePaintTree();

	    if(sel->type==AggregatorPaintable::Node){
		AggregatorNode* sel_node=(AggregatorNode*)sel;

		if(tar->type==AggregatorPaintable::Fork){
		    AggregatorFork* tar_fork=(AggregatorFork*)tar;

		    AggregatorHistoryStep* step=history->AddStep_MoveNode(sel_node->id,tar_fork->id);
		    assert(step);
		    if(!ApplyStep(step))assert(false);
		    SelectNode(sel_node);
		}else if(tar->type==AggregatorPaintable::Node){
		    AggregatorNode* tar_node=(AggregatorNode*)tar;

		    AggregatorHistoryStep_UniteNodes* step=history->AddStep_UniteNodes(sel_node->id,tar_node->id);
		    assert(step);
		    if(!ApplyStep(step))assert(false);

		    AggregatorNode* union_node=GetNodeById(step->new_inode);
		    assert(union_node);
		    SelectNode(union_node);
		};
	    }else if(sel->type==AggregatorPaintable::Fork){
		AggregatorFork* sel_fork=(AggregatorFork*)sel;
		if(tar->type==AggregatorPaintable::Fork){
		    AggregatorFork* tar_fork=(AggregatorFork*)tar;
		    assert(sel_fork->parent==tar_fork->parent);//swap places

		    AggregatorHistoryStep* step=history->AddStep_SwapForks(sel_fork->id,tar_fork->id);
		    assert(step);
		    if(!ApplyStep(step))assert(false);
		}else if(tar->type==AggregatorPaintable::Node){
		    AggregatorNode* tar_node=(AggregatorNode*)tar;

		    int n_sub_nodes=0;
		    int n_sub_forks=1;

		    ListTree(sel_fork,[&](AggregatorNode* node){++n_sub_nodes;return false;},
				      [&](AggregatorFork* fork){++n_sub_forks;return false;});
		    AggregatorHistoryStep_CloneFork* step=history->AddStep_CloneFork(sel_fork->id,tar_node->id,n_sub_nodes,n_sub_forks);
		    assert(step);
		    int inew_node=0;
		    int inew_fork=1;

		    step->old_ifork(0)=sel_fork->id;
		    ListTree(sel_fork,[&](AggregatorNode* node){
			step->old_inode(inew_node++)=node->id;
			return false;
		    },[&](AggregatorFork* fork){
			step->old_ifork(inew_fork++)=fork->id;
			return false;
		    });
		    if(!ApplyStep(step))assert(false);
		    AggregatorFork* new_fork=GetForkById(step->new_ifork(0));
		    assert(new_fork);
		    SelectNode(tar_node);
		    selected_fork=new_fork;
		};
	    }else if(sel->type==AggregatorPaintable::Antigoal){
		AggregatorAntigoal* sel_anti=(AggregatorAntigoal*)sel;
		AggregatorNode* sel_node=sel_anti->node;
		if(tar->type==AggregatorPaintable::Node){
		    AggregatorNode* tar_node=(AggregatorNode*)tar;

		    AggregatorHistoryLink* link=CreateLink(sel_anti);
		    assert(link);
		    AggregatorHistoryStep_InheritAntigoal* step=history->AddStep_InheritAntigoal(link,tar_node->id);
		    assert(step);
		    if(!ApplyStep(step))assert(false);
		    SelectNode(tar_node);
//		    #warning "Make it rather via step"
//		    if(!AddAntigoal(tar_node,sel_anti))assert(false);
		};
	    };
	    InitMatches();
	    Validate();
	    InitPaintTree();
	    return true;
	};
    };

    paint.UpdateSelTar(paint.targeted(),paint.targeted());
    UpdateSelection();

    return true;
}

void Aggregator::ReleaseUnusedVars()
{
//LOG("ReleaseUnusedVars")ENDL
    int soft_refs[n_vars()];
    int hard_refs[n_vars()];
    for(int i=0;i<n_vars();++i)hard_refs[i]=soft_refs[i]=0;

    for(int i=0;i<ret_com_n_vars;++i){
	assert(ret_comnam_varmap);
	int nam_var=ret_comnam_varmap[i];
	assert(nam_var>=0&&nam_var<n_vars());
	++hard_refs[nam_var];
	++soft_refs[nam_var];
    };

    auto f0=[&](AggregatorNode* node){
	for(int i=0;i<n_vars();++i){
	    int pat_var=node->nampat_varmap[i];
	    if(pat_var>=0){
		++soft_refs[i];
		if(i==node->pat_vars[pat_var].nam_var)++hard_refs[i];
	    };
	};
	for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	    for(int i=0;i<n_vars();++i){
		int dst_var=anti->namdst_varmap[i];
		if(dst_var>=0){
		    ++soft_refs[i];
		    if(i==anti->dstnam_varmap[dst_var])++hard_refs[i];
		};
	    };
	};
	return false;
    };

    f0(src);
    ListTree(dst,f0,nullptr,true);

    auto unref=[&](int i){return (namer.vars[i].keep_soft?soft_refs:hard_refs)[i]==0;};

    bool unref_any=false;
    for(int i=0;i<n_vars();++i){
	if(unref(i)){
	    unref_any=true;
	    AggregatorPortVar* pv=namer.vars[i].port_var;
	    if(pv){
//		namer.vars[i].port_var=0;
		HidePortVar(pv);
	    };
	}else if(hard_refs[i]>0)namer.vars[i].keep_soft=false;
    };

    if(!unref_any)return;

    auto f1=[&](AggregatorNode* node){
	for(int i=0;i<n_vars();++i){
	    if(unref(i)){
		node->nampat_varmap[i]=-1;
	    };
	};
	for(Item* item=node->antis.next;item!=&node->antis;item=item->next){
	    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	    for(int i=0;i<n_vars();++i){
		if(unref(i)){
		    anti->namdst_varmap[i]=-1;
		};
	    };
	};
	return false;
    };

    f1(src);
    ListTree(dst,f1,nullptr,true);

    for(int i=0;i<n_vars();++i){
	if(unref(i)){
	    nambirth[i]=0;
	};
    };
    namer.ReleaseUnusedVars(unref);
    UpdateNames();
}

bool Aggregator::ListTree(AggregatorNode* node,std::function<bool(AggregatorNode*)> cb_node,std::function<bool(AggregatorFork*)>cb_fork,bool including_root)
{
    if(including_root&&cb_node&&cb_node(node))return true;
    for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	if(cb_fork&&cb_fork(fork))return true;
	if(ListTree(fork,cb_node,cb_fork))return true;
    };
    return false;
}

bool Aggregator::ListTree(AggregatorFork* fork,std::function<bool(AggregatorNode*)> cb_node,std::function<bool(AggregatorFork*)>cb_fork)
{
    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	if(cb_node&&cb_node(node))return true;
	if(ListTree(node,cb_node,cb_fork))return true;
    };
    return false;
}

AggregatorNode* Aggregator::GetNodeById(int id)
{
    if(!dst)return 0;
    if(id==dst->id){
	return dst;
    };
    AggregatorNode* res=0;
    ListTree(dst,[&](AggregatorNode* node){
	if(node->id!=id)return false;
	res=node;
	return true;
    },nullptr);
    return res;
}


AggregatorFork* Aggregator::GetForkById(int id)
{
    if(!dst)return 0;
    AggregatorFork* res=0;
    ListTree(dst,nullptr,[&](AggregatorFork* fork){
	if(fork->id!=id)return false;
	res=fork;
	return true;
    });
    return res;
}

void Aggregator::UpdateUpstages(AggregatorNode* node)
{
    for(int pat_var=0;pat_var<node->pat_n_vars();++pat_var){
	node->pat_vars[pat_var].upstage.Init(node->pat_vars[pat_var].stage);
    };

    bool first_fork=true;
    for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);

	AggregatorVarUpstage fork_upstages[node->pat_n_vars()];
	bool first_bran=true;
	for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	    AggregatorNode* cnode=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    UpdateUpstages(cnode);
	    for(int par_var=0;par_var<node->pat_n_vars();++par_var){
		int chi_var=cnode->parpat_varmap[par_var];
		assert(chi_var>=0&&chi_var<cnode->pat_n_vars());
		if(first_bran)fork_upstages[par_var]=cnode->pat_vars[chi_var].upstage;
		else fork_upstages[par_var]=fork_upstages[par_var]^cnode->pat_vars[chi_var].upstage;
	    };
	    first_bran=false;
	};
	for(int i=0;i<node->pat_n_vars();++i){
	    if(first_fork) node->pat_vars[i].upstage=fork_upstages[i]&node->pat_vars[i].stage;
	    else node->pat_vars[i].upstage=node->pat_vars[i].upstage&fork_upstages[i];
	    fork->tmp_upstages[i]=fork_upstages[i];
	};
	first_fork=false;
    };
}

void Aggregator::UpdateUpstages()
{
    UpdateUpstages(dst);
    UpdateUpstages(src);
}

bool Aggregator::Save(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"\n<aggregator"))return false;
    assert(history);
    if(history->port){
	if(!PrintString(p1,end," port="))return false;
	if(!PrintString(p1,end,history->port->name))return false;
    };
    if(selected_node){
	if(!PrintString(p1,end," selected_node="))return false;
	if(!Print_int32_Base10(p1,end,selected_node->id))return false;
	if(selected_fork){
	    assert(selected_fork->parent==selected_node);
	    int ifork=0;
	    for(Item* item=selected_node->forks.next;;item=item->next){
		assert(item!=&selected_node->forks);
		if(item==&selected_fork->from_parent)break;
		++ifork;
	    };
	    if(!PrintString(p1,end," selected_fork="))return false;
	    if(!Print_int32_Base10(p1,end,ifork))return false;
	};
	if(selected_line>=0){
	    assert(selected_line<CountLines(selected_node,true));
	    if(!PrintString(p1,end," selected_line="))return false;
	    if(!Print_int32_Base10(p1,end,selected_line))return false;
	};
    };
    if(undo){
	if(!PrintString(p1,end," undo="))return false;
	if(!Print_int32_Base10(p1,end,undo->id))return false;
    };
    if(!PrintString(p1,end,">\n"))return false;

    if(!history->port){
	if(!history->Save(p1,end))return false;
    };
    if(!PrintString(p1,end,"</aggregator>\n"))return false;
    p=p1;
    return true;
}

bool Aggregator::Load(const char* &p,const char* end)
{
//    assert(namer.n_used_vars==0&&namer.n_vars==0&&!src&&!dst);
    assert(namer.n_used_vars==0);
    assert(!src->pat&&!dst->pat);
    IndexPort* loaded_port=0;
    selected_node=0;
    selected_fork=0;
    selected_line=-1;
    int selected_iline=-1;
    const char* p1=p;
    int return_ifork=-1;
    int selected_inode=-1;
    int selected_ifork=-1;
    uint32_t next_uid;
    uint32_t undo_id=(uint32_t)-1;
    if(!ParseString(p1,end,"<aggregator"))return false;
    ParseSpace(p1,end);
    if(ParseString(p1,end,"port=")){
	const char* p_name=p1;
	if(!ParseName(p1,end))return false;
	loaded_port=base->FindPort(p_name,p1);
	if(!loaded_port)return false;
	ParseSpace(p1,end);
    };

    if(ParseString(p1,end,"selected_node=")){
	uint32_t n;
	if(!Parse_uint32_Base10(p1,end,&n))return false;
	selected_inode=n;
	assert(selected_inode>=0);
	ParseSpace(p1,end);
	if(ParseString(p1,end,"selected_fork=")){
	    if(!Parse_uint32_Base10(p1,end,&n))return false;
	    selected_ifork=n;
	    assert(selected_ifork>=0);
	    ParseSpace(p1,end);
	}else if(ParseString(p1,end,"selected_line=")){
	    if(!Parse_uint32_Base10(p1,end,&n))return false;
	    selected_iline=n;
	    assert(selected_iline>=0);
	    ParseSpace(p1,end);
	};
    };
    if(ParseString(p1,end,"undo=")){
	if(!Parse_uint32_Base10(p1,end,&undo_id))return false;
	ParseSpace(p1,end);
    };

    if(!ParseChar(p1,end,'>'))assert(0);
    ParseSpace(p1,end);

    FreePaintTree();

    assert(history&&!history->port);
    history->Free();
    free(history);

    if(loaded_port){
	if(loaded_port->proof){
	    history=loaded_port->proof;
	}else{
	    history=(AggregatorHistory*)malloc(sizeof(AggregatorHistory));
	    assert(history);
	    history->Init(loaded_port);
	    loaded_port->proof=history;
	};
    }else{
	history=(AggregatorHistory*)malloc(sizeof(AggregatorHistory));
	assert(history);
	history->Init();
	if(!history->Load(p1,end,base))assert(false);
	ParseSpace(p1,end);
    };
    history->aggregator=this;

//int istep=0;
    for(Item* item=history->steps.next;item!=&history->steps;item=item->next){
	AggregatorHistoryStep* step=GetAggregateByMember(AggregatorHistoryStep,from_history,item);
//LOG("undo_id=%d,step->id=%d",undo_id,step->id)ENDL
	if(step->id==undo_id){
	    undo=step;
	    break;
	};
	if(!ApplyStep(step))assert(false);
    };
    if(dst){
	for(Item* item=dst->forks.next;item!=&dst->forks;item=item->next){
	    if(0==return_ifork--)return_fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	};
    };

    if(selected_inode>=0){
	AggregatorNode* node=GetNodeById(selected_inode);
	if(node){
	    SelectNode(node);
	    selected_line=selected_iline;
	    for(Item* item=selected_node->forks.next;item!=&selected_node->forks;item=item->next){
		if(0==selected_ifork--)selected_fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	    };
//	    if(selected_line>=CountLines(selected_node))selected_line=-1;
	};
    };

    if(!ParseString(p1,end,"</aggregator>"))assert(0);
    p=p1;
    InitMatches();
    InitPaintTree();
    Validate();
    return true;
}

bool Aggregator::IsTargetable(AggregatorPaintable* tar,AggregatorPaintable* sel)
{
    if(tar&&sel){
	if(tar->type==AggregatorPaintable::Fork){
	    AggregatorFork* tar_fork=(AggregatorFork*)tar;
	    if(sel->type==AggregatorPaintable::Fork){
		AggregatorFork* sel_fork=(AggregatorFork*)sel;
		if(tar_fork->parent==sel_fork->parent)return true;
	    }else if(sel->type==AggregatorPaintable::Node){
		AggregatorNode* sel_node=(AggregatorNode*)sel;
		for(AggregatorFork* fork=sel_node->parent_fork;fork;fork=fork->parent->parent_fork){
		    if(fork==tar_fork){
			return tar_fork->abstract()==!sel_node->port;
		    };
		};
	    };
	}else if(tar->type==AggregatorPaintable::Node){
	    AggregatorNode* tar_node=(AggregatorNode*)tar;
	    if(sel->type==AggregatorPaintable::Fork){
		AggregatorFork* sel_fork=(AggregatorFork*)sel;
		AggregatorNode* sel_node=sel_fork->parent;
		if(tar_node==sel_node)return true;
		for(AggregatorFork* fork=tar_node->parent_fork;fork;fork=fork->parent->parent_fork){
		    if(fork==sel_fork)break;
		    if(fork->parent==sel_node){
			return sel_fork->abstract()||tar_node->port;
		    };
		};
	    }else if(sel->type==AggregatorPaintable::Node){
		AggregatorNode* sel_node=(AggregatorNode*)sel;
		AggregatorFork* sel_fork=sel_node->parent_fork;
		if(sel_fork){
		    if(tar_node->parent_fork==sel_fork||tar_node==sel_fork->parent){
			if(GetListSize(&sel_fork->branches)>2)return true;
		    }else{
			assert(sel_fork->parent);
			for(AggregatorFork* f=sel_fork->parent->parent_fork;f;f=f->parent->parent_fork){
			    if(f->parent==tar_node){
				return f->abstract()==!sel_node->port;
			    };
			};
/*
			for(AggregatorNode* p=sel_fork->parent->parent;p;p=p->parent){
			    if(p==tar_node){
				if(!sel_node->port()==!tar_node->port()){
				    return true;
				};
			    };
			};
*/
		    };
		};
	    }else if(sel->type==AggregatorPaintable::Antigoal){
		AggregatorAntigoal* sel_anti=(AggregatorAntigoal*)sel;
		AggregatorNode* sel_node=sel_anti->node;
		for(AggregatorNode* p=tar_node->parent;p;p=p->parent){
		    if(p==sel_node)return true;
		};
	    };
	};
    };
    return false;
}


bool Aggregator::IsTargetable(AggregatorPaintable* tar)
{
    if(selected_line<0){
	return IsTargetable(tar,selected_fork?(AggregatorPaintable*)selected_fork:
			                      selected_anti?(AggregatorPaintable*)selected_anti:(AggregatorPaintable*)selected_node);
//	return IsTargetable(tar,selected_fork?(AggregatorPaintable*)selected_fork:(AggregatorPaintable*)selected_node);
    }else{
	return false;
    };
}

bool Aggregator::SetReturn()
{
    if(return_fork)return false;
    assert(src&&dst);
//    if(!src)return false;
//    if(!selected_fork||selected_fork->parent!=dst)return false;
    assert(history);

    if(!history->port){
	assert(!"Not implemented yet");
	//Create it's own
	return false;
    }else{
	IndexFork* fork=history->port->owner;
	const int ind_n_vars=fork->src->n_vars();

	AggregatorFork* agfork=0;
	if(fork->n_branches==1){
	    if(selected_fork){
		LOG()
		return false;
	    };
	}else{
	    agfork=selected_fork;
	    if(!agfork||agfork->parent!=dst){
		LOG()
		return false;
	    };
	    if(GetListSize(&agfork->branches)!=fork->n_branches){
		LOG()
		return false;
	    };
	};

	if(!CompareTabs(src->pat,fork->src->pattern))return false;
	Pattern2* dstpats[fork->n_branches];
	AggregatorNode* dstnodes[fork->n_branches];
	for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	    IndexBranch* bran=&fork->branches[ibranch];
	    const int* inddst_varmap=fork->srcdst(ibranch);
	    dstpats[ibranch]=CreatePattern2([&](std::function<void(Func*,const int*)> cb){
		if(src)fork->src->pattern->ListPredicates([&](Func* func,const int* src_params){
		    int dst_params[func->n_params()];
		    for(int i=0;i<func->n_params();++i)dst_params[i]=inddst_varmap[src_params[i]];
		    cb(func,dst_params);
		    return false;
		});
		if(bran->dst->pattern){
		    bran->dst->pattern->ListPredicates([&](Func* func,const int* params){cb(func,params);return false;});
		};
	    });
	    assert(dstpats[ibranch]->n_vars==bran->dst_n_vars);
	};
	bool compatible=true;
	if(fork->n_branches==1){
	    dstnodes[0]=dst;
	    if(!CompareTabs(dst->pat,dstpats[0]))compatible=false;
	}else{
	    assert(agfork);
	    int ibranch=-1;
	    for(Item* item=agfork->branches.next;item!=&agfork->branches;item=item->next){
		++ibranch;
		AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
		dstnodes[ibranch]=node;
		if(!CompareTabs(node->pat,dstpats[ibranch]))compatible=false;
	    };
	};
	bool res=false;
	int comnam_varmap[fork->com_n_vars];
	if(compatible){
	    res=MatchSubpattern(fork->src->pattern,src->pat,0,[&](const int* indsrc_varmap){
		if(!IsPermutation(ind_n_vars,indsrc_varmap))return false;
		for(int i=0;i<ind_n_vars;++i)comnam_varmap[i]=src->pat_vars[indsrc_varmap[i]].nam_var;
		for(int i=ind_n_vars;i<fork->com_n_vars;++i){
		    comnam_varmap[i]=-1;
		};
		std::function<bool(int)> F;F=[&](int ibranch){
		    int dst_n_vars=fork->branches[ibranch].dst_n_vars;
		    AggregatorNode* node=dstnodes[ibranch];
		    assert(node->pat_n_vars()==dst_n_vars);
		    int dstpat_varmap[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstpat_varmap[i]=-1;
		    for(int ind_var=0;ind_var<ind_n_vars;++ind_var){
			int dst_var=fork->srcdst(ibranch)[ind_var];
			int pat_var;
			int src_var=indsrc_varmap[ind_var];
			assert(src_var>=0&&src_var<ind_n_vars);
			if(node->parent==src){
			    pat_var=node->parpat_varmap[src_var];
			}else{
			    assert(node->parent==dst);
			    int par_var=dst->parpat_varmap[src_var];
			    assert(par_var>=0&&par_var<dst->pat_n_vars());
			    pat_var=node->parpat_varmap[par_var];
			};
			assert(pat_var>=0&&pat_var<node->pat_n_vars());
			if(dstpat_varmap[dst_var]==-1)dstpat_varmap[dst_var]=pat_var;
			else if(dstpat_varmap[dst_var]!=pat_var)return false;
		    };
		    return MatchSubpattern(dstpats[ibranch],node->pat,dstpat_varmap,[&](const int* dstpat_varmap){
			if(!IsPermutation(dst_n_vars,dstpat_varmap))return false;
			bool comref[fork->com_n_vars];
			bool compatible=true;
			for(int com_var=ind_n_vars;com_var<fork->com_n_vars;++com_var){
			    comref[com_var]=false;
			    int dst_var=fork->srcdst(ibranch)[com_var];
			    if(dst_var<0||!compatible)continue;
			    assert(dst_var<dst_n_vars);
			    int pat_var=dstpat_varmap[dst_var];
			    assert(pat_var>=0&&pat_var<dst_n_vars);
			    if(comnam_varmap[com_var]<0){
				comnam_varmap[com_var]=node->pat_vars[pat_var].nam_var;
				comref[com_var]=true;
			    }else{
				compatible=(node->nampat_varmap[comnam_varmap[com_var]]==pat_var);
			    };
			};
			if(compatible){
			    if(ibranch==fork->n_branches-1)return true;
			    if(F(ibranch+1))return true;
			};
			for(int com_var=ind_n_vars;com_var<fork->com_n_vars;++com_var){
			    if(comref[com_var])comnam_varmap[com_var]=-1;
			};
			return false;
		    });
		};

		return F(0);
	    });
	    if(res){
		for(int com_var=0;com_var<fork->com_n_vars;++com_var){
		    int nam_var=comnam_varmap[com_var];
		    assert(nam_var>=0&&nam_var<n_vars());
		    for(int i=0;i<com_var;++i)assert(nam_var!=comnam_varmap[i]);
		};
	    };
	};
	for(int i=0;i<fork->n_branches;++i)Release(dstpats[i]);

	if(res){
	    ClearHistoryTail();
	    int ret_inodes[fork->n_branches];
	    Var* ret_vars[fork->com_n_vars];
	    for(int i=0;i<fork->com_n_vars;++i){
		int nam_var=comnam_varmap[i];
		assert(nam_var>=0&&nam_var<n_vars());
		ret_vars[i]=namer.vars[nam_var].var;
	    };

	    for(int i=0;i<fork->n_branches;++i)ret_inodes[i]=dstnodes[i]->id;
	    AggregatorHistoryStep_Return* step=history->AddStep_Return(fork->com_n_vars,ret_vars,fork->n_branches,ret_inodes);
	    if(!step)return assert(false);
	    if(!ApplyStep(step))return assert(false);
	    FreePaintTree();
	    InitPaintTree();
	    return true;
	};

    };

    return false;
}

void Aggregator::ClearHistoryTail()
{
    if(undo){
	assert(history);
	history->DelStepsSince(undo);
	undo=0;
    };
}

void Aggregator::PrintVarStages(int nam_var,AggregatorNode* node)
{
    assert(nam_var>=0&&nam_var<n_vars());
    if(!node)node=nambirth[nam_var];
    assert(node);
    fprintf(stderr,"Var stages of var '%s':\n",namer.vars[nam_var].var->name);
    std::function <void(AggregatorNode*,int shift)> f;f=[&](AggregatorNode* node,int shift){
	for(int i=0;i<shift;++i)fprintf(stderr,"    ");
	fprintf(stderr,"<Node id=%d ",node->id);
	int pat_var=node->nampat_varmap[nam_var];
	if(pat_var<0){
	    fprintf(stderr,"unused");
	}else{
	    assert(pat_var<node->pat_n_vars());
	    AggregatorVarStage s=node->pat_vars[pat_var].stage;
	    AggregatorVarUpstage u=node->pat_vars[pat_var].upstage;
	    fprintf(stderr,"stage=%d upstage=%d lastuse=%d|%d defunct=%d|%d deleted=%d|%d",
			   s.stage,u.stage,s.lastuse_step,u.lastuse_step,
			   s.defunct_step,u.defunct_step,s.deleted_step,u.deleted_step);
	};
	fprintf(stderr,">\n");
	if(node==src){
	    f(dst,shift+1);
	};
	for(Item* item=node->forks.next;item!=&node->forks;item=item->next){
	    AggregatorFork* fork=GetAggregateByMember(AggregatorFork,from_parent,item);
	    for(int i=0;i<shift+1;++i)fprintf(stderr,"    ");
//	    fprintf(stderr,"<fork %p>\n",fork);
	    AggregatorVarUpstage u=fork->tmp_upstages[pat_var];
	    fprintf(stderr,"<fork ");
	    if(pat_var<0){
		fprintf(stderr,"unused>\n");
	    }else{
		fprintf(stderr,"%p upstage=%d lastuse=%d defunct=%d deleted=%d>\n",
			       fork,u.stage,u.lastuse_step,u.defunct_step,u.deleted_step);
	    };
	    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
		AggregatorNode* cnode=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
		f(cnode,shift+2);
	    };
	};
    };
    f(node,1);
}
