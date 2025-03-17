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
#include "parsing.h"
#include "index.h"
#include "names.h"
#include "utils.h"

bool IndexPort::uses_var(int com_var)
{
    if(com_var<0||com_var>=owner->com_n_vars)return false;
    for(int ibranch=0;ibranch<owner->n_branches;++ibranch){
	if(0==(abstract_varsets()[ibranch]&(1<<com_var)))return true;
    };
    return false;
}

bool IndexPort::abstract_dst(int ibranch,int dst_var)
{
    assert(ibranch>=0&&ibranch<owner->n_branches);
    assert(dst_var>=0&&dst_var<owner->branches[ibranch].dst_n_vars);
    for(int com_var=0;com_var<owner->com_n_vars;++com_var)if(owner->srcdst(ibranch)[com_var]==dst_var){
	if(0==(abstract_varsets()[ibranch]&(1<<com_var)))return false;
    };
    return true;
}

void IndexPort::Delete()
{
    assert(prooflinks.Empty());
    if(proof){
	AggregatorHistory* ah=proof;
	if(ah->aggregator){
	    ah->port=0;
	}else{
	    ah->Free();
	    free(ah);
	};
    };
    if(axiom)axiom->Free();
    FreeItem(&from_owner);
    free(axiom);
    free(this);
}

void DeleteFork(IndexFork* fork)
{
    assert(fork->prooflinks.Empty());
    while(!fork->ports.Empty()){
	IndexPort* port=GetAggregateByMember(IndexPort,from_owner,fork->ports.next);
	port->Delete();
    };
    while(!fork->branch_perms.Empty()){
	IndexBranchPermutation* bp=GetAggregateByMember(IndexBranchPermutation,from_fork,fork->branch_perms.next);
	while(!bp->var_perms.Empty()){
	    IndexVarPermutation* vp=GetAggregateByMember(IndexVarPermutation,from_fork_bp,bp->var_perms.next);
	    FreeItem(&vp->from_fork_bp);
	    free(vp);
	};
	FreeItem(&bp->from_fork);
	free(bp);
    };
    if(fork->src){
	FreeItem(&fork->from_src);
	InitList(&fork->from_src);
	fork->src=0;
    };
    Release(fork->mid_pat);
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	IndexBranch* bran=&fork->branches[ibranch];
	if(bran->dst){
	    FreeItem(&bran->from_dst);
	    InitList(&bran->from_dst);
	    bran->dst=0;
	};
    };

    free(fork);
}


void ProofLink::Delete()
{
    FreeItem(&from_src);
    FreeItem(&from_dst);
    free(this);
}


void Release(IndexFork* &fork)
{
    if(!fork)return;
    assert(fork->ref_count>0);
    if(0==--fork->ref_count){
//	DeleteFork(fork);
    };
    fork=0;
}

int IndexBranchPermutation::Convert(int src)
{
    int dst=0;
    for(int i=0;i<fork->n_branches;++i){
	if(src&(1<<i))dst|=(1<<perm[i]);
    };
    return dst;
}

int IndexBranchPermutation::ConvertInv(int src)
{
    int dst=0;
    for(int i=0;i<fork->n_branches;++i){
	if(src&(1<<perm[i]))dst|=(1<<i);
    };
    return dst;
}

bool IndexFork::ListPermutations(std::function<bool(IndexVarPermutation*)> cb)
{
    for(Item* item=branch_perms.next;item!=&branch_perms;item=item->next){
	IndexBranchPermutation* fbp=GetAggregateByMember(IndexBranchPermutation,from_fork,item);
	for(Item* item=fbp->var_perms.next;item!=&fbp->var_perms;item=item->next){
	    IndexVarPermutation* fvp=GetAggregateByMember(IndexVarPermutation,from_fork_bp,item);
	    if(cb(fvp))return true;
	};
    };
    return false;
}

