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
#include "parsing.h"
#include "pattern2.h"
#include "names.h"
#include "utils.h"

bool ParseLink(const char* &p,const char* end,int src_n_vars,int max_com_n_vars,
	       int& com_n_vars,int& dst_pat_n_vars,int& dst_n_vars,int* comdst_varmap,
	       std::function<int(const char*&,const char*)> cbParseVar,
	       std::function<void(Func*,const int*)> cbPredicate)
{
    const int max_src_n_vars=std::min((int)sizeof(int)*8-1,max_pattern_vars);
    assert(src_n_vars<=max_src_n_vars);
    assert(src_n_vars<=max_com_n_vars);
    for(int i=0;i<src_n_vars;++i)comdst_varmap[i]=-1;
    com_n_vars=src_n_vars;

    const char* p1=p;
    ParseSpace(p1,end);

    static const int max_n_lines=16;
    static const int max_new_vars=16;

    struct Line{
	Func* func;
	int eq_size;
	int params[max_func_params];
    } lines[max_n_lines];

    int n_lines=0;

    bool varref[max_com_n_vars];for(int i=0;i<max_com_n_vars;++i)varref[i]=false;
    while(n_lines<max_n_lines){
	Line* line=&lines[n_lines];
	line->eq_size=src_n_vars;
	int tmp_eq[max_func_params];
	if(ParsePredicate(p1,end,line->func,line->params,cbParseVar)){
	    for(int j=0;j<line->func->n_params();++j){
		int v=line->params[j];
		if(v<0||v>=max_com_n_vars){
		    LOG()
		    return false;
		};
		while(com_n_vars<=v){
		    varref[com_n_vars]=false;
		    comdst_varmap[com_n_vars]=-1;
		    ++com_n_vars;
		};
		varref[v]=true;
	    };
	}else if(src_n_vars>1&&ParseEquation(p1,end,line->eq_size,tmp_eq,cbParseVar)){
	    line->eq_size=SortTinyArray(line->eq_size,tmp_eq,line->params);
	    if(line->eq_size<2){LOG()return false;}
	    line->func=0;
	    for(int i=0;i<line->eq_size;++i){
		int v=line->params[i];
		if(v<0||v>=src_n_vars){
		    LOG()
		    return false;
		};
	    };
	}else{
	    break;
	};
	++n_lines;
	ParseSpace(p1,end);
	if(ParseChar(p1,end,';'))ParseSpace(p1,end);
    };
    if(n_lines==0){
	LOG()
	return false;
    };

    int eqs[max_n_lines];
    int n_eqs=0;
    for(int i=0;i<n_lines;++i){
	Line* line=&lines[i];
	if(line->func)continue;
	assert(line->eq_size>1);
	int eq=0;
	for(int i=0;i<line->eq_size;++i){
	    int src_var=line->params[i];
	    assert(src_var>=0&&src_var<src_n_vars);
	    eq|=(1<<src_var);
	};
	for(int i=0;i<n_eqs;++i){
	    if(eq&eqs[i]){
		eq|=eqs[i];
		eqs[i]=eqs[--n_eqs];
	    };
	};
	eqs[n_eqs++]=eq;
    };

    dst_pat_n_vars=0;
    for(int i=0;i<n_eqs;++i){
	bool ref=false;
	for(int j=0;j<src_n_vars;++j)if(eqs[i]&(1<<j)){
	    if(varref[j])ref=true;
	};
	if(ref){
	    for(int j=0;j<src_n_vars;++j)if(eqs[i]&(1<<j)){
		comdst_varmap[j]=dst_pat_n_vars;
	    };
	    ++dst_pat_n_vars;
	    eqs[i]=0;
	};
    };

    for(int i=0;i<com_n_vars;++i){
	if(varref[i]&&comdst_varmap[i]<0){
	    comdst_varmap[i]=dst_pat_n_vars++;
	};
    };
    dst_n_vars=dst_pat_n_vars;

    for(int i=0;i<n_eqs;++i)if(eqs[i]){
	for(int j=0;j<src_n_vars;++j)if(eqs[i]&(1<<j)){
	    assert(comdst_varmap[j]<0);
	    comdst_varmap[j]=dst_n_vars;
	};
	++dst_n_vars;
    };

    for(int i=0;i<n_lines;++i){
	Line* line=&lines[i];
	if(!line->func)continue;
	const int n_params=line->func->n_params();
	int dst_params[n_params];
	for(int i=0;i<n_params;++i)dst_params[i]=comdst_varmap[line->params[i]];
	cbPredicate(line->func,dst_params);
    };
    p=p1;
    return true;
}

