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
#include "axiom-editor.h"
#include "input.h"
#include "names.h"
#include "parsing.h"
#include "utils.h"

Step2Link* Step2Link::Create(IndexFork* fork,int ibranch,bool backward)
{
    Step2Link* bl=(Step2Link*)malloc(sizeof(Step2Link));
    assert(bl);
    bl->fork=AddRef(fork);
    bl->ibranch=ibranch;
    bl->backward=backward;
    bl->port=0;
    return bl;
}

Step2Link* Step2Link::Create(IndexPort* port,bool backward)
{
    Step2Link* bl=(Step2Link*)malloc(sizeof(Step2Link));
    assert(bl);
    bl->port=port;
    bl->fork=AddRef(port->owner);
    bl->ibranch=-1;
    bl->backward=backward;
    return bl;
}

void Step2Link::Delete()
{
    if(!this)return;
    Release(fork);
    free(this);
}


namespace{
    enum{
	color_base,
	color_bg,
	color_bg_sel,
	color_boundary,
	color_branched,
	color_fork_func,
	color_fork_var,
	color_func,
	color_func_portable,
	color_oldvar,
	color_newvar,
	colorCount
    };

    static SDL_Color colors[colorCount]={
	{224,224,224,0},//color_base
	{255,255,255,0},//color_bg
	{224,224,255,0},//color_bg_sel
	{224,224,224,0},//color_boundary
	{0,0,255,0},//color_branched
	{96,96,96,0},//color_fork_func
	{96,164,96,0},//color_fork_var
	{0,0,0,0},//color_func
	{0,64,0,0},//color_func_never
	{0,128,0,0},//color_oldvar
	{64,0,128,0},//color_newvar
    };
}

void AxiomEditor::Init()
{
    base=&main_base;
    index=0;//AddRef(base->root);
    selected_named=0;
    step=0;
    paint.Init();
    paint.n_colors=colorCount;
    paint.colors=colors;
    SetStep0(0,false);
}

void AxiomEditor::Free()
{
    FreePaintTree();
    Release(index);
}


bool AxiomEditor::input()
{
    return paint.selected()&&paint.targeted()==paint.selected()&&paint.selected()->input;
}


bool AxiomEditor::EnterPort(IndexFork* fork,const char* text)
{
    const char* p=text;
    const char* end=text+strlen(text);
    ParseSpace(p,end);
    if(!ParseString(p,end,"port"))return false;
    if(!ParseSpace(p,end))return false;
    const char* p_name=p;
    if(!ParseName(p,end))return false;
    const char* end_name=p;
    ParseSpace(p,end);

    if(p!=end)return false;
    if(base->FindPort(p_name,end_name))return false;
    IndexPort* port=CreatePort(fork,p_name,end_name);
    if(!port)return false;
    SetStep2(fork->src,fork,port,-1,false,false);
    return true;
}

bool AxiomEditor::EnterUndefs(IndexFork* fork,int ibranch,const char* text)
{
    const char* p=text;
    const char* end=text+strlen(text);
    ParseSpace(p,end);
    if(!ParseString(p,end,"undefs"))return false;

    if(!ParseSpace(p,end))return false;
    const char* p_name=p;
    if(!ParseName(p,end))return false;
    const char* end_name=p;

    int del_defined=0;
    int del_defunct=0;
    int abstracts=0;

    ParseSpace(p,end);
    if(!ParseChar(p,end,'{'))return false;
    bool comma=false;
    while(true){
	ParseSpace(p,end);
	const char* p1=p;
	if(comma){
	    if(!ParseChar(p1,end,','))break;
	    ParseSpace(p1,end);
	};
	comma=true;
	bool abstract=false;
	bool defunct=false;
	if(ParseChar(p1,end,'&'))defunct=true;
	else if(ParseChar(p1,end,'?'))abstract=true;
	ParseSpace(p1,end);
	uint32_t id;
	if(!Parse_uint32_Base10(p1,end,&id))break;
	if(id>=fork->com_n_vars)return false;
	if(!abstract&&id>=fork->src->n_vars())return false;
	(abstract?abstracts:(defunct?del_defunct:del_defined))|=(1<<id);
	p=p1;
    };

    if(abstracts&(del_defined|del_defunct))return false;

    if(!ParseChar(p,end,'}'))return false;
    ParseSpace(p,end);

    if(p!=end)return false;

    IndexPort* port=base->FindPort(p_name,end_name);
    if(!port||port->owner!=fork)return false;



    //... todo: check if it disrupts existing proofs
    port->del_defined_varsets[ibranch]=del_defined|del_defunct;
    port->del_defunct_varsets()[ibranch]=del_defunct;
    port->abstract_varsets()[ibranch]=abstracts;

    SetStep2(fork->src,fork,0,ibranch,false,false);
    return true;
}

bool AxiomEditor::EnterDefdeps(const char* text)
{
    const char* p=text;
    const char* end=text+strlen(text);
    if(!ParseString(p,end,"defdeps")||!ParseSpace(p,end))return false;
    Func* func;
    int params[max_func_params];
    if(!ParsePredicate(p,end,func,params,[&](const char* &p,const char* end){
	if(ParseString(p,end,"const"))return 0;
	else if(ParseString(p,end,"in"))return 1;
	else if(ParseString(p,end,"out"))return 2;
	else return -1;
    }))return false;
    ParseSpace(p,end);
    if(p!=end)return false;
    AddFuncDefdep(func,params);

    SetStep0(func,false);

    return true;
}

bool AxiomEditor::EnterRename(const char* text)
{
    const char* p=text;
    const char* end=text+strlen(text);
    if(!ParseString(p,end,"rename")||!ParseSpace(p,end))return false;
    if(ParseString(p,end,"port")){
	if(!ParseSpace(p,end))return false;
	const char* p0=p;
	if(!ParseName(p,end))return false;
	const char* end0=p;
	ParseSpace(p,end);
	if(!ParseChar(p,end,'='))return false;
	ParseSpace(p,end);
	const char* p1=p;
	if(!ParseName(p,end))return false;
	const char* end1=p;
	ParseSpace(p,end);
	if(p!=end)return false;
	IndexPort* port=base->FindPort(p0,end0);
	if(!port||!port->Rename(p1,end1))return false;
	SetStep2(port->owner->src,port->owner,port,-1,false,false);
	return true;
    }else if(ParseString(p,end,"func")){
	if(!ParseSpace(p,end))return false;
	//...
	assert(!"Not implemented yet");
	return false;
    };
    return false;
}


