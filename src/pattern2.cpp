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
#include "utils.h"


Permutator::Permutator(int n_vars)
{
    assert(n_vars>=0&&n_vars<max_pattern_vars);
    this->n_vars=n_vars;
    for(int s=0;s<2;++s)for(int i=0;i<n_vars;++i)data[s][i]=-1;
}

Permutator::Permutator(const Permutator& src)
{
    n_vars=src.n_vars;
    for(int s=0;s<2;++s)for(int i=0;i<n_vars;++i)data[s][i]=src.data[s][i];
}

bool Permutator::Add(int v0,int v1)
{
    assert(v0>=0&&v0<n_vars&&v1>=0&&v1<n_vars);
    if(data[0][v0]==-1&&data[1][v1]==-1){
	data[0][v0]=v1;
	data[1][v1]=v0;
	return true;
    }else{
	return data[0][v0]==v1&&data[1][v1]==v0;
    };
}

bool Pattern2Table::FindRow(const int* row)
{
    bool compatible=false;
    for(int irow=0;irow<n_rows&&!compatible;++irow){
	compatible=true;
	for(int col=0;col<n_cols&&compatible;++col){
	    compatible=(rows[irow*n_cols+col]==row[col]);
	};
    };
    return compatible;
}

bool Pattern2::FindPredicate(Func* func,const int* params)
{
    if(!this)return false;
    for(int itab=0;itab<n_tabs;++itab){
	if(tabs[itab].func==func)return tabs[itab].FindRow(params);
    };
    return false;
}

bool Pattern2::ListPredicates(std::function<bool(Func*,const int*)> callback)
{
    if(!this)return false;
    for(int itab=0;itab<n_tabs;++itab){
	Pattern2Table* tab=&tabs[itab];
	for(int irow=0;irow<tab->n_rows;++irow){
	    if(callback(tab->func,tab->rows+irow*tab->n_cols))return true;
	};
    };
    return false;
}


bool CheckForRowEquations(Pattern2* pattern,const int* varmap)
{
    for(int src_itab=0;src_itab<pattern->n_tabs;++src_itab){
	Pattern2Table* src_tab=&pattern->tabs[src_itab];
	int rowmask=0;
	for(int irow0=0;irow0<src_tab->n_rows;++irow0){
	    if(rowmask&(1<<irow0))continue;
	    rowmask|=(1<<irow0);
	    int* row0=src_tab->rows+src_tab->n_cols*irow0;
	    int dups=1;
	    for(int irow1=irow0+1;irow1<src_tab->n_rows;++irow1){
		if(rowmask&(1<<irow1))continue;
		int* row1=src_tab->rows+src_tab->n_cols*irow1;
		bool compatible=true;
		for(int col=0;col<src_tab->n_cols&&compatible;++col){
		    compatible=(varmap[row0[col]]==varmap[row1[col]]);
		};
		if(compatible){
		    ++dups;
		    rowmask|=(1<<irow1);
		    if(dups>1)return true;
		};
	    };
	};
    };
    return false;
}

void InitTabmap(int* tabmap,Pattern2* src,Pattern2* dst)
{
    int src_n_tabs=(src?src->n_tabs:0);
    int dst_n_tabs=(dst?dst->n_tabs:0);
    int dst_itab=0;
    for(int src_itab=0;src_itab<src_n_tabs;++src_itab){
	bool has=false;
	while(true){
	    if(dst_itab>=dst_n_tabs)break;
	    if(dst->tabs[dst_itab].func->id>src->tabs[src_itab].func->id)break;
	    if(dst->tabs[dst_itab].func->id==src->tabs[src_itab].func->id){has=true;break;};
	    ++dst_itab;
	};
	tabmap[src_itab]=(has?dst_itab++:-1);
    };
}

bool CheckForSurjection(Pattern2* src,const int* varmap,Pattern2* dst)
{
    if(!src)return true;
    int tabmap[src->n_tabs];
    InitTabmap(tabmap,src,dst);
    for(int src_itab=0;src_itab<src->n_tabs;++src_itab){
	Pattern2Table* src_tab=&src->tabs[src_itab];
	int dst_itab=tabmap[src_itab];
	if(dst_itab<0)return false;
	Pattern2Table* dst_tab=&dst->tabs[tabmap[src_itab]];
	for(int src_row=0;src_row<src_tab->n_rows;++src_row){
	    bool compatible=false;
	    int dst_row;
	    for(dst_row=0;dst_row<dst_tab->n_rows&&!compatible;++dst_row){
		compatible=true;
		for(int col=0;col<src_tab->n_cols&&compatible;++col){
		    int src_param=src_tab->rows[src_row*src_tab->n_cols+col];
		    int dst_param=dst_tab->rows[dst_row*dst_tab->n_cols+col];
		    compatible=(dst_param==varmap[src_param]);
		};
	    };
	    if(!compatible)return false;
	};
    };
    return true;
}

bool CheckForInverseOfSurjection(Pattern2* src,const int* varmap,Pattern2* dst)
{
    if(!src)return !dst;
    int dst_old_n_vars=(dst?dst->n_vars:0);

    const int max_dst_n_vars=dst_old_n_vars+src->n_vars;
    int dstsrc_varmap[max_dst_n_vars];for(int i=0;i<max_dst_n_vars;++i)dstsrc_varmap[i]=-1;
    for(int src_var=0;src_var<src->n_vars;++src_var){
	int dst_var=varmap[src_var];
	assert(dst_var>=0&&dst_var<max_dst_n_vars);
	if(dstsrc_varmap[dst_var]!=-1)return false;
	dstsrc_varmap[dst_var]=src_var;
    };
    if(!dst)return true;
    int src_new_n_vars=0;
    for(int dst_var=0;dst_var<dst_old_n_vars;++dst_var){
	if(dstsrc_varmap[dst_var]==-1)dstsrc_varmap[dst_var]=src->n_vars+src_new_n_vars++;
    };

    return CheckForSurjection(dst,dstsrc_varmap,src);
}