bool ParseLink(const char* &p,const char* end,Pattern2* src,int max_com_n_vars,
	       int& com_n_vars,int& dst_n_vars,int* comdst_varmap,Pattern2* &dst,
	       std::function<int(const char*&,const char*)> cbParseVar)
{
    const int src_n_vars=(src?src->n_vars:0);
    bool valid=true;
    const char* p1;
    int mid_pat_n_vars;
    int dst_pat_n_vars=0;
    int commid_varmap[max_com_n_vars];
    int middst_varmap[max_pattern_vars];for(int i=0;i<max_pattern_vars;++i)middst_varmap[i]=-1;
    dst=CreatePattern2([&](std::function<void(Func*,const int*)> cbPredicate){
	p1=p;
	if(!ParseLink(p1,end,src_n_vars,max_com_n_vars,
		      com_n_vars,mid_pat_n_vars,dst_n_vars,commid_varmap,cbParseVar,[&](Func* func,const int* mid_params){

	    const int n_params=func->n_params();
	    bool has=false;
	    if(src)for(int itab=0;itab<src->n_tabs&&!has;++itab){
		Pattern2Table* tab=&src->tabs[itab];
		if(tab->func==func){
		    for(int irow=0;irow<tab->n_rows&&!has;++irow){
			has=true;
			for(int col=0;col<n_params&&has;++col){
			    int src_var=tab->rows[irow*n_params+col];
			    assert(src_var>=0&&src_var<src->n_vars);
			    has=(commid_varmap[src_var]==mid_params[col]);
			};
		    };
		};
	    };
	    if(!has){
		int dst_params[n_params];
		for(int i=0;i<n_params;++i){
		    int mid_var=mid_params[i];
		    assert(mid_var>=0&&mid_var<max_pattern_vars);
		    int& dst_var=middst_varmap[mid_var];
		    if(dst_var<0)dst_var=dst_pat_n_vars++;
		    dst_params[i]=dst_var;
		};
		cbPredicate(func,dst_params);
	    };
	})){
	    valid=false;
	};
    });
    if(valid){
	int hid_var=dst_pat_n_vars;
	for(int com_var=0;com_var<com_n_vars;++com_var){
	    int mid_var=commid_varmap[com_var];
	    int& dst_var=comdst_varmap[com_var];
	    if(mid_var<0){
		if(com_var<src_n_vars)dst_var=dst_n_vars++;
	    }else{
		dst_var=middst_varmap[mid_var];
		if(dst_var<0){
		    if(mid_var<mid_pat_n_vars)dst_var=hid_var++;
		    else dst_var=mid_var;
		};
	    };
	};
	assert(hid_var==mid_pat_n_vars);
    };
    if(!valid||dst_pat_n_vars<=0){
	Release(dst);
	dst=0;
	if(!valid)return false;
    }else{
	assert(dst&&dst->n_vars==dst_pat_n_vars);
    };
    p=p1;
    return true;
}

bool PrintLink(char* &p,const char* end,int src_n_vars,int dst_n_vars,const int* srcdst_varmap,Pattern2* dst,
	       std::function<bool(char*&,const char*,int)> cbPrintVar)
{
    int dstsrc_dups[dst_n_vars];
    int dstsrc_data[dst_n_vars*src_n_vars];
    int* dstsrc_vars[dst_n_vars];

    InvertVarmap(src_n_vars,dst_n_vars,srcdst_varmap,dstsrc_dups,dstsrc_data,dstsrc_vars);
    char* p1=p;

    bool first=true;
    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	assert(dstsrc_dups[dst_var]>0);
	if(dstsrc_dups[dst_var]<2)continue;
	if(!first&&!PrintString(p1,end,"; "))return false;
	first=false;
	if(!PrintEquation(p1,end,dstsrc_dups[dst_var],dstsrc_vars[dst_var],cbPrintVar))return false;
    };
    if(dst)for(int itab=0;itab<dst->n_tabs;++itab){
	Pattern2Table* tab=&dst->tabs[itab];
	for(int irow=0;irow<tab->n_rows;++irow){
	    if(!first&&!PrintString(p1,end,"; "))return false;
	    first=false;
	    int src_params[tab->n_cols];
	    for(int i=0;i<tab->n_cols;++i){
		int dst_var=tab->rows[irow*tab->n_cols+i];
		assert(dst_var>=0&&dst_var<dst_n_vars);
		src_params[i]=dstsrc_vars[dst_var][0];
	    };
	    if(!PrintPredicate(p1,end,tab->func,src_params,cbPrintVar))return false;
	};
    };
    p=p1;
    return true;
}