bool AxiomEditor::Enter(const char* text)
{
    LOG("\n*************************\n\nEnter: %s\n",text);

    assert(paint.selected()&&paint.selected()->input);

    const char* p=text;
    const char* end=text+strlen(text);

    if(EnterRename(text))return true;
    if(step<2){
	if(EnterDefdeps(text))return true;

	Index2* next_index;
	ParseSpace(p,end);
	if(ParseChar(p,end,'/')){
	    ParseSpace(p,end);
	    if(p!=end)return false;
	    next_index=AddRef(base->root);
	}else{
/*
	    const char* p1=p;
	    if(step==1&&selected_named&&ParseString(p1,end,"rename")&&ParseSpace(p1,end)){
		const char* p_new_name=p1;
		uint32_t id;
		if(ParseName(p1,end)||Parse_uint32_Base10(p1,end,&id)){
		    const char* end_new_name=p1;
		    ParseSpace(p1,end);
		    if(p1==end){
			bool exist=false;
			if(selected_named->type==NamedObject::Func){
//			    RenameFunc((Func*)selected_named,p_new_name,end_new_name);
			    assert(!"Not implemented yet");
			    //will affect patterns due to table ordering
			}else{
			    assert(!"Not implemented yet");
			};
		    };
		};
	    };
*/

	    Pattern2* pattern;
//	    Pattern2Link* patind=0;

	    int com_n_vars=0;
	    int dst_n_vars;
	    int comdst_varmap[max_pattern_vars];

	    if(!ParseLink(p,end,0,dst_n_vars,comdst_varmap,pattern,[&](const char* &p,const char* end){
		uint32_t id;
		const char* p1=p;
		if(!Parse_uint32(p1,end,&id)||id>=max_pattern_vars)return -1;
		p=p1;
		return (int)id;
	    })){
		LOG("Parse failed")ENDL
		return false;
	    };

//	    if(!ParseLink2(p,end,0,0,pattern))return false;
	    ParseSpace(p,end);
	    if(p!=end){
		Release(pattern);
		return false;
	    };
	    int dstind_varmap[dst_n_vars];
//	    next_index=base->GetIndex(pattern,patind);
	    next_index=base->GetIndex(pattern,dstind_varmap);
//	    Release(patind);
	    Release(pattern);
	};
	assert(next_index);
	SetStep2(next_index,0,0,-1,false,false);
	Release(next_index);
	return true;
    };
    assert(step==2);
    assert(index);

    PaintTreeNode* pnode=paint.selected()->parent;
    assert(pnode);
    if(!pnode->user_data)pnode=pnode->parent;
    assert(pnode&&pnode->user_data);
    Step2Link* sl=(Step2Link*)pnode->user_data;

    if(sl->fork){
	if(sl->ibranch>=0){
	    return EnterUndefs(sl->fork,sl->ibranch,text);
	}else{
	    return EnterPort(sl->fork,text);
	};
    };
//    assert(!sl->fork);

    struct BranchInfo{
	Index2* dst;
	int dst_n_vars;
	int comdst_varmap[max_pattern_vars];
//	Pattern2Link* srcdst;
	void Init()
	{
	    for(int i=0;i<max_pattern_vars;++i)comdst_varmap[i]=-1;
	    dst=0;
	    dst_n_vars=0;
//	    srcdst=0;
	}
	void Free()
	{
	    Release(dst);
//	    Release(srcdst);
	}
    };

    Index2* fork_dst[max_n_branches];
    const int* fork_comdst[max_n_branches];
    int fork_dst_n_vars[max_n_branches];

    BranchInfo branches[max_n_branches];

    ParseSpace(p,end);
    bool valid=true;
    int n_branches=0;

    int com_n_vars=index->n_vars();
    while(n_branches<max_n_branches&&valid){
	ParseSpace(p,end);
	BranchInfo* bi=&branches[n_branches++];
	bi->Init();

	Pattern2* dst;
	int inddst_varmap[index->n_vars()];

	if(!ParseLink(p,end,index->pattern,bi->dst_n_vars,bi->comdst_varmap,dst,[&](const char* &p,const char* end){
	    uint32_t id;
	    const char* p1=p;
	    if(!Parse_uint32(p1,end,&id)||id>=max_pattern_vars)return -1;
	    if(com_n_vars<=id)com_n_vars=id+1;
	    p=p1;
	    return (int)id;
	})){
	    valid=false;
	    break;
	};

LOG("dst=")Print(dst);
LOG("bi->comdst_varmap=")PrintVarmap(bi->dst_n_vars,bi->comdst_varmap);ENDL

//	Pattern2Link* dst_patind=0;
	int dst_patind[dst?dst->n_vars:0];
	bi->dst=base->GetIndex(dst,dst_patind);
	assert(bi->dst);
LOG("bi->dst=")Print(bi->dst->pattern);ENDL
//	if(dst_patind){
	if(dst!=bi->dst->pattern){
LOG("dst_patind=")PrintVarmap(dst->n_vars,dst_patind);ENDL
//	    assert(dst!=bi->dst->pattern);
	    assert(IsPermutation(dst->n_vars,dst_patind));
//	    assert(dst!=bi->dst->pattern&&IsPermutation(dst->n_vars,dst_patind->varmap));
	    for(int com_var=0;com_var<com_n_vars;++com_var){
		int& v=bi->comdst_varmap[com_var];
		if(v>=0&&v<bi->dst->n_vars()){
		    v=dst_patind[v];
		};
	    };
//	    Release(dst_patind);
	};
	Release(dst);
	fork_dst[n_branches-1]=bi->dst;
	fork_comdst[n_branches-1]=bi->comdst_varmap;
	fork_dst_n_vars[n_branches-1]=bi->dst_n_vars;

	ParseSpace(p,end);
	if(!ParseChar(p,end,'|'))break;
    };

    if(p!=end){
	valid=false;
    };
    if(n_branches==0)return false;
    if(!valid){//||!CheckSrcPermutationInvariance(index,n_branches,fork_dst,fork_comdst)){
LOG("invalid")ENDL
	for(int i=0;i<n_branches;++i)branches[i].Free();
	return false;
    };
    IndexFork* fork=CreateFork(index,n_branches,com_n_vars,fork_dst_n_vars,fork_comdst,fork_dst);
    if(!fork){
	LOG()return false;
    };
    SetStep2(index,fork,0,-1,false,false);
    Release(fork);

    for(int i=0;i<n_branches;++i)branches[i].Free();
    if(!index->base){
	assert(!"Lost in refactoring");
    };
    return true;
}



