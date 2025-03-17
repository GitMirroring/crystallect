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
#include "assert.h"

#include <stdio.h>
#include <string.h>

#include "names.h"
#include "parsing.h"
#include "utils.h"

Item funcs;
Item vars;

//int total_n_funcs;
int Func::count;
static const int allow_func_reloading=false;

void EnsureNamesInited()
{
    static bool inited=false;
    if(!inited){
	inited=true;
	InitList(&funcs);
	Func::count=0;
	InitList(&vars);
    };
}

Func* FindFunc(const char* p,const char* end)
{
    EnsureNamesInited();
    assert(!allow_func_reloading);
    for(Item* item=funcs.next;item!=&funcs;item=item->next){
	Func* func=(Func*)item;

	int len=strlen(func->name);
	if(len==end-p&&!memcmp(p,func->name,len)){
	    return func;
	};
    };
    return 0;
}

Func* GetFunc(const char* p,const char* end,int argc,bool ret)
{
    int n_params=argc+(ret?1:0);
    assert(n_params>0&&n_params<max_func_params);
    EnsureNamesInited();


    for(Item* item=funcs.next;item!=&funcs;item=item->next){
	Func* func=(Func*)item;

	int len=strlen(func->name);
	if(len==end-p&&!memcmp(p,func->name,len)){
	    if(func->argc==argc&&func->ret==ret)return func;
	    if(!allow_func_reloading)return 0;
	};
/*
	if(func->argc==argc&&func->ret==ret){
	    int len=strlen(func->name);
	    if(len==end-p&&!memcmp(p,func->name,len))return func;
	};
*/
    };
    Func* func=(Func*)malloc(sizeof(Func)+end-p+1);
    assert(func);
    func->NamedObject::type=NamedObject::Func;
    func->name=(char*)(void*)(func+1);
    func->argc=argc;
    func->ret=ret;
    memcpy(func->name,p,end-p);
    func->name[end-p]='\0';
    InitList(&func->defdeps);

    Item* item=funcs.next;
    int id=0;
    while(item!=&funcs){
	Func* func0=(Func*)item;
	assert(id==func0->id);
	int c=strcasecmp(func->name,func0->name);
	if(c==0)c=strcmp(func->name,func0->name);
	if(c<=0){
	    if(c<0)break;
	    if(func->argc<=func0->argc){
		if(func->argc<func0->argc)break;
		if(!func->ret){
		    assert(func0->ret);
		    break;
		}else{
		    assert(!func0->ret);
		};
	    };
	};
	++id;
	item=item->next;
    };
    func->id=id++;
    InitItem(func,item);
    while(item!=&funcs){
	Func* func0=(Func*)item;
	++func0->id;
	assert(id++==func0->id);
	item=item->next;
    };
//    ++total_n_funcs;
    ++Func::count;
    assert(id==Func::count);
    return func;
}

Func* GetFunc(int id)
{
    EnsureNamesInited();
    for(Item* item=funcs.next;item!=&funcs;item=item->next){
	Func* func=(Func*)item;
	if(func->id==id)return func;
    };
    return 0;
}

Var* GetVar(const char* p,const char* end)
{
    EnsureNamesInited();
    for(Item* item=vars.next;item!=&vars;item=item->next){
	Var* var=(Var*)item;
	int len=strlen(var->name);
	if(len==end-p&&!memcmp(p,var->name,len)){
	    ++var->ref_count;
	    return var;
	};
    };
    Var* var=(Var*)malloc(sizeof(Var)+end-p+1);
    assert(var);
    var->NamedObject::type=NamedObject::Var;
    var->name=(char*)(void*)(var+1);
    var->ref_count=1;
    memcpy(var->name,p,end-p);
    var->name[end-p]='\0';
    InitItem(var,&vars);
    return var;
}

void ReleaseVar(Var* var)
{
//if(var)fprintf(stderr,"%s %d: Release var %s ref_count=%d\n",__FILE__,__LINE__,var->name,var->ref_count);
    if(var&&0==--var->ref_count){
//fprintf(stderr,"%s %d: delete var %s\n",__FILE__,__LINE__,var->name);
	FreeItem(var);
	free(var);
    };
}


bool FuncDefdep::Print(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintPredicate(p1,end,func,GetIdentityVarmap(),[&](char* &p,const char* end,int var){
	static const char* names[3]={"const","in","out"};
	int i=0;
	if(src_varset&(1<<var))i=1;
	else if(dst_varset&(1<<var))i=2;
	return PrintString(p,end,names[i]);
    }))return false;
    p=p1;
    return true;
}

