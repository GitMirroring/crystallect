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
#include "utils.h"

Base main_base;

void Index2::Init(Pattern2* pattern)
{
    id=0;
    this->pattern=AddRef(pattern);
    InitAutomorphisms(&var_automorphisms,this->pattern);
    InitList(&forks);
    InitList(&brans);
    ref_count=1;
    base=0;
    InitList(&from_base);

}


void Base::Init()
{
    root=(Index2*)malloc(sizeof(Index2));
    assert(root);
    root->Init(0);
    root->base=this;
    InitList(&all_indexes);
    InitItem(&root->from_base,&all_indexes);
}

void Base::Free()
{
    while(all_indexes.next!=&all_indexes){
	Index2* index=GetAggregateByMember(Index2,from_base,all_indexes.next);
	Delete(index);
    };
}

Index2* Base::GetIndexById(int id)
{
    for(Item* item=all_indexes.next;item!=&all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(index->id==id)return index;
    };
    return 0;
}

IndexFork* Base::GetForkById(int id)
{
    for(Item* item=all_indexes.next;item!=&all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
	    IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
	    if(fork->id==id)return fork;
	};
    };
    return 0;
}

Index2* Base::FindIndex(Pattern2* pattern,int* patind_varmap)
{
    if(!pattern){
	return root;
    };

    for(Item* item=all_indexes.next;item!=&all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(index->n_vars()!=pattern->n_vars)continue;
	bool ret=false;

	int indpat_varmap[pattern->n_vars];for(int i=0;i<pattern->n_vars;++i)indpat_varmap[i]=-1;

	MatchSubpattern(index->pattern,pattern,indpat_varmap,[&](const int* indpat_varmap){
	    if(IsPermutation(index->n_vars(),indpat_varmap)&&CompareTabs(pattern,index->pattern)){
		assert(Compare(pattern,index->pattern));
		for(int i=0;i<index->n_vars();++i)patind_varmap[indpat_varmap[i]]=i;

		return ret=true;
	    };
	    return false;
	});
	if(ret)return index;
    };
    return 0;
}

IndexPort* Base::FindPort(const char* name,const char* end)
{
    for(Item* item=all_indexes.next;item!=&all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
	    IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
	    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
		IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
		int len=strlen(port->name);
		if(len==end-name&&!memcmp(name,port->name,len))return port;
	    };
	};
    };
    return 0;
}

void Delete(Index2* index)
{
    ++index->ref_count;
    while(!index->forks.Empty()){
	DeleteFork(GetAggregateByMember(IndexFork,from_src,index->forks.next));
    };
    if(!index->brans.Empty()){
	assert(!"Not implemented");
    };
    if(index->pattern){
	Release(index->pattern);
    };
    index->var_automorphisms.Free();

    FreeItem(&index->from_base);
    InitList(&index->from_base);
    index->base=0;
    --index->ref_count;
    if(index->ref_count==0){
	free(index);
    };
}

void Released(Index2* index)
{
    if(!index->base){
	free(index);
    };
    if(index->forks.Empty()&&index->brans.Empty()){
	Delete(index);
    };
}


void Release(Index2* &index)
{
    if(!index)return;
    assert(index->ref_count>0);
    if(0==--index->ref_count){
	Released(index);
    };
    index=0;
}

Index2* Base::CreateIndex(Pattern2* pattern)
{
    assert(pattern);
    Index2* index=(Index2*)malloc(sizeof(Index2));
    assert(index);
    index->Init(pattern);
    index->base=this;
    InitItem(&index->from_base,&all_indexes);

    return index;
}

Index2* Base::GetIndex(Pattern2* pattern,int* patind_varmap)
{
    if(!pattern){
	return AddRef(root);
    };
    Index2* index=FindIndex(pattern,patind_varmap);
    if(index){
	return AddRef(index);
    };
    index=CreateIndex(pattern);
    for(int i=0;i<pattern->n_vars;++i)patind_varmap[i]=i;
    return index;
}

bool SaveIndex2(char* &p,const char* end,Index2* index)
{
    char* p1=p;
    if(!PrintString(p1,end,"<index id="))return false;
    if(!Print_int32_Base10(p1,end,index->id))return false;
    assert(index->pattern);
    if(!PrintString(p1,end," >"))return false;
    if(!SavePattern2(p1,end,index->pattern))return false;
    if(!PrintString(p1,end,"</index>\n"))return false;
    p=p1;
    return true;
}