int GetIndexBranchLines(IndexBranch* bran,int max_n_lines,Func** funcs,int* sizes,int** params)
{
    IndexFork* fork=GetAggregateByMember(IndexFork,branches[bran->ibranch],bran);
    assert(bran->dst->pattern||fork->src);
    int n_lines=0;
    Index2* child=bran->dst;
    Index2* parent=fork->src;

    int eq_sizes[bran->dst_n_vars];
    int eqs[bran->dst_n_vars][fork->com_n_vars];
    for(int dst=0;dst<bran->dst_n_vars;++dst)eq_sizes[dst]=0;
    for(int src=0;src<fork->com_n_vars;++src){
	int dst=bran->srcdst()[src];
	if(dst>=0){
	    assert(dst<bran->dst_n_vars);
	    eqs[dst][eq_sizes[dst]++]=src;
	};
    };
    for(int dst=0;dst<bran->dst_n_vars;++dst){
	assert(eq_sizes[dst]>0);
	assert(n_lines<max_n_lines);
	assert(eq_sizes[dst]<=max_func_params);
	if(eq_sizes[dst]>1){
	    funcs[n_lines]=0;
	    sizes[n_lines]=eq_sizes[dst];
	    for(int i=0;i<eq_sizes[dst];++i)params[n_lines][i]=eqs[dst][i];
	    ++n_lines;
	};
    };
    if(child->pattern)for(int chi_itab=0;chi_itab<child->pattern->n_tabs;++chi_itab){
	Pattern2Table* chi_tab=&child->pattern->tabs[chi_itab];
	for(int irow=0;irow<chi_tab->n_rows;++irow){
	    assert(n_lines<max_n_lines);
	    funcs[n_lines]=chi_tab->func;
	    sizes[n_lines]=chi_tab->n_cols;
	    for(int i=0;i<chi_tab->n_cols;++i){
		int dst=chi_tab->rows[irow*chi_tab->n_cols+i];
		assert(dst>=0&&dst<child->n_vars());
		int src=eqs[dst][0];
		params[n_lines][i]=src;
	    };
	    ++n_lines;
	};
    };

    return n_lines;
}


bool AxiomEditor::DelSelected()
{
LOG("AxiomEditor::DelSelected")ENDL

    if(step==0){
	if(paint.selected()&&!paint.selected()->input){
	    NamedObject* named=(NamedObject*)paint.selected()->user_data;
	    assert(named);
	    if(named->type==NamedObject::FuncDefdep){
		//Should take care of any dependencies
		FuncDefdep* fd=(FuncDefdep*)named;
		Func* func=fd->func;
		fd->Delete();
		SetStep0(func,false);
		return true;
	    };
	};
	return false;
    };


    if(step!=2||!paint.selected()||!paint.selected()->user_data)return false;
    Step2Link* sl=(Step2Link*)paint.selected()->user_data;

    if(!sl->fork)return false;
    if(sl->ibranch!=-1&&sl->fork->n_branches>1)return false;
    if(sl->port){
	if(!sl->port->prooflinks.Empty())return false;
	Item* next=sl->port->from_owner.next;
	if(next==&sl->port->owner->ports)next=sl->port->from_owner.prev;
	IndexPort* next_port=(next==&sl->port->owner->ports?0:GetAggregateByMember(IndexPort,from_owner,next));
	sl->port->Delete();
        SetStep2(index,sl->fork,next_port,sl->ibranch,sl->backward,false);
    }else{
	if(!sl->fork->prooflinks.Empty())return false;
	for(Item* item=sl->fork->ports.next;item!=&sl->fork->ports;item=item->next){
	    IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
	    if(!port->prooflinks.Empty())return false;
	};
	Item* next=sl->fork->from_src.next;
	if(next==&sl->fork->src->forks)next=sl->fork->from_src.prev;
	IndexFork* next_fork=(next==&sl->fork->src->forks?0:GetAggregateByMember(IndexFork,from_src,next));
	DeleteFork(sl->fork);
	if(!index->base){
	    assert("Lost in refactoring");
	};
        SetStep2(index,next_fork,0,sl->ibranch,sl->backward,false);
    };
    return true;
}

bool AxiomEditor::GoToSelected()
{
    if(step==0){
	if(paint.selected()&&!paint.selected()->input){
	    NamedObject* named=(NamedObject*)paint.selected()->user_data;
	    assert(named);
	    if(named->type==NamedObject::FuncDefdep)return false;
	    SetStep1(named,0,false);
	    return true;
	}else{
	    return false;
	};
    }else if(step==1){
	//...

	if(paint.selected()&&!paint.selected()->input){
	    Index2* next_index=(Index2*)paint.selected()->user_data;
	    assert(next_index);
	    SetStep2(next_index,0,0,-1,false,false);
	    return true;
	}else if(!paint.selected()){
	    SetStep0(selected_named,false);
	    return true;
	}else{
	    return false;
	};
    }else{
	assert(step==2);
	if(!paint.selected()){
	    SetStep1(selected_named,index,false);
	    return true;
	}else if(paint.selected()->input){
	    return false;
	}else if(paint.selected()->user_data){
	    Step2Link* sl=(Step2Link*)paint.selected()->user_data;
	    if(sl->fork&&sl->ibranch>=0&&!sl->port){
		assert(sl->ibranch<sl->fork->n_branches);
		IndexBranch* bran=&sl->fork->branches[sl->ibranch];
		assert((sl->backward?bran->dst:sl->fork->src)==index);
		Index2* next_index=AddRef(sl->backward?sl->fork->src:bran->dst);
		SetStep2(next_index,sl->fork,0,sl->ibranch,!sl->backward,false);
		return true;
	    };
	    if(sl->port&&sl->backward){
		SetStep2(sl->port->owner->src,sl->port->owner,0,-1,false,false);
		return true;
	    };
	};
	return false;
    };
}