bool MatchSubpattern(Pattern2* key,Pattern2* pattern,int* keypat_varmap,std::function<bool(const int* keypat_varmap)> callback)
{
    if(!key)return callback(keypat_varmap);
    if(!pattern)return false;

    assert(key&&pattern);
    Pattern2Table* pat_tabs[key->n_tabs];
//    int max_key_n_rows=0;
    int total_key_cells=0;
    int max_n_cols=0;
    int max_pat_n_rows=0;
    for(int itab=0;itab<key->n_tabs;++itab){
	Pattern2Table* key_tab=&key->tabs[itab];
	total_key_cells+=key_tab->n_cols*key_tab->n_rows;
//	if(max_key_n_rows<key_tab->n_rows)max_key_n_rows=key_tab->n_rows;
	pat_tabs[itab]=0;
	for(int pat_itab=0;pat_itab<pattern->n_tabs&&!pat_tabs[itab];++pat_itab){
	    Pattern2Table* pat_tab=&pattern->tabs[pat_itab];
	    if(pat_tab->func==key_tab->func)pat_tabs[itab]=pat_tab;
	};
	if(!pat_tabs[itab])return false;
	if(max_n_cols<key_tab->n_cols)max_n_cols=key_tab->n_cols;
	if(max_pat_n_rows<pat_tabs[itab]->n_rows)max_pat_n_rows=pat_tabs[itab]->n_rows;
    };

    int local_keypat_varmap[key->n_vars];
    int refs[key->n_vars];for(int i=0;i<key->n_vars;++i)refs[i]=0;
    if(!keypat_varmap){
	keypat_varmap=local_keypat_varmap;
	for(int i=0;i<key->n_vars;++i)keypat_varmap[i]=-1;
    }else{
	for(int i=0;i<key->n_vars;++i)if(keypat_varmap[i]>=0){
	    if(keypat_varmap[i]>=pattern->n_vars)return false;
	    ++refs[i];
	};
    };

    auto IsCompatible=[&](int extra_refs,const int* key_vars,const int* pat_vars){
	bool compatible=true;
	for(int i=0;i<extra_refs;++i){
	    int key_var=key_vars[i];
	    assert(0==refs[key_var]);
	    ++refs[key_var];
	    keypat_varmap[key_var]=pat_vars[i];
	};
	for(int itab=0;itab<key->n_tabs&&compatible;++itab){
	    Pattern2Table* key_tab=&key->tabs[itab];
	    Pattern2Table* pat_tab=pat_tabs[itab];
	    const int n_cols=key_tab->n_cols;
	    for(int key_irow=0;key_irow<key_tab->n_rows&&compatible;++key_irow){
		const int* key_row=key_tab->rows+n_cols*key_irow;
		compatible=false;
		for(int pat_irow=0;pat_irow<pat_tab->n_rows&&!compatible;++pat_irow){
		    compatible=true;
		    for(int col=0;col<n_cols&&compatible;++col){
			int key_var=key_row[col];
			int pat_var=pat_tab->rows[pat_irow*n_cols+col];
			compatible=(refs[key_var]==0||keypat_varmap[key_var]==pat_var);
		    };
		};
	    };
	};
	for(int i=0;i<extra_refs;++i){
	    int key_var=key_vars[i];
	    --refs[key_var];
	    assert(0==refs[key_var]);
	    keypat_varmap[key_var]=-1;
	};
	return compatible;
    };

    int unref_varsets_data[total_key_cells];
    const int* unref_varsets_data_end=unref_varsets_data+total_key_cells;

    struct UnrefVarset{
	int size;
	int* vars;
	int itab;
	int irow;
    };

    const int max_unref_varsets=key->n_rows();
    UnrefVarset unref_varsets[max_unref_varsets];

    std::function<bool()> F1;F1=[&](){
	int n_unref_vars=0;
	for(int i=0;i<key->n_vars;++i)if(refs[i]==0)++n_unref_vars;
	if(n_unref_vars==0)return IsCompatible(0,0,0)&&callback(keypat_varmap);

	int n_unref_varsets=0;
	int* unref_varsets_data_p=unref_varsets_data;

	for(int itab=0;itab<key->n_tabs;++itab){
	    Pattern2Table* key_tab=&key->tabs[itab];
	    const int n_cols=key_tab->n_cols;
	    for(int irow=0;irow<key_tab->n_rows;++irow){
		int unrefs[n_cols];
		int n_unrefs=0;
		for(int col=0;col<n_cols;++col){
		    int key_var=key_tab->rows[irow*n_cols+col];
		    if(refs[key_var]>0)continue;
		    bool has=false;
		    int i_unref;
		    for(i_unref=0;i_unref<n_unrefs;++i_unref){
			if(unrefs[i_unref]>=key_var){
			    has=(unrefs[i_unref]==key_var);
			    break;
			};
		    };
		    if(!has){
			for(int j=n_unrefs;j>i_unref;--j)unrefs[j]=unrefs[j-1];
			unrefs[i_unref]=key_var;
			++n_unrefs;
		    };
		};
		if(n_unrefs==0)continue;
		assert(n_unrefs>0);
		bool tosave=true;

		for(int ivarset=0;ivarset<n_unref_varsets&&tosave;++ivarset){
		    UnrefVarset* uf=unref_varsets+ivarset;
		    int i0=0,i1=0;
		    bool extra0=false,extra1=false;
		    while(true){
			if(i0>=uf->size){
			    if(i1<n_unrefs)extra1=true;
			    break;
			}else if(i1>=n_unrefs){
			    extra0=true;
			    break;
			}else if(uf->vars[i0]<unrefs[i1]){
			    extra0=true;
			    ++i0;
			}else if(unrefs[i1]<uf->vars[i0]){
			    extra1=true;
			    ++i1;
			}else{
			    ++i0;
			    ++i1;
			};
		    };
		    if(!extra0){
			tosave=false;
		    }else if(!extra1){
			unref_varsets[ivarset--]=unref_varsets[--n_unref_varsets];
		    };
		};
		if(tosave){
		    assert(n_unref_varsets<max_unref_varsets);
		    UnrefVarset* uf=&unref_varsets[n_unref_varsets++];
		    uf->itab=itab;
		    uf->irow=irow;
		    uf->size=n_unrefs;
		    uf->vars=unref_varsets_data_p;
		    unref_varsets_data_p+=n_unrefs;
		    assert(unref_varsets_data_p<=unref_varsets_data_end);
		    for(int i=0;i<n_unrefs;++i)uf->vars[i]=unrefs[i];
		};
	    };
	};
	assert(n_unref_varsets>0);

	int best_ivarset=-1;
	int best_n_cases;
	int best_cases[max_pat_n_rows][max_n_cols];

	for(int ivarset=0;ivarset<n_unref_varsets;++ivarset){
	    UnrefVarset* uf=unref_varsets+ivarset;
	    assert(uf->itab>=0&&uf->itab<key->n_tabs);
	    Pattern2Table* key_tab=&key->tabs[uf->itab];
	    Pattern2Table* pat_tab=pat_tabs[uf->itab];
	    assert(uf->irow>=0&&uf->irow<key_tab->n_rows);

	    int pat_vars[pat_tab->n_rows][uf->size];
	    int n_cases=0;

	    const int n_cols=key_tab->n_cols;
	    const int* key_row=key_tab->rows+uf->irow*n_cols;

	    for(int pat_irow=0;pat_irow<pat_tab->n_rows;++pat_irow){
		const int* pat_row=pat_tab->rows+pat_irow*n_cols;

		bool compatible=true;
		for(int i=0;i<uf->size;++i)pat_vars[n_cases][i]=-1;
		for(int col=0;col<n_cols&&compatible;++col){
		    int key_var=key_row[col];
		    assert(key_var>=0&&key_var<key->n_vars);
		    if(refs[key_var]>0){
			compatible=(keypat_varmap[key_var]==pat_row[col]);
		    }else{
			int i_unref=0;
			while(true){
			    assert(i_unref<uf->size);
			    if(uf->vars[i_unref]==key_var)break;
			    ++i_unref;
			};
			pat_vars[n_cases][i_unref]=pat_row[col];
		    };
		};
		if(!compatible)continue;
		for(int i=0;i<uf->size;++i)assert(pat_vars[n_cases][i]>=0);
		bool used=false;
		for(int i=0;i<n_cases&&!used;++i){
		    used=true;
		    for(int j=0;j<uf->size&&used;++j)used=(pat_vars[i][j]==pat_vars[n_cases][j]);
		};
		if(used)continue;

		if(IsCompatible(uf->size,uf->vars,pat_vars[n_cases]))++n_cases;
	    };

	    if(n_cases==0)return false;

	    UnrefVarset* best_uf=(best_ivarset<0?0:unref_varsets+best_ivarset);

	    if(best_ivarset<0||n_cases<best_n_cases||n_cases==best_n_cases&&uf->size>best_uf->size){
		best_ivarset=ivarset;
		best_n_cases=n_cases;
		for(int i=0;i<n_cases;++i)for(int j=0;j<uf->size;++j)best_cases[i][j]=pat_vars[i][j];
	    };
	};

	assert(best_ivarset>=0);

	UnrefVarset saved_uf=unref_varsets[best_ivarset];
	int saved_uf_vars[saved_uf.size];for(int i=0;i<saved_uf.size;++i)saved_uf_vars[i]=saved_uf.vars[i];

	saved_uf.vars=saved_uf_vars;

	for(int icase=0;icase<best_n_cases;++icase){
	    for(int i=0;i<saved_uf.size;++i){
		int key_var=saved_uf.vars[i];
		assert(0==refs[key_var]);
		++refs[key_var];
		keypat_varmap[key_var]=best_cases[icase][i];
	    };
	    if(F1())return true;
	    for(int i=0;i<saved_uf.size;++i){
		int key_var=saved_uf.vars[i];
		--refs[key_var];
		assert(0==refs[key_var]);
		keypat_varmap[key_var]=-1;
	    };
	};

	return false;
    };

    return F1();
}