void FuncDefdep::Delete()
{
    FreeItem(&from_func);
    free(this);
}

void AddFuncDefdep(Func* func,const int* params)
{
    int src_varset=0;
    int dst_varset=0;
    for(int i=0;i<func->n_params();++i){
	if(params[i]==1)src_varset|=(1<<i);
	else if(params[i]==2)dst_varset|=(1<<i);
	else assert(params[i]==0);
    };
    if(src_varset==0||dst_varset==0)return;

    for(Item* item=func->defdeps.next;item!=&func->defdeps;){
	FuncDefdep* fr=GetAggregateByMember(FuncDefdep,from_func,item);
	item=item->next;
	if(0==(src_varset&~fr->src_varset)&&0==(dst_varset&~fr->dst_varset))return;
	if(0==(fr->src_varset&~src_varset)&&0==(fr->dst_varset&~dst_varset)){
	    FreeItem(&fr->from_func);
	    free(fr);
	};
    };
    FuncDefdep* fd=(FuncDefdep*)malloc(sizeof(FuncDefdep));
    assert(fd);
    fd->type=NamedObject::FuncDefdep;
    fd->name=0;
    fd->func=func;
    fd->src_varset=src_varset;
    fd->dst_varset=dst_varset;
    InitItem(&fd->from_func,&func->defdeps);
}

bool PrintVar(Var* var,char* &p,const char* end)
{
    ssize_t len=strlen(var->name);
    if(!PrintData(p,end,&len))return false;
    if(!PrintData(p,end,var->name,len))return false;
    return true;
}

Var* ParseVar(const char* &p,const char* end)
{
    ssize_t len;
    if(!ParseData(p,end,&len))return 0;
    if(end-p<len)return 0;
    Var* var=GetVar(p,p+len);
    p+=len;
    return var;
}

Var* ParseVarText(const char* &p,const char* end)
{
    const char* p0=p;
    uint32_t id;
    if(ParseName(p,end)||Parse_uint32(p,end,&id)){
	Var* var=GetVar(p0,p);
	return var;
    };
    return 0;
}

bool ParseVarmap(const char* &p,const char* end,int& n_vars,Var** vars,int min_n_vars)
{
    const char* p1=p;
    if(!ParseChar(p1,end,'{'))return false;
    int n=0;
    bool valid=false;
    while(true){
	ParseSpace(p1,end);
	if(ParseChar(p1,end,'}')){
	    valid=true;
	    break;
	};
	if(n>=n_vars)break;
	if(n){
	    if(!ParseChar(p1,end,','))break;
	    ParseSpace(p1,end);
	};
	vars[n]=ParseVarText(p1,end);
	if(!vars[n])break;
	++n;
    };
    if(!valid||n<min_n_vars){
	for(int i=0;i<n;++i)ReleaseVar(vars[i]);
	return false;
    };
    n_vars=n;
    p=p1;
    return true;
}

bool PrintVarmap(char* &p,const char* end,int n_vars,Var** vars,bool allow_nulls)
{
    char* p1=p;
    if(!PrintChar(p1,end,'{'))return false;
    for(int i=0;i<n_vars;++i){
	if(i&&!PrintChar(p1,end,','))return false;
	assert(allow_nulls||vars[i]);
//	if(!PrintString(p1,end,vars[i]->name))return false;
	if(!PrintString(p1,end,vars[i]?vars[i]->name:"?"))return false;
    };
    if(!PrintChar(p1,end,'}'))return false;
    p=p1;
    return true;
}

bool ParseSizedVarmap(const char* &p,const char* end,int n_vars,Var** vars)
{
    return ParseVarmap(p,end,n_vars,vars,n_vars);
}


bool PrintPredicate(char* &p,const char* end,Func* func,Var** params)
{
    if(!PrintString(p,end,func->name))return false;
    if(!PrintChar(p,end,'('))return false;
    for(int i=0;i<func->argc;++i){
	if(i&&!PrintString(p,end,", "))return false;
	if(!PrintString(p,end,params[i]?params[i]->name:"?"))return false;
    };
    if(!PrintChar(p,end,')'))return false;
    if(func->ret){
	if(!PrintString(p,end," = "))return false;
	if(!PrintString(p,end,params[func->argc]?params[func->argc]->name:"?"))return false;
    };
    return true;
}