IndexVarPermutation* IndexFork::GetVarPermutation(const int* var_perm)
{
    assert(IsPermutation(src->n_vars(),var_perm));
    IndexVarPermutation* res=0;

/*
    for(Item* item=branch_perms.next;item!=&branch_perms&&!res;item=item->next){
	IndexBranchPermutation* fbp=GetAggregateByMember(IndexBranchPermutation,from_fork,item);
	for(Item* item=fbp->var_perms.next;item!=&fbp->var_perms&&!res;item=item->next){
	    IndexVarPermutation* fvp=GetAggregateByMember(IndexVarPermutation,from_fork_bp,item);
	    res=fvp;
	    for(int i=0;i<src->n_vars();++i)if(fvp->perm[i]!=var_perm[i])res=0;
	};
    };
/*Causes a rare glitch without calling ListPermutations, just while initializing the lambda, so replaced with an inline scan
//But opens up another glitch elsewhere, just some memory corruption I guess
*/
    ListPermutations([&](IndexVarPermutation* vp){
	for(int i=0;i<src->n_vars();++i)if(vp->perm[i]!=var_perm[i])return false;
	res=vp;
	return true;
    });
    assert(res);
    return res;
}


bool IndexFork::CreatesNewVars(int ibranch)
{
    assert(ibranch>=0&&ibranch<n_branches);
    for(int src_var=src->n_vars();src_var<com_n_vars;++src_var){
	if(srcdst(ibranch)[src_var]>=0)return true;
    };
    return false;
}

IndexVarPermutation* IndexFork::identity()
{
    IndexVarPermutation* res=0;
    for(Item* item=branch_perms.next;item!=&branch_perms;item=item->next){
	IndexBranchPermutation* fbp=GetAggregateByMember(IndexBranchPermutation,from_fork,item);
	if(IsIdentity(n_branches,fbp->perm)){
	    for(Item* item=fbp->var_perms.next;item!=&fbp->var_perms;item=item->next){
		IndexVarPermutation* fvp=GetAggregateByMember(IndexVarPermutation,from_fork_bp,item);
		if(IsIdentity(src->n_vars(),fvp->perm))return fvp;
	    };
	};
    };
    assert(!"Must have identity");
    return 0;
}

void AddPermutation(IndexFork* fork,const int* var_perm,const int* branch_perm)
{
    assert(IsPermutation(fork->n_vars(),var_perm));
    assert(IsPermutation(fork->n_branches,branch_perm));
    IndexBranchPermutation* fbp=0;
    IndexVarPermutation* fvp=0;

    for(Item* item=fork->branch_perms.next;item!=&fork->branch_perms;item=item->next){
	IndexBranchPermutation* fbp0=GetAggregateByMember(IndexBranchPermutation,from_fork,item);
	bool compatible=true;
	for(int i=0;i<fork->n_branches&&compatible;++i)compatible=(fbp0->perm[i]==branch_perm[i]);
	if(compatible){
	    assert(!fbp);
	    fbp=fbp0;
	};

	for(Item* item=fbp0->var_perms.next;item!=&fbp0->var_perms;item=item->next){
	    IndexVarPermutation* fvp0=GetAggregateByMember(IndexVarPermutation,from_fork_bp,item);
	    bool compatible=true;
	    for(int i=0;i<fork->n_vars()&&compatible;++i)compatible=(fvp0->perm[i]==var_perm[i]);
	    if(compatible){
		assert(!fvp);
		assert(fbp==fbp0);
		fvp=fvp0;
	    };
	};

    };
    if(!fbp){
	assert(!fvp);
	fbp=(IndexBranchPermutation*)malloc(sizeof(IndexBranchPermutation)+sizeof(int)*fork->n_branches);
	assert(fbp);
	fbp->fork=fork;
	InitItem(&fbp->from_fork,&fork->branch_perms);
	InitList(&fbp->var_perms);
	for(int i=0;i<fork->n_branches;++i)fbp->perm[i]=branch_perm[i];
    };

    if(!fvp){
	fvp=(IndexVarPermutation*)malloc(sizeof(IndexVarPermutation)+sizeof(int)*fork->n_vars());
	assert(fvp);
	fvp->fork_bp=fbp;
	InitItem(&fvp->from_fork_bp,&fbp->var_perms);
	for(int i=0;i<fork->n_vars();++i)fvp->perm[i]=var_perm[i];
    };
}


int* IndexFork::srcmid()
{
    return (int*)(void*)(branches+n_branches);
}

int* IndexFork::srcdst(int ibranch)
{
    assert(ibranch>=0&&ibranch<n_branches);
    return ((int*)(void*)(branches+n_branches))+com_n_vars+ibranch*(com_n_vars+mid_n_vars);
}

