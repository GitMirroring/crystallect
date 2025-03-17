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
#include "AggregatorPorts.h"
#include "aggregator.h"
#include "parsing.h"
#include "utils.h"


void AggregatorPortFork::Validate()
{
    assert(port);
    for(int com_var=0;com_var<port->owner->com_n_vars;++com_var){
	AggregatorPortNodeVar* com_pnv=com_vars()[com_var].var;
	if(com_pnv){
	    assert(com_pnv->definer.var);
	    assert(port->uses_var(com_var));
	}else{
	    assert(com_var>=port->owner->src->n_vars()||!port->uses_var(com_var));
	};
    };
    for(int ibranch=0;ibranch<port->owner->n_branches;++ibranch){
	if(!branches[ibranch].dst)continue;
	for(int dst_var=0;dst_var<port->owner->branches[ibranch].dst_n_vars;++dst_var){
	    AggregatorPortNodeVar* dst_pnv=branches[ibranch].dst_vars[dst_var].var;
	    if(dst_pnv){
		assert(dst_pnv->definer.var);
		assert(!port->abstract_dst(ibranch,dst_var));
	    }else{
		assert(port->abstract_dst(ibranch,dst_var));
	    };
	};
    };
}

void AggregatorPortUpdef::Validate()
{
    for(int ivar=0;ivar<n_vars;++ivar){
	AggregatorPortNodeVar* pnv0=parent_varset()[ivar].var;
	assert(pnv0);
	assert(pnv0->definer.var);
	for(int ibranch=0;ibranch<n_branches;++ibranch){
	    AggregatorPortNodeVar* pnv1=child_varset(ibranch)[ivar].var;
	    assert(pnv1);
if(!(pnv1->definer.var)){
LOG("ibranch=%d ivar=%d",ibranch,ivar)ENDL
};
	    assert(pnv1->definer.var);
	};
    };
}

void AggregatorPortVarlink::Init(AggregatorPortVar* var)
{
    this->var=var;
    if(var){
	InitItem(&from_var,&var->def_links);
    }else{
	InitList(&from_var);
    };
}

void AggregatorPortVarlink::Free()
{
    if(var){
	FreeItem(&from_var);
	InitList(&from_var);
	var=0;
    };
}

void AggregatorPortNodeVarlink::Init(AggregatorPortNodeVar* var)
{
    this->var=var;
    if(var){
	InitItem(&from_var,&var->links);
    }else{
	InitList(&from_var);
    };
}

void AggregatorPortNodeVarlink::Free()
{
    if(var){
	FreeItem(&from_var);
	InitList(&from_var);
	var=0;
    };
}

void Aggregator::DeletePortFork(AggregatorPortFork* pf)
{
    IndexFork* fork=pf->port->owner;
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	AggregatorPortFork::Branch* bran=&pf->branches[ibranch];
	if(bran->dst){
	    if(!bran->dst->anode){
		DeletePort(bran->dst);
		assert(!bran->dst);
	    }else{
		bran->dst=0;
		FreeItem(&bran->from_dst);
		for(int i=0;i<fork->branches[ibranch].dst_n_vars;++i){
		    bran->dst_vars[i].Free();
		};
	    };
	};
    };

    FreeItem(&pf->from_aggregator);
    FreeItem(&pf->from_src);
    for(int i=0;i<fork->com_n_vars;++i)pf->com_vars()[i].Free();
    free(pf);
}


void AggregatorPortUpdef::Delete()
{
    FreeItem(&from_aggregator);
    FreeItem(&from_parent);
    for(int i=0;i<n_vars;++i)parent_varset()[i].Free();
    for(int ibranch=0;ibranch<n_branches;++ibranch){
	AggregatorPortUpdef::Branch* bran=(AggregatorPortUpdef::Branch*)&branches[ibranch];
	if(!bran->child)continue;
	FreeItem(&bran->from_child);
	for(int i=0;i<n_vars;++i){
	    child_varset(ibranch)[i].Free();
	};
    };
    free(this);
}


void AggregatorPortFunc::Delete()
{
    if(dst){
	assert(dst->func_as_dst=this);
	dst->func_as_dst=0;
	dst=0;
    };
    for(int iarg=0;iarg<argc;++iarg){
	AggregatorPortFunc::Arg* arg=&argv[iarg];
	if(arg->src){
	    FreeItem(&arg->from_src);
	    arg->src=0;
	};
    };
    free(this);
}

void Aggregator::ClearPorts()
{
LOG("Aggregator::ClearPorts()")ENDL
    while(!port_nodes.Empty()){
	AggregatorPortNode* node=GetAggregateByMember(AggregatorPortNode,from_aggregator,port_nodes.next);
	DeletePort(node);
    };
LOG()
    assert(port_steps.Empty());
    while(!port_vars.Empty()){
	AggregatorPortVar* port_var=GetAggregateByMember(AggregatorPortVar,from_aggregator,port_vars.next);
	assert(port_var->def_links.Empty());
	port_var->Delete();
    };
LOG()
}

AggregatorPortVar* Aggregator::CreatePortVar()
{
    AggregatorPortVar* var=(AggregatorPortVar*)malloc(sizeof(AggregatorPortVar));
    assert(var);
    InitItem(&var->from_aggregator,&port_vars);
    InitList(&var->def_links);
    return var;
}

AggregatorPortVar* Aggregator::ObtainNamedPortVar(int nam_var)
{
    assert(nam_var>=0&&nam_var<n_vars());
    AggregatorPortVar* &pv=namer.vars[nam_var].port_var;
    if(!pv){
	pv=CreatePortVar();
	pv->nam_var=nam_var;
	pv->com_var=-1;
	if(ret_com_n_vars>0&&ret_comnam_varmap){
	    for(int i=0;i<ret_com_n_vars;++i){
		if(ret_comnam_varmap[i]==nam_var){
		    pv->com_var=i;
		    break;
		};
	    };
	};
    };
    return pv;
}


AggregatorPortNodeVar* AggregatorPortNode::CreateVar()
{
    AggregatorPortNodeVar* var=(AggregatorPortNodeVar*)malloc(sizeof(AggregatorPortNodeVar));
    assert(var);
    var->owner=this;
    var->owner_pat_var=-1;
    InitItem(&var->from_owner,&vars);
    InitList(&var->links);
    var->definer.Init();
    return var;
}