Step2Link* AxiomEditor::GetSelectedStep2Link()
{
    if(step!=2)return 0;
    if(!paint.selected())return 0;

    PaintTreeNode* p;
    for(p=paint.selected();p&&!p->user_data;p=p->parent);
    return p?(Step2Link*)p->user_data:0;
}

IndexPort* AxiomEditor::GetSelectedPort()
{
    Step2Link* sl=GetSelectedStep2Link();
    return sl?sl->port:0;
}

bool AxiomEditor::Save(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"<AxiomEditor step="))return false;
    if(!Print_int32_Base10(p1,end,step))return false;
    if(paint.selected()&&paint.selected()->input){
	if(!PrintString(p1,end," selected_input"))return false;
    };
    switch(step){
    case 0:
	if(paint.selected()&&!paint.selected()->input){
	    Func* func=(Func*)paint.selected()->user_data;
	    if(!PrintString(p1,end," selected_func="))return false;
	    if(!PrintString(p1,end,func->name))return false;
	};
	break;
    case 1:
	if(paint.selected()&&!paint.selected()->input){
	    Index2* index=(Index2*)paint.selected()->user_data;
	    if(!PrintString(p1,end," index="))return false;
	    if(!Print_int32_Base10(p1,end,index->id))return false;
	};
	if(selected_named){
	    assert(selected_named->type==NamedObject::Func);
	    Func* func=(Func*)selected_named;
	    if(!PrintString(p1,end," selected_func="))return false;
	    if(!PrintString(p1,end,func->name))return false;
	};
	break;
    case 2:{
	assert(index);

	Step2Link* sl=GetSelectedStep2Link();
	if(sl&&sl->port){
	    if(!PrintString(p1,end," port="))return false;
	    if(!PrintString(p1,end,sl->port->name))return false;
	}else if(sl&&sl->fork){
	    if(!PrintString(p1,end," fork="))return false;
	    if(!Print_int32_Base10(p1,end,sl->fork->id))return false;
	}else{
	    if(!PrintString(p1,end," index="))return false;
	    if(!Print_int32_Base10(p1,end,index->id))return false;
	};
	if(sl&&sl->fork){
	    if(sl->ibranch>=0&&sl->ibranch<sl->fork->n_branches){
		if(!PrintString(p1,end," branch="))return false;
		if(!Print_int32_Base10(p1,end,sl->ibranch))return false;
	    };
	    if(sl->backward&&!PrintString(p1,end," backward"))return false;
	};

	break;
      }
    defaut:
	assert(!"Unexpected type");
	return false;
    };
    if(!PrintString(p1,end,">"))return false;
    p=p1;
    return true;
}

bool AxiomEditor::Load(const char* &p,const char* end)
{
    const char* p1=p;
    if(!ParseString(p1,end,"<AxiomEditor step="))return false;
    uint32_t id;
    if(!Parse_uint32_Base10(p1,end,&id))return false;
    ParseSpace(p1,end);
    bool input=false;
    if(ParseString(p1,end,"selected_input")){
	input=true;
	ParseSpace(p1,end);
    };

    switch(id){
    case 0:{
	NamedObject* named=0;
	if(ParseString(p1,end,"selected_func=")){
	    ParseSpace(p1,end);
	    const char* p_name=p1;
	    if(!ParseName(p1,end))return assert(false);
	    Func* func=FindFunc(p_name,p1);
	    if(!func)return assert(false);
	    named=func;
	};
	SetStep0(named,input);
	break;
      };
    case 1:{
	Index2* index=0;
	if(ParseString(p1,end,"index=")){
	    if(!Parse_uint32_Base10(p1,end,&id))return assert(false);
	    index=base->GetIndexById(id);
	    if(!index)return assert(false);
	    ParseSpace(p1,end);
	};
	NamedObject* named=0;
	if(ParseString(p1,end,"selected_func=")){
	    ParseSpace(p1,end);
	    const char* p_name=p1;
	    if(!ParseName(p1,end))return assert(false);
	    Func* func=FindFunc(p_name,p1);
	    if(!func)return assert(false);
	    named=func;
	};
	SetStep1(named,index,input);
	break;
      }
    case 2:{
	IndexPort* port=0;
	IndexFork* fork=0;
	Index2* index=0;
	int ibranch=-1;
	bool backward=false;
	if(ParseString(p1,end,"port=")){
	    const char* p_name=p1;
	    if(!ParseName(p1,end))return assert(false);
	    port=base->FindPort(p_name,p1);
	    if(!port)return assert(false);
	    fork=port->owner;
	}else if(ParseString(p1,end,"fork=")){
	    if(!Parse_uint32_Base10(p1,end,&id))return assert(false);
	    fork=base->GetForkById(id);
	    if(!fork)return assert(false);
	}else{
	    if(!ParseString(p1,end,"index="))return assert(false);
	    if(!Parse_uint32_Base10(p1,end,&id))return assert(false);
	    index=base->GetIndexById(id);
	    if(!index)return assert(false);
	};
	ParseSpace(p1,end);
	if(ParseString(p1,end,"branch=")){
	    if(!Parse_uint32_Base10(p1,end,&id))return assert(false);
	    ibranch=id;
	    assert(fork&&id>=0&&id<fork->n_branches);
	    ParseSpace(p1,end);
	};
	backward=ParseString(p1,end,"backward");
	ParseSpace(p1,end);
	if(fork){
	    if(backward){
		assert(ibranch>=0);
		index=fork->branches[ibranch].dst;
	    }else{
		index=fork->src;
	    };
	};
	assert(index);

	SetStep2(index,fork,port,ibranch,backward,input);
	break;
      }
    defaut:
	assert(!"Unexpected step");
	return false;
    };
    ParseSpace(p1,end);
    if(!ParseString(p1,end,">"))return assert(false);

    p=p1;
    return true;
}