int* IndexFork::middst(int ibranch)
{
    assert(ibranch>=0&&ibranch<n_branches);
    return ((int*)(void*)(branches+n_branches))+com_n_vars+ibranch*(com_n_vars+mid_n_vars)+com_n_vars;
}

int* IndexBranch::srcdst()
{
    IndexFork* fork=GetAggregateByMember(IndexFork,branches[ibranch],this);
    return fork->srcdst(ibranch);
}


bool InitPermutations(IndexFork* fork,const int* dst_n_vars,const int** srcdst,Index2** dst)
{
    Index2* src=fork->src;
    const int n_branches=fork->n_branches;
    return !src->var_automorphisms.ListElements([&](const int* src_perm){
	int bra_perm[n_branches];
	bool must=false;
	for(int ibranch0=0;ibranch0<n_branches;++ibranch0){
		bra_perm[ibranch0]=-1;
		Index2* dst0=dst[ibranch0];
		int dst0_n_vars=dst_n_vars[ibranch0];
		int _dst01_perm[dst0_n_vars];
		int _dst10_perm[dst0_n_vars];
		bool compatible=true;
		for(int ibranch1=0;ibranch1<n_branches;++ibranch1){
		    if(dst[ibranch1]!=dst0||dst_n_vars[ibranch1]!=dst0_n_vars)continue;
		    bool compatible=true;
		    for(int i=0;i<dst0_n_vars;++i)_dst01_perm[i]=_dst10_perm[i]=-1;
		    for(int src0_var=0;src0_var<src->n_vars();++src0_var){
			int src1_var=src_perm[src0_var];
			int dst0_var=srcdst[ibranch0][src0_var];
			int dst1_var=srcdst[ibranch1][src1_var];
			if(dst0_var<0||dst1_var<0){
			    if(dst0_var>=0||dst1_var>=0)compatible=false;
			    continue;
			};
			assert(dst0_var<dst0_n_vars&&dst1_var<dst0_n_vars);

			if(_dst01_perm[dst0_var]==-1)_dst01_perm[dst0_var]=dst1_var;
			else if(_dst01_perm[dst0_var]!=dst1_var){compatible=false;break;};
			if(_dst10_perm[dst1_var]==-1)_dst10_perm[dst1_var]=dst0_var;
			else if(_dst10_perm[dst1_var]!=dst0_var){compatible=false;break;};
		    };
		    if(!compatible)continue;

		    int dst01_perm[dst0_n_vars];
		    int dst10_perm[dst0_n_vars];
		    compatible=dst0->var_automorphisms.ListElements([&](const int* dst_perm1){
			CopyArray(dst0_n_vars,_dst01_perm,dst01_perm);
			CopyArray(dst0_n_vars,_dst10_perm,dst10_perm);
			for(int dst0_var=0;dst0_var<dst0->n_vars();++dst0_var){
			    int dst1_var=dst_perm1[dst0_var];
			    if(dst01_perm[dst0_var]==-1)dst01_perm[dst0_var]=dst1_var;
			    else if(dst01_perm[dst0_var]!=dst1_var)return false;
			    if(dst10_perm[dst1_var]==-1)dst10_perm[dst1_var]=dst0_var;
			    else if(dst10_perm[dst1_var]!=dst0_var)return false;
			};
			return true;
		    });
		    if(compatible){
			for(int i=0;i<dst0_n_vars;++i)assert(dst01_perm[i]>=0&&dst10_perm[i]>=0);
			if(bra_perm[ibranch0]!=-1)return true;
			bra_perm[ibranch0]=ibranch1;
			if(ibranch0!=ibranch1)must=true;
		    };
		};
	};

	if(!IsPermutation(n_branches,bra_perm)){
	    return must;
	};

	AddPermutation(fork,src_perm,bra_perm);
	return false;
    });
}