void AggregatorPortVar::Delete()
{
    FreeItem(&from_aggregator);
    while(!def_links.Empty()){
	AggregatorPortVarlink* link=GetAggregateByMember(AggregatorPortVarlink,from_var,def_links.next);
	assert(link->var==this);
	FreeItem(&link->from_var);
	InitList(&link->from_var);
	link->var=0;
    };
    assert(def_links.Empty());

    free(this);
}

/*
void AggregatorPortVar::Join(AggregatorPortVar* dst)
{
LOG("AggregatorPortVar::Join %s to %s",initial_var?initial_var->name:0,dst->initial_var?dst->initial_var->name:0)ENDL
    assert(dst&&dst!=this);
    while(!links.Empty()){
	AggregatorPortVarlink* link=GetAggregateByMember(AggregatorPortVarlink,from_root_var,links.next);
	assert(link->root_var==this);
	AggregatorPortNodeVar* pnv0=link->node_var;
	bool has=false;
	for(Item* item=dst->links.next;item!=&dst->links;item=item->next){
	    AggregatorPortVarlink* link1=GetAggregateByMember(AggregatorPortVarlink,from_root_var,item);
	    AggregatorPortNodeVar* pnv1=link1->node_var;
	    if(pnv0->owner==pnv1->owner){
		if(link->def)link1->def=true;
		link->Delete();
		if(pnv0!=pnv1)pnv0->Join(pnv1);
		has=true;
		break;
	    };
	};
	if(!has){
	    link->root_var=dst;
	    FreeItem(&link->from_root_var);
	    InitItem(&link->from_root_var,&dst->links);
	};
    };
}
*/

void AggregatorPortNodeVar::Hide(bool del)
{
    if(owner_pat_var==-1)return;
    assert(owner);
    assert(owner_pat_var>=0);
    assert(owner->anode);
    assert(owner_pat_var<owner->anode->pat_n_vars());
    assert(owner->anode->port==owner);
    AggregatorNodeVar* anv=&owner->anode->pat_vars[owner_pat_var];
    assert(anv->port_var==this);
    anv->port_var=0;
int nam_var=anv->nam_var;
    owner_pat_var=-1;
//#warning "Should think about"
//Deleting with links may be valid for inconcsistent nodes
//But anyways should service definer for deleted stage vars as well as they needed by port_steps
    if(links.Empty()){
	if(del)Delete();
    }else{
if(!definer.var){
LOG("owner->anode->id=%d nam_var=%d",owner->anode->id,nam_var)ENDL
};
	assert(definer.var);
if(del&&!definer.var)Delete();
    };
}

void AggregatorPortNodeVar::Delete()
{
    Hide(false);
    FreeItem(&from_owner);
    definer.Free();
    while(!links.Empty()){
	AggregatorPortNodeVarlink* link=GetAggregateByMember(AggregatorPortNodeVarlink,from_var,links.next);
	assert(link->var==this);
	link->var=0;
	FreeItem(&link->from_var);
	InitList(&link->from_var);
    };
    free(this);
}

void Aggregator::Join(AggregatorPortNodeVar* src_pnv,AggregatorPortNodeVar* dst_pnv)
{
    assert(dst_pnv&&dst_pnv!=src_pnv);
    if(src_pnv->definer.var){
	if(!dst_pnv->definer.var||CompareNamPriorities(src_pnv->definer.var->nam_var,dst_pnv->definer.var->nam_var)>0){
	    dst_pnv->definer.Free();
	    dst_pnv->definer.Init(src_pnv->definer.var);
	};
    };

    while(!src_pnv->links.Empty()){
	AggregatorPortNodeVarlink* link=GetAggregateByMember(AggregatorPortNodeVarlink,from_var,src_pnv->links.next);
	assert(link->var==src_pnv);
	link->var=dst_pnv;
	FreeItem(&link->from_var);
	InitItem(&link->from_var,&dst_pnv->links);
    };
    src_pnv->Delete();
}


void Aggregator::DeletePort(AggregatorPortNode* port)
{
    LOG("Aggregator::DeletePortNode(port=%p)  port->anode->id=%d",port,port->anode?port->anode->id:-1)ENDL

    if(port->anode){
	HidePort(port,false);
    };
    assert(!port->anode);

    while(!port->funcs_as_src.Empty()){
	AggregatorPortFunc::Arg* arg=GetAggregateByMember(AggregatorPortFunc::Arg,from_src,port->funcs_as_src.next);
	assert(arg->src==port&&arg->iarg>=0);
	AggregatorPortFunc* pf=GetAggregateByMember(AggregatorPortFunc,argv[arg->iarg],arg);
	assert(arg->iarg<=pf->argc);
	assert(pf->dst!=port);
LOG("pf->dst=%p",pf->dst)ENDL
	DeletePort(pf->dst);
    };
    if(port->func_as_dst){
	AggregatorPortFunc* pf=port->func_as_dst;
	port->func_as_dst=0;
	assert(pf->dst==port);
	pf->dst=0;
	for(int iarg=0;iarg<pf->argc;++iarg){
	    FreeItem(&pf->argv[iarg].from_src);
	};
	free(pf);
    };
    while(!port->forks_as_dst.Empty()){
	AggregatorPortFork::Branch* bran=GetAggregateByMember(AggregatorPortFork::Branch,from_dst,port->forks_as_dst.next);
	assert(bran->ibranch>=0);
	AggregatorPortFork* pf=GetAggregateByMember(AggregatorPortFork,branches[bran->ibranch],bran);
	IndexFork* fork=pf->port->owner;
	assert(bran->ibranch<fork->n_branches);
	FreeItem(&bran->from_dst);
	bran->dst=0;

	for(int dst_var=0;dst_var<fork->branches[bran->ibranch].dst_n_vars;++dst_var){
	    bran->dst_vars[dst_var].Free();
	};

    };
    while(!port->forks_as_src.Empty()){
	AggregatorPortFork* fork=GetAggregateByMember(AggregatorPortFork,from_src,port->forks_as_src.next);
	DeletePortFork(fork);
    };

    while(!port->updefs_as_parent.Empty()){
	AggregatorPortUpdef* updef=GetAggregateByMember(AggregatorPortUpdef,from_parent,port->updefs_as_parent.next);
	updef->Delete();
    };
    while(!port->updefs_as_child.Empty()){
	AggregatorPortUpdef::Branch* bran=GetAggregateByMember(AggregatorPortUpdef::Branch,from_child,port->updefs_as_child.next);
	assert(bran->ibranch>=0);
	AggregatorPortUpdef* updef=GetAggregateByMember(AggregatorPortUpdef,branches[bran->ibranch],bran);
	updef->Delete();
    };
    while(!port->vars.Empty()){
	AggregatorPortNodeVar* var=GetAggregateByMember(AggregatorPortNodeVar,from_owner,port->vars.next);
	var->Delete();
    };
    FreeItem(&port->from_aggregator);
    free(port);
}