void ListAutomorphisms(Pattern2* pattern,std::function<void(const int*)> cb)
{
    int tab_order[pattern->n_tabs];
    int n_rows=0;
    for(int itab0=0;itab0<pattern->n_tabs;++itab0){
	Pattern2Table* tab0=&pattern->tabs[itab0];
	n_rows+=tab0->n_rows;
	int itab1;
	for(itab1=0;itab1<itab0;++itab1){
	    Pattern2Table* tab1=&pattern->tabs[tab_order[itab1]];
	    if(tab0->n_rows<tab1->n_rows||tab0->n_rows==tab1->n_rows&&tab0->n_cols>tab1->n_cols)break;
	};
	for(int i=itab0;i>itab1;--i)tab_order[i]=tab_order[i-1];
	tab_order[itab1]=itab0;
    };

    struct Step{
	int n_vars;
	int n_rows;
	int* vars;
	int (*rows)[2];
    };

    int defined_vars[pattern->n_vars];
    int defined_rows[n_rows][2];

    Step steps_data[n_rows];
    int rowmap_data[n_rows][2];
    int varmap0[pattern->n_vars];
    int varmap1[pattern->n_vars];

    int (*rowmap[pattern->n_tabs])[2];
    Step* steps[pattern->n_tabs];

    int n_defined_vars=0;
    int n_defined_rows=0;


    n_rows=0;
    for(int itab=0;itab<pattern->n_tabs;++itab){
	steps[itab]=steps_data+n_rows;
	rowmap[itab]=rowmap_data+n_rows;
	const int tab_n_rows=pattern->tabs[tab_order[itab]].n_rows;
	for(int i=0;i<tab_n_rows;++i){
	    rowmap[itab][i][0]=-1;
	    rowmap[itab][i][1]=-1;
	    steps[itab][i].n_vars=0;
	    steps[itab][i].n_rows=0;
	};
	n_rows+=tab_n_rows;
    };
    for(int i=0;i<pattern->n_vars;++i)varmap0[i]=varmap1[i]=-1;


    auto FreeStep=[&](Step* step){
	assert(step->n_vars>=0&&step->n_vars<=n_defined_vars);
	assert(step->n_rows>=0&&step->n_rows<=n_defined_rows);
	assert(step->vars+step->n_vars==defined_vars+n_defined_vars);
	assert(step->rows+step->n_rows==defined_rows+n_defined_rows);

	for(int i=0;i<step->n_vars;++i){
	    int ivar0=step->vars[i];
	    int ivar1=varmap0[ivar0];
	    assert(ivar1>=0&&ivar1<pattern->n_vars&&varmap1[ivar1]==ivar0);
	    varmap0[ivar0]=-1;
	    varmap1[ivar1]=-1;
	};
	for(int irow=0;irow<step->n_rows;++irow){
	    int itab=step->rows[irow][0];
	    Pattern2Table* tab=&pattern->tabs[tab_order[itab]];
	    int row0=step->rows[irow][1];
	    assert(row0>=0&&row0<tab->n_rows);
	    int row1=rowmap[itab][row0][0];
	    assert(row1>=0&&row1<tab->n_rows);
	    assert(rowmap[itab][row1][1]==row0);
	    rowmap[itab][row0][0]=-1;
	    rowmap[itab][row1][1]=-1;
	};
	n_defined_vars-=step->n_vars;
	n_defined_rows-=step->n_rows;
	step->n_vars=0;
	step->n_rows=0;
    };

    auto InitStep=[&](Step* step,int itab,int src_row,int dst_row){
	step->n_vars=0;
	step->n_rows=0;
	step->vars=defined_vars+n_defined_vars;
	step->rows=defined_rows+n_defined_rows;

	assert(rowmap[itab][src_row][0]<0);
	if(rowmap[itab][dst_row][1]>=0&&rowmap[itab][dst_row][1]!=src_row)return false;

	Pattern2Table* tab=&pattern->tabs[tab_order[itab]];
	bool compatible=true;
	for(int col=0;col<tab->n_cols;++col){
	    int src_var=tab->rows[src_row*tab->n_cols+col];
	    int dst_var=tab->rows[dst_row*tab->n_cols+col];
	    if(varmap0[src_var]<0&&varmap1[dst_var]<0){
		varmap0[src_var]=dst_var;
		varmap1[dst_var]=src_var;
		step->vars[step->n_vars++]=src_var;
		++n_defined_vars;
	    }else if(varmap0[src_var]!=dst_var||varmap1[dst_var]!=src_var){
		compatible=false;
	    };
	};

	if(!compatible){
	    FreeStep(step);
	    return false;
	};

	rowmap[itab][src_row][0]=dst_row;
	rowmap[itab][dst_row][1]=src_row;
	step->rows[step->n_rows][0]=itab;
	step->rows[step->n_rows][1]=src_row;
	++step->n_rows;
	++n_defined_rows;

	int prev_n_vars=0;
	while(prev_n_vars<step->n_vars){
	    prev_n_vars=step->n_vars;
	    for(int itab=0;itab<pattern->n_tabs;++itab){
		Pattern2Table* tab=&pattern->tabs[tab_order[itab]];
		for(int src_row=0;src_row<tab->n_rows;++src_row){
		    if(rowmap[itab][src_row][0]>=0)continue;
		    int row=-1;
		    bool incompatible=true;
		    for(int dst_row=0;dst_row<tab->n_rows;++dst_row){
			bool compatible=(rowmap[itab][dst_row][1]<0||rowmap[itab][dst_row][1]==src_row);

			int varmap0t[pattern->n_vars];for(int i=0;i<pattern->n_vars;++i)varmap0t[i]=varmap0[i];
			int varmap1t[pattern->n_vars];for(int i=0;i<pattern->n_vars;++i)varmap1t[i]=varmap1[i];

			for(int col=0;col<tab->n_cols&&compatible;++col){
			    int src_var=tab->rows[src_row*tab->n_cols+col];
			    int dst_var=tab->rows[dst_row*tab->n_cols+col];


			    if(varmap0t[src_var]<0)varmap0t[src_var]=dst_var;
			    else if(varmap0t[src_var]!=dst_var)compatible=false;
			    if(varmap1t[dst_var]<0)varmap1t[dst_var]=src_var;
			    else if(varmap1t[dst_var]!=src_var)compatible=false;
			};
			if(compatible){
			    incompatible=false;
			    if(row==-1){
				row=dst_row;
			    }else{
				row=-1;
				break;
			    };
			};
		    };
		    if(incompatible){
			FreeStep(step);
			return false;
		    };
		    if(row>=0){
			rowmap[itab][src_row][0]=row;
			rowmap[itab][row][1]=src_row;
			step->rows[step->n_rows][0]=itab;
			step->rows[step->n_rows][1]=src_row;
			++step->n_rows;
			++n_defined_rows;
			for(int col=0;col<tab->n_cols;++col){
			    int src_var=tab->rows[src_row*tab->n_cols+col];
			    int dst_var=tab->rows[row*tab->n_cols+col];
			    if(varmap0[src_var]<0){
				varmap0[src_var]=dst_var;
				assert(varmap1[dst_var]<0||varmap1[dst_var]==src_var);
				varmap1[dst_var]=src_var;
				step->vars[step->n_vars++]=src_var;
				++n_defined_vars;
			    }else{
				assert(varmap0[src_var]==dst_var&&varmap1[dst_var]==src_var);
			    };
			};
		    };
		};
	    };
	};
	return true;
    };


    int itab=0;
    int irow=0;
    int dst=0;
    Pattern2Table* tab;

    while(true){
	if(itab==pattern->n_tabs){
	    cb(varmap0);
	    //... apply
	}else{
	    tab=&pattern->tabs[tab_order[itab]];
	    Step* step=&steps[itab][irow];
	    assert(step->n_vars==0&&step->n_rows==0);

	    bool back=false;
	    if(rowmap[itab][irow][0]==-1){
		back=true;
		for(;dst<tab->n_rows;++dst){
		    if(InitStep(step,itab,irow,dst)){
			back=false;
			break;
		    };
		};
	    };
	    if(!back){
		++irow;
		if(irow>=tab->n_rows){
		    irow=0;
		    ++itab;
		};
		dst=0;
		continue;
	    };
	};

	while(true){
	    if(irow==0){
		if(--itab<0)break;
		tab=&pattern->tabs[tab_order[itab]];
		irow=tab->n_rows-1;
	    }else{
		--irow;
	    };
	    Step* step=&steps[itab][irow];
	    if(step->n_vars>0){
		dst=rowmap[itab][irow][0];
		assert(dst>=0);
		FreeStep(step);
		assert(rowmap[itab][irow][0]==-1);
		++dst;
		break;
	    };
	};
	if(itab<0)break;
    };
}


void InitAutomorphisms(PermutationGroup* var_automorphisms,Pattern2* pattern)
{
    var_automorphisms->Init(pattern?pattern->n_vars:0);
    if(pattern)ListAutomorphisms(pattern,[&](const int* perm){
	var_automorphisms->AddElement(perm);
    });
}

void Release(Pattern2* &pattern)
{
    if(!pattern)return;
    assert(pattern->ref_count>0);
    if(0<--pattern->ref_count)return;

    for(int itab=0;itab<pattern->n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	free(tab->rows);
	tab->rows=0;
    };
    free(pattern);
    pattern=0;
}

