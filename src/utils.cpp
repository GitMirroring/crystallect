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
#include "Item.h"
#include "parsing.h"
#include "utils.h"

const char* log_last_file=0;
int log_last_line=0;

bool ForAllPermutations(int n_vars,int n_vals,std::function<bool(const int* vals)> callback)
{
    assert(n_vars>0&&n_vals>=n_vars);
    assert(callback);
    int perm[n_vars];
    int iter=n_vars;
    uint64_t mask=0;
    bool iter_moved=true;
    while(iter_moved){
	int j=0;
	for(int i=iter-1;i>=0;--i){
	    while(mask&(uint64_t(1)<<j))++j;
	    mask|=(uint64_t(1)<<j);
	    perm[i]=j++;
	};
	iter=0;
	if(callback(perm))return true;
	iter_moved=false;
	while(iter<n_vars){
	    mask&=~(uint64_t(1)<<perm[iter]);
	    while(++perm[iter]<n_vals){
		if(!(mask&(uint64_t(1)<<perm[iter]))){
		    mask|=(uint64_t(1)<<perm[iter]);
		    iter_moved=true;
		    break;
		};
	    };
	    if(iter_moved)break;
	    ++iter;
	};
    };
    return false;
}

bool ForAllCombinations(int n_vars,int n_vals,std::function<bool(const int* vals)> callback)
{
    if(n_vars==0)return callback(0);
    int vals[n_vars];
    int iter=0;
    while(true){
	while(iter<n_vars)vals[iter++]=0;
	if(callback(vals))return true;
	while(++vals[--iter]==n_vals){
	    if(iter==0)return false;
	};
	++iter;
    };
    return false;
}

bool ForAllCombinations(int n_vars,const int* n_vals,std::function<bool(const int* vals)> callback)
{
    if(n_vars==0)return callback(0);
    for(int i=0;i<n_vars;++i)if(n_vals[i]<=0)return false;
    int vals[n_vars];
    int iter=0;
    while(true){
	while(iter<n_vars)vals[iter++]=0;
	if(callback(vals))return true;
	--iter;
	while(++vals[iter]==n_vals[iter]){
	    if(iter==0)return false;
	    --iter;
	};
	++iter;
    };
    return false;
}

void PrintVarmap(int size,const int* varmap)
{
    if(!varmap){fprintf(stderr,"NULL");return;};
    fprintf(stderr,"{");
    for(int i=0;i<size;++i)fprintf(stderr,"%s%d",i?",":"",varmap[i]);
    fprintf(stderr,"}");
}

void PrintVarmap(int size,const bool* varmap)
{
    if(!varmap){fprintf(stderr,"NULL");return;};
    fprintf(stderr,"{");
    for(int i=0;i<size;++i)fprintf(stderr,"%s%d",i?",":"",varmap[i]);
    fprintf(stderr,"}");
}

bool SaveVarmap(char* &p,const char* end,int size,const int* data)
{
    assert(data);
    char* p1=p;
    if(!PrintChar(p1,end,'{'))return false;
    for(int i=0;i<size;++i){
        if(i&&!PrintChar(p1,end,','))return false;
        if(!Print_int32_Base10(p1,end,data[i]))return false;
    };
    if(!PrintChar(p1,end,'}'))return false;
    p=p1;
    return true;
}

bool SaveVarmap(char* &p,const char* end,int size,const bool* data)
{
    assert(data);
    char* p1=p;
    if(!PrintChar(p1,end,'{'))return false;
    for(int i=0;i<size;++i){
        if(i&&!PrintChar(p1,end,','))return false;
        if(!PrintChar(p1,end,data[i]?'1':'0'))return false;
    };
    if(!PrintChar(p1,end,'}'))return false;
    p=p1;
    return true;
}

bool LoadVarmap(const char* &p,const char* end,int& size,int* data)
{
    const char* p1=p;
    if(!ParseChar(p1,end,'{'))return false;
    int count=0;
    uint32_t id;
    while(true){
	ParseSpace(p1,end);
	if(ParseChar(p1,end,'}'))break;
	if(count>0){
	    if(!ParseChar(p1,end,','))return false;
	    ParseSpace(p1,end);
	};
	if(count>=size)return false;
	if(ParseString(p1,end,"-1")){
	    data[count]=-1;
	}else if(Parse_uint32(p1,end,&id)){
	    data[count]=(int)id;
	    if(data[count]<0)return false;
	}else{
	    return false;
	};
	++count;
    };
    p=p1;
    size=count;
    return true;
}