AggregatorPortNode* Aggregator::CreatePort()
{
    AggregatorPortNode* port=(AggregatorPortNode*)malloc(sizeof(AggregatorPortNode));
    assert(port);
    InitList(&port->forks_as_src);
    InitList(&port->forks_as_dst);
    InitList(&port->updefs_as_parent);
    InitList(&port->updefs_as_child);
    InitList(&port->funcs_as_src);
    InitItem(&port->from_aggregator,&port_nodes);
    InitList(&port->vars);
    port->anode=0;
    port->func_as_dst=0;
    return port;
}


void Aggregator::HidePortVar(AggregatorPortVar* pv)
{
    if(pv->nam_var>=0){
	assert(pv->nam_var<n_vars());
	assert(pv==namer.vars[pv->nam_var].port_var);
	namer.vars[pv->nam_var].port_var=0;
	pv->nam_var=-1;
	assert(pv->com_var==-1);
    };

    if(pv->def_links.Empty()){
	pv->Delete();
    };
}

void Aggregator::HidePort(AggregatorPortNode* node,bool del)
{
    if(node->anode){
LOG("HidePort anode->id=%d del=%d",node->anode->id,del)ENDL
	assert(node->anode->port==node);
	for(int pat_var=0;pat_var<node->anode->pat_n_vars();++pat_var){
	    AggregatorNodeVar* anv=&node->anode->pat_vars[pat_var];
//LOG("anv->nam_var=%d anv->stage.stage=%d",anv->nam_var,anv->stage.stage)ENDL
	    if(anv->port_var)anv->port_var->Hide();
	};
	node->anode->port=0;
	node->anode=0;
    };

    if(del&&node->forks_as_src.Empty()&&node->forks_as_dst.Empty()&&node->funcs_as_src.Empty()
	&&node->updefs_as_parent.Empty()&&node->updefs_as_child.Empty())
    {
	if(!node->func_as_dst){
	    DeletePort(node);
	};
    };
}


void Aggregator::JoinWithoutVars(AggregatorPortNode* old,AggregatorPortNode* res)
{
LOG("JoinPortNodes old=%p,res=%p",old,res)ENDL
    assert(old&&res&&old!=res);
    assert(!old->anode);
    assert(old->vars.Empty());
    while(!old->forks_as_src.Empty()){
	AggregatorPortFork* pf=GetAggregateByMember(AggregatorPortFork,from_src,old->forks_as_src.next);
	assert(pf->src==old);
	pf->src=res;
	FreeItem(&pf->from_src);
	InitItem(&pf->from_src,&res->forks_as_src);
    };
    while(!old->forks_as_dst.Empty()){
	AggregatorPortFork::Branch* bran=GetAggregateByMember(AggregatorPortFork::Branch,from_dst,old->forks_as_dst.next);
	assert(bran->dst==old&&bran->ibranch>=0);
	bran->dst=res;
	FreeItem(&bran->from_dst);
	InitItem(&bran->from_dst,&res->forks_as_dst);
    };

    while(!old->updefs_as_parent.Empty()){
	AggregatorPortUpdef* updef=GetAggregateByMember(AggregatorPortUpdef,from_parent,old->updefs_as_parent.next);
	assert(updef->parent==old);
	updef->parent=res;
	FreeItem(&updef->from_parent);
	InitItem(&updef->from_parent,&res->updefs_as_parent);
    };
    while(!old->updefs_as_child.Empty()){
	AggregatorPortUpdef::Branch* bran=GetAggregateByMember(AggregatorPortUpdef::Branch,from_child,old->updefs_as_child.next);
	assert(bran->child==old&&bran->ibranch>=0);
	bran->child=res;
	FreeItem(&bran->from_child);
	InitItem(&bran->from_child,&res->updefs_as_child);
    };

    while(!old->funcs_as_src.Empty()){
	AggregatorPortFunc::Arg* arg=GetAggregateByMember(AggregatorPortFunc::Arg,from_src,old->funcs_as_src.next);
	assert(arg->src==old&&arg->iarg>=0);

	AggregatorPortFunc* pf=GetAggregateByMember(AggregatorPortFunc,argv[arg->iarg],arg);
	assert(arg->iarg<pf->argc);
	if(pf->dst==res){
	    pf->Delete();
	}else{
	    arg->src=res;
	    FreeItem(&arg->from_src);
	    InitItem(&arg->from_src,&res->funcs_as_src);
	};
    };
    if(old->func_as_dst){
	old->func_as_dst->Delete();
	//May be some functional consequences?
    };

    DeletePort(old);
}



AggregatorPortFork* Aggregator::CreatePortFork(AggregatorPortNode* parent,IndexPort* port,int branchset)
{
    IndexFork* fork=port->owner;
    const int ind_n_vars=fork->src->n_vars();
    const int com_n_vars=fork->com_n_vars;

    int total_vars=com_n_vars;
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	if(branchset&(1<<ibranch))total_vars+=fork->branches[ibranch].dst_n_vars;
    };

    AggregatorPortFork* step=(AggregatorPortFork*)
	malloc(sizeof(AggregatorPortFork)+sizeof(AggregatorPortFork::Branch)*fork->n_branches
		+sizeof(AggregatorPortNodeVarlink)*total_vars);
    assert(step);

    step->type=AggregatorPortStep::typeFork;
    step->src=parent;
    InitItem(&step->from_aggregator,&port_steps);
    InitItem(&step->from_src,&parent->forks_as_src);
    step->port=port;

    for(int i=0;i<com_n_vars;++i)step->com_vars()[i].Init();

    AggregatorPortNodeVarlink* last=step->com_vars()+com_n_vars;

    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	AggregatorPortFork::Branch* bran=&step->branches[ibranch];
	bran->dst=0;
	InitList(&bran->from_dst);
	bran->ibranch=ibranch;

	if(branchset&(1<<ibranch)){
	    int dst_n_vars=fork->branches[ibranch].dst_n_vars;
	    bran->dst_vars=last;
	    for(int i=0;i<dst_n_vars;++i)(last++)->Init();
	}else{
	    bran->dst_vars=0;
	};
    };