bool CompareTabs(Pattern2* pat0,Pattern2* pat1)
{
    if(pat0==pat1)return true;
    else if(!pat0||!pat1)return false;
    if(pat0->n_vars!=pat1->n_vars)return false;
    if(pat0->n_tabs!=pat1->n_tabs)return false;
    for(int itab=0;itab<pat0->n_tabs;++itab){
	Pattern2Table* tab0=&pat0->tabs[itab];
	Pattern2Table* tab1=&pat1->tabs[itab];
	if(tab0->func!=tab1->func)return false;
	if(tab0->n_cols!=tab1->n_cols)return false;
	if(tab0->n_rows!=tab1->n_rows)return false;
    };
    return true;
}

bool Compare(Pattern2* pat0,Pattern2* pat1)
{
    if(pat0==pat1)return true;
    if(!CompareTabs(pat0,pat1))return false;

    if(pat0){
	return ForAllPermutations(pat0->n_vars,pat1->n_vars,[&](const int* varmap){
	    for(int itab=0;itab<pat0->n_tabs;++itab){
		Pattern2Table* tab0=&pat0->tabs[itab];
		Pattern2Table* tab1=&pat1->tabs[itab];
		bool compatible=true;
		for(int irow0=0;irow0<tab0->n_rows&&compatible;++irow0){
		    compatible=false;
		    for(int irow1=0;irow1<tab1->n_rows&&!compatible;++irow1){
			compatible=true;
			for(int col=0;col<tab0->n_cols&&compatible;++col){
			    int v0=tab0->rows[irow0*tab0->n_cols+col];
			    int v1=tab1->rows[irow1*tab1->n_cols+col];
			    compatible=(varmap[v0]==v1);
			};
		    };
		};
		if(!compatible)return false;
	    };
	    return true;
	});
    };

    return true;
}

bool SavePattern2(char* &p,const char* end,Pattern2* pattern)
{
    char buf[256];
    snprintf(buf,sizeof(buf),"<pattern n_vars=%d n_tabs=%d tabs={",pattern->n_vars,pattern->n_tabs);
    if(!PrintString(p,end,buf))return false;
    for(int itab=0;itab<pattern->n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	snprintf(buf,sizeof(buf),"%s%s(%d,%d,%d)",itab?",":"",tab->func->name,tab->func->argc,tab->func->ret,tab->n_rows);
	if(!PrintString(p,end,buf))return false;
    };
    if(!PrintString(p,end,"}>"))return false;
    for(int itab=0;itab<pattern->n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	for(int row=0;row<tab->n_rows;++row){
	    if((itab||row)&&!PrintString(p,end,";"))return false;
	    if(!PrintPredicate(p,end,tab->func,tab->rows+row*tab->n_cols))return false;
	};
    };

    if(!PrintString(p,end,"</pattern>"))return false;
    return true;
}

Pattern2* CreatePattern2Begin(int n_vars,int n_tabs,Func** tab_funcs,const int* tab_n_rows)
{
    Pattern2* pattern=(Pattern2*)malloc(sizeof(Pattern2)+sizeof(Pattern2Table)*n_tabs);
    assert(pattern);
    pattern->ref_count=1;
    pattern->n_vars=n_vars;
    pattern->n_tabs=n_tabs;
    for(int itab=0;itab<n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	tab->func=tab_funcs[itab];
	tab->n_cols=tab->func->n_params();
	tab->n_rows=tab_n_rows[itab];
	tab->rows=(int*)malloc(sizeof(int)*tab->n_rows*tab->n_cols);
	assert(tab->n_cols==0||tab->rows);
    };
    return pattern;
}

Pattern2* CreatePattern2Complete(Pattern2* pattern)
{
    if(!pattern)return 0;
    return pattern;
}

Pattern2* CreatePattern2(Pattern2* parent,int n_vars,const int* varmap,Func* func,const int* params)
{
    assert(parent);
    assert(n_vars>0&&n_vars<=max_pattern_vars);
    for(int i=0;i<parent->n_vars;++i)assert(varmap[i]>=0&&varmap[i]<n_vars);
    int n_tabs=parent->n_tabs;
    int pred_itab=n_tabs;
    bool has_pred_tab=false;
    if(func){
	for(pred_itab=0;pred_itab<parent->n_tabs;++pred_itab){
	    if(parent->tabs[pred_itab].func->id>=func->id){
		if(parent->tabs[pred_itab].func==func)has_pred_tab=true;
		break;
	    };
	};
	if(!has_pred_tab)++n_tabs;
    };
    Pattern2* pattern=(Pattern2*)malloc(sizeof(Pattern2)+sizeof(Pattern2Table)*n_tabs);
    assert(pattern);
    pattern->ref_count=1;
    pattern->n_vars=n_vars;
    pattern->n_tabs=n_tabs;
//    InitList(&pattern->var_automorphisms);
    for(int itab=0;itab<n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	if(has_pred_tab||itab!=pred_itab){
	    Pattern2Table* par_tab=&parent->tabs[has_pred_tab||itab<pred_itab?itab:itab-1];
	    const int n_cols=par_tab->n_cols;
	    int rows[n_cols*(par_tab->n_rows+1)];
	    int n_rows=0;
	    auto AddRow=[&](const int* src_row){
		int* dst_row=rows;
		for(int irow=0;irow<n_rows;++irow){
		    bool has=true;
		    for(int col=0;col<n_cols&&has;++col)has=(dst_row[col]==src_row[col]);
		    if(has)return;
		    dst_row+=n_cols;
		};
		for(int col=0;col<n_cols;++col)dst_row[col]=src_row[col];
		++n_rows;
	    };
	    for(int irow=0;irow<par_tab->n_rows;++irow){
		int* par_row=par_tab->rows+irow*par_tab->n_cols;
		int row[n_cols];
		for(int col=0;col<n_cols;++col)row[col]=varmap[par_row[col]];
		AddRow(row);
	    };
	    if(itab==pred_itab)AddRow(params);
	    tab->func=par_tab->func;
	    tab->n_cols=n_cols;
	    tab->n_rows=n_rows;
	    tab->rows=(int*)malloc(sizeof(int)*n_cols*n_rows);
	    assert(tab->rows);
	    for(int i=0;i<n_cols*n_rows;++i)tab->rows[i]=rows[i];
	}else{
	    assert(func);
	    tab->func=func;
	    tab->n_cols=func->n_params();
	    tab->n_rows=1;
	    tab->rows=(int*)malloc(sizeof(int)*tab->n_cols);
	    assert(tab->rows);
	    for(int col=0;col<tab->n_cols;++col)tab->rows[col]=params[col];
	};
    };
//    InitAutomorphisms(pattern);
    return pattern;
}


