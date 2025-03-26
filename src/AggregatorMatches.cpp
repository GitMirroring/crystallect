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
#include "input.h"
#include "parsing.h"
#include "utils.h"

void AggregatorConind::Delete()
{
    assert(matches.Empty());
    FreeItem(&from_node);
    Release(index);
    free(this);
}


void AggregatorLineMatch::Delete()
{
    FreeItem(&from_match);
    FreeItem(&from_line);
    if(line->matches.Empty())line->Delete();
    if(paint){
	assert(paint->user_data==(AggregatorPaintable*)this);
	paint->user_data=0;
    };
    free(this);
}

void AggregatorMatchCase::Delete()
{
    FreeItem(&from_match);
    free(this);
}

void AggregatorColine::Delete()
{
    assert(matches.Empty());
    FreeItem(&from_cofunc);
    if(cofunc->lines.Empty())cofunc->Delete();
    if(paint){
	assert(paint->user_data==(AggregatorPaintable*)this);
	paint->user_data=0;
    };
    free(this);
}

void AggregatorCofunc::Delete()
{
    assert(lines.Empty());
    FreeItem(&from_node);
    if(paint){
	assert(paint->user_data==(AggregatorPaintable*)this);
	paint->user_data=0;
    };
    free(this);
}

AggregatorColine* AggregatorNode::GetColine(Func* func,const int* params)
{
    const int n_cols=(func?func->n_params():2);

    AggregatorCofunc* cofunc=0;
    Item* item;
    for(item=cofuncs.next;item!=&cofuncs;item=item->next){
	AggregatorCofunc* cofunc0=GetAggregateByMember(AggregatorCofunc,from_node,item);
	if(!func||cofunc0->func&&func->id<=cofunc0->func->id){
	    if(func==cofunc0->func)cofunc=cofunc0;
	    break;
	};
    };
    if(!cofunc){
	cofunc=(AggregatorCofunc*)malloc(sizeof(AggregatorCofunc));
	assert(cofunc);
	cofunc->AggregatorPaintable::type=AggregatorPaintable::Cofunc;
	cofunc->paint=0;
	cofunc->func=func;
	InitItem(&cofunc->from_node,item);
	InitList(&cofunc->lines);
    };
    for(item=cofunc->lines.next;item!=&cofunc->lines;item=item->next){
	AggregatorColine* coline=GetAggregateByMember(AggregatorColine,from_cofunc,item);
	int cmp=0;
	for(int i=0;i<n_cols&&cmp==0;++i)cmp=params[i]-coline->pat_params[i];
	if(cmp==0)return coline;
	if(cmp<0)break;
    };

    AggregatorColine* coline=(AggregatorColine*)malloc(sizeof(AggregatorColine)+sizeof(int)*n_cols);
    assert(coline);
    coline->AggregatorPaintable::type=AggregatorPaintable::Coline;
    coline->paint=0;
    coline->cofunc=cofunc;
    InitItem(&coline->from_cofunc,item);
    InitList(&coline->matches);
    coline->direct=false;
    coline->portable=false;
    for(int col=0;col<n_cols;++col)coline->pat_params[col]=params[col];
    return coline;
}

AggregatorConind* AggregatorNode::GetConind(IndexFork* fork,const int* indpat_varmap,int* resind_perm)
{
    assert(fork);
    for(Item* item=coninds.next;item!=&coninds;item=item->next){
	AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,item);
	if(fork->src!=conind->index)continue;
	if(!fork->src->pattern)return conind;
	if(fork->ListPermutations([&](IndexVarPermutation* ivp){
	    for(int i=0;i<fork->src->n_vars();++i){
		if(indpat_varmap[ivp->perm[i]]!=conind->indpat_varmap[i])return false;
	    };
	    for(int i=0;i<fork->src->n_vars();++i)resind_perm[ivp->perm[i]]=i;
	    return true;
	}))return conind;
    };
    AggregatorConind* conind=(AggregatorConind*)malloc(sizeof(AggregatorConind)+sizeof(int)*fork->src->n_vars());
    assert(conind);
    conind->type=AggregatorPaintable::Conind;
    conind->paint=0;
    conind->index=AddRef(fork->src);

    InitItem(&conind->from_node,&coninds);
    InitList(&conind->matches);
    for(int i=0;i<fork->src->n_vars();++i){
	conind->indpat_varmap[i]=indpat_varmap[i];
	resind_perm[i]=i;
    };
    return conind;
}