bool PrintPredicate(char* &p,const char* end,Func* func,const int* params)
{
    if(!PrintString(p,end,func->name))return false;
    if(!PrintChar(p,end,'('))return false;
    for(int i=0;i<func->argc;++i){
	if(i&&!PrintString(p,end,", "))return false;
	if(!Print_int32_Base10(p,end,params[i]))return false;
    };
    if(!PrintChar(p,end,')'))return false;
    if(func->ret){
	if(!PrintString(p,end," = "))return false;
	if(!Print_int32_Base10(p,end,params[func->argc]))return false;
    };
    return true;
}

bool PrintPredicate(char* &p,const char* end,Func* func,const int* params,std::function<bool(char*&,const char*,int)> cbPrintVar)
{
    if(!PrintString(p,end,func->name))return false;
    if(!PrintChar(p,end,'('))return false;
    for(int i=0;i<func->argc;++i){
	if(i&&!PrintString(p,end,", "))return false;
	if(!cbPrintVar(p,end,params[i]))return false;
    };
    if(!PrintChar(p,end,')'))return false;
    if(func->ret){
	if(!PrintString(p,end," = "))return false;
	if(!cbPrintVar(p,end,params[func->argc]))return false;
    };
    return true;
}

bool PrintEquation(char* &p,const char* end,int eq_size,Var** eq)
{
    for(int i=0;i<eq_size;++i){
	if(i&&!PrintString(p,end," = "))return false;
	if(!PrintString(p,end,eq[i]->name))return false;
    };
    return true;
}

bool PrintEquation(char* &p,const char* end,int eq_size,const int* eq)
{
    for(int i=0;i<eq_size;++i){
	if(i&&!PrintString(p,end," = "))return false;
	if(!Print_int32_Base10(p,end,eq[i]))return false;
    };
    return true;
}

bool PrintEquation(char* &p,const char* end,int eq_size,const int* eq,std::function<bool(char*&,const char*,int)> cbPrintVar)
{
    for(int i=0;i<eq_size;++i){
	if(i&&!PrintString(p,end," = "))return false;
	if(!cbPrintVar(p,end,eq[i]))return false;
    };
    return true;
}

bool ParsePredicate(const char* &p,const char* end,Func* &func,Var** params,int max_params,bool allow_nulls)
{
    uint32_t id;
    const char* p1=p;
    ParseSpace(p1,end);
    const char* p_func=p1;
    if(!ParseName(p1,end))return false;
    const char* end_func=p1;
    ParseSpace(p1,end);
    if(!ParseChar(p1,end,'('))return false;

    int argc=0;
    const char* s_params[max_params][2];
    while(true){
	ParseSpace(p1,end);
	if(ParseChar(p1,end,')'))break;
	if(argc>=max_params)return false;
	if(argc>0){
	    if(!ParseChar(p1,end,','))return false;
	    ParseSpace(p1,end);
	    if(argc>=max_func_params-1)return false;
	};
	s_params[argc][0]=p1;
	if(allow_nulls&&ParseChar(p1,end,'?')){
	    s_params[argc][0]=0;
	}else{
	    if(!ParseName(p1,end)&&!Parse_uint32(p1,end,&id))return false;
	    s_params[argc][1]=p1;
	};
	++argc;
    };
    const char* p2=p1;
//    p=p1;
    bool ret=false;
    ParseSpace(p2,end);
    if(ParseChar(p2,end,'=')){
	if(argc>=max_params)return false;
	ParseSpace(p2,end);
	s_params[argc][0]=p2;
	if(allow_nulls&&ParseChar(p2,end,'?')){
	    s_params[argc][0]=0;
	    p1=p2;
	    ret=true;
	}else if(ParseName(p2,end)||Parse_uint32(p2,end,&id)){
	    s_params[argc][1]=p2;
	    p1=p2;
	    ret=true;
	};
    };
    if(argc==0&&!ret)return false;
    func=GetFunc(p_func,end_func,argc,ret);
    if(!func)return false;
    for(int i=0;i<func->n_params();++i){
	params[i]=(s_params[i][0]?GetVar(s_params[i][0],s_params[i][1]):0);
    };
    p=p1;
    return true;
}