LOG("CreatePortFork() return %p",step)ENDL

    return step;
}


AggregatorPortUpdef* Aggregator::CreatePortUpdef(AggregatorFork* agfork,int upd_n_vars,const int* par_vars)
{
LOG("CreatePortUpdef(fork->id=%d) ",agfork->id)PrintVarmap(upd_n_vars,par_vars);ENDL
/*
for(int i=0;i<upd_n_vars;++i){
int nam_var=agfork->parent->pat_vars[par_vars[i]].nam_var;
LOG("nam_vars[%d]=%s",i,namer.vars[nam_var].var->name)ENDL
};
*/
    assert(agfork->parent->port);
    if(!agfork->parent->port){LOG()return 0;}
    assert(!agfork->parent->inconsistent);
    for(int i=0;i<upd_n_vars;++i)assert(par_vars[i]>=0&&par_vars[i]<agfork->parent->pat_n_vars());
    AggregatorNode* brans[GetListSize(&agfork->branches)];
    int n_branches=0;
    for(Item* item=agfork->branches.next;item!=&agfork->branches;item=item->next){
	AggregatorNode* anode=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	if(anode->inconsistent){
	    assert(!anode->port);
	    continue;
	};
	if(!anode->port){LOG()return 0;}
	brans[n_branches++]=anode;
    };
    AggregatorPortUpdef* updef=(AggregatorPortUpdef*)
	malloc(sizeof(AggregatorPortUpdef)+sizeof(AggregatorPortUpdef::Branch)*n_branches
	      +sizeof(AggregatorPortNodeVarlink)*(n_branches+1)*upd_n_vars);
    assert(updef);
    updef->type=AggregatorPortStep::typeUpdef;
    InitItem(&updef->from_aggregator,&port_steps);
    updef->parent=agfork->parent->port;
    InitItem(&updef->from_parent,&updef->parent->updefs_as_parent);
    updef->n_branches=n_branches;
    updef->n_vars=upd_n_vars;
    for(int i=0;i<upd_n_vars;++i){
	int par_var=par_vars[i];
	assert(par_var>=0&&par_var<agfork->parent->pat_n_vars());

	AggregatorPortNodeVar* port_node_var=agfork->parent->pat_vars[par_var].port_var;
	assert(port_node_var);
	updef->parent_varset()[i].Init(port_node_var);
//int definer_nam_var=(port_node_var->definer.var?port_node_var->definer.var->nam_var:-1);
//LOG("par_definer = %s",definer_nam_var>=0?namer.vars[definer_nam_var].var->name:0)ENDL
    };
    for(int ibranch=0;ibranch<n_branches;++ibranch){
	AggregatorPortUpdef::Branch* bran=&updef->branches[ibranch];
	bran->ibranch=ibranch;
	bran->child=brans[ibranch]->port;
	InitItem(&bran->from_child,&bran->child->updefs_as_child);
	for(int i=0;i<upd_n_vars;++i){
	    int chi_var=brans[ibranch]->parpat_varmap[par_vars[i]];
	    assert(chi_var>=0&&chi_var<brans[ibranch]->pat_n_vars());

	    AggregatorPortNodeVar* port_node_var=brans[ibranch]->pat_vars[chi_var].port_var;
	    assert(port_node_var);
	    updef->child_varset(ibranch)[i].Init(port_node_var);

//int definer_nam_var=(port_node_var->definer.var?port_node_var->definer.var->nam_var:-1);
//LOG("bra_definer = %s",definer_nam_var>=0?namer.vars[definer_nam_var].var->name:0)ENDL

	};
    };
    return updef;
}

AggregatorPortFunc* Aggregator::CreatePortFunc(AggregatorPortNode* dst,bool conj,int _argc,AggregatorPortNode** _argv)
{
    assert(dst&&!dst->func_as_dst);
    assert(_argc>0);
    AggregatorPortNode* argv[_argc];
    int argc=SortTinyArray(_argc,_argv,argv);
    assert(argc>1);

    AggregatorPortFunc* res_pf=(AggregatorPortFunc*)malloc(sizeof(AggregatorPortFunc)+sizeof(AggregatorPortFunc::Arg)*argc);
    assert(res_pf);
    dst->func_as_dst=res_pf;
    res_pf->dst=dst;
    res_pf->argc=argc;
    res_pf->conj=conj;
    for(int iarg=0;iarg<argc;++iarg){
	AggregatorPortFunc::Arg* arg=&res_pf->argv[iarg];
	arg->src=argv[iarg];
	arg->iarg=iarg;
	Item* next;
	for(next=arg->src->funcs_as_src.next;next!=&arg->src->funcs_as_src;next=next->next){
	    if(next>&arg->from_src)break;
	};
	InitItem(&arg->from_src,next);
    };
    return res_pf;
}


void PrintDeclaration(IndexPort* port,std::function<const char*(int)> com_names)
{
    printf("%s %s(",port->owner->n_branches>1?"int":"void",port->name);
    bool comma=false;
    for(int com_var=0;com_var<port->owner->com_n_vars;++com_var){
	if(!port->uses_var(com_var))continue;
	printf("%ssize_t%s",comma?",":"",com_var<port->owner->src->n_vars()?"":"*");
	if(com_names&&com_names(com_var))printf(" _%s",com_names(com_var));
	comma=true;
    };
    printf(")");
}