Pattern2* CreatePattern2(Pattern2* src,int* srcdst,int& n_new_vars,
			 std::function<bool(std::function<bool(Func*,int,const int*)>)> cb)
{
    for(int i=0;i<src->n_vars;++i)srcdst[i]=i;
    int dst_n_vars=src->n_vars;
    int n_preds=0;
    int add_n_tabs=0;
    Func* last_func=0;
    cb([&](Func* func,int n_params,const int* params){
	if(func){
	    if(func!=last_func){
		last_func=func;
		++add_n_tabs;
	    };
	    ++n_preds;
	    return false;
	};
	int v0=dst_n_vars;
	for(int i=0;i<n_params;++i){
	    assert(params[i]>=0&&params[i]<src->n_vars);
	    if(srcdst[params[i]]<v0)v0=srcdst[params[i]];
	};
	for(int i=0;i<n_params;++i){
	    int v1=srcdst[params[i]];
	    if(v1!=v0){
		assert(v0<v1);
		for(int src_var=0;src_var<src->n_vars;++src_var){
		    if(srcdst[src_var]==v1)srcdst[src_var]=v0;
		    else if(srcdst[src_var]==dst_n_vars-1)srcdst[src_var]=v1;
		};
		--dst_n_vars;
	    };
	};
	return false;
    });

    Func* dst_funcs[src->n_tabs+add_n_tabs];
    int dst_n_tabs=src->n_tabs;
    for(int itab=0;itab<src->n_tabs;++itab){
	dst_funcs[itab]=src->tabs[itab].func;
    };

    cb([&](Func* func,int n_params,const int* params){
	if(!func)return false;
	int itab;
	for(itab=0;itab<dst_n_tabs;++itab){
	    if(func==dst_funcs[itab])return false;
	    if(func->id<dst_funcs[itab]->id)break;
	};
	for(int itab1=dst_n_tabs;itab1>itab;--itab1)dst_funcs[itab1]=dst_funcs[itab1-1];
	dst_funcs[itab]=func;
	++dst_n_tabs;
	return false;
    });

    const int max_n_rows=src->n_rows()+n_preds;
    int dst_data[dst_n_tabs][max_n_rows*max_func_params];
    int* dst_rows[dst_n_tabs];
    int dst_n_rows[dst_n_tabs];

    n_new_vars=0;
    int src_n_vars=src->n_vars;
    int srcdst_extras[max_pattern_vars];

    auto AddRow=[&](int dst_itab,const int* src_params){
	const int n_cols=dst_funcs[dst_itab]->n_params();
	int* dst_params=dst_rows[dst_itab]+dst_n_rows[dst_itab]*n_cols;
	for(int col=0;col<n_cols;++col){
	    int src_var=src_params[col];
	    assert(src_var>=0&&src_var<max_pattern_vars);
	    int dst_var;
	    if(src_var<src->n_vars){
		dst_var=srcdst[src_var];
	    }else{
		while(src_n_vars<=src_var)srcdst_extras[src_n_vars++]=-1;
		if(srcdst_extras[src_var]==-1){
		    srcdst_extras[src_var]=dst_n_vars+n_new_vars++;
		};
		dst_var=srcdst_extras[src_var];
	    };
	    dst_params[col]=dst_var;
	};
	bool exist=false;
	for(int dst_irow=0;dst_irow<dst_n_rows[dst_itab]&&!exist;++dst_irow){
	    exist=true;
	    for(int col=0;col<n_cols&&exist;++col)exist=(dst_params[col]==dst_rows[dst_itab][dst_irow*n_cols+col]);
	};
	if(!exist)++dst_n_rows[dst_itab];
    };

    for(int dst_itab=0;dst_itab<dst_n_tabs;++dst_itab){
	dst_rows[dst_itab]=dst_data[dst_itab];
	dst_n_rows[dst_itab]=0;
	Func* func=dst_funcs[dst_itab];
	for(int src_itab=0;src_itab<src->n_tabs;++src_itab){
	    Pattern2Table* src_tab=&src->tabs[src_itab];
	    if(src_tab->func==func){
		for(int src_irow=0;src_irow<src_tab->n_rows;++src_irow){
		    AddRow(dst_itab,src_tab->rows+src_irow*src_tab->n_cols);
		};
	    };
	};
    };

    cb([&](Func* func,int n_params,const int* params){
	if(!func)return false;
	int dst_itab=0;
	while(func!=dst_funcs[dst_itab]){
	    ++dst_itab;
	    assert(dst_itab<dst_n_tabs);
	};
	AddRow(dst_itab,params);
	return false;
    });

    Pattern2* dst=CreatePattern2Begin(dst_n_vars+n_new_vars,dst_n_tabs,dst_funcs,dst_n_rows);
    for(int itab=0;itab<dst_n_tabs;++itab){
	Pattern2Table* tab=&dst->tabs[itab];
	for(int i=0;i<tab->n_rows*tab->n_cols;++i)tab->rows[i]=dst_rows[itab][i];
    };

    return dst;
}

Pattern2* CreatePattern2(std::function<void(std::function<void(Func*,const int*)>)> cb)
{
    int n_vars=0;
    int n_preds=0;
    int add_n_tabs=0;

    struct Pred:Item{
	int params[];
    };
    struct Tab:Item{
	Func* func;
	Item preds;
	int n_rows;
    };

    Item tabs;
    InitList(&tabs);
    cb([&](Func* func,const int* params){
	assert(func);
	const int n_params=func->n_params();
	for(int i=0;i<n_params;++i)assert(params[i]>=0);
	Item* item;
	Tab* tab=0;
	for(item=tabs.next;item!=&tabs;item=item->next){
	    Tab* tab0=(Tab*)item;
	    if(tab0->func->id>func->id)break;
	    if(tab0->func==func){
		tab=tab0;
		break;
	    };
	};
	if(!tab){
	    tab=(Tab*)malloc(sizeof(Tab));
	    assert(tab);
	    InitItem(tab,item);
	    tab->func=func;
	    InitList(&tab->preds);
	    tab->n_rows=0;
	};
	for(Item* item=tab->preds.next;item!=&tab->preds;item=item->next){
	    Pred* pred=(Pred*)item;
	    bool compatible=true;
	    for(int i=0;i<n_params&&compatible;++i)compatible=(pred->params[i]==params[i]);
	    if(compatible)return;
	};
	Pred* pred=(Pred*)malloc(sizeof(Pred)+sizeof(int)*n_params);
	assert(pred);
	for(int i=0;i<n_params;++i){
	    if(n_vars<=params[i])n_vars=params[i]+1;
	    pred->params[i]=params[i];
	};
	InitItem(pred,&tab->preds);
	++tab->n_rows;
    });
    const int n_tabs=GetListSize(&tabs);
    if(n_tabs==0)return 0;
    Func* funcs[n_tabs];
    int n_rows[n_tabs];
    int itab=0;
    for(Item* item=tabs.next;item!=&tabs;item=item->next){
	Tab* tab=(Tab*)item;
	funcs[itab]=tab->func;
	n_rows[itab]=tab->n_rows;
	++itab;
    };
    Pattern2* dst=CreatePattern2Begin(n_vars,n_tabs,funcs,n_rows);
    itab=0;
    while(!tabs.Empty()){
	Tab* ltab=(Tab*)tabs.next;
	FreeItem(ltab);
	Pattern2Table* ptab=&dst->tabs[itab++];
	int* dst=ptab->rows;
	while(!ltab->preds.Empty()){
	    Pred* pred=(Pred*)ltab->preds.next;
	    FreeItem(pred);
	    for(int col=0;col<ptab->n_cols;++col){
		*(dst++)=pred->params[col];
	    };
	    free(pred);
	};
	free(ltab);
    };

    return dst;
}


Pattern2* CreatePattern2SplitVar(Pattern2* parent,int ivar,int n_new_vars)
{
    assert(parent->n_vars+n_new_vars<max_pattern_vars);
    assert(ivar>=0&&ivar<parent->n_vars);

    Pattern2* pattern=(Pattern2*)malloc(sizeof(Pattern2)+sizeof(Pattern2Table)*parent->n_tabs);
    assert(pattern);
    pattern->ref_count=1;
    pattern->n_vars=parent->n_vars+n_new_vars;
    pattern->n_tabs=parent->n_tabs;
    for(int itab=0;itab<parent->n_tabs;++itab){
	Pattern2Table* src_tab=&parent->tabs[itab];
	Pattern2Table* dst_tab=&pattern->tabs[itab];
	const int n_cols=src_tab->n_cols;
	int rows[max_table_rows*n_cols];
	dst_tab->func=src_tab->func;
	dst_tab->n_cols=src_tab->n_cols;
	int dst_n_rows=0;
	for(int src_irow=0;src_irow<src_tab->n_rows;++src_irow){
	    int* src_row=src_tab->rows+src_irow*n_cols;
	    int ms[n_cols];
	    for(int i=0;i<n_cols;++i)ms[i]=(src_row[i]==ivar?1+n_new_vars:1);
	    ForAllCombinations(n_cols,ms,[&](const int* comb){
		assert(dst_n_rows<max_table_rows);
		int* dst_row=rows+dst_n_rows*n_cols;
		++dst_n_rows;
		for(int col=0;col<n_cols;++col){
		    dst_row[col]=(comb[col]==0?src_row[col]:parent->n_vars+comb[col]-1);
		};
		return false;
	    });
	};
	dst_tab->n_rows=dst_n_rows;
	dst_tab->rows=(int*)malloc(sizeof(int)*dst_n_rows*n_cols);
	assert(dst_tab->rows);
	for(int i=0;i<dst_n_rows*n_cols;++i)dst_tab->rows[i]=rows[i];
    };

    return pattern;
}