IndexFork* CreateFork(Index2* src,int n_branches,int com_n_vars,const int* dst_n_vars,const int** comdst,Index2** dst)
{
    assert(n_branches>0&&n_branches<=max_n_branches);
    assert(src&&com_n_vars>=src->n_vars());
    assert(com_n_vars<=max_pattern_vars);

    bool comref[com_n_vars];for(int i=0;i<com_n_vars;++i)comref[i]=false;
    for(int ibranch=0;ibranch<n_branches;++ibranch){
	assert(dst[ibranch]&&comdst[ibranch]);
	if(dst_n_vars[ibranch]<dst[ibranch]->n_vars()||dst_n_vars[ibranch]>com_n_vars){LOG()return 0;}
	bool dstref[dst_n_vars[ibranch]];for(int i=0;i<dst_n_vars[ibranch];++i)dstref[i]=false;
	for(int com_var=0;com_var<com_n_vars;++com_var){
	    int dst_var=comdst[ibranch][com_var];
	    if(dst_var<0){
		if(com_var<src->n_vars()){LOG()return 0;}
	    }else{
		if(dst_var>=dst_n_vars[ibranch]){LOG()return 0;}
		dstref[dst_var]=true;
		comref[com_var]=true;
	    };
	};
	for(int i=dst[ibranch]->n_vars();i<dst_n_vars[ibranch];++i)if(!dstref[i]){LOG()return 0;}
    };
    for(int i=src->n_vars();i<com_n_vars;++i)if(!comref[i]){LOG()return 0;}

    int mid_max_n_vars=0;for(int i=0;i<n_branches;++i)if(mid_max_n_vars<dst_n_vars[i])mid_max_n_vars=dst_n_vars[i];
    mid_max_n_vars+=com_n_vars;
    int srcmid_varmap[com_n_vars];
    int middst_varmap0[n_branches][mid_max_n_vars];
    int* middst_varmap[n_branches];for(int i=0;i<n_branches;++i)middst_varmap[i]=middst_varmap0[i];

    Pattern2* mid_pat=0;
    int mid_n_vars;

    if(n_branches==1){
	mid_pat=AddRef(dst[0]->pattern);
	mid_n_vars=dst_n_vars[0];
	for(int i=0;i<com_n_vars;++i)srcmid_varmap[i]=comdst[0][i];
	for(int i=0;i<mid_n_vars;++i)middst_varmap[0][i]=i;
    }else{

	Pattern2* dst_pats[n_branches];
	for(int i=0;i<n_branches;++i)dst_pats[i]=dst[i]->pattern;
	mid_pat=CreatePattern2Common(com_n_vars,n_branches,comdst,dst_n_vars,dst_pats,mid_n_vars,srcmid_varmap,middst_varmap);
    };

    IndexFork* fork=(IndexFork*)malloc(sizeof(IndexFork)+sizeof(IndexBranch)*n_branches
					+sizeof(int)*(com_n_vars+n_branches*(com_n_vars+mid_n_vars)));
    assert(fork);
    fork->ref_count=1;
    fork->src=src;
    fork->mid_pat=mid_pat;
    InitItem(&fork->from_src,&src->forks);
    InitList(&fork->branch_perms);
    InitList(&fork->ports);
    InitList(&fork->prooflinks);
    fork->n_branches=n_branches;
    fork->com_n_vars=com_n_vars;
    fork->mid_n_vars=mid_n_vars;
    for(int com_var=0;com_var<com_n_vars;++com_var){
	int mid_var=srcmid_varmap[com_var];
	assert(mid_var>=0&&mid_var<mid_n_vars);
	fork->srcmid()[com_var]=mid_var;
    };

    for(int ibranch=0;ibranch<n_branches;++ibranch){
	IndexBranch* bran=&fork->branches[ibranch];
	bran->ibranch=ibranch;
	bran->dst=dst[ibranch];
	InitItem(&bran->from_dst,&bran->dst->brans);
	int* combra=fork->srcdst(ibranch);
	bran->dst_n_vars=dst_n_vars[ibranch];
	for(int com_var=0;com_var<com_n_vars;++com_var){
	    int dst_var=comdst[ibranch][com_var];
	    assert(dst_var==-1||dst_var>=0&&dst_var<bran->dst_n_vars);
	    combra[com_var]=dst_var;
	};
	int* midbra=fork->middst(ibranch);
	for(int mid_var=0;mid_var<mid_n_vars;++mid_var){
	    int dst_var=middst_varmap[ibranch][mid_var];
	    assert(dst_var==-1||dst_var>=0&&dst_var<bran->dst_n_vars);
	    midbra[mid_var]=dst_var;
	};
    };

    if(!InitPermutations(fork,dst_n_vars,comdst,dst)){
	DeleteFork(fork);
	return 0;
    };

    return fork;
}