void Aggregator::InitMatches(AggregatorNode* node)
{
//LOG("Aggregator::InitMatches(node->id=%d)",node->id)ENDL
    assert(!node->matches_inited);
    node->matches_inited=true;
    node->matches_inconsistent=false;
    node->toggle_mc=0;
    if(node->inconsistent)return;

    assert(node->cofuncs.Empty());
    assert(node->coninds.Empty());

    for(Item* item=base->all_indexes.next;item!=&base->all_indexes&&!node->inconsistent;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(index->forks.Empty())continue;
	const int ind_n_vars=index->n_vars();
	MatchSubpattern(index->pattern,node->pat,0,[&](const int* _indpat_varmap){
	    for(Item* item=index->forks.next;item!=&index->forks;item=item->next){
		IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);
		int matind_varper[ind_n_vars];
		AggregatorConind* conind=node->GetConind(fork,_indpat_varmap,matind_varper);

		AggregatorMatch* match=0;
		for(Item* item=conind->matches.next;item!=&conind->matches&&!match;item=item->next){
		    AggregatorMatch* match0=GetAggregateByMember(AggregatorMatch,from_conind,item);
		    if(match0->fork==fork)match=match0;
		};
		if(!match){
		    match=(AggregatorMatch*)malloc(sizeof(AggregatorMatch)+sizeof(AggregatorMatch::Branch)*fork->n_branches);
		    assert(match);
		    match->type=AggregatorPaintable::Match;
		    match->paint=0;
		    match->conind=conind;
		    match->fork=AddRef(fork);

		    match->portable=node->CanApplyPort(conind->indpat_varmap,fork);

		    InitItem(&match->from_conind,&conind->matches);
		    InitList(&match->colines);
		    match->inconsistent=false;
		    for(int i=0;i<fork->n_branches;++i){
			InitList(&match->branches[i].cases);
		    };
		};
		IndexVarPermutation* matind_vp=0;
		if(fork->n_branches>1&&fork->n_vars()>1)matind_vp=fork->GetVarPermutation(matind_varper);
		for(int pat_ibranch=0;pat_ibranch<fork->n_branches;++pat_ibranch){
		    int mat_ibranch=(matind_vp?matind_vp->fork_bp->perm[pat_ibranch]:pat_ibranch);
		    assert(pat_ibranch>=0&&pat_ibranch<fork->n_branches);
		    IndexBranch* bran=&fork->branches[pat_ibranch];
		    const int dst_n_vars=bran->dst_n_vars;
		    int dstpat_varmap[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstpat_varmap[i]=-1;

		    bool fact_compatible=true;
		    for(int ind_var=0;ind_var<index->n_vars();++ind_var){
			int pat_var=_indpat_varmap[ind_var];
			int dst_var=bran->srcdst()[ind_var];
			assert(dst_var>=0&&dst_var<dst_n_vars);

			if(pat_var<0)fact_compatible=false;
			else if(dstpat_varmap[dst_var]==-1)dstpat_varmap[dst_var]=pat_var;
			else if(dstpat_varmap[dst_var]!=pat_var)fact_compatible=false;
		    };
		    AggregatorMatch::Branch* amb=&match->branches[mat_ibranch];
		    auto f=[&](const int* dstpat_varmap){
			AggregatorMatchCase* mcase=0;
			for(Item* item=amb->cases.next;item!=&amb->cases&&!mcase;item=item->next){
			    AggregatorMatchCase* mcase0=GetAggregateByMember(AggregatorMatchCase,from_match,item);
			    if(!bran->dst->pattern){
				mcase=mcase0;
				break;
			    }else if(bran->dst->var_automorphisms.ListElements([&](const int* perm){
				for(int i=0;i<bran->dst->n_vars();++i){
				    if(dstpat_varmap[perm[i]]!=mcase0->dstpat_varmap[i])return false;
				};
				for(int i=bran->dst->n_vars();i<bran->dst_n_vars;++i){
				    assert(dstpat_varmap[i]==mcase0->dstpat_varmap[i]);
				};
				mcase=mcase0;
				return true;
			    }))break;
			};
			if(!mcase){
			    mcase=(AggregatorMatchCase*)malloc(sizeof(AggregatorMatchCase)+sizeof(int)*bran->dst_n_vars);
			    assert(mcase);
			    mcase->type=AggregatorPaintable::MatchCase;
			    mcase->paint=0;
			    mcase->match=match;
			    InitItem(&mcase->from_match,&amb->cases);
			    mcase->ibranch=mat_ibranch;
			    for(int i=0;i<bran->dst_n_vars;++i)mcase->dstpat_varmap[i]=dstpat_varmap[i];
			};

			return false;
		    };
		    if(fact_compatible){
			if(!bran->dst->pattern&&f(dstpat_varmap)||
			    bran->dst->pattern&&MatchSubpattern(bran->dst->pattern,node->pat,dstpat_varmap,f))
			{
//			    assert(node->inconsistent);
//			    return true;
			};
		    };
		};
	    };
	    return false;
	});
    };
    for(Item* item=node->coninds.next;item!=&node->coninds;item=item->next){
	AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,item);
	conind->inconsistent=false;
	for(Item* item=conind->matches.next;item!=&conind->matches;item=item->next){
	    AggregatorMatch* match=GetAggregateByMember(AggregatorMatch,from_conind,item);
	    match->inconsistent=false;
	    int fact_ibranch=-1;
	    for(int ibranch=0;ibranch<match->fork->n_branches;++ibranch){
		AggregatorMatch::Branch* amb=&match->branches[ibranch];
		if(!amb->cases.Empty()){
		    if(fact_ibranch==-1)fact_ibranch=ibranch;
		    else if(fact_ibranch!=ibranch)node->matches_inconsistent=conind->inconsistent=match->inconsistent=true;
		};
	    };
	};
    };
    for(Item* item=node->coninds.next;item!=&node->coninds;item=item->next){
	AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,item);

	for(Item* item=conind->matches.next;item!=&conind->matches;item=item->next){
	    AggregatorMatch* match=GetAggregateByMember(AggregatorMatch,from_conind,item);
	    if(match->inconsistent)continue;
	    int used_ibranch=-1;
	    bool multibranch=false;
	    for(int ibranch=0;ibranch<match->n_branches();++ibranch){
		AggregatorMatch::Branch* amb=&match->branches[ibranch];
		if(!amb->cases.Empty()){
		    if(used_ibranch>=0)multibranch=true;
		    used_ibranch=ibranch;
		};
	    };

	    if(!multibranch)for(int ibranch=0;ibranch<match->n_branches();++ibranch){
		if(used_ibranch<0||ibranch==used_ibranch&&match->fork->CreatesNewVars(ibranch)){
		    AddConseqs(node,match,ibranch);
		};
	    };
	};
    };
    ValidateMatches(node);
}