namespace{

void InitPaintTree0(PaintTree* paint,Base* base,NamedObject* selected,bool input)
{
    paint->Init();
    paint->n_colors=colorCount;
    paint->colors=colors;
    int max_id=-1;
    EnsureNamesInited();
    for(Item* item=funcs.next;item!=&funcs;item=item->next){
	Func* func=(Func*)item;

	assert(func->id>=0);
	if(max_id<func->id)max_id=func->id;
    };
    struct FuncInfo{
	Func* func;
	int n_indexes;
	void Init(Func* _func){func=_func;n_indexes=0;}
    };

    FuncInfo fis[max_id+1];for(int i=0;i<=max_id;++i)fis[i].Init(GetFunc(i));
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(!index->pattern)continue;
//	if(index->src_links.Empty()&&!index->nevers.Full())continue;
	for(int itab=0;itab<index->pattern->n_tabs;++itab){
	    Func* func=index->pattern->tabs[itab].func;
	    assert(func->id>=0&&func->id<=max_id);
	    FuncInfo* fi=&fis[func->id];
	    assert(fi->func==func);
	    ++fi->n_indexes;
	};
    };
    int y=0;
    paint->root.subs_boundary_color=color_bg;
    for(int id=0;id<=max_id;++id){
	FuncInfo* fi=&fis[id];
	assert(fi->func);

	static const int max_length=256;
	char text_chars[max_length];
	uint8_t text_colors[max_length];
	char* p_chars=text_chars;
	const char* end_chars=text_chars+max_length;
	uint8_t* p_colors=text_colors;
	char* p=p_chars;

	if(!PrintPredicate(p_chars,end_chars,fi->func,GetIdentityVarmap()))assert(0);
	if(!PrintString(p_chars,end_chars," ["))assert(0);
	if(!Print_int32_Base10(p_chars,end_chars,fi->n_indexes))assert(0);
	if(!PrintString(p_chars,end_chars,"]"))assert(0);

	PaintTreeNode* func_pnode=paint->root.CreateSub(p_chars-text_chars);
	memcpy(func_pnode->text_chars(),text_chars,func_pnode->n_symbols);
	memset(func_pnode->text_colors(),color_func,func_pnode->n_symbols);
	func_pnode->bg_color=color_bg;
	func_pnode->bg_sel_color=color_bg_sel;
	func_pnode->bg_tar_color=color_bg_sel;
	func_pnode->user_data=(NamedObject*)fi->func;
	func_pnode->selectable=true;
	func_pnode->subs_shift_lines=1;
	if(!input&&fi->func==selected){
	    paint->UpdateSelTar(func_pnode);
	};

	if(!fi->func->defdeps.Empty()){
	    for(Item* item=fi->func->defdeps.next;item!=&fi->func->defdeps;item=item->next){
		FuncDefdep* fd=GetAggregateByMember(FuncDefdep,from_func,item);
		char buf[256];
		char* p=buf;
		const char* end=buf+sizeof(buf);
		PrintString(p,end,"defdeps ");
		char* p0=p;
	        if(!fd->Print(p,end))assert(false);
		PaintTreeNode* fd_pnode=func_pnode->CreateSub(p-buf);
		memcpy(fd_pnode->text_chars(),buf,fd_pnode->n_symbols);
		memset(fd_pnode->text_colors(),color_fork_func,p0-buf);
		memset(fd_pnode->text_colors()+(p0-buf),color_func,p-p0);
		fd_pnode->bg_color=color_bg;
		fd_pnode->bg_sel_color=color_bg_sel;
		fd_pnode->bg_tar_color=color_bg_sel;
		fd_pnode->selectable=true;
		fd_pnode->user_data=(NamedObject*)fd;
	    };
	};

    };
    PaintTreeNode* input_pnode=paint->root.CreateSub(0);
    input_pnode->input=true;
    input_pnode->bg_color=color_bg;
    input_pnode->bg_sel_color=color_bg_sel;
    input_pnode->bg_tar_color=color_bg_sel;
    input_pnode->selectable=true;
    if(input){
	paint->UpdateSelTar(input_pnode);
    };

}