IndexPort* CreatePort(IndexFork* fork,const char* p_name,const char* end_name)
{
    assert(fork);
    assert(end_name>p_name);
//    IndexPort* port=(IndexPort*)malloc(sizeof(IndexPort)+sizeof(int)*3*fork->n_branches+end_name-p_name+1);
    IndexPort* port=(IndexPort*)malloc(sizeof(IndexPort)+sizeof(int)*3*fork->n_branches);
    assert(port);
    port->owner=fork;
    port->axiom=0;
    port->proof=0;
    InitItem(&port->from_owner,&fork->ports);
    for(int i=0;i<fork->n_branches;++i)port->del_defined_varsets[i]=0;
    for(int i=0;i<fork->n_branches;++i)port->del_defunct_varsets()[i]=0;
    for(int i=0;i<fork->n_branches;++i)port->abstract_varsets()[i]=0;
    port->name=(char*)malloc(end_name-p_name+1);
    memcpy(port->name,p_name,end_name-p_name);
    port->name[end_name-p_name]='\0';
    InitList(&port->prooflinks);
    return port;
}

bool IndexPort::Rename(const char* p,const char* end)
{
    assert(owner&&owner->src&&owner->src->base);
    assert(end>p);
    if(owner->src->base->FindPort(p,end))return false;
    free(name);
    name=(char*)malloc(end-p+1);
    memcpy(name,p,end-p);
    name[end-p]='\0';
    return true;
}

bool SavePort(char* &p,const char* end,IndexPort* port)
{
    char* p1=p;
    if(!PrintString(p1,end,"    <port name="))return false;
    if(!PrintString(p1,end,port->name))return false;
    if(!PrintString(p1,end," del_defined="))return false;
    if(!SaveVarmap(p1,end,port->owner->n_branches,port->del_defined_varsets))return false;
    if(!PrintString(p1,end," del_defunct="))return false;
    if(!SaveVarmap(p1,end,port->owner->n_branches,port->del_defunct_varsets()))return false;
    if(!PrintString(p1,end," abstract="))return false;
    if(!SaveVarmap(p1,end,port->owner->n_branches,port->abstract_varsets()))return false;
    if(!PrintString(p1,end,">\n"))return false;
    if(port->axiom&&port->axiom->n_rows>0){
	if(!port->axiom->Save(p1,end))return false;
    };
    p=p1;
    return true;
}

IndexPort* LoadPort(const char* &p,const char* end,IndexFork* owner)
{
    const char* p1=p;
    if(!ParseString(p1,end,"<port name="))return 0;
    const char* p_name=p1;
    if(!ParseName(p1,end))return 0;
    const char* end_name=p1;
    ParseSpace(p1,end);
    int del_defined_varsets[owner->n_branches];
    int del_defunct_varsets[owner->n_branches];
    int abstract_varsets[owner->n_branches];
    if(ParseString(p1,end,"del_defined=")){
	if(!LoadSizedVarmap(p1,end,owner->n_branches,del_defined_varsets)){LOG()return 0;}
	ParseSpace(p1,end);
    }else{
	for(int i=0;i<owner->n_branches;++i)del_defined_varsets[i]=0;
    };
    if(ParseString(p1,end,"del_defunct=")){
	if(!LoadSizedVarmap(p1,end,owner->n_branches,del_defunct_varsets)){LOG()return 0;}
	ParseSpace(p1,end);
    }else{
	for(int i=0;i<owner->n_branches;++i)del_defunct_varsets[i]=0;
    };
    if(ParseString(p1,end,"abstract=")){
	if(!LoadSizedVarmap(p1,end,owner->n_branches,abstract_varsets)){LOG()return 0;}
	ParseSpace(p1,end);
    }else{
	for(int i=0;i<owner->n_branches;++i)abstract_varsets[i]=0;
    };

    if(!ParseString(p1,end,">")){LOG()return 0;}
    IndexPort* port=CreatePort(owner,p_name,end_name);
    assert(port);
    for(int i=0;i<owner->n_branches;++i){
	port->del_defined_varsets[i]=del_defined_varsets[i]|del_defunct_varsets[i];
	port->del_defunct_varsets()[i]=del_defunct_varsets[i];
	port->abstract_varsets()[i]=abstract_varsets[i];
    };
    p=p1;

    InputCode* code=0;
    ParseSpace(p1,end);
    code=(InputCode*)malloc(sizeof(InputCode));
    assert(code);
    code->Init();
    if(code->Load(p1,end)){
	p=p1;
    }else{
	code->Free();
	free(code);
	code=0;
    };
    port->axiom=code;

    return port;
}