void Aggregator::ClearMatches(AggregatorNode* node)
{
    node->matches_inited=false;
    node->selected_coline=0;
    while(!node->coninds.Empty()){
	AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,node->coninds.next);
	while(!conind->matches.Empty()){
	    AggregatorMatch* match=GetAggregateByMember(AggregatorMatch,from_conind,conind->matches.next);
	    for(int ibranch=0;ibranch<match->fork->n_branches;++ibranch){
		AggregatorMatch::Branch* amb=&match->branches[ibranch];
		while(!amb->cases.Empty()){
		    AggregatorMatchCase* mcase=GetAggregateByMember(AggregatorMatchCase,from_match,amb->cases.next);
		    mcase->Delete();
		};
	    };
	    while(!match->colines.Empty()){
		AggregatorLineMatch* lm=GetAggregateByMember(AggregatorLineMatch,from_match,match->colines.next);
		lm->Delete();
	    };
	    Release(match->fork);
	    FreeItem(&match->from_conind);
	    free(match);
	};
	conind->Delete();
    };
    assert(node->cofuncs.Empty());
}

void Aggregator::InitMatchesForTree(AggregatorNode* node)
{
    if(!node->matches_inited)InitMatches(node);
    ListChilds(node,[&](AggregatorNode* cnode){
	InitMatchesForTree(cnode);
	return false;
    });
}

void Aggregator::InitMatchesForTree(AggregatorFork* fork)
{
    for(Item* item=fork->branches.next;item!=&fork->branches;item=item->next){
	AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	InitMatchesForTree(node);
    };
}

void Aggregator::InitMatches()
{
    matches_inited=true;
    if(dst){
	InitMatchesForTree(dst);
	if(!matches_inited)InitMatchesForTree(dst);
    };
}

void Aggregator::ClearMatches()
{
    matches_inited=false;
    ListTree(dst,[&](AggregatorNode* node){ClearMatches(node);return false;},nullptr,true);
}


void AggregatorNode::ListCaseLines(AggregatorMatch* match,AggregatorMatchCase* mc,std::function<void(Func*,int,const int*)> cb)
{
    IndexFork* fork=match->fork;
    assert(mc->ibranch>=0&&mc->ibranch<fork->n_branches);
    IndexBranch* bran=&match->fork->branches[mc->ibranch];
    const int ind_n_vars=fork->src->n_vars();
    const int com_n_vars=fork->com_n_vars;
    const int dst_n_vars=bran->dst_n_vars;


    int compat_varmap[com_n_vars];
    for(int ind_var=0;ind_var<ind_n_vars;++ind_var)compat_varmap[ind_var]=match->conind->indpat_varmap[ind_var];
    for(int com_var=ind_n_vars;com_var<com_n_vars;++com_var){
	int dst_var=fork->srcdst(mc->ibranch)[com_var];
	compat_varmap[com_var]=(dst_var<0?-1:mc->dstpat_varmap[dst_var]);
    };

    int comtmp_varmap[com_n_vars];
    int dsttmp_varmap[dst_n_vars];
    int pattmp_varmap[pat_n_vars()];


    int tmp_n_vars=MergeVarmaps(com_n_vars,fork->srcdst(mc->ibranch),compat_varmap,
				dst_n_vars,dst_n_vars,0,pat_n_vars(),
				comtmp_varmap,dsttmp_varmap,pattmp_varmap);


    int dstsrc_dups[dst_n_vars];
    int* dstsrc_vars[dst_n_vars];
    int dstsrc_data[dst_n_vars*com_n_vars];
    InvertVarmap(com_n_vars,dst_n_vars,fork->srcdst(mc->ibranch),dstsrc_dups,dstsrc_data,dstsrc_vars);

    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	const int eq_size=dstsrc_dups[dst_var];
	if(eq_size>1){
	    int pat_params[eq_size];
	    UpdateVarmap(eq_size,dstsrc_vars[dst_var],pat_params,com_n_vars,pat_n_vars(),compat_varmap,false);
	    cb(0,eq_size,pat_params);
	};
    };
    bran->dst->pattern->ListPredicates([&](Func* func,const int* dst_params){
	int pat_params[func->n_params()];
	for(int i=0;i<func->n_params();++i)pat_params[i]=mc->dstpat_varmap[dst_params[i]];
	cb(func,func->n_params(),pat_params);
	return false;
    });
}