PaintTreeNode* AddLine(PaintTreeNode* parent,const char* func_name,int argc,bool ret,const int* params,int bg_color,int color_func,int n_old_vars)
{
    const int n_params=argc+(ret?1:0);

    static const int max_length=256;
    char text_chars[max_length];
    uint8_t text_colors[max_length];
    char* p_chars=text_chars;
    const char* end_chars=text_chars+max_length;
    uint8_t* p_colors=text_colors;
    char* p=p_chars;

    if(func_name){
	if(!PrintString(p_chars,end_chars,func_name))assert(0);
	if(!PrintChar(p_chars,end_chars,'('))assert(0);
	for(int i=0;i<argc;++i){
	    if(i){
		if(!PrintChar(p_chars,end_chars,','))assert(0);
	    };
	    while(p<p_chars){*(p_colors++)=color_func;++p;};
	    if(!Print_int32_Base10(p_chars,end_chars,params[i]))assert(0);
	    while(p<p_chars){*(p_colors++)=(params[i]<n_old_vars?color_oldvar:color_newvar);++p;};
	};
	if(!PrintChar(p_chars,end_chars,')'))assert(0);
	while(p<p_chars){*(p_colors++)=color_func;++p;};
	if(ret){
	    if(!PrintChar(p_chars,end_chars,'='))assert(0);
	    while(p<p_chars){*(p_colors++)=color_func;++p;};
	    if(!Print_int32_Base10(p_chars,end_chars,params[argc]))assert(0);
	    while(p<p_chars){*(p_colors++)=(params[argc]<n_old_vars?color_oldvar:color_newvar);++p;};
	};
    }else{
	for(int i=0;i<n_params;++i){
	    if(i){
		if(!PrintChar(p_chars,end_chars,'='))assert(0);
		while(p<p_chars){*(p_colors++)=color_func;++p;};
	    };
	    if(!Print_int32_Base10(p_chars,end_chars,params[i]))assert(0);
	    while(p<p_chars){*(p_colors++)=(params[i]<n_old_vars?color_oldvar:color_newvar);++p;};
	};
//	if(!PrintEquation(p_chars,end_chars,n_params,params))assert(0);
    };
    PaintTreeNode* sub=parent->CreateSub(p_chars-text_chars);
    memcpy(sub->text_chars(),text_chars,sub->n_symbols);
    memcpy(sub->text_colors(),text_colors,sub->n_symbols);
//    memset(sub->text_colors(),color_func,sub->n_symbols);//to colorize later
    sub->bg_color=bg_color;
    sub->bg_sel_color=color_bg_sel;
    sub->bg_tar_color=color_bg_sel;
    return sub;
}

void AddPredicates(PaintTreeNode* node,Pattern2* pattern,int bg_color,int color_func)
{
    for(int itab=0;itab<pattern->n_tabs;++itab){
	Pattern2Table* tab=&pattern->tabs[itab];
	for(int irow=0;irow<tab->n_rows;++irow){
	    AddLine(node,tab->func->name,tab->func->argc,tab->func->ret,tab->rows+irow*tab->n_cols,bg_color,color_func,pattern->n_vars);
	};
    };
}

void InitPaintTree1(PaintTree* paint,Base* base,NamedObject* selected_named,Index2* selected_index,bool input)
{
    paint->Init();
    paint->n_colors=colorCount;
    paint->colors=colors;
    paint->root.subs_boundary_color=color_boundary;
const bool show_axioms_only=false;

//    ForallFork* selected_ff=(selected_named&&selected_named->NamedObject::type==NamedObject::Fork?(ForallFork*)selected_named:0);
//    if(selected_ff)assert(!"Lost in refactoring");

    Func* selected_func=(selected_named&&selected_named->type==NamedObject::Func?(Func*)selected_named:0);

    int y=0;
    for(Item* item=base->all_indexes.next;item!=&base->all_indexes;item=item->next){
	Index2* index=GetAggregateByMember(Index2,from_base,item);
	if(!index->pattern)continue;

//	bool compatible=(!selected_func&&!selected_ff);
	bool compatible=!selected_func;

	if(selected_func)for(int itab=0;itab<index->pattern->n_tabs&&!compatible;++itab){
	    compatible=(index->pattern->tabs[itab].func==selected_func);
	};

	if(!compatible)continue;

	PaintTreeNode* inode=paint->root.CreateSub(0);
	inode->bg_color=color_bg;
	inode->bg_sel_color=color_bg_sel;
	inode->bg_tar_color=color_bg_sel;
	inode->subs_boundary_color=color_bg;
	inode->subs_shift_lines=1;
	inode->user_data=AddRef(index);
	inode->selectable=true;
	if(index==selected_index){
	    paint->UpdateSelTar(inode);
	};

	AddPredicates(inode,index->pattern,color_bg,color_func);
    };
    PaintTreeNode* input_pnode=paint->root.CreateSub(0);
    input_pnode->input=true;
    input_pnode->bg_color=color_bg;
    input_pnode->bg_sel_color=color_bg_sel;
    input_pnode->bg_tar_color=color_bg_sel;
    input_pnode->selectable=true;
    if(input)paint->UpdateSelTar(input_pnode);
}