bool PrintDeclaration(char* &p,const char* end,IndexPort* port,std::function<const char*(int)> com_names)
{
    char* &p1=p;
    if(!PrintString(p1,end,port->owner->n_branches>1?"int ":"void "))return false;
    if(!PrintString(p1,end,port->name))return false;
    if(!PrintString(p1,end,"("))return false;
    bool comma=false;
    for(int com_var=0;com_var<port->owner->com_n_vars;++com_var){
	if(!port->uses_var(com_var))continue;
	if(comma&&!PrintString(p1,end,","))return false;
	if(!PrintString(p1,end,"size_t"))return false;
	if(com_var>=port->owner->src->n_vars()&&!PrintString(p1,end,"*"))return false;
	if(com_names&&com_names(com_var)){
	    if(!PrintString(p1,end," _"))return false;
	    if(!PrintString(p1,end,com_names(com_var)))return false;
	};
	comma=true;
    };
    if(!PrintString(p1,end,")"))return false;
    p=p1;
    return true;
}

bool Aggregator::PrintCode(char* &p,const char* end)
{
LOG("Aggregator::PrintCode")ENDL
    char* p1=p;

    assert(history&&history->port);
    assert(ret_com_n_vars==history->port->owner->com_n_vars);
    assert(ret_n_branches==history->port->owner->n_branches);
    assert(ret_comnam_varmap);

    assert(dst&&dst->port);

    for(Item* item=port_nodes.next;item!=&port_nodes;item=item->next){
	AggregatorPortNode* node=GetAggregateByMember(AggregatorPortNode,from_aggregator,item);
	if(node==dst->port)node->id=0;
	else node->id=-1;
    };

    IndexFork* owner=history->port->owner;


    Var* com_vars[owner->com_n_vars];

    for(int com_var=0;com_var<owner->com_n_vars;++com_var){
	if(!history->port->uses_var(com_var)){
	    com_vars[com_var]=0;
	    continue;
	};
	AggregatorPortVar* port_var=0;
	int nam_var=ret_comnam_varmap[com_var];
	assert(nam_var>=0&&nam_var<namer.n_used_vars);
	port_var=namer.vars[nam_var].port_var;
	com_vars[com_var]=namer.vars[nam_var].var;
	if(port_var){
//LOG("com_var=%d nam_var=%d, port_var->com_var=%d, port_var->nam_var=%d",com_var,nam_var,port_var->com_var,port_var->nam_var)ENDL
	    assert(port_var->nam_var==nam_var);
	    assert(port_var->com_var==com_var);
	};
    };

    if(!PrintDeclaration(p1,end,history->port,[&](int i){return com_vars[i]?com_vars[i]->name:0;}))return false;
    if(!PrintString(p1,end,"\n"))return false;

    int max_n_nodes=GetListSize(&port_nodes);
    int max_n_vars=GetListSize(&port_vars);

    if(!PrintString(p1,end,"{\n    bool nodes["))return false;
    if(!Print_int32_Base10(p1,end,max_n_nodes))return false;
    if(!PrintString(p1,end,"]={1"))return false;
    for(int i=1;i<max_n_nodes;++i)if(!PrintString(p1,end,",0"))return false;
    if(!PrintString(p1,end,"};\n"))return false;


    bool comma=false;
    for(int nam_var=0;nam_var<n_vars();++nam_var){
	AggregatorPortVar* var=namer.vars[nam_var].port_var;
	if(!var)continue;
	assert(var->nam_var==nam_var);
	if(var->com_var>=0)continue;
	if(!PrintString(p1,end,comma?",":"    size_t "))return false;
	if(!PrintString(p1,end,"_"))return false;
	if(!PrintString(p1,end,namer.vars[nam_var].var->name))return false;
	comma=true;
    };
    if(comma&&!PrintString(p1,end,";\n"))return false;
    comma=false;
    for(int nam_var=0;nam_var<n_vars();++nam_var){
	AggregatorPortVar* var=namer.vars[nam_var].port_var;
	if(!var)continue;
	assert(var->nam_var==nam_var);
	if(!PrintString(p1,end,comma?",":"    bool "))return false;
	if(!PrintString(p1,end,"defined_"))return false;
	if(!PrintString(p1,end,namer.vars[nam_var].var->name))return false;
	if(!PrintString(p1,end,var->com_var<owner->src->n_vars()&&history->port->uses_var(var->com_var)?"=1":"=0"))return false;
	comma=true;
    };
    if(comma&&!PrintString(p1,end,";\n"))return false;

    int n_unnamed_vars=0;
    for(Item* item=port_vars.next;item!=&port_vars;item=item->next){
	AggregatorPortVar* var=GetAggregateByMember(AggregatorPortVar,from_aggregator,item);
	if(var->nam_var==-1){
	    assert(var->com_var==-1);
	    var->id=n_unnamed_vars++;
	};
    };

    if(n_unnamed_vars>0){
	if(!PrintString(p1,end,"    size_t unnamed_vars["))return false;
	if(!Print_int32_Base10(p1,end,n_unnamed_vars))return false;
	if(!PrintString(p1,end,"];\n"))return false;
	if(!PrintString(p1,end,"    bool defined_unnamed["))return false;
	if(!Print_int32_Base10(p1,end,n_unnamed_vars))return false;
	if(!PrintString(p1,end,"]={0"))return false;
	for(int i=1;i<n_unnamed_vars;++i)if(!PrintString(p1,end,",0"))return false;
	if(!PrintString(p1,end,"};\n"))return false;
    };

    int next_node_id=1;

    std::function<bool(AggregatorPortNode* port_node)> DefineNode; DefineNode=[&](AggregatorPortNode* port_node){
	assert(port_node);
	if(port_node->id>=0)return true;
	if(port_node->func_as_dst){
	    AggregatorPortFunc* port_func=port_node->func_as_dst;
	    for(int iarg=0;iarg<port_func->argc;++iarg){
		if(!DefineNode(port_func->argv[iarg].src))return false;
	    };
	    port_node->id=next_node_id++;

	    if(!PrintString(p1,end,"    nodes["))return false;
	    if(!Print_int32_Base10(p1,end,port_node->id))return false;
	    if(!PrintString(p1,end,"]=("))return false;
	    for(int iarg=0;iarg<port_func->argc;++iarg){
		if(iarg&&!PrintString(p1,end,port_func->conj?"&&":"||"))return false;
		if(!PrintString(p1,end,"nodes["))return false;
		if(!Print_int32_Base10(p1,end,port_func->argv[iarg].src->id))return false;
		if(!PrintString(p1,end,"]"))return false;
	    };
	    if(!PrintString(p1,end,");\n"))return false;
	};
	assert(port_node->id>=0);
	return true;
    };


    auto PrintVar=[&](AggregatorPortVar* var,bool ref){
//#warning "Temporarily commented"
	assert(var);
	if(!var)return PrintString(p1,end,"?");
	if(var->nam_var>=0){
	    assert(var->nam_var<n_vars());
	    if(var->com_var>=owner->src->n_vars()){
		if(!ref&&!PrintString(p1,end,"*"))return false;
	    }else{
		if(ref&&!PrintString(p1,end,"&"))return false;
	    };
	    if(!PrintString(p1,end,"_"))return false;
	    if(!PrintString(p1,end,namer.vars[var->nam_var].var->name))return false;
	}else{
	    assert(var->id>=0&&var->id<n_unnamed_vars);
	    if(ref&&!PrintString(p1,end,"&"))return false;
	    if(!PrintString(p1,end,"unnamed_vars["))return false;
	    if(!Print_int32_Base10(p1,end,var->id))return false;
	    if(!PrintString(p1,end,"]"))return false;
	};
	return true;
    };

    auto PrintDefiner=[&](AggregatorPortVar* var){
	assert(var);
	if(!PrintString(p1,end,"defined_"))return false;
	if(var->nam_var>=0){
	    assert(var->nam_var<n_vars());
	    if(!PrintString(p1,end,namer.vars[var->nam_var].var->name))return false;
	}else{
	    assert(var->id>=0&&var->id<n_unnamed_vars);
	    if(!PrintString(p1,end,"unnamed["))return false;
	    if(!Print_int32_Base10(p1,end,var->id))return false;
	    if(!PrintString(p1,end,"]"))return false;
	};
	return true;
    };

    auto PrintAssertDefined=[&](AggregatorPortVar* var,bool value){
	assert(var);
	if(!PrintString(p1,end,"assert("))return false;
	if(!value&&!PrintString(p1,end,"!"))return false;
	if(!PrintDefiner(var))return false;
	if(!PrintString(p1,end,");\n"))return false;
	return true;
    };

    auto PrintAssign=[&](AggregatorPortVar* src,AggregatorPortVar* dst,int shift){
	assert(src&&dst&&src!=dst);
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintString(p1,end,"assert("))return false;
	if(!PrintDefiner(src))return false;
	if(!PrintString(p1,end,");\n"))return false;
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintString(p1,end,"assert(!"))return false;
	if(!PrintDefiner(dst))return false;
	if(!PrintString(p1,end,"||"))return false;
	if(!PrintVar(src,false))return false;
	if(!PrintString(p1,end,"=="))return false;
	if(!PrintVar(dst,false))return false;
	if(!PrintString(p1,end,");\n"))return false;
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintVar(dst,false))return false;
	if(!PrintString(p1,end,"="))return false;
	if(!PrintVar(src,false))return false;
	if(!PrintString(p1,end,";\n"))return false;
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintDefiner(dst))return false;
	if(!PrintString(p1,end,"=true;\n"))return false;
	return true;
    };

    auto PrintAssignFromTmp=[&](AggregatorPortVar* pv,int com_var,int shift){
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintString(p1,end,"assert(!"))return false;
	if(!PrintDefiner(pv))return false;
	if(!PrintString(p1,end,"||"))return false;
	if(!PrintVar(pv,false))return false;
	if(!PrintString(p1,end,"==tmp"))return false;
	if(!Print_int32_Base10(p1,end,com_var))return false;
	if(!PrintString(p1,end,");\n"));
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintVar(pv,false))return false;
	if(!PrintString(p1,end,"=tmp"))return false;
	if(!Print_int32_Base10(p1,end,com_var))return false;
	if(!PrintString(p1,end,";\n"))return false;
	for(int i=0;i<shift;++i)if(!PrintString(p1,end,"    "))return false;
	if(!PrintDefiner(pv))return false;
	if(!PrintString(p1,end,"=true;\n"))return false;
	return true;
    };



    auto ComparePriorities=[&](AggregatorPortVar* v0,AggregatorPortVar* v1){
	if(v0==v1)return 0;
	if(!v0)return v1?-1:0;
	else if(!v1)return 1;
	return CompareNamPriorities(v0->nam_var,v1->nam_var);
    };

    auto PrintNodeVar=[&](AggregatorPortNodeVar* var,bool ref){
//#warning "Temporarily commented"
	assert(var);
	if(!var)return PrintString(p1,end,"?");
	AggregatorPortVar* root_var=var->definer.var;
	assert(root_var);
	if(root_var){
	    return PrintVar(root_var,ref);
	}else{
	    return PrintString(p1,end,"?");
	};
    };



    for(Item* item=port_steps.next;item!=&port_steps;item=item->next){
	AggregatorPortStep* port_step=GetAggregateByMember(AggregatorPortStep,from_aggregator,item);
	if(port_step->type==AggregatorPortStep::typeFork){
	    AggregatorPortFork* port_fork=(AggregatorPortFork*)(port_step);
char tmp[256];snprintf(tmp,sizeof(tmp),"/""/port_fork %p\n",port_fork);
PrintString(p1,end,tmp);
	    IndexFork* fork=port_fork->port->owner;
	    int single_ibranch=-1;
	    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
		if(port_fork->branches[ibranch].dst){
		    if(single_ibranch<0){
			single_ibranch=ibranch;
		    }else{
			single_ibranch=-1;
			break;
		    };
		};
	    };

	    const int ind_n_vars=fork->src->n_vars();
	    const int com_n_vars=fork->com_n_vars;

	    if(!DefineNode(port_fork->src))return false;
	    if(!PrintString(p1,end,"    if(nodes["))return false;
	    if(!Print_int32_Base10(p1,end,port_fork->src->id))return false;
	    if(!PrintString(p1,end,"]){\n"))return false;
if(port_fork->src->anode){
char tmp[256];snprintf(tmp,sizeof(tmp),"/""/anode->id=%d\n",port_fork->src->anode->id);
PrintString(p1,end,tmp);
};
	    bool comma=false;
	    for(int i=ind_n_vars;i<com_n_vars;++i){
//	    for(int i=0;i<com_n_vars;++i){
//		AggregatorPortNodeVar* pnv=port_fork->com_vars()[i].var;
//		if(!pnv){
		    if(!port_fork->port->uses_var(i))continue;
		    if(!PrintString(p1,end,comma?",":"        size_t "))return false;
		    if(!PrintString(p1,end,"tmp"))return false;
		    if(!Print_int32_Base10(p1,end,i))return false;
		    comma=true;
//		};
	    };
	    if(comma&&!PrintString(p1,end,";\n"))return false;
//	    for(int i=0;i<com_n_vars;++i){
	    for(int i=0;i<ind_n_vars;++i){
		AggregatorPortNodeVar* pnv=port_fork->com_vars()[i].var;
		if(pnv){
		    if(!PrintString(p1,end,"        "))return false;
		    if(!PrintAssertDefined(pnv->definer.var,true))return false;
		};
	    };

	    if(!PrintString(p1,end,"        "))return false;
	    if(single_ibranch<0&&!PrintString(p1,end,"int ret="))return false;
	    if(!PrintString(p1,end,port_fork->port->name))return false;
	    if(!PrintString(p1,end,"("))return false;

	    comma=false;
	    for(int i=0;i<com_n_vars;++i){
		if(!port_fork->port->uses_var(i))continue;
		AggregatorPortNodeVar* node_var=port_fork->com_vars()[i].var;
		if(comma&&!PrintString(p1,end,","))return false;
		comma=true;
//		if(node_var){
		if(node_var&&i<ind_n_vars){
		    if(!PrintNodeVar(node_var,i>=ind_n_vars))return false;
		}else{
		    assert(i>=ind_n_vars);
		    if(!PrintString(p1,end,"&tmp"))return false;
		    if(!Print_int32_Base10(p1,end,i))return false;
		};
	    };

	    if(!PrintString(p1,end,");\n"))return false;


	    for(int i=ind_n_vars;i<com_n_vars;++i){
		AggregatorPortNodeVar* pnv=port_fork->com_vars()[i].var;
		if(pnv&&!PrintAssignFromTmp(pnv->definer.var,i,2))return false;
	    };

	    if(single_ibranch<0){
		if(!PrintString(p1,end,"        switch(ret){\n"))return false;
	    };
	    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
		AggregatorPortFork::Branch* port_bran=&port_fork->branches[ibranch];
		if(!port_bran->dst)continue;
		if(port_bran->dst->id<0){
		    port_bran->dst->id=next_node_id++;
		};
		if(single_ibranch<0){
		    if(!PrintString(p1,end,"        case "))return false;
		    if(!Print_int32_Base10(p1,end,ibranch))return false;
		    if(!PrintString(p1,end,":\n            nodes["))return false;
		    if(!Print_int32_Base10(p1,end,port_bran->dst->id))return false;
		    if(!PrintString(p1,end,"]=true;\n"))return false;
		};

		for(int com_var=ind_n_vars;com_var<com_n_vars;++com_var){
		    int dst_var=fork->srcdst(ibranch)[com_var];
		    if(dst_var<0)continue;
		    if(port_fork->port->abstract_dst(ibranch,dst_var))continue;
		    AggregatorPortNodeVar* par_var=port_fork->com_vars()[com_var].var;
		    AggregatorPortNodeVar* bra_var=port_bran->dst_vars[dst_var].var;
//#warning "Temporarily commented next line"
		    assert(bra_var);

		    if(!par_var&&!PrintAssignFromTmp(bra_var->definer.var,com_var,single_ibranch<0?3:2))return false;

/*
		    if(!par_var){
			if(!PrintString(p1,end,"            "))return false;
			if(!PrintNodeVar(bra_var,false))return false;
			if(!PrintString(p1,end,"=tmp"))return false;
			if(!Print_int32_Base10(p1,end,com_var))return false;
			if(!PrintString(p1,end,";\n"))return false;
		    };
		    if(!PrintString(p1,end,single_ibranch<0?"            ":"        "))return false;
		    if(!PrintDefiner(bra_var->definer.var))return false;
		    if(!PrintString(p1,end,"=true;\n"))return false;
*/
		};

		for(int iv0=0;iv0<ind_n_vars;++iv0){
		    for(int iv1=iv0+1;iv1<ind_n_vars;++iv1){
			if(fork->srcdst(ibranch)[iv0]==fork->srcdst(ibranch)[iv1]){
			    AggregatorPortNodeVar* v0=port_fork->com_vars()[iv0].var;
			    AggregatorPortNodeVar* v1=port_fork->com_vars()[iv1].var;
			    assert(v0&&v1);
			    if(v0==v1)continue;
			    if(!PrintString(p1,end,"            assert("))return false;
			    if(!PrintNodeVar(v0,false))return false;
			    if(!PrintString(p1,end,"=="))return false;
			    if(!PrintNodeVar(v1,false))return false;
			    if(!PrintString(p1,end,");\n"))return false;
			};
		    };
		};
		if(single_ibranch<0&&!PrintString(p1,end,"            break;\n"))return false;
	    };
	    if(single_ibranch<0){
		if(!PrintString(p1,end,"        default: assert(!\"Unexpected return value\");\n"))return false;
		if(!PrintString(p1,end,"        };\n"))return false;
	    };
	    if(!PrintString(p1,end,"    };\n"))return false;
	}else if(port_step->type==AggregatorPortStep::typeUpdef){
	    AggregatorPortUpdef* updef=(AggregatorPortUpdef*)port_step;
//PrintString(p1,end,"/""/updef\n");

	    bool diffed_vars[updef->n_vars];for(int i=0;i<updef->n_vars;++i)diffed_vars[i]=0;
	    bool diffed_brans[updef->n_branches];for(int i=0;i<updef->n_branches;++i)diffed_brans[i]=0;
	    bool diffed_any=false;
	    for(int ivar=0;ivar<updef->n_vars;++ivar){
		AggregatorPortNodeVar* pnv=updef->parent_varset()[ivar].var;
		assert(pnv);
		AggregatorPortVar* pv=pnv->definer.var;
		assert(pv);
		for(int ibranch=0;ibranch<updef->n_branches;++ibranch){
		    AggregatorPortNodeVar* cnv=updef->child_varset(ibranch)[ivar].var;
		    assert(cnv);
		    AggregatorPortVar* cv=cnv->definer.var;
//#warning "Temporarily commented"
		    assert(cv);
		    //...

		    if(pv!=cv)diffed_any=diffed_vars[ivar]=diffed_brans[ibranch]=true;
		};
	    };

//#warning "Temporarily commented"
	    if(!diffed_any)continue;

	    assert(updef->parent);
	    DefineNode(updef->parent);
//#warning "Temporarily trued"
	    for(int i=0;i<updef->n_branches;++i)if(diffed_brans[i])DefineNode(updef->branches[i].child);
	    if(!PrintString(p1,end,"    if(nodes["))return false;
	    if(!Print_int32_Base10(p1,end,updef->parent->id))return false;
	    if(!PrintString(p1,end,"]){\n"))return false;

	    bool first=true;
	    for(int ibranch=0;ibranch<updef->n_branches;++ibranch){
//#warning "Temporarily commented"
		if(!diffed_brans[ibranch])continue;

		if(!PrintString(p1,end,"        "))return false;
		if(!first&&!PrintString(p1,end,"}else "))return false;
		if(!PrintString(p1,end,"if(nodes["))return false;
		if(!Print_int32_Base10(p1,end,updef->branches[ibranch].child->id))return false;
		if(!PrintString(p1,end,"]){\n"))return false;
		first=false;
		for(int ivar=0;ivar<updef->n_vars;++ivar){
		    AggregatorPortVar* pv=updef->parent_varset()[ivar].var->definer.var;
		    AggregatorPortVar* cv=updef->child_varset(ibranch)[ivar].var->definer.var;
//#warning "Temporarily commented"
		    if(pv==cv)continue;
		    if(!PrintAssign(cv,pv,3))return false;

		};
	    };
	    if(!first&&!PrintString(p1,end,"        };\n"))return false;
	    if(!PrintString(p1,end,"    };\n"))return false;
	};
    };

    if(dst->ret_value!=-1){
	assert(dst->ret_value==0);
	assert(ret_n_branches==1);
    };

    std::function<bool(AggregatorNode*)> f;f=[&](AggregatorNode* node){
//PrintString(p1,end,"/""/ f(node->id=");
//Print_int32_Base10(p1,end,node->id);
//PrintString(p1,end,")\n");

	if(!node->port)return false;
	if(node->ret_value==-1){
	    if(ListChilds(node,f))return true;
	}else{
	    assert(node->ret_value>=0);
	    assert(node->ret_value<owner->n_branches);
	    if(!DefineNode(node->port))return true;

	    if(ret_n_branches>1){
		if(!PrintString(p1,end,"    if(nodes["))return true;
		if(!Print_int32_Base10(p1,end,node->port->id))return true;
		if(!PrintString(p1,end,"]){\n"))return true;
	    };

	    for(int com_var=history->port->owner->src->n_vars();com_var<history->port->owner->com_n_vars;++com_var){
		if(owner->srcdst(node->ret_value)[com_var]<0)continue;
		if(history->port->abstract_varsets()[node->ret_value]&(1<<com_var))continue;
		int nam_var=ret_comnam_varmap[com_var];
		assert(nam_var>=0&&nam_var<n_vars());
		AggregatorPortVar* pv=namer.vars[nam_var].port_var;
		assert(pv);
		AggregatorPortNodeVar* pnv=0;
		int pat_var=node->nampat_varmap[nam_var];
		if(pat_var>=0){
		    assert(pat_var<node->pat_n_vars());
		    pnv=node->pat_vars[pat_var].port_var;
		    assert(pnv);
		};
		assert(pnv);
		assert(pnv->definer.var);
		if(pnv->definer.var!=pv){

		    if(!PrintAssign(pnv->definer.var,pv,ret_n_branches>1?2:1))return false;
		};
	    };
	    if(ret_n_branches>1){
		if(!PrintString(p1,end,"        return "))return true;
		if(!Print_int32_Base10(p1,end,node->ret_value))return true;
		if(!PrintString(p1,end,";\n    };\n"))return true;
	    };
	};

	return false;
    };
    if(f(dst))return false;
    if(ret_n_branches>1){
	if(!PrintString(p1,end,"    return -1;\n"))return false;
    };
    if(!PrintString(p1,end,"}\n"))return false;
    p=p1;
    return true;
}


