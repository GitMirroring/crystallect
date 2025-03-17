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

SDL_Color Aggregator_colors[AggregatorColorCount]={
	{224,224,224,0},//AggregatorColor_base=0,
	{255,255,255,0},//AggregatorColor_bg=1,
	{224,224,255,0},//AggregatorColor_bg_sel=2,
	{224,224,224,0},//AggregatorColor_bg_toggled,
	{192,192,224,0},//AggregatorColor_bg_toggled_sel,
	{224,255,224,0},//AggregatorColor_bg_targetable,
	{255,224,224,0},//AggregatorColor_bg_nontargetable,
	{224,255,255,0},//AggregatorColor_bg_flagged,
	{192,192,192,0},//AggregatorColor_fork_boundary,
	{224,224,224,0},//AggregatorColor_node_boundary,
	{96,96,96,0},//AggregatorColor_fork_func,
	{96,164,96,0},//AggregatorColor_fork_var,
	{0,0,0,0},//AggregatorColor_func,
	{96,96,192,0},//AggregatorColor_func_nonportable,
	{0,96,0,0},//AggregatorColor_func_portable,
	{0,0,255,0},//AggregatorColor_func_branched,
	{255,0,0,0},//AggregatorColor_func_never,
	{128,128,0,0},//AggregatorColor_goal,
	{192,64,0,0},//AggregatorColor_goal_never,
	{0,128,0,0},//AggregatorColor_var_defined,
	{64,0,128,0},//AggregatorColor_var_free,
//	{128,255,128,0},//AggregatorColor_var_defunct,
//	{192,128,255,0},//AggregatorColor_var_deleted,
	{128,192,128,0},//AggregatorColor_var_defunct,
	{160,128,192,0},//AggregatorColor_var_deleted,
	{255,0,0,0},//AggregatorColor_var_error,
	{128,128,128,0},//AggregatorColor_var_unassigned,
};


PaintTreeNode* Aggregator::AddLine(PaintTreeNode* pnode,const char* prefix,int color_prefix,const char* func_name,int color_func,
				   int func_argc,int n_params,const int* nam_params,const int* param_colors,bool toggled)
{
    char text[256];
    uint8_t colors[256];
    char* p_text=text;
    const char* end_text=text+sizeof(text);
    uint8_t* p_colors=colors;
    char* p=p_text;

    if(prefix){
	if(!PrintString(p_text,end_text,prefix))assert(0);
	while(p<p_text){
	    ++p;
	    *(p_colors++)=color_prefix;
	};
    };

    if(func_name){
	if(!PrintString(p_text,end_text,func_name))assert(0);
	if(!PrintChar(p_text,end_text,'('))assert(0);
	while(p<p_text){
	    ++p;
	    *(p_colors++)=color_func;
	};
    };

    for(int iparam=0;iparam<n_params;++iparam){
	if(iparam>0||func_name&&func_argc==0){
	    if(!PrintString(p_text,end_text,func_name?(iparam<func_argc?",":")="):"="))assert(0);
	    while(p<p_text){
		++p;
		*(p_colors++)=color_func;
	    };
	};
	int nam_var=nam_params[iparam];
	assert(nam_var>=0&&nam_var<namer.n_vars);
	if(!PrintString(p_text,end_text,namer.vars[nam_var].var->name))assert(0);
	while(p<p_text){
	    ++p;
	    *(p_colors++)=param_colors[iparam];
	};
    };
    if(func_name&&func_argc==n_params){
	if(!PrintString(p_text,end_text,")"))assert(0);
	while(p<p_text){
	    ++p;
	    *(p_colors++)=color_func;
	};
    };

    PaintTreeNode* cnode=pnode->CreateSub(p_text-text);
    memcpy(cnode->text_chars(),text,p_text-text);
    memcpy(cnode->text_colors(),colors,p_text-text);
    cnode->bg_color=(toggled?AggregatorColor_bg_toggled:AggregatorColor_bg);
    cnode->bg_sel_color=(toggled?AggregatorColor_bg_toggled_sel:AggregatorColor_bg_sel);
    cnode->bg_tar_color=AggregatorColor_bg_nontargetable;
    return cnode;
}


PaintTreeNode* Aggregator::AddLine(PaintTreeNode* pnode,Func* func,int n_params,const int* nam_params,const int* param_colors,int color_func,bool toggled)
{
    return AddLine(pnode,0,0,func?func->name:0,color_func,func?func->argc:0,n_params,nam_params,param_colors,toggled);
}