Index2* LoadIndex2(const char* &p,const char* end,int _id)
{
    uint32_t id;
    Pattern2* pattern=0;

    const char* p1=p;
    ParseSpace(p1,end);
    if(!ParseString(p1,end,"<index id="))return 0;
    if(!Parse_uint32_Base10(p1,end,&id))assert(0);
    assert(id==_id);
    ParseSpace(p1,end);
    if(!ParseString(p1,end,">"))assert(0);
    Index2* index=(Index2*)malloc(sizeof(Index2));
    assert(index);
    index->Init(0);
    index->id=_id;
    index->ref_count=0;
    ParseSpace(p1,end);
    index->pattern=LoadPattern2(p1,end);

    index->var_automorphisms.Free();
    if(!index->pattern)assert(0);
    InitAutomorphisms(&index->var_automorphisms,index->pattern);
    ParseSpace(p1,end);
    if(!ParseString(p1,end,"</index>"))assert(0);
    p=p1;
    return index;
}

bool SaveAxioms(char* &p,const char* end,Base* base)
{
    char* p1=p;
    if(!PrintString(p1,end,"<FuncDefdeps>\n"))return false;
    for(Item* item=funcs.next;item!=&funcs;item=item->next){
	Func* func=(Func*)item;
	for(Item* item=func->defdeps.next;item!=&func->defdeps;item=item->next){
	    FuncDefdep* fd=GetAggregateByMember(FuncDefdep,from_func,item);
/*
	    int params[func->n_params()];
	    for(int i=0;i<func->n_params();++i){
		if(fr->src_varset&(1<<i))params[i]=1;
		else if(fr->dst_varset&(1<<i))params[i]=2;
		else params[i]=0;
	    };
*/
	    if(!PrintString(p1,end,"    "))return false;
	    if(!fd->Print(p1,end))return false;
/*
	    if(!PrintPredicate(p1,end,func,params,[&](char* &p,const char* end,int var){
		const char* names[3]={"const","in","out"};
		assert(var>=0&&var<3);
		return PrintString(p1,end,names[var]);
	    }))return false;
*/
	    if(!PrintString(p1,end,"\n"))return false;
	};
    };
    if(!PrintString(p1,end,"</FuncDefdeps>\n"))return false;
    if(!PrintString(p1,end,"<axioms>\n"))return false;
    int id=1;
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(index==base->root){
	    index->id=0;
	    continue;
	};
	index->id=id++;
	if(!SaveIndex2(p1,end,index))return false;
    };
    int fork_id=0;
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
	    IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
	    fork->id=fork_id++;
	    if(!SaveFork(p1,end,fork))return false;
	};
    };
    if(!PrintString(p1,end,"</axioms>\n"))return false;
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
	    IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
	    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
		IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
		if(port->proof){
		    if(!port->proof->Save(p1,end))return false;
		};
	    };
	};
    };
    p=p1;
    return true;
}

bool LoadAxioms(const char* &p,const char* end,Base* base)
{
    const char* p1=p;

    base->Free();
    base->Init();

    ParseSpace(p1,end);

    if(ParseString(p1,end,"<FuncDefdeps>")){
	ParseSpace(p1,end);
	while(!ParseString(p1,end,"</FuncDefdeps>")){
	    ParseSpace(p1,end);
	    Func* func;
	    int params[max_func_params];
	    if(!ParsePredicate(p1,end,func,params,[&](const char* &p,const char* end){
		if(ParseString(p,end,"const"))return 0;
		else if(ParseString(p,end,"in"))return 1;
		else if(ParseString(p,end,"out"))return 2;
		else return -1;
	    }))return assert(false);
	    AddFuncDefdep(func,params);
	    ParseSpace(p1,end);
	};
	ParseSpace(p1,end);
    };


    if(!ParseString(p1,end,"<axioms>"))return assert(false);
    ParseSpace(p1,end);

    Item new_indexes;
    InitList(&new_indexes);

    Index2* new_root=(Index2*)malloc(sizeof(Index2));
    assert(new_root);
    new_root->Init(0);
    new_root->base=base;
    new_root->id=0;
    InitItem(&new_root->from_base,&new_indexes);
    Index2* index;
    uint32_t id=1;
    while(index=LoadIndex2(p1,end,id)){
	InitItem(&index->from_base,&new_indexes);
	index->base=base;
	++id;
	ParseSpace(p1,end);
    };
    IndexFork* fork;
    while(fork=LoadFork(p1,end,&new_indexes)){
	Release(fork);
	ParseSpace(p1,end);
    };

    ParseSpace(p1,end);
    if(!ParseString(p1,end,"</axioms>"))return assert(false);

    InitItem(&base->all_indexes,&new_indexes);
    FreeItem(&new_indexes);
    base->root=new_root;

    p=p1;

    while(true){
	ParseSpace(p1,end);
	AggregatorHistory* agghis=(AggregatorHistory*)malloc(sizeof(AggregatorHistory));
	assert(agghis);
	agghis->Init();
	if(!agghis->Load(p1,end,base)){
	    agghis->Free();
	    free(agghis);
	    break;
	};
	p=p1;
    };
    return true;
}