void AggregatorNode::ListConseqLines(AggregatorMatch* match,int ibranch,std::function<void(Func*,int,const int*)> cb)
{
    IndexBranch* bran=&match->fork->branches[ibranch];
    const int ind_n_vars=match->fork->src->n_vars();
    const int com_n_vars=match->fork->com_n_vars;
    const int dst_n_vars=bran->dst_n_vars;

    int compat_varmap[com_n_vars];
    for(int i=0;i<ind_n_vars;++i)compat_varmap[i]=match->conind->indpat_varmap[i];
    for(int i=ind_n_vars;i<com_n_vars;++i)compat_varmap[i]=pat_n_vars()+(i-ind_n_vars);

    const int ext_pat_n_vars=pat_n_vars()+com_n_vars-ind_n_vars;

    int comcon_varmap[com_n_vars];
    int patcon_varmap[ext_pat_n_vars];
    int dstcon_varmap[dst_n_vars];

    int con_n_vars=MergeVarmaps(com_n_vars,compat_varmap,match->fork->srcdst(ibranch),
				ext_pat_n_vars,ext_pat_n_vars,dst_n_vars,dst_n_vars,
				comcon_varmap,patcon_varmap,dstcon_varmap);

    int conpat_dups[con_n_vars];
    int* conpat_vars[con_n_vars];
    int conpat_data[con_n_vars*ext_pat_n_vars];
    InvertVarmap(ext_pat_n_vars,con_n_vars,patcon_varmap,conpat_dups,conpat_data,conpat_vars);

    for(int con_var=0;con_var<con_n_vars;++con_var){
	assert(conpat_dups[con_var]>0);
	if(conpat_dups[con_var]>1)cb(0,conpat_dups[con_var],conpat_vars[con_var]);
    };

    if(bran->dst->pattern){
	ForAllCombinations(con_n_vars,conpat_dups,[&](const int* comb){
	    int dstpat[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstpat[i]=-1;
	    for(int com_var=0;com_var<com_n_vars;++com_var){
		int dst_var=match->fork->srcdst(ibranch)[com_var];
		if(dst_var<0)continue;
		assert(dst_var<dst_n_vars);
		int con_var=comcon_varmap[com_var];
		assert(con_var>=0&&con_var<con_n_vars);
		int pat_var=conpat_vars[con_var][comb[con_var]];
		assert(pat_var>=0&&pat_var<ext_pat_n_vars);
		assert(dstpat[dst_var]==-1||dstpat[dst_var]==pat_var);
		dstpat[dst_var]=pat_var;
	    };
	    for(int i=0;i<dst_n_vars;++i)assert(dstpat[i]>=0);
	    for(int itab=0;itab<bran->dst->pattern->n_tabs;++itab){
		Pattern2Table* dst_tab=&bran->dst->pattern->tabs[itab];
		const int n_params=dst_tab->n_cols;
		for(int irow=0;irow<dst_tab->n_rows;++irow){
		    int pat_params[n_params];
		    for(int col=0;col<n_params;++col){
			int dst_var=dst_tab->rows[irow*dst_tab->n_cols+col];
			assert(dst_var>=0&&dst_var<bran->dst_n_vars);
			int pat_var=dstpat[dst_var];
			assert(pat_var>=0&&pat_var<ext_pat_n_vars);
			pat_params[col]=pat_var;
		    };
		    cb(dst_tab->func,n_params,pat_params);
		};
	    };
	    return false;
	});
    };
}

void Aggregator::AddConseqs(AggregatorNode* node,AggregatorMatch* match,int ibranch)
{
    auto AddLineP=[&](Func* func,const int* pat_params){
	for(Item* item=match->colines.next;item!=&match->colines;item=item->next){
	    AggregatorLineMatch* lm=GetAggregateByMember(AggregatorLineMatch,from_match,item);
	    if(lm->line->cofunc->func!=func)continue;
	    bool same=true;
	    for(int iparam=0;iparam<lm->line->n_params()&&same;++iparam)same=(pat_params[iparam]==lm->line->pat_params[iparam]);
	    if(same){
		return;
	    };
	};
	AggregatorColine* coline=node->GetColine(func,pat_params);
	if(match->portable)coline->portable=true;
	if(match->n_branches()==1||!match->branches[ibranch].cases.Empty())coline->direct=true;
	AggregatorLineMatch* lm=(AggregatorLineMatch*)malloc(sizeof(AggregatorLineMatch));
	assert(lm);
	lm->type=AggregatorPaintable::LineMatch;
	lm->paint=0;
	lm->match=match;
	lm->line=coline;
	InitItem(&lm->from_match,&match->colines);
	InitItem(&lm->from_line,&coline->matches);
    };

    node->ListConseqLines(match,ibranch,[&](Func* func,int n_params,const int* params){
	if(!func){
	    for(int i=0;i<n_params;++i)for(int j=i+1;j<n_params;++j){
		int p2[2]={params[i],params[j]};
		assert(p2[0]<p2[1]);
		AddLineP(0,params);
	    };
	}else{
	    int line_params[n_params];
	    int newpat[n_params];
	    int n_new_vars=0;

	    for(int col=0;col<n_params;++col){
		int pat_var=params[col];
		assert(pat_var>=0&&pat_var<max_pattern_vars);
		if(pat_var>=node->pat_n_vars()){
		    int inew;
		    for(inew=0;inew<n_new_vars;++inew){
			if(newpat[inew]==pat_var)break;
		    };
		    if(inew==n_new_vars)newpat[n_new_vars++]=pat_var;
		    pat_var=node->pat_n_vars()+inew;
		};
		line_params[col]=pat_var;
	    };
	    AddLineP(func,line_params);
	};
    });
}



void Aggregator::LoadPaintConseqs()
{
//LOG("Aggregator::LoadPaintConseqs")ENDL
    paint_conseqs.Validate();
    if(!selected_node)return;
    paint_conseqs.need_calc_geometry=true;
    paint_conseqs.root.subs_boundary_color=AggregatorColor_fork_boundary;
    paint_conseqs.root.bg_color=AggregatorColor_bg;
    paint_conseqs.root.bg_sel_color=AggregatorColor_bg_sel;
    paint_conseqs.root.bg_tar_color=AggregatorColor_bg_sel;
//    paint_conseqs.root.subs_boundary_color=AggregatorColor_bg;


    auto F=[&](bool conseqs,bool incofact){
//LOG("F(conseqs=%d,incofact=%d) selected_coline=%p",conseqs,incofact,selected_node->selected_coline)ENDL
	for(Item* item=selected_node->coninds.next;item!=&selected_node->coninds;item=item->next){
	    AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,item);
	    if(!(conseqs&&conind->flag||incofact&&conind->inconsistent))continue;

	    PaintTreeNode* conind_pnode=paint_conseqs.root.CreateSub(0);
	    conind_pnode->subs_shift_lines=1;
	    conind_pnode->subs_boundary_color=AggregatorColor_bg;
	    conind_pnode->bg_color=AggregatorColor_bg;
	    conind_pnode->bg_sel_color=AggregatorColor_bg_sel;
	    conind_pnode->bg_tar_color=AggregatorColor_bg_sel;
	    conind_pnode->user_data=(AggregatorPaintable*)conind;
	    conind_pnode->selectable=true;
	    conind->paint=conind_pnode;

	    PaintTreeNode* base_pnode=conind_pnode->CreateSub(0);
	    base_pnode->subs_shift_lines=0;
	    base_pnode->subs_boundary_color=AggregatorColor_base;
	    base_pnode->bg_color=AggregatorColor_base;
	    base_pnode->bg_sel_color=AggregatorColor_bg_sel;
	    base_pnode->bg_tar_color=AggregatorColor_bg_sel;

	    if(!conind->index->pattern){
		PaintTreeNode* pnode=base_pnode->CreateSub(1);
		pnode->text_chars()[0]='/';
		pnode->text_colors()[0]=AggregatorColor_func;
		pnode->bg_color=AggregatorColor_base;
		pnode->bg_sel_color=AggregatorColor_bg_sel;
		pnode->bg_tar_color=AggregatorColor_bg_sel;
	    }else{
		for(int itab=0;itab<conind->index->pattern->n_tabs;++itab){
		    Pattern2Table* tab=&conind->index->pattern->tabs[itab];
		    for(int irow=0;irow<tab->n_rows;++irow){
			const int* ind_row=tab->rows+tab->n_cols*irow;
			int nam_params[tab->n_cols];
			int param_colors[tab->n_cols];
			for(int col=0;col<tab->n_cols;++col){
			    int ind_var=ind_row[col];
			    assert(ind_var>=0&&ind_var<conind->index->n_vars());
			    int pat_var=conind->indpat_varmap[ind_var];
			    int nam_var=selected_node->pat_vars[pat_var].nam_var;
			    nam_params[col]=nam_var;
			    param_colors[col]=AggregatorColor_var_free;
			    if(pat_var>=0){
				assert(pat_var<selected_node->pat_n_vars());
				param_colors[col]=selected_node->pat_vars[pat_var].upstage.color();
			    };
			};
			PaintTreeNode* pnode=AddLine(base_pnode,tab->func,tab->n_cols,nam_params,param_colors,AggregatorColor_func);
			pnode->bg_color=AggregatorColor_base;
			pnode->bg_sel_color=AggregatorColor_bg_sel;
			pnode->bg_tar_color=AggregatorColor_bg_sel;
		    };
		};
	    };

	    PaintTreeNode* matches_pnode=conind_pnode->CreateSub(0);
	    matches_pnode->subs_shift_lines=1;
	    matches_pnode->subs_boundary_color=AggregatorColor_fork_boundary;
	    matches_pnode->bg_color=AggregatorColor_bg;
	    matches_pnode->bg_sel_color=AggregatorColor_bg;
	    matches_pnode->bg_tar_color=AggregatorColor_bg;
	    matches_pnode->cycled_move=false;

	    for(Item* item=conind->matches.next;item!=&conind->matches;item=item->next){
		AggregatorMatch* match=GetAggregateByMember(AggregatorMatch,from_conind,item);
		if(!(conseqs&&match->flag||incofact&&match->inconsistent))continue;

		PaintTreeNode* match_pnode=matches_pnode->CreateSub(0);
		match_pnode->bg_color=AggregatorColor_bg;
		match_pnode->bg_sel_color=AggregatorColor_bg_sel;
		match_pnode->bg_tar_color=AggregatorColor_bg_sel;
		match_pnode->subs_shift_lines=1;
		match_pnode->subs_boundary_color=AggregatorColor_node_boundary;
		match_pnode->user_data=(AggregatorPaintable*)match;
		match_pnode->selectable=true;

		match->paint=match_pnode;

		bool has_applicable_ports=selected_node->CanApplyPort(conind->indpat_varmap,match->fork);

		for(int ibranch=0;ibranch<match->n_branches();++ibranch){
		    AggregatorMatch::Branch* amb=&match->branches[ibranch];

		    PaintTreeNode* bran_pnode=match_pnode->CreateSub(0);
		    bran_pnode->bg_color=AggregatorColor_bg;
		    bran_pnode->bg_sel_color=AggregatorColor_bg_sel;
		    bran_pnode->bg_tar_color=AggregatorColor_bg_sel;
		    bran_pnode->subs_boundary_color=(conseqs?AggregatorColor_bg:AggregatorColor_fork_boundary);
		    bran_pnode->selectable=!conseqs;

		    PaintTreeNode* tonode=bran_pnode;

		    bool toggled=false;

		    auto AddLine1P=[&](Func* func,int n_params,const int* pat_params){
			int param_colors[n_params];
			int nam_params[n_params];
			for(int i=0;i<n_params;++i){
			    param_colors[i]=AggregatorColor_var_free;
			    int pat_var=pat_params[i];
			    assert(pat_var>=0&&pat_var<max_pattern_vars);
			    int& nam_var=nam_params[i];
			    if(pat_var<selected_node->pat_n_vars()){
				nam_var=selected_node->pat_vars[pat_var].nam_var;
				assert(nam_var>=0&&nam_var<n_vars());
				param_colors[i]=selected_node->pat_vars[pat_var].upstage.color();
			    }else{
				nam_var=n_vars()+(pat_var-selected_node->pat_n_vars());
				assert(nam_var>=n_vars()&&nam_var<max_pattern_vars);
				while(nam_var>=namer.n_vars)namer.AddNumericVar();
			    };
			};
			int color_func=(has_applicable_ports?AggregatorColor_func_portable:AggregatorColor_func);
			PaintTreeNode* pnode=AddLine(tonode,func,n_params,nam_params,param_colors,color_func,toggled);
		    };

		    if(conseqs)selected_node->ListConseqLines(match,ibranch,AddLine1P);
		    else bran_pnode->subs_shift_lines=1;

		    if(incofact)for(Item* item=amb->cases.next;item!=&amb->cases;item=item->next){
			AggregatorMatchCase* mc=GetAggregateByMember(AggregatorMatchCase,from_match,item);
			toggled=(mc==selected_node->toggle_mc);

			PaintTreeNode* mc_pnode=bran_pnode->CreateSub(0);
			mc_pnode->bg_color=(toggled?AggregatorColor_bg_toggled:AggregatorColor_bg);
			mc_pnode->bg_sel_color=(toggled?AggregatorColor_bg_toggled_sel:AggregatorColor_bg_sel);
			mc_pnode->bg_tar_color=mc_pnode->bg_sel_color;
			mc_pnode->subs_boundary_color=AggregatorColor_node_boundary;
			mc_pnode->selectable=true;
			mc_pnode->user_data=mc;
			mc->paint=mc_pnode;
			tonode=mc_pnode;
			selected_node->ListCaseLines(match,mc,AddLine1P);
		    };
		};
		if(conseqs&&has_applicable_ports){
		    PaintTreeNode* ports_pnode=match_pnode->CreateSub(0);
		    ports_pnode->bg_color=AggregatorColor_bg;
		    ports_pnode->bg_sel_color=AggregatorColor_bg_sel;
		    ports_pnode->bg_tar_color=AggregatorColor_bg_sel;
		    ports_pnode->subs_shift_lines=1;
		    ports_pnode->subs_boundary_color=AggregatorColor_node_boundary;
		    ports_pnode->hiding=true;
		    for(Item* item=match->fork->ports.next;item!=&match->fork->ports;item=item->next){
			IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
			if(!selected_node->CanApplyPort(conind->indpat_varmap,port))continue;
			PaintTreeNode* pnode=ports_pnode->CreateSub(5+strlen(port->name));
			memcpy(pnode->text_chars(),"port ",5);
			memcpy(pnode->text_chars()+5,port->name,strlen(port->name));
			memset(pnode->text_colors(),AggregatorColor_fork_func,5);
			memset(pnode->text_colors()+5,AggregatorColor_func_portable,strlen(port->name));
			pnode->bg_color=AggregatorColor_bg;
			pnode->bg_sel_color=AggregatorColor_bg_sel;
			pnode->bg_tar_color=AggregatorColor_bg_sel;
			pnode->selectable=true;
		    };
		};
	    };
	};
	paint_conseqs.Validate();
    };
    if(selected_line>=0){
	int iline=selected_line;
	if(selected_node->inconsistent||selected_node->matches_inconsistent){
	    if(iline--==0){
		if(!selected_node->inconsistent)F(false,true);
		return;
	    };
	};
    };
    if(!selected_node->selected_coline){
	paint_conseqs.root.subs_shift_lines=1;
	for(Item* item=selected_node->cofuncs.next;item!=&selected_node->cofuncs;item=item->next){
	    AggregatorCofunc* cofunc=GetAggregateByMember(AggregatorCofunc,from_node,item);
	    PaintTreeNode* fnode=paint_conseqs.root.CreateSub(0);
	    fnode->bg_color=AggregatorColor_bg;
	    fnode->bg_sel_color=AggregatorColor_bg_sel;
	    fnode->bg_tar_color=AggregatorColor_bg_sel;
	    fnode->subs_boundary_color=AggregatorColor_node_boundary;
	    fnode->subs_shift_lines=1;
	    fnode->cycled_move=false;
	    fnode->selectable=true;

	    cofunc->paint=fnode;
	    fnode->user_data=(AggregatorPaintable*)cofunc;
	    for(int step=0;step<2;++step)for(Item* item=cofunc->lines.next;item!=&cofunc->lines;item=item->next){
		AggregatorColine* coline=GetAggregateByMember(AggregatorColine,from_cofunc,item);
		if(coline->direct!=(step==0))continue;
		int nam_params[coline->n_params()];
		int param_colors[coline->n_params()];
		for(int i=0;i<coline->n_params();++i){
		    param_colors[i]=AggregatorColor_var_free;
		    int pat_var=coline->pat_params[i];
		    assert(pat_var>=0&&pat_var<max_pattern_vars);
		    int& nam_var=nam_params[i];
		    if(pat_var<selected_node->pat_n_vars()){
			nam_var=selected_node->pat_vars[pat_var].nam_var;
			assert(nam_var>=0&&nam_var<n_vars());
			param_colors[i]=selected_node->pat_vars[pat_var].upstage.color();
		    }else{
			nam_var=n_vars()+(pat_var-selected_node->pat_n_vars());
			assert(nam_var<max_pattern_vars);
			while(nam_var>=namer.n_vars)namer.AddNumericVar();
		    };

		};
		int color_func=(coline->direct?(coline->portable?AggregatorColor_func_portable:AggregatorColor_func)
					      :AggregatorColor_func_branched);
		PaintTreeNode* lnode=AddLine(fnode,coline->cofunc->func,coline->n_params(),nam_params,param_colors,color_func);
		coline->paint=lnode;
		lnode->user_data=(AggregatorPaintable*)coline;
		lnode->selectable=true;
	    };
	};
    }else{
	paint_conseqs.root.subs_shift_lines=1;

	for(Item* item=selected_node->coninds.next;item!=&selected_node->coninds;item=item->next){
	    AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,item);
	    conind->flag=false;
	};
	for(Item* item=selected_node->selected_coline->matches.next;item!=&selected_node->selected_coline->matches;item=item->next){
	    AggregatorLineMatch* lm=GetAggregateByMember(AggregatorLineMatch,from_line,item);
	    AggregatorConind* conind=lm->match->conind;
	    if(!conind->flag){
		conind->flag=true;
		for(Item* item=conind->matches.next;item!=&conind->matches;item=item->next){
		    AggregatorMatch* match=GetAggregateByMember(AggregatorMatch,from_conind,item);
		    match->flag=false;
		};
	    };
	    lm->match->flag=true;
	};
	F(true,false);
    };
    paint_conseqs.Validate();
}