void Aggregator::InitPaintTree(PaintTreeNode* parent_pnode,AggregatorNode* anode)
{
    assert(!anode->paint);

    anode->paint=parent_pnode->CreateSub(0);
    anode->paint->bg_color=(anode->flag?AggregatorColor_bg_flagged:AggregatorColor_bg);
    anode->paint->bg_sel_color=AggregatorColor_bg_sel;
    anode->paint->bg_tar_color=(IsTargetable(anode)?AggregatorColor_bg_targetable:AggregatorColor_bg_nontargetable);
    anode->paint->subs_boundary_color=AggregatorColor_node_boundary;
    anode->paint->subs_shift_lines=1;
    anode->paint->user_data=anode;
    anode->paint->selectable=true;

    int iline=-1;

    const int color_func=(anode->inconsistent?AggregatorColor_func_never:
					      (anode->port?AggregatorColor_func:AggregatorColor_func_nonportable));
//				(anode->port()&&!anode->port()->abstract?AggregatorColor_func:AggregatorColor_func_nonportable));

    if(anode->inconsistent||anode->matches_inconsistent){
	++iline;
	const char* text=(anode->inconsistent?"inconsistency (-)":"inconsistency (+)");
	int len=strlen(text);
	PaintTreeNode* inode=anode->paint->CreateSub(len);
	memcpy(inode->text_chars(),text,len);
	memset(inode->text_colors(),AggregatorColor_func_never,len);
	inode->bg_color=AggregatorColor_bg;
	inode->bg_sel_color=AggregatorColor_bg_sel;
	inode->bg_tar_color=AggregatorColor_bg_nontargetable;
	inode->selectable=!anode->inconsistent;
	if(selected_node==anode&&!selected_fork&&iline==selected_line){
	    paint.UpdateSelTar(inode);
	};
    };
    if(anode->ret_value!=-1&&!(anode->parent&&anode->parent->ret_value==anode->ret_value)){
	char text[256];
	if(anode->ret_value>=0){
	    snprintf(text,sizeof(text),"return %d",anode->ret_value);
	}else{
	    strcpy(text,"return mixed");
	};
	int len=strlen(text);
	PaintTreeNode* rnode=anode->paint->CreateSub(len);
	memcpy(rnode->text_chars(),text,len);
	memset(rnode->text_colors(),anode->ret_value>=0?AggregatorColor_fork_func:AggregatorColor_func_never,len);
	rnode->bg_color=AggregatorColor_bg;
	rnode->bg_sel_color=AggregatorColor_bg;
	rnode->bg_tar_color=AggregatorColor_bg;
	rnode->selectable=false;
    };


    ListEquations(anode,[&](int n_params,const int* nam_params){
	int param_colors[n_params];

	for(int i=0;i<n_params;++i){
	    param_colors[i]=AggregatorColor_var_free;
	    assert(nam_params[i]>=0);
	    if(nam_params[i]<n_vars()){
		int pat_var=anode->nampat_varmap[nam_params[i]];
		if(pat_var>=0){
		    assert(pat_var<anode->pat_n_vars());
		    param_colors[i]=anode->pat_vars[pat_var].upstage.color();
		};
	    };
	};

	++iline;
	PaintTreeNode* line_node=AddLine(anode->paint,0,n_params,nam_params,param_colors,color_func,iline==anode->selected_line);
	line_node->selectable=true;
	if(selected_node==anode&&!selected_fork&&iline==selected_line){
	    paint.UpdateSelTar(line_node);
	};
	return false;
    });
    ListPredicates(anode,[&](int fact_itab,int fact_irow){
	assert(fact_itab>=0&&anode->pat&&fact_itab<anode->pat->n_tabs);
	Pattern2Table* fact_tab=&anode->pat->tabs[fact_itab];
	assert(fact_irow>=0&&fact_irow<fact_tab->n_rows);
	const int n_cols=fact_tab->n_cols;

	int nam_params[n_cols];
	int param_colors[n_cols];

	for(int i=0;i<n_cols;++i){
	    int pat_var=fact_tab->rows[fact_irow*n_cols+i];
	    assert(pat_var>=0&&pat_var<anode->pat_n_vars());
	    nam_params[i]=anode->pat_vars[pat_var].nam_var;
	    assert(nam_params[i]>=0&&nam_params[i]<n_vars());
	    param_colors[i]=anode->pat_vars[pat_var].upstage.color();
	};

	++iline;
	PaintTreeNode* line_node=AddLine(anode->paint,fact_tab->func,n_cols,nam_params,param_colors,
					 color_func,iline==anode->selected_line);
	line_node->selectable=true;
	if(selected_node==anode&&!selected_fork&&iline==selected_line){
	    paint.UpdateSelTar(line_node);
	};
	return false;
    });

    PaintTreeNode* input_pnode=anode->paint->CreateSub(0);
    input_pnode->input=true;
    input_pnode->bg_color=AggregatorColor_bg;
    input_pnode->bg_sel_color=AggregatorColor_bg;
    input_pnode->bg_tar_color=AggregatorColor_bg;
    input_pnode->subs_boundary_color=AggregatorColor_bg;
    input_pnode->selectable=true;
    input_pnode->hiding=true;

    if(selected_node==anode&&!selected_fork&&selected_line<0){
	if(input){
	    paint.UpdateSelTar(input_pnode);
	}else{
	    paint.UpdateSelTar(anode->paint);
	};
    };

	for(Item* item=anode->antis.next;item!=&anode->antis;item=item->next){
	    AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	    anti->paint=anode->paint->CreateSub(4);
	    memcpy(anti->paint->text_chars(),"anti",4);
	    memset(anti->paint->text_colors(),AggregatorColor_fork_func,4);
	    anti->paint->bg_color=AggregatorColor_bg;
	    anti->paint->bg_sel_color=AggregatorColor_bg_sel;
	    anti->paint->bg_tar_color=AggregatorColor_bg_nontargetable;
	    anti->paint->subs_boundary_color=AggregatorColor_node_boundary;
	    anti->paint->subs_shift_lines=1;
	    anti->paint->user_data=anti;
	    anti->paint->selectable=true;
	    int dstpat_dups[anti->dst_n_vars];
	    int dstpat_data[anti->dst_n_vars*anode->pat_n_vars()];
	    int* dstpat_vars[anti->dst_n_vars];
	    InvertVarmap(anode->pat_n_vars(),anti->dst_n_vars,anti->patdst_varmap,dstpat_dups,dstpat_data,dstpat_vars);
	    for(int dst_var=0;dst_var<anti->dst_n_vars;++dst_var){
		int eq_size=dstpat_dups[dst_var];
		if(eq_size>1){
		    int nam_params[eq_size];
		    int param_colors[eq_size];
		    for(int i=0;i<eq_size;++i){
			int pat_var=dstpat_vars[dst_var][i];
			assert(pat_var>=0&&pat_var<anode->pat_n_vars());
			param_colors[i]=anode->pat_vars[pat_var].upstage.color();
			nam_params[i]=anode->pat_vars[pat_var].nam_var;
		    };
		    PaintTreeNode* line_node=AddLine(anti->paint,0,eq_size,nam_params,param_colors,color_func,false);
		};
	    };
	    anti->dst->ListPredicates([&](Func* func,const int* dst_params){
		const int n_params=func->n_params();
		int nam_params[n_params];
		int param_colors[n_params];
		for(int i=0;i<n_params;++i){
		    int dst_var=dst_params[i];
		    assert(dst_var>=0&&dst_var<anti->dst_n_vars);
		    int nam_var=anti->dstnam_varmap[dst_var];
		    assert(nam_var>=0&&nam_var<n_vars());
		    int pat_var=anode->nampat_varmap[nam_var];

		    param_colors[i]=(pat_var>=0&&pat_var<anode->pat_n_vars()?anode->pat_vars[pat_var].upstage.color()
										:AggregatorColor_var_unassigned);

		    nam_params[i]=nam_var;
		};
		PaintTreeNode* line_node=AddLine(anti->paint,func,n_params,nam_params,param_colors,color_func,false);
		return false;
	    });
	};

    for(Item* item=anode->forks.next;item!=&anode->forks;item=item->next){
	AggregatorFork* af=GetAggregateByMember(AggregatorFork,from_parent,item);
	assert(!af->paint);
	char text[256];
	char* p_text=text;
	const char* end_text=text+sizeof(text);

	if(!PrintString(p_text,end_text,"fork "))assert(0);
	if(!Print_int32_Base10(p_text,end_text,af->id))assert(0);
	bool comma=false;
	for(Item* item=af->branches.next;item!=&af->branches;item=item->next){
	    AggregatorNode* node=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    if(!PrintString(p_text,end_text,comma?",":"("))assert(0);
	    comma=true;
	    if(!Print_int32_Base10(p_text,end_text,node->id))assert(0);
	};
	if(!PrintString(p_text,end_text,")"))assert(0);

	af->paint=anode->paint->CreateSub(p_text-text);
	memcpy(af->paint->text_chars(),text,p_text-text);
	memset(af->paint->text_colors(),AggregatorColor_fork_func,p_text-text);

	af->paint->bg_color=(af->flag?AggregatorColor_bg_flagged:AggregatorColor_bg);
	af->paint->bg_sel_color=AggregatorColor_bg_sel;
	af->paint->bg_tar_color=(IsTargetable(af)?AggregatorColor_bg_targetable:AggregatorColor_bg_nontargetable);
	af->paint->subs_boundary_color=AggregatorColor_fork_boundary;
	af->paint->subs_shift_lines=1;
	af->paint->user_data=af;
	af->paint->selectable=true;
	if(selected_node==anode&&selected_fork==af){
	    paint.UpdateSelTar(af->paint);
	};

	for(Item* item=af->branches.next;item!=&af->branches;item=item->next){
	    AggregatorNode* bran=GetAggregateByMember(AggregatorNode,from_parent_fork,item);
	    InitPaintTree(af->paint,bran);
	};

    };
}