bool LoadVarmap(const char* &p,const char* end,int& size,bool* data)
{
    const char* p1=p;
    if(!ParseChar(p1,end,'{'))return false;
    int count=0;
    while(true){
	ParseSpace(p1,end);
	if(ParseChar(p1,end,'}'))break;
	if(count>0){
	    if(!ParseChar(p1,end,','))return false;
	    ParseSpace(p1,end);
	};
	if(count>=size)return false;
	if(ParseString(p1,end,"0")){
	    data[count]=0;
	}else if(ParseString(p1,end,"1")){
	    data[count]=1;
	}else{
	    return false;
	};
	++count;
    };
    p=p1;
    size=count;
    return true;
}

bool LoadSizedVarmap(const char* &p,const char* end,int size,int* data)
{
    int sz=size;
    const char* p1=p;
    if(!LoadVarmap(p1,end,sz,data))return false;
    if(sz!=size)return false;
    p=p1;
    return true;
}

bool LoadSizedVarmap(const char* &p,const char* end,int size,bool* data)
{
    int sz=size;
    const char* p1=p;
    if(!LoadVarmap(p1,end,sz,data))return false;
    if(sz!=size)return false;
    p=p1;
    return true;
}

int MergeVarmaps(int src_n_vars,const int* srcdst0,const int* srcdst1,
		 int dst0_pat_n_vars,int dst0_opt_n_vars,int dst1_pat_n_vars,int dst1_opt_n_vars,
		 int* srcres,int* dst0res_varmap,int* dst1res_varmap)
{
    static const int max_varmap_size=0x10000;
//LOG("MergeVarmaps")ENDL
//LOG("srcdst0=")PrintVarmap(src_n_vars,srcdst0);ENDL
//LOG("srcdst1=")PrintVarmap(src_n_vars,srcdst1);ENDL
//LOG("dst0_n_vars=%d:%d",dst0_pat_n_vars,dst0_opt_n_vars)ENDL
//LOG("dst1_n_vars=%d:%d",dst1_pat_n_vars,dst1_opt_n_vars)ENDL
    assert(src_n_vars>=0&&src_n_vars<=max_varmap_size);
    assert(dst0_pat_n_vars>=0&&dst0_opt_n_vars>=dst0_pat_n_vars&&dst0_opt_n_vars<=max_varmap_size);
    assert(dst1_pat_n_vars>=0&&dst1_opt_n_vars>=dst1_pat_n_vars&&dst1_opt_n_vars<=max_varmap_size);

    int l_srcres[src_n_vars];
    if(src_n_vars>0&&!srcres)srcres=l_srcres;
    for(int i=0;i<src_n_vars;++i)srcres[i]=-1;

    const int* srcdst[2]={srcdst0,srcdst1};
    int dst_pat_n_vars[2]={dst0_pat_n_vars,dst1_pat_n_vars};
    int dst_opt_n_vars[2]={dst0_opt_n_vars,dst1_opt_n_vars};
    int* dstres[2]={dst0res_varmap,dst1res_varmap};

    int res_n_vars=0;

    for(int side=0;side<2;++side){
	for(int i=0;i<src_n_vars;++i)assert(srcdst[side][i]<dst_opt_n_vars[side]);
	for(int dst_var=0;dst_var<dst_opt_n_vars[side];++dst_var)dstres[side][dst_var]=-1;
    };

    for(int src_var=0;src_var<src_n_vars;++src_var){
	if(srcres[src_var]>=0)continue;
	bool dst0set[dst0_opt_n_vars];
	bool dst1set[dst1_opt_n_vars];
	bool* dstset[2]={dst0set,dst1set};
	int min_dst[2]={dst0_opt_n_vars,dst1_opt_n_vars};

	bool added=false;
	for(int side=0;side<2;++side){
	    for(int i=0;i<dst_opt_n_vars[side];++i)dstset[side][i]=false;
	    int dst_var=srcdst[side][src_var];
	    if(dst_var!=-1){
		assert(dstres[side][dst_var]==-1);
		dstset[side][dst_var]=true;
		min_dst[side]=dst_var;
		added=true;
	    };
	};
	if(!added)continue;
	while(added){
	    added=false;
	    for(int j=src_var+1;j<src_n_vars;++j){
		if(srcres[j]>=0)continue;
		int v[2]={srcdst0[j],srcdst1[j]};
		if(v[0]>=0&&v[1]>=0){
		    bool* pb[2]={&dst0set[v[0]],&dst1set[v[1]]};
		    for(int side=0;side<2;++side){
			if(*pb[1-side]&&!*pb[side]){
			    *pb[side]=true;
			    if(v[side]<min_dst[side])min_dst[side]=v[side];
			    added=true;
			};
		    };
		};
	    };
	};
	if(min_dst[0]<dst0_pat_n_vars||min_dst[1]<dst1_pat_n_vars||min_dst[0]<dst0_opt_n_vars&&min_dst[1]<dst1_opt_n_vars){
	    for(int j=src_var;j<src_n_vars;++j){
		if(srcres[j]>=0)continue;
		bool has=false;
		int v[2]={srcdst0[j],srcdst1[j]};
		for(int side=0;side<2;++side){
		    assert(v[side]==-1||v[side]>=0&&v[side]<dst_opt_n_vars[side]);
		    if(v[side]>=0&&dstset[side][v[side]]){
			has=true;
			int& dr=dstres[side][v[side]];
			assert(dr==-1||dr==res_n_vars);
			dr=res_n_vars;
		    };
		};
		if(has)srcres[j]=res_n_vars;
	    };
	    ++res_n_vars;
	};
    };
    for(int side=0;side<2;++side){
	for(int i=0;i<dst_pat_n_vars[side];++i){
	    if(dstres[side][i]<0){
		dstres[side][i]=res_n_vars++;
	    };
	};
    };
    return res_n_vars;
}