Pattern2* CreatePattern2RemoveRow(Pattern2* parent,int rem_itab,int rem_irow,int* parret_varmap)
{
    assert(rem_itab>=0&&rem_itab<parent->n_tabs);
    assert(rem_irow>=0&&rem_irow<parent->tabs[rem_itab].n_rows);
    int refs[parent->n_vars];for(int i=0;i<parent->n_vars;++i)refs[i]=0;

    Func* new_funcs[parent->n_tabs];
    int new_n_rows[parent->n_tabs];
    int new_n_tabs=0;
    for(int itab=0;itab<parent->n_tabs;++itab){
	Pattern2Table* tab=&parent->tabs[itab];
	new_n_rows[new_n_tabs]=tab->n_rows-(itab==rem_itab?1:0);
	if(new_n_rows[new_n_tabs]>0){
	    new_funcs[new_n_tabs++]=tab->func;
	    for(int irow=0;irow<tab->n_rows;++irow){
		if(itab==rem_itab&&irow==rem_irow)continue;
		for(int col=0;col<tab->n_cols;++col){
		    int var=tab->rows[irow*tab->n_cols+col];
		    assert(var>=0&&var<parent->n_vars);
		    refs[var]++;
		};
	    };
	};
    };
    int shift=0;
    for(int par_var=0;par_var<parent->n_vars;++par_var){
	if(refs[par_var]==0){
	    parret_varmap[par_var]=-1;
	    ++shift;
	}else{
	    parret_varmap[par_var]=par_var-shift;
	};
    };
    if(new_n_tabs==0)return 0;
    Pattern2* pattern=CreatePattern2Begin(parent->n_vars-shift,new_n_tabs,new_funcs,new_n_rows);
    int new_itab=0;
    for(int old_itab=0;old_itab<parent->n_tabs;++old_itab){
	Pattern2Table* old_tab=&parent->tabs[old_itab];
	if(old_itab==rem_itab&&old_tab->n_rows==1)continue;
	Pattern2Table* new_tab=&pattern->tabs[new_itab++];
	int new_irow=0;
	for(int old_irow=0;old_irow<old_tab->n_rows;++old_irow){
	    if(old_itab==rem_itab&&old_irow==rem_irow)continue;
	    int* old_row=old_tab->rows+old_irow*old_tab->n_cols;
	    int* new_row=new_tab->rows+(new_irow++)*new_tab->n_cols;
	    for(int col=0;col<old_tab->n_cols;++col){
		int v=parret_varmap[old_row[col]];
		assert(v>=0&&v<pattern->n_vars);
		new_row[col]=v;
	    };
	};
    };
    pattern=CreatePattern2Complete(pattern);
    return pattern;
}


Pattern2* CreatePattern2Merge(int par_n_vars,const int* parlt,int lt_n_vars,Pattern2* lt_pat,
					     const int* parrt,int rt_n_vars,Pattern2* rt_pat,
			      int* parres,int* ltres,int* rtres,int& res_n_vars)
{
    const int lt_pat_n_vars=(lt_pat?lt_pat->n_vars:0);
    const int rt_pat_n_vars=(rt_pat?rt_pat->n_vars:0);
//    assert(lt_pat||rt_pat);
    assert(lt_n_vars>=lt_pat_n_vars&&rt_n_vars>=rt_pat_n_vars);

    res_n_vars=MergeVarmaps(par_n_vars,parlt,parrt,lt_n_vars,lt_n_vars,rt_pat_n_vars,rt_n_vars,parres,ltres,rtres);

    int res_pat_n_vars=0;
    {
	bool pat_refs[res_n_vars];for(int i=0;i<res_n_vars;++i)pat_refs[i]=0;
	for(int i=0;i<lt_pat_n_vars;++i){
	    int res_var=ltres[i];
	    assert(res_var>=0&&res_var<res_n_vars);
	    pat_refs[res_var]=true;
	};
	for(int i=0;i<rt_pat_n_vars;++i){
	    int res_var=rtres[i];
	    assert(res_var>=0&&res_var<res_n_vars);
	    pat_refs[res_var]=true;
	};

	for(int i=0;i<res_n_vars;++i)if(pat_refs[i])++res_pat_n_vars;

	int resord[res_n_vars];
	int ordered0=0;
	int ordered1=0;
	for(int i=0;i<res_n_vars;++i){
	    if(pat_refs[i])resord[i]=ordered0++;
	    else resord[i]=res_pat_n_vars+ordered1++;
	};
	assert(ordered0==res_pat_n_vars&&ordered0+ordered1==res_n_vars);
	for(int i=0;i<lt_n_vars;++i)if(ltres[i]>=0)ltres[i]=resord[ltres[i]];
	for(int i=0;i<rt_n_vars;++i)if(rtres[i]>=0)rtres[i]=resord[rtres[i]];
	if(parres)for(int i=0;i<par_n_vars;++i)if(parres[i]>=0)parres[i]=resord[parres[i]];
    }

    const int lt_n_tabs=(lt_pat?lt_pat->n_tabs:0);
    const int rt_n_tabs=(rt_pat?rt_pat->n_tabs:0);

    int n_funcs=lt_n_tabs+rt_n_tabs;
    Func* funcs[n_funcs];
    int func_n_rows[n_funcs];
    Pattern2Table* tabmap0[n_funcs];
    Pattern2Table* tabmap1[n_funcs];

    int* res_rows[n_funcs];

    n_funcs=0;

    int res_data[(lt_pat->n_rows()+rt_pat->n_rows())*max_func_params];
    int* p_res_data=res_data;


    int itab0=0;
    int itab1=0;
    while(true){
	Pattern2Table* tab0=(itab0<lt_n_tabs?&lt_pat->tabs[itab0]:0);
	Pattern2Table* tab1=(itab1<rt_n_tabs?&rt_pat->tabs[itab1]:0);
	if(!tab0&&!tab1)break;
	if(tab0&&tab1){
	    if(tab1->func->id<tab0->func->id){
		tab0=0;
	    }else if(tab0->func->id<tab1->func->id){
		tab1=0;
	    };
	};
	if(tab0)++itab0;
	if(tab1)++itab1;
	tabmap0[n_funcs]=tab0;
	tabmap1[n_funcs]=tab1;
	funcs[n_funcs]=(tab0?tab0->func:tab1->func);

	Pattern2Table* tabs[2]={tab0,tab1};
	int* varmaps[2]={ltres,rtres};

	const int n_cols=(tab0?tab0->n_cols:tab1->n_cols);

	res_rows[n_funcs]=p_res_data;
	func_n_rows[n_funcs]=0;

	for(int side=0;side<2;++side){
	    Pattern2Table* tab=tabs[side];
	    if(!tab)continue;
	    for(int src_irow=0;src_irow<tab->n_rows;++src_irow){
		for(int col=0;col<n_cols;++col){
		    int src_var=tab->rows[src_irow*n_cols+col];
		    p_res_data[col]=varmaps[side][src_var];
		};

		bool exist=false;
		for(int res_irow=0;res_irow<func_n_rows[n_funcs]&&!exist;++res_irow){
		    exist=true;
		    for(int col=0;col<n_cols&&exist;++col)exist=(res_rows[n_funcs][res_irow*n_cols+col]==p_res_data[col]);
		};
		if(!exist){
		    p_res_data+=n_cols;
		    ++func_n_rows[n_funcs];
		};
	    };
	};

	++n_funcs;
    };

    Pattern2* res=0;
    if(n_funcs){
	res=CreatePattern2Begin(res_pat_n_vars,n_funcs,funcs,func_n_rows);
	for(int itab=0;itab<res->n_tabs;++itab){
	    Pattern2Table* tab=&res->tabs[itab];
	    for(int i=0;i<tab->n_rows*tab->n_cols;++i)tab->rows[i]=res_rows[itab][i];
	};
	res=CreatePattern2Complete(res);
    };
    return res;
}


Pattern2* CreatePattern2Merge(int par_n_vars,const int* parlt,int lt_nam_n_vars,int lt_his_n_vars,Pattern2* lt_pat,
					     const int* parrt,int rt_nam_n_vars,int rt_his_n_vars,Pattern2* rt_pat,
			      int* parres,int* ltres,int* rtres,int& res_nam_n_vars,int& res_his_n_vars)
{
    assert(lt_nam_n_vars>=(lt_pat?lt_pat->n_vars:0)&&rt_nam_n_vars>=(rt_pat?rt_pat->n_vars:0));
    assert(lt_nam_n_vars<=lt_his_n_vars&&rt_nam_n_vars<=rt_his_n_vars);
    Pattern2* res_pat=CreatePattern2Merge(par_n_vars,parlt,lt_his_n_vars,lt_pat,parrt,rt_his_n_vars,rt_pat,
					  parres,ltres,rtres,res_his_n_vars);

    bool resnam[res_his_n_vars];for(int i=0;i<res_his_n_vars;++i)resnam[i]=false;
    int resperm[res_his_n_vars];
    for(int i=0;i<lt_nam_n_vars;++i)resnam[ltres[i]]=true;
    for(int i=0;i<rt_nam_n_vars;++i)resnam[rtres[i]]=true;
    int tmp_n_vars=0;
    for(int i=0;i<res_his_n_vars;++i)if(resnam[i])resperm[i]=tmp_n_vars++;
    res_nam_n_vars=tmp_n_vars;
    for(int i=0;i<res_his_n_vars;++i)if(!resnam[i])resperm[i]=tmp_n_vars++;
    assert(tmp_n_vars==res_his_n_vars);
    UpdateVarmap(lt_nam_n_vars,ltres,res_his_n_vars,res_his_n_vars,resperm);
    UpdateVarmap(rt_nam_n_vars,rtres,res_his_n_vars,res_his_n_vars,resperm);

    if(parres)UpdateVarmap(par_n_vars,parres,res_his_n_vars,res_his_n_vars,resperm);

    return res_pat;
}