PaintTreeNode* AddBranchPaintNode(AxiomEditor* editor,PaintTreeNode* pnode,IndexBranch* bran,bool selected)
{
    IndexFork* fork=GetAggregateByMember(IndexFork,branches[bran->ibranch],bran);

    PaintTreeNode* node=pnode->CreateSub(0);
    node->subs_shift_lines=1;
    node->subs_boundary_color=color_boundary;
    node->bg_color=color_bg;
    node->bg_sel_color=color_bg_sel;
    node->bg_tar_color=color_bg_sel;
    node->selectable=true;

    const int max_n_lines=16;
    Func* funcs[max_n_lines];
    int sizes[max_n_lines];
    int params[max_n_lines][max_func_params];
    int* params1[max_n_lines];
    for(int i=0;i<max_n_lines;++i)params1[i]=params[i];

    int n_lines=GetIndexBranchLines(bran,max_n_lines,funcs,sizes,params1);
    assert(n_lines>0);

    for(int i=0;i<n_lines;++i){
	const int n_params=sizes[i];

	int color=(!fork->ports.Empty()?color_func_portable:color_func);

	PaintTreeNode* lnode;
	if(funcs[i]){
	    Func* func=funcs[i];
	    lnode=AddLine(node,func->name,func->argc,func->ret,params[i],color_bg,color,fork->src->n_vars());
	}else{
	    lnode=AddLine(node,0,sizes[i],false,params[i],color_bg,color,fork->src->n_vars());
	};
    };

    PaintTreeNode* unode=node->CreateSub(6);
    memcpy(unode->text_chars(),"undefs",6);
    memset(unode->text_colors(),color_fork_func,6);
    unode->bg_color=color_bg;
    unode->bg_sel_color=color_bg_sel;
    unode->bg_tar_color=color_bg_sel;
    unode->subs_shift_lines=1;
    unode->selectable=true;
    unode->hiding=true;
    for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
	IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);
	int del_defined_varset=port->del_defined_varsets[bran->ibranch];
	int del_defunct_varset=port->del_defunct_varsets()[bran->ibranch];
	int abstract_varset=port->abstract_varsets()[bran->ibranch];
	if(del_defined_varset){
	    char text_chars[256];
	    uint8_t text_colors[256];
	    char* p_text=text_chars;
	    const char* end_text=text_chars+sizeof(text_chars);
	    uint8_t* p_colors=text_colors;
	    char* p=p_text;
	    if(!PrintString(p_text,end_text,port->name))assert(0);
	    while(p<p_text){++p;*(p_colors++)=color_func_portable;}

	    if(!PrintChar(p_text,end_text,'{'))assert(0);
	    while(p<p_text){++p;*(p_colors++)=color_fork_func;}
	    bool comma=false;
//	    for(int ind_var=0;ind_var<fork->src->n_vars();++ind_var){
	    for(int ind_var=0;ind_var<fork->com_n_vars;++ind_var){
		bool del_defined=(del_defined_varset&(1<<ind_var));
		bool del_defunct=(del_defunct_varset&(1<<ind_var));
		bool abstract=(abstract_varset&(1<<ind_var));
		if(!del_defined&&!del_defunct&&!abstract)continue;
		if(comma&&!PrintChar(p_text,end_text,','))assert(0);
		comma=true;
		while(p<p_text){++p;*(p_colors++)=color_fork_func;}
		if(del_defunct&&!PrintChar(p_text,end_text,'&'))assert(0);
		if(abstract&&!PrintChar(p_text,end_text,'?'))assert(0);
		if(!Print_int32_Base10(p_text,end_text,ind_var))assert(0);
		while(p<p_text){++p;*(p_colors++)=color_newvar;}
	    };
	    if(!PrintChar(p_text,end_text,'}'))assert(0);
	    while(p<p_text){++p;*(p_colors++)=color_fork_func;}

	    int len=p_text-text_chars;

	    PaintTreeNode* snode=unode->CreateSub(len);

	    memcpy(snode->text_chars(),text_chars,len);
	    memcpy(snode->text_colors(),text_colors,len);

	    snode->bg_color=color_bg;
	    snode->bg_sel_color=color_bg_sel;
	    snode->bg_tar_color=color_bg_sel;
	    snode->selectable=false;
	};
    };
    PaintTreeNode* inode=unode->CreateSub(0);
    inode->input=true;
    inode->bg_color=color_bg;
    inode->bg_sel_color=color_bg_sel;
    inode->bg_tar_color=color_bg_sel;
    inode->selectable=true;
    inode->hiding=true;

    node->user_data=Step2Link::Create(fork,bran->ibranch,false);
    if(selected)editor->paint.UpdateSelTar(node);

    return node;
}

void AddUsedBy(PaintTreeNode* mnode,IndexFork* fork,IndexPort* port)
{
    Item* prooflinks=(port?&port->prooflinks:&fork->prooflinks);
    if(prooflinks->Empty())return;

    char text_chars[256];
    snprintf(text_chars,sizeof(text_chars),"used by %ld",GetListSize(prooflinks));
    int len=strlen(text_chars);
    PaintTreeNode* unode=mnode->CreateSub(len);
    memcpy(unode->text_chars(),text_chars,len);
    memset(unode->text_colors(),color_fork_func,len);

    unode->bg_color=color_bg;
    unode->bg_sel_color=color_bg_sel;
    unode->bg_tar_color=color_bg_sel;
    unode->selectable=true;
    unode->subs_shift_lines=1;

    for(Item* item=prooflinks->next;item!=prooflinks;item=item->next){
	ProofLink* pl=GetAggregateByMember(ProofLink,from_src,item);
	const char* text;
	uint8_t color=color_func;
	if(pl->dst->port){
	    text=pl->dst->port->name;
	    color=color_func_portable;
	}else if(pl->dst->aggregator){
	    text="<unassigned aggregator>";
	}else{
	    text="<unassigned history>";
	};
	int len=strlen(text);
	PaintTreeNode* lnode=unode->CreateSub(len);
	memcpy(lnode->text_chars(),text,len);
	memset(lnode->text_colors(),color,len);

	lnode->bg_color=color_bg;
	lnode->bg_sel_color=color_bg_sel;
	lnode->bg_tar_color=color_bg_sel;
	lnode->hiding=true;
	lnode->selectable=true;
	if(pl->dst->port)lnode->user_data=Step2Link::Create(pl->dst->port,true);
    };
}