bool PrintCodeH(char* &p,const char* end,Base* base)
{
    char* p1=p;
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
	    IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
	    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
		IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
		if(!PrintDeclaration(p1,end,port,nullptr))return false;
		if(!PrintString(p1,end,";\n"))return false;
	    };
	};
    };
    p=p1;
    return true;
}

bool PrintCodeC(char* &p,const char* end,Base* base)
{
    char* p1=p;
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
	    IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
	    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
		IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
		if(port->proof){
LOG("Printing proof for port %s...",port->name)ENDL
		    if(!PrintString(p1,end,"\n"))return false;
		    Aggregator l_aggregator;
		    if(!port->proof->aggregator){
LOG("Loading aggregator for port %s...",port->name)ENDL
			l_aggregator.Init(base,port->proof);
		    };
		    bool res=port->proof->aggregator->PrintCode(p1,end);
		    if(port->proof->aggregator==&l_aggregator)l_aggregator.Free();
		    if(!res)return false;
		}else if(port->axiom){
		    if(!PrintString(p1,end,"\n"))return false;
		    char name[16];
		    if(!PrintDeclaration(p1,end,port,[&](int i){
			snprintf(name,sizeof(name),"%d",i);
			return name;
		    }))return false;
		    if(!PrintString(p1,end,"\n{\n"))return false;
		    if(!port->axiom->PrintCode(p1,end,4))return false;
		    if(!PrintString(p1,end,"\n}\n"))return false;
		};
	    };
	};
    };
    p=p1;
    return true;
}


void Aggregator::ValidatePortUpdefs()
{
return;
}