Pattern2* LoadPattern2(const char* &p,const char* end)
{
    const char* p1=p;
    ParseSpace(p1,end);
    uint32_t n_vars,n_tabs;
    if(!ParseString(p1,end,"<pattern n_vars="))return 0;
    if(!Parse_uint32_Base10(p1,end,&n_vars))return 0;
    if(!ParseString(p1,end," n_tabs="))return 0;
    if(!Parse_uint32_Base10(p1,end,&n_tabs))return 0;
    if(!ParseString(p1,end," tabs={"))return 0;

    Func* tab_funcs[n_tabs];
    uint32_t tab_n_rows[n_tabs];

    for(int itab=0;itab<n_tabs;++itab){
	if(itab&&!ParseChar(p1,end,','))return 0;
	const char* p_name=p1;
	if(!ParseName(p1,end))return 0;
	const char* end_name=p1;
	uint32_t argc,ret;
	if(!ParseChar(p1,end,'('))return 0;
	if(!Parse_uint32_Base10(p1,end,&argc))return 0;
	if(!ParseChar(p1,end,','))return 0;
	if(!Parse_uint32_Base10(p1,end,&ret))return 0;
	if(!ParseChar(p1,end,','))return 0;
	if(!Parse_uint32_Base10(p1,end,&tab_n_rows[itab]))return 0;
	if(!ParseChar(p1,end,')'))return 0;
	tab_funcs[itab]=GetFunc(p_name,end_name,argc,ret);
	if(!tab_funcs[itab])return 0;
    };
    if(!ParseChar(p1,end,'}'))return 0;
    ParseSpace(p1,end);
    if(!ParseChar(p1,end,'>'))return 0;

    Pattern2* pattern=CreatePattern2Begin(n_vars,n_tabs,tab_funcs,(int32_t*)tab_n_rows);
    bool valid=true;
    for(int itab=0;itab<n_tabs&&valid;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	for(int irow=0;irow<tab->n_rows&&valid;++irow){
	    ParseSpace(p1,end);
	    if(irow>0||itab>0){
		if(!ParseChar(p1,end,';'))valid=false;
		ParseSpace(p1,end);
	    };
	    Func* func;
	    if(!ParsePredicate(p1,end,func,tab->rows+irow*tab->n_cols,tab->n_cols))valid=false;
	    if(func!=tab->func)valid=false;
	};
    };

    if(valid){
	ParseSpace(p1,end);
    	if(ParseString(p1,end,"</pattern>")){
	    pattern=CreatePattern2Complete(pattern);
	    p=p1;
	    return pattern;
	};
    };
    Release(pattern);
    return 0;
}


void Print(Pattern2* pattern)
{
    if(!pattern){fprintf(stderr,"<null>");return;}
    for(int itab=0;itab<pattern->n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	Func* func=tab->func;
	for(int i=0;i<tab->n_rows;++i){
	    char buf[256];char* p=buf;
	    PrintPredicate(p,buf+sizeof(buf)-1,func,tab->rows+i*tab->n_cols);
	    *p='\0';
	    fprintf(stderr,"%s;",buf);
	};
    };
}

Pattern2* Clone(Pattern2* old)
{
    Pattern2* res=(Pattern2*)malloc(sizeof(Pattern2)+sizeof(Pattern2Table)*old->n_tabs);
    assert(res);
    res->ref_count=1;
    res->n_vars=old->n_vars;
    res->n_tabs=old->n_tabs;
//    res->var_automorphisms.Init(&old->var_automorphisms);
    for(int itab=0;itab<res->n_tabs;++itab){
	Pattern2Table* old_tab=&old->tabs[itab];
	Pattern2Table* new_tab=&res->tabs[itab];
	new_tab->func=old_tab->func;
	new_tab->n_cols=old_tab->n_cols;
	new_tab->n_rows=old_tab->n_rows;
	new_tab->rows=(int*)malloc(sizeof(int)*old_tab->n_rows*old_tab->n_cols);
	assert(new_tab->rows);
	for(int i=0;i<old_tab->n_rows*old_tab->n_cols;++i)new_tab->rows[i]=old_tab->rows[i];
    };
    return res;
}

Pattern2* Convert(Pattern2* old,int new_n_vars,const int* oldnew)
{
    if(!old)return 0;
    assert(new_n_vars<old->n_vars);
    assert(old->ref_count>0);
    for(int i=0;i<old->n_vars;++i)assert(oldnew[i]>=0&&oldnew[i]<new_n_vars);

    Pattern2* res;
    if(old->ref_count==1){
	res=old;
    }else{
	res=Clone(old);
	Release(old);
    };
//    res->var_automorphisms.Convert(new_n_vars,oldnew); 

    for(int itab=0;itab<res->n_tabs;++itab){
	Pattern2Table* tab=&res->tabs[itab];
	int new_rows[tab->n_rows][tab->n_cols];
	int n_new_rows=0;
	for(int irow=0;irow<tab->n_rows;++irow){
	    for(int col=0;col<tab->n_cols;++col)new_rows[n_new_rows][col]=oldnew[tab->rows[irow*tab->n_cols+col]];
	    bool has=false;
	    for(int i=0;i<n_new_rows&&!has;++i){
		has=true;
		for(int j=0;j<tab->n_cols&&has;++j)has=(new_rows[n_new_rows][j]==new_rows[i][j]);
	    };
	    if(!has)++n_new_rows;
	};
	if(n_new_rows!=tab->n_rows){
	    free(tab->rows);
	    tab->rows=(int*)malloc(sizeof(int)*n_new_rows);
	    assert(tab->rows);
	    tab->n_rows=n_new_rows;
	};
	for(int i=0;i<n_new_rows;++i)for(int j=0;j<tab->n_cols;++j)tab->rows[tab->n_cols*i+j]=new_rows[i][j];
    };
    res->n_vars=new_n_vars;

    return res;
}