void Aggregator::FreePaintTree()
{
    ClearPaintConseqs();
//    if(paint.root.subs.Empty())return;
//    paint.UpdateSelTar(0);

    paint.Clear([&](void* user_data){
	AggregatorPaintable* ap=(AggregatorPaintable*)user_data;
	assert(ap);
	ap->paint=0;
    });
}


void Aggregator::InitPaintTree()
{
//LOG("Aggregator::InitPaintTree()")ENDL
    if(src){
	int color_func=(src->inconsistent?AggregatorColor_func_never:AggregatorColor_func);
	PaintTreeNode* bnode=paint.root.CreateSub(0);
	bnode->bg_color=AggregatorColor_base;
	bnode->bg_sel_color=AggregatorColor_base;
	bnode->bg_tar_color=AggregatorColor_base;
	bnode->subs_boundary_color=AggregatorColor_base;
	assert(history);
	if(history->port&&ret_com_n_vars==history->port->owner->com_n_vars){
	    int nam_params[ret_com_n_vars];
	    int param_colors[ret_com_n_vars];
	    int n_params=0;
	    for(int com_var=0;com_var<ret_com_n_vars;++com_var){
		if(history->port->uses_var(com_var)){
		    int nam_var=ret_comnam_varmap[com_var];
		    assert(nam_var>=0&&nam_var<n_vars());
		    nam_params[n_params]=nam_var;
		    int pat_var=src->nampat_varmap[nam_var];
		    if(pat_var<0){
			param_colors[n_params]=AggregatorColor_var_unassigned;
		    }else{
			assert(pat_var<src->pat_n_vars());
			param_colors[n_params]=src->pat_vars[pat_var].upstage.color();
		    };
		    ++n_params;
		};
	    };

	    PaintTreeNode* line_node=AddLine(bnode,"port ",AggregatorColor_fork_func,history->port->name,color_func,
					     n_params,n_params,nam_params,param_colors);
	    line_node->bg_color=AggregatorColor_base;
	    line_node->bg_sel_color=AggregatorColor_base;
	    line_node->bg_tar_color=AggregatorColor_base;
	};
	if(src->pat)for(int itab=0;itab<src->pat->n_tabs;++itab){
	    Pattern2Table* tab=&src->pat->tabs[itab];
	    for(int irow=0;irow<tab->n_rows;++irow){
		int nam_params[tab->n_cols];
		int param_colors[tab->n_cols];
		for(int col=0;col<tab->n_cols;++col){
		    int pat_var=tab->rows[irow*tab->n_cols+col];
		    nam_params[col]=src->pat_vars[pat_var].nam_var;
		    param_colors[col]=src->pat_vars[pat_var].upstage.color();
		};
		PaintTreeNode* line_node=AddLine(bnode,tab->func,tab->n_cols,nam_params,param_colors,color_func);
		line_node->bg_color=AggregatorColor_base;
		line_node->bg_sel_color=AggregatorColor_base;
		line_node->bg_tar_color=AggregatorColor_base;
	    };
	};
    };
    PaintTreeNode* input_pnode=paint.root.CreateSub(0);
    input_pnode->input=true;
    input_pnode->bg_color=AggregatorColor_bg;
    input_pnode->bg_sel_color=AggregatorColor_bg;
    input_pnode->bg_tar_color=AggregatorColor_bg;
    input_pnode->selectable=true;

    if(input&&!selected_node){
	paint.UpdateSelTar(input_pnode);
    };

    if(dst){
	InitPaintTree(&paint.root,dst);
    };
    LoadPaintConseqs();
    paint.Validate();
}

bool Aggregator::UpdateTargetability(PaintTreeNode* pnode)
{
    if(!pnode)pnode=&paint.root;
    bool updated=false;
    uint8_t tar_color=(IsTargetable((AggregatorPaintable*)pnode->user_data)?AggregatorColor_bg_targetable:AggregatorColor_bg_nontargetable);
    if(tar_color!=pnode->bg_tar_color){
	pnode->bg_tar_color=tar_color;
	updated=true;
    };
    for(Item* item=pnode->subs.next;item!=&pnode->subs;item=item->next){
	PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,item);
	if(UpdateTargetability(sub))updated=true;
    };
    return updated;
}