bool SaveFork(char* &p,const char* end,IndexFork* fork)
{
    char* p1=p;

    char buf[256];
    int n=snprintf(p1,end-p1,"<fork id=%d src=%d n_vars=%d n_branches=%d>\n",
		   fork->id,fork->src->id,fork->com_n_vars,fork->n_branches);
    if(n<0||n>=end-p1)return false;
    p1+=n;
    for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	if(!PrintString(p1,end,"    <branch dst="))return false;
	if(!Print_int32_Base10(p1,end,fork->branches[ibranch].dst->id))return false;
	if(!PrintString(p1,end," n_vars="))return false;
	if(!Print_int32_Base10(p1,end,fork->branches[ibranch].dst_n_vars))return false;
	if(!PrintString(p1,end," srcdst="))return false;
	if(!SaveVarmap(p1,end,fork->com_n_vars,fork->branches[ibranch].srcdst()))return false;
	if(!PrintString(p1,end,">\n"))return false;
    };
    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
	IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
	if(!SavePort(p1,end,port))return false;
    };
    p=p1;
    return true;
}

IndexFork* LoadFork(const char* &p,const char* end,Item* new_indexes)
{
    const char* p1=p;

    uint32_t id,src_id,com_n_vars,n_branches;
    bool portable=false;

    if(!ParseString(p1,end,"<fork id="))return 0;
    if(!Parse_uint32_Base10(p1,end,&id))assert(0);
    if(!ParseString(p1,end," src="))assert(0);
    if(!Parse_uint32_Base10(p1,end,&src_id))assert(0);
    if(!ParseString(p1,end," n_vars="))assert(0);
    if(!Parse_uint32_Base10(p1,end,&com_n_vars))assert(0);
    if(!ParseString(p1,end," n_branches="))assert(0);
    if(!Parse_uint32_Base10(p1,end,&n_branches))assert(0);
    assert(n_branches>0&&n_branches<=max_n_branches);
    if(!ParseString(p1,end,">"))assert(0);
    Index2* src=0;

    for(Item* item=new_indexes->next;item!=new_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(index->id==src_id){
	    src=index;
	    break;
	};
    };
    if(!src||com_n_vars<src->n_vars())assert(0);
    Index2* dst[n_branches];
    int _srcdst[n_branches][com_n_vars];
    const int* srcdst[n_branches];
    int dst_n_vars[n_branches];

    for(int ibranch=0;ibranch<n_branches;++ibranch){
	uint32_t dst_id,n_vars;
	ParseSpace(p1,end);
	if(!ParseString(p1,end,"<branch dst="))assert(0);
	if(!Parse_uint32_Base10(p1,end,&dst_id))assert(0);
	if(!ParseString(p1,end," n_vars="))assert(0);
	if(!Parse_uint32_Base10(p1,end,&n_vars))assert(0);
	if(!ParseString(p1,end," srcdst="))assert(0);
	srcdst[ibranch]=_srcdst[ibranch];
	dst_n_vars[ibranch]=n_vars;
	if(!LoadSizedVarmap(p1,end,com_n_vars,_srcdst[ibranch]))assert(0);
	if(!ParseString(p1,end,">"))assert(0);

	dst[ibranch]=0;
	for(Item* item=new_indexes->next;item!=new_indexes;item=item->next){
	    Index2* index=GetAggregateByMember(Index2,from_base,item);
	    if(index->id==dst_id){
		dst[ibranch]=index;
		break;
	    };
	};
	assert(dst[ibranch]);
	assert(dst_n_vars[ibranch]>=dst[ibranch]->n_vars());
    };

//    if(!CheckSrcPermutationInvariance(src,n_branches,dst,srcdst))assert(0);
    IndexFork* fork=CreateFork(src,n_branches,com_n_vars,dst_n_vars,srcdst,dst);
    if(!fork){
	LOG("id=%d",id);ENDL;
	assert(false);
	return 0;
    };
    fork->id=id;

    while(true){
	const char* p2=p1;
	ParseSpace(p2,end);
	IndexPort* port=LoadPort(p2,end,fork);
	if(!port)break;
	p1=p2;
    };

    p=p1;

    return fork;
}