Pattern2* CreatePattern2Common(int com_n_vars,int n_pats,const int** compat_varmaps,Pattern2** pats,int* comres_varmap)
{
    int max_pat_n_vars=0;
    for(int i=0;i<n_pats;++i)if(pats[i]&&pats[i]->n_vars>max_pat_n_vars)max_pat_n_vars=pats[i]->n_vars;

    int patcom_dups[n_pats][max_pat_n_vars];
    int* _patcom_vars[n_pats][max_pat_n_vars];
    int** patcom_vars[n_pats];
    int patcom_data[n_pats][max_pat_n_vars*com_n_vars];

    int best_ipat0=-1;
    int best_m;
    for(int ipat=0;ipat<n_pats;++ipat){
	patcom_vars[ipat]=_patcom_vars[ipat];
	int pat_n_vars=(pats[ipat]?pats[ipat]->n_vars:0);
	InvertVarmap(com_n_vars,pat_n_vars,compat_varmaps[ipat],patcom_dups[ipat],patcom_data[ipat],patcom_vars[ipat]);
	int m=1;
	for(int i=0;i<pat_n_vars;++i){
	    int m0=m;
	    if(patcom_dups[ipat][i]>0){
		m*=patcom_dups[ipat][i];
		assert(m0<=m);
	    };
	};
	assert(m>0);
	if(best_ipat0<0||m<best_m){
	    best_ipat0=ipat;
	    best_m=m;
	};
    };
    assert(best_ipat0>=0);
    const int ipat0=best_ipat0;
    const int pat0_n_tabs=(pats[ipat0]?pats[ipat0]->n_tabs:0);
    const int pat0_n_vars=(pats[ipat0]?pats[ipat0]->n_vars:0);
    Pattern2Table* tabs[n_pats];
    Func* last_func=0;
    int since=-1;
    bool stop=false;

    int res_n_tabs=pat0_n_tabs;

    Func* res_funcs[res_n_tabs];
    int* res_rows[res_n_tabs];
    int res_n_rows[res_n_tabs];
    res_n_tabs=0;
    bool used[com_n_vars];for(int i=0;i<com_n_vars;++i)used[i]=false;
    int ipat=0;
    while(true){
	bool scanable=false;
	for(int itab=0;;++itab){
	    if(!pats[ipat]||itab>=pats[ipat]->n_tabs){
		stop=true;
		break;
	    }else{
		Pattern2Table* tab=&pats[ipat]->tabs[itab];
		tabs[ipat]=tab;
		if(!last_func||tab->func->id>last_func->id){
		    last_func=tab->func;
		    since=ipat;
		    break;
		}else if(since>=0&&tab->func==last_func){
		    if(since==ipat){
			scanable=true;
			since=-1;
		    };
		    break;
		};
	    };
	};
	if(stop)break;
	if(scanable){
	    const int n_cols=tabs[0]->n_cols;

	    static const int max_n_rows=256;

	    int com_rows[max_n_rows*com_n_vars];
	    int com_n_rows=0;
	    int* com_row=com_rows;

	    for(int irow0=0;irow0<tabs[ipat0]->n_rows;++irow0){

		int coldups[n_cols];
		const int* colpat0=tabs[ipat0]->rows+irow0*n_cols;

		bool compatible=true;

		for(int col=0;col<n_cols&&compatible;++col){
		    int pat0_var=colpat0[col];
		    assert(pat0_var>=0&&pat0_var<pat0_n_vars);
		    coldups[col]=patcom_dups[ipat0][pat0_var];
		    compatible=(coldups[col]>0);
		};
		if(!compatible)continue;
		ForAllCombinations(n_cols,coldups,[&](const int* comb){
		    assert(com_n_rows<max_n_rows);
		    for(int col=0;col<n_cols;++col){
			int com_var=patcom_vars[ipat0][colpat0[col]][comb[col]];
			assert(com_var>=0&&com_var<com_n_vars);
			com_row[col]=com_var;
		    };
		    bool compatible=true;
		    for(int ipat1=0;ipat1<n_pats&&compatible;++ipat1){
			if(ipat1==ipat0)continue;
			compatible=false;
			for(int irow1=0;irow1<tabs[ipat1]->n_rows&&!compatible;++irow1){
			    compatible=true;
			    for(int col=0;col<n_cols&&compatible;++col){
				int com_var=com_row[col];
				int pat1_var=tabs[ipat1]->rows[irow1*n_cols+col];
				compatible=(pat1_var==compat_varmaps[ipat1][com_var]);
			    };
			};
		    };
		    if(compatible){
			++com_n_rows;
			com_row+=n_cols;
		    };
		    return false;
		});
	    };

	    if(com_n_rows>0){
		res_rows[res_n_tabs]=(int*)malloc(sizeof(int)*n_cols*com_n_rows);
		assert(res_rows[res_n_tabs]);
		for(int i=0;i<n_cols*com_n_rows;++i){
		    int com_var=com_rows[i];
		    used[com_var]=true;
		    res_rows[res_n_tabs][i]=com_var;
		};
		res_n_rows[res_n_tabs]=com_n_rows;
		res_funcs[res_n_tabs]=last_func;
		++res_n_tabs;
	    };
	};
	++ipat;
	if(ipat==n_pats)ipat=0;
    };
    int res_n_vars=0;
    for(int com_var=0;com_var<com_n_vars;++com_var){
	comres_varmap[com_var]=(used[com_var]?res_n_vars++:-1);
    };

    const int res_pat_n_vars=res_n_vars;

    for(int com_var=0;com_var<com_n_vars;++com_var){
	if(comres_varmap[com_var]==-1)comres_varmap[com_var]=res_n_vars++;
    };

    Pattern2* res=0;

    if(res_n_tabs>0){
	res=(Pattern2*)malloc(sizeof(Pattern2)+sizeof(Pattern2Table)*res_n_tabs);
	assert(res);
	res->n_vars=res_pat_n_vars;
	res->n_tabs=res_n_tabs;
	res->ref_count=1;
	for(int itab=0;itab<res_n_tabs;++itab){
	    Pattern2Table* tab=&res->tabs[itab];
	    tab->func=res_funcs[itab];
	    tab->n_cols=tab->func->n_params();
	    tab->n_rows=res_n_rows[itab];
	    tab->rows=res_rows[itab];
	    for(int i=0;i<tab->n_cols*tab->n_rows;++i){
		int& var=tab->rows[i];
		assert(var>=0&&var<com_n_vars);
		var=comres_varmap[var];
		assert(var>=0&&var<res_n_vars);
	    };
	};
	res=CreatePattern2Complete(res);
    };
    return res;
}


Pattern2* CreatePattern2Common(int par_n_vars,int n_branches,const int** parbra_varmaps,const int* bra_n_vars,Pattern2** bra_pats,
			       int& res_n_vars,int* parres_varmap,int** resbra_varmaps)
{
    assert(par_n_vars<=max_pattern_vars&&n_branches>1);
    for(int ibranch=0;ibranch<n_branches;++ibranch){
	assert((bra_pats[ibranch]?bra_pats[ibranch]->n_vars:0)<=bra_n_vars[ibranch]);
	assert(bra_n_vars[ibranch]<=max_pattern_vars);
    };

    int eqs[par_n_vars][par_n_vars];
    int eq_sizes[par_n_vars];
    int n_eqs=0;

    for(int par_var=0;par_var<par_n_vars;++par_var){
	bool common_undef=true;
	bool common_def=true;
	for(int ibranch=0;ibranch<n_branches;++ibranch){
	    if(parbra_varmaps[ibranch][par_var]<0)common_def=false;
	    else common_undef=false;
	};
	bool compatible=false;
	if(common_def)for(int ieq=0;ieq<n_eqs&&!compatible;++ieq){
	    compatible=true;
	    for(int ibranch=0;ibranch<n_branches&&compatible;++ibranch){
		compatible=(parbra_varmaps[ibranch][par_var]==parbra_varmaps[ibranch][eqs[ieq][0]]);
	    };
	    if(compatible){
		eqs[ieq][eq_sizes[ieq]++]=par_var;
	    };
	};
	if(!common_undef&&!compatible){
	    eq_sizes[n_eqs]=1;
	    eqs[n_eqs][0]=par_var;
	    ++n_eqs;
	};
    };

    int parcom_varmap[par_n_vars];for(int i=0;i<par_n_vars;++i)parcom_varmap[i]=-1;

    for(int ieq=0;ieq<n_eqs;++ieq){
	for(int i=0;i<eq_sizes[ieq];++i){
	    int par_var=eqs[ieq][i];
	    parcom_varmap[par_var]=ieq;
	};
    };
    int com_n_vars=n_eqs;

    int _combra_varmap[n_branches][com_n_vars];
    int* combra_varmap[n_branches];

    for(int ibranch=0;ibranch<n_branches;++ibranch){
	combra_varmap[ibranch]=_combra_varmap[ibranch];
	for(int com_var=0;com_var<com_n_vars;++com_var)combra_varmap[ibranch][com_var]=-1;
	for(int par_var=0;par_var<par_n_vars;++par_var){
	    int com_var=parcom_varmap[par_var];
	    if(com_var<0)continue;
	    int bra_var=parbra_varmaps[ibranch][par_var];
	    assert(bra_var==-1||bra_var>=0&&bra_var<bra_n_vars[ibranch]);
	    assert(com_var>=0&&com_var<com_n_vars);
	    assert(combra_varmap[ibranch][com_var]==-1||combra_varmap[ibranch][com_var]==bra_var);
	    combra_varmap[ibranch][com_var]=bra_var;
	};
    };

    int comres_varmap[com_n_vars];

    Pattern2* res_pat=CreatePattern2Common(com_n_vars,n_branches,(const int**)combra_varmap,bra_pats,comres_varmap);

    assert(IsPermutation(com_n_vars,comres_varmap));

    res_n_vars=com_n_vars;

    int rescom_varmap[com_n_vars];for(int i=0;i<com_n_vars;++i)rescom_varmap[comres_varmap[i]]=i;

    for(int i=0;i<par_n_vars;++i)parres_varmap[i]=(parcom_varmap[i]<0?-1:comres_varmap[parcom_varmap[i]]);

    for(int ibranch=0;ibranch<n_branches;++ibranch){
	for(int res_var=0;res_var<res_n_vars;++res_var){
	    int com_var=rescom_varmap[res_var];
	    assert(com_var>=0&&com_var<com_n_vars);
	    int bra_var=combra_varmap[ibranch][com_var];
	    resbra_varmaps[ibranch][res_var]=bra_var;
	};
    };

    return res_pat;
}