void Aggregator::ClearPaintConseqs()
{
    paint_conseqs.Clear([&](void* user_data){
	AggregatorPaintable* ap=(AggregatorPaintable*)user_data;
	if(ap){
	    ap->paint=0;
	};
    });
}

void Aggregator::UpdateConseqs()
{
    ClearPaintConseqs();
    LoadPaintConseqs();
}

bool Aggregator::EnterConseqs()
{
    if(selected_node&&selected_node->selected_coline){
	PaintTreeNode* pnode=paint_conseqs.selected();
	if(!pnode){
	    AggregatorColine* coline=selected_node->selected_coline;
	    selected_node->selected_coline=0;
	    UpdateConseqs();
	    assert(coline->paint);
	    paint_conseqs.UpdateSelTar(coline->paint);
	    return true;
	}else{
	    AggregatorPaintable* ap=(AggregatorPaintable*)pnode->user_data;
	    int iport=-1;
	    if(!ap&&pnode->parent){
		for(Item* item=pnode->parent->subs.next;item!=&pnode->parent->subs;item=item->next){
		    ++iport;
		    if(item==&pnode->from_parent)break;
		};
		assert(pnode->parent->parent);
		ap=(AggregatorPaintable*)pnode->parent->parent->user_data;
	    };
	    assert(ap&&ap->type==AggregatorPaintable::Match);
	    AggregatorMatch* match=(AggregatorMatch*)ap;

	    IndexPort* port=0;
	    for(Item* item=match->fork->ports.next;item!=&match->fork->ports&&iport>=0;item=item->next){
		if(iport--==0)port=GetAggregateByMember(IndexPort,from_owner,item);
	    };

	    Apply(selected_node,match,port);
	    return true;
	};
    }else if(paint_conseqs.selected()){

	bool inco=false;

	if(selected_node&&selected_line>=0){
	    int iline=selected_line;
	    if(selected_node->inconsistent||selected_node->matches_inconsistent){
		if(iline--==0){
		    if(selected_node->inconsistent)return false;
		    inco=true;
		};
	    };
	};

	if(inco){
	    AggregatorPaintable* ap=(AggregatorPaintable*)paint_conseqs.selected()->user_data;
	    if(ap&&ap->type==AggregatorPaintable::MatchCase){
		AggregatorMatchCase* &toggle_mc=selected_node->toggle_mc;
		AggregatorMatchCase* mc=(AggregatorMatchCase*)ap;
		if(toggle_mc==mc){
		    toggle_mc=0;
		    UpdateConseqs();
		    assert(mc->paint);
		    paint_conseqs.UpdateSelTar(mc->paint);
		    return true;
		}else if(!toggle_mc||toggle_mc->match!=mc->match||toggle_mc->ibranch==mc->ibranch){
		    toggle_mc=mc;
		    UpdateConseqs();
		    assert(mc->paint);
		    paint_conseqs.UpdateSelTar(mc->paint);
		    return true;
		}else{
		    ApplyInconsistency(selected_node,toggle_mc,mc);
		    return true;
		};
	    };
	}else if(selected_node){
	    AggregatorPaintable* ap=(AggregatorPaintable*)paint_conseqs.selected()->user_data;
	    if(ap&&ap->type==AggregatorPaintable::Coline){
		selected_node->selected_coline=(AggregatorColine*)ap;
		UpdateConseqs();
		return true;
	    };
	};
    };
    return false;
}

void Aggregator::ValidateMatches(AggregatorNode* node)
{
    for(Item* item=node->coninds.next;item!=&node->coninds;item=item->next){
	AggregatorConind* conind=GetAggregateByMember(AggregatorConind,from_node,item);
	for(Item* item=conind->matches.next;item!=&conind->matches;item=item->next){
	    AggregatorMatch* match=GetAggregateByMember(AggregatorMatch,from_conind,item);
	    assert(match->conind==conind);
	    assert(match->fork->src==conind->index);
	    for(int ibranch=0;ibranch<match->fork->n_branches;++ibranch){
		AggregatorMatch::Branch* amb=&match->branches[ibranch];
		for(Item* item=amb->cases.next;item!=&amb->cases;item=item->next){
		    AggregatorMatchCase* mc=GetAggregateByMember(AggregatorMatchCase,from_match,item);
		    assert(mc->match==match&&mc->ibranch==ibranch);
		};
	    };
	    for(Item* item=match->colines.next;item!=&match->colines;item=item->next){
		AggregatorLineMatch* lm=GetAggregateByMember(AggregatorLineMatch,from_match,item);
		assert(lm->match==match);
	    };
	};
    };
}