void InvertVarmap(int src_n_vars,int dst_n_vars,const int* srcdst,int* dstsrc_dups,int* table,int** dstsrc_vars)
{
    for(int i=0;i<dst_n_vars;++i){
	dstsrc_dups[i]=0;
	dstsrc_vars[i]=table+i*src_n_vars;
    };
    for(int src_var=0;src_var<src_n_vars;++src_var){
	int dst_var=srcdst[src_var];
	if(dst_var>=0&&dst_var<dst_n_vars){
	    dstsrc_vars[dst_var][dstsrc_dups[dst_var]++]=src_var;
	};
    };
}

void UpdateVarmap(int size,const int* src,int* dst,int old_n_vars,int new_n_vars,const int* oldnew_varmap,bool allow_nulls)
{
    for(int i=0;i<size;++i){
	if(src[i]>=0){
	    assert(src[i]<old_n_vars);
	    dst[i]=oldnew_varmap[src[i]];
if(!(dst[i]==-1&&allow_nulls||dst[i]>=0&&dst[i]<new_n_vars)){
LOG("allow_nulls=%d,i=%d",allow_nulls,i)ENDL
LOG("src=")PrintVarmap(size,src);ENDL
LOG("oldnew_varmap=")PrintVarmap(old_n_vars,oldnew_varmap);ENDL
};
	    assert(dst[i]==-1&&allow_nulls||dst[i]>=0&&dst[i]<new_n_vars);
	}else{
	    assert(allow_nulls);
	    if(dst!=src)dst[i]=src[i];
	};
    };
}

void UpdateVarmap(int size,int* varmap,int old_n_vars,int new_n_vars,const int* oldnew_varmap,bool allow_nulls)
{
    UpdateVarmap(size,varmap,varmap,old_n_vars,new_n_vars,oldnew_varmap,allow_nulls);
}

bool IsPermutation(int n_vars,const int* varmap)
{
    int dups[n_vars];for(int i=0;i<n_vars;++i)dups[i]=0;
    for(int src_var=0;src_var<n_vars;++src_var){
	int dst_var=varmap[src_var];
	if(dst_var<0||dst_var>=n_vars)return false;
	++dups[dst_var];
    };
    for(int i=0;i<n_vars;++i)if(dups[i]!=1)return false;
    return true;
}

bool IsIdentity(int n_vars,const int* varmap)
{
    for(int i=0;i<n_vars;++i)if(varmap[i]!=i)return false;
    return true;
}

void TestMallocs(int n)
{
    Item list;
    InitList(&list);
    for(int i=0;i<n;++i){
	Item* p=(Item*)malloc(sizeof(Item));//+double(rand())*0x100/RAND_MAX);
	assert(p);
	InitItem(p,&list);
    };
    while(!list.Empty()){
	Item* p=list.next;
	FreeItem(p);
	free(p);
    };
}