bool ParsePredicate(const char* &p,const char* end,Func* &func,int* params,int max_params)
{
    uint32_t id;
    const char* p1=p;
    ParseSpace(p1,end);
    const char* p_func=p1;
    if(!ParseName(p1,end))return false;
    const char* end_func=p1;
    ParseSpace(p1,end);
    if(!ParseChar(p1,end,'('))return false;

    int argc=0;
    while(true){
	ParseSpace(p1,end);
	if(ParseChar(p1,end,')'))break;
	if(argc>=max_params)return false;
	if(argc>0){
	    if(!ParseChar(p1,end,','))return false;
	    ParseSpace(p1,end);
	};
	if(!Parse_uint32(p1,end,&id))return false;
	params[argc]=id;
	++argc;
    };
    const char* p2=p1;
//    p=p1;
    bool ret=false;
    ParseSpace(p2,end);
    if(ParseChar(p2,end,'=')){
	if(argc>=max_params)return false;
	ParseSpace(p2,end);
	if(Parse_uint32(p2,end,&id)){
	    params[argc]=id;
	    p1=p2;
	    ret=true;
	};
    };
    if(argc==0&&!ret)return false;
    func=GetFunc(p_func,end_func,argc,ret);
    if(!func)return false;
    p=p1;
    return true;
}

bool ParsePredicate(const char* &p,const char* end,Func* &func,int* params,std::function<int(const char*&,const char*)> cbParseVar)
{
    const char* p1=p;
    ParseSpace(p1,end);
    const char* p_func=p1;
    if(!ParseName(p1,end))return false;
    const char* end_func=p1;
    ParseSpace(p1,end);
    if(!ParseChar(p1,end,'('))return false;

    int argc=0;
    while(true){
	ParseSpace(p1,end);
	if(ParseChar(p1,end,')'))break;
	if(argc>=max_func_params)return false;
	if(argc>0){
	    if(!ParseChar(p1,end,','))return false;
	    ParseSpace(p1,end);
	};
	int var=cbParseVar(p1,end);
	if(var<0)return false;
	params[argc]=var;
	++argc;
    };
    const char* p2=p1;
//    p=p1;
    bool ret=false;
    ParseSpace(p2,end);
    if(ParseChar(p2,end,'=')){
	if(argc>=max_func_params)return false;
	ParseSpace(p2,end);
	int var=cbParseVar(p2,end);
	if(var>=0){
	    params[argc]=var;
	    p1=p2;
	    ret=true;
	};
    };
    if(argc==0&&!ret)return false;
    func=GetFunc(p_func,end_func,argc,ret);
    if(!func)return false;
    p=p1;
    return true;
}

bool ParseEquation(const char* &p,const char* end,int& eq_size,Var** eq)
{
    uint32_t id;
    const char* p1=p;
    const char* p2=p;
    int max_size=eq_size;
    eq_size=0;
    while(eq_size<max_size){
	ParseSpace(p1,end);
	const char* p0=p1;
	if(!ParseName(p1,end)&&!Parse_uint32(p1,end,&id))break;
	eq[eq_size++]=GetVar(p0,p1);
	p2=p1;
	ParseSpace(p1,end);
	if(!ParseChar(p1,end,'='))break;
    };
    if(eq_size<2){
	for(int i=0;i<eq_size;++i)ReleaseVar(eq[i]);
	eq_size=0;
	return false;
    };
    p=p2;
    return true;
}

bool ParseEquation(const char* &p,const char* end,int& eq_size,int* eq)
{
    uint32_t id;
    const char* p1=p;
    const char* p2=p;
    int max_size=eq_size;
    eq_size=0;
    while(eq_size<max_size){
	ParseSpace(p1,end);
	const char* p0=p1;
	if(!Parse_uint32(p1,end,&id))break;
	eq[eq_size++]=id;
	p2=p1;
	ParseSpace(p1,end);
	if(!ParseChar(p1,end,'='))break;
    };
    if(eq_size<2){
	eq_size=0;
	return false;
    };
    p=p2;
    return true;
}

bool ParseEquation(const char* &p,const char* end,int& eq_size,int* eq,std::function<int(const char*&,const char*)> cbParseVar)
{
    const char* p1=p;
    const char* p2=p;
    int max_size=eq_size;
    eq_size=0;
    while(eq_size<max_size){
	ParseSpace(p1,end);
	const char* p0=p1;
	int var=cbParseVar(p1,end);
	if(var<0)break;
	eq[eq_size++]=var;
	p2=p1;
	ParseSpace(p1,end);
	if(!ParseChar(p1,end,'='))break;
    };
    if(eq_size<2){
	eq_size=0;
	return false;
    };
    p=p2;
    return true;
}