void InitPaintTree2(AxiomEditor* editor,IndexFork* selected_fork,IndexPort* selected_port,
		    int selected_ibranch,bool parent_side,bool input)
{
LOG()
    assert(editor->index);
    editor->paint.Init();
    editor->paint.n_colors=colorCount;
    editor->paint.colors=colors;
    editor->paint.root.subs_boundary_color=color_boundary;

    const int max_n_lines=16;
    int n_lines;
    Func* funcs[max_n_lines];
    int sizes[max_n_lines];
    int params[max_n_lines][max_func_params];
    int* params1[max_n_lines];
    for(int i=0;i<max_n_lines;++i)params1[i]=params[i];

//    for(Item* item=editor->index->dst_links.next;item!=&editor->index->dst_links;item=item->next){
    for(Item* item=editor->index->brans.next;item!=&editor->index->brans;item=item->next){
	IndexBranch* bran=GetAggregateByMember(IndexBranch,from_dst,item);
	IndexFork* fork=GetAggregateByMember(IndexFork,branches[bran->ibranch],bran);
	Index2* parent=fork->src;

	PaintTreeNode* inode=editor->paint.root.CreateSub(parent->pattern?0:1);
	if(!parent->pattern){
	    inode->text_chars()[0]='/';
	    inode->text_colors()[0]=color_func;
	};
	inode->subs_boundary_color=color_base;
	inode->bg_color=color_bg;
	inode->bg_sel_color=color_bg_sel;
	inode->bg_tar_color=color_bg_sel;
	inode->subs_shift_lines=1;

	inode->user_data=Step2Link::Create(fork,bran->ibranch,true);
	inode->selectable=true;
	if(parent_side&&selected_fork==fork&&selected_ibranch==bran->ibranch){
	    assert(!input);
	    editor->paint.UpdateSelTar(inode);
	};
	if(parent->pattern){
	    AddPredicates(inode,parent->pattern,color_base,color_func);
	};
	int n_lines=GetIndexBranchLines(bran,max_n_lines,funcs,sizes,params1);
	for(int i=0;i<n_lines;++i){
	    int cf=(fork->n_branches>1?color_branched:color_func);
	    if(funcs[i]){
		AddLine(inode,funcs[i]->name,funcs[i]->argc,funcs[i]->ret,params[i],color_bg,cf,parent->n_vars());
	    }else{
		AddLine(inode,0,sizes[i],false,params[i],color_bg,cf,parent->n_vars());
	    };
	};
    };

    PaintTreeNode* bnode;
    if(editor->index->pattern){
	bnode=editor->paint.root.CreateSub(0);
	AddPredicates(bnode,editor->index->pattern,color_base,color_func);
    }else{
	bnode=editor->paint.root.CreateSub(1);
	bnode->text_chars()[0]='/';
	bnode->text_colors()[0]=color_func;
    };
    bnode->subs_boundary_color=color_base;
    bnode->bg_color=color_base;
    bnode->bg_sel_color=color_base;
    bnode->bg_tar_color=color_base;


    for(Item* item=editor->index->forks.next;item!=&editor->index->forks;item=item->next){
	IndexFork* fork=GetAggregateByMember(IndexFork,from_src,item);

	PaintTreeNode* fnode=editor->paint.root.CreateSub(0);
	fnode->subs_shift_lines=1;
	fnode->subs_boundary_color=color_base;
	fnode->bg_color=color_bg;
	fnode->bg_sel_color=color_bg_sel;
	fnode->bg_tar_color=color_bg_sel;
	fnode->selectable=true;
	if(fork==selected_fork&&!input&&selected_ibranch<0)editor->paint.UpdateSelTar(fnode);
	fnode->user_data=Step2Link::Create(fork,-1,false);

	for(int ibranch=0;ibranch<fork->n_branches;++ibranch){
	    AddBranchPaintNode(editor,fnode,&fork->branches[ibranch],!parent_side&&selected_fork==fork&&selected_ibranch==ibranch);
	};
	PaintTreeNode* mnode=fnode->CreateSub(0);
	mnode->subs_shift_lines=1;
	mnode->subs_boundary_color=color_boundary;
	mnode->bg_color=color_bg;
	mnode->bg_sel_color=color_bg_sel;
	mnode->bg_tar_color=color_bg_sel;
	mnode->selectable=true;
	mnode->hiding=true;

	for(Item* item=fork->ports.next;item!=&fork->ports;item=item->next){
	    IndexPort* port=GetAggregateByMember(IndexPort,from_owner,item);

	    char text_chars[256];
	    uint8_t text_colors[256];
	    char* p_text=text_chars;
	    const char* end_text=text_chars+sizeof(text_chars);
	    uint8_t* p_colors=text_colors;
	    char* p=p_text;
	    PrintString(p_text,end_text,"port ");
	    while(p<p_text){++p;*(p_colors++)=color_fork_func;}
	    if(!PrintString(p_text,end_text,port->name))assert(0);
	    while(p<p_text){++p;*(p_colors++)=color_func_portable;}
	    int len=p_text-text_chars;

	    PaintTreeNode* pnode=mnode->CreateSub(len);

	    memcpy(pnode->text_chars(),text_chars,len);
	    memcpy(pnode->text_colors(),text_colors,len);

	    pnode->bg_color=color_bg;
	    pnode->bg_sel_color=color_bg_sel;
	    pnode->bg_tar_color=color_bg_sel;
	    pnode->selectable=true;
	    pnode->subs_shift_lines=1;
	    pnode->user_data=Step2Link::Create(port,false);
	    if(port==selected_port)editor->paint.UpdateSelTar(pnode);
	    AddUsedBy(pnode,0,port);
	};

	PaintTreeNode* inode=mnode->CreateSub(0);
	inode->input=true;
	inode->bg_color=color_bg;
	inode->bg_sel_color=color_bg_sel;
	inode->bg_tar_color=color_bg_sel;
	inode->selectable=true;
	inode->hiding=!fork->ports.Empty();
	if(fork==selected_fork&&input&&selected_ibranch<0)editor->paint.UpdateSelTar(inode);

	AddUsedBy(mnode,fork,0);
    };
LOG()
    PaintTreeNode* input_pnode=editor->paint.root.CreateSub(0);
    input_pnode->input=true;
    input_pnode->bg_color=color_bg;
    input_pnode->bg_sel_color=color_bg_sel;
    input_pnode->bg_tar_color=color_bg_sel;
    input_pnode->selectable=true;

    editor->paint.root.user_data=Step2Link::Create(0,-1,false);
    if(!parent_side&&!selected_fork){
	editor->paint.UpdateSelTar(input?input_pnode:0);
    };
}

}


void AxiomEditor::FreePaintTree()
{
    if(step==0){
	paint.Clear();
    }else if(step==1){
	paint.Clear([&](void* user_data){
	    Index2* index=(Index2*)user_data;
	    Release(index);
	});
    }else if(step==2){
	paint.Clear([&](void* user_data){
	    Step2Link* sl=(Step2Link*)user_data;
	    sl->Delete();
	});
    };
}



void AxiomEditor::SetStep0(NamedObject* named,bool input)
{
    FreePaintTree();
    step=0;
    selected_named=named;
    InitPaintTree0(&paint,base,named,input);
}

void AxiomEditor::SetStep1(NamedObject* named,Index2* index,bool input)
{
    FreePaintTree();
    step=1;
    selected_named=named;
    InitPaintTree1(&paint,base,named,index,input);
}

void AxiomEditor::SetStep2(Index2* index,IndexFork* fork,IndexPort* port,int ibranch,bool parent_side,bool input)
{
    FreePaintTree();
    step=2;
    AddRef(index);
    Release(this->index);
    this->index=index;
    InitPaintTree2(this,fork,port,ibranch,parent_side,input);
}

