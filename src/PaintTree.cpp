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
#include "Bitmap.h"
#include "Font.h"
#include "PaintTree.h"
#include "utils.h"

static const double pi=asin(1.0)*2;

Item* PaintTreeNode::subs_edge()
{
    Item* edge=&subs;
    while(edge->prev!=&subs){
	PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,edge->prev);
	if(sub->n_lines>0)break;
	edge=edge->prev;
    };
    return edge;
}

void PaintTreeNode::Init(PaintTreeNode* parent,int n_symbols)
{
    InitList(&subs);
    this->n_symbols=n_symbols;
    this->parent=parent;
    last_selected_sub=0;
    if(parent){
	bool parent_was_empty=parent->subs.Empty();
	InitItem(&from_parent,&parent->subs);
    };
    text_n_pixels=0;
    subs_shift_lines=0;
    n_lines=1;
    bg_color=0;
    subs_boundary_color=0;
    user_data=0;
    input=false;
    cycled_move=true;
    hiding=false;
    selectable=false;
    subs_seltar=false;
}

void Delete(PaintTreeNode* &node)
{
    if(!node)return;
    assert(node->subs.Empty());
    if(node->parent){
	FreeItem(&node->from_parent);
    };
    free(node);
    node=0;
}

void PaintTree::Init()
{
    root.Init(0,0);
    offset[0]=offset[1]=0;
    wh[0]=wh[1]=0;
    need_calc_geometry=true;
    _selected=0;
    _targeted=0;
    colors=0;
}

void PaintTree::Clear(PaintTreeNode* node,std::function<void(void*)> cb_release_user_data)
{
    while(!node->subs.Empty()){
	PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,node->subs.next);
	Clear(sub,cb_release_user_data);
	free(sub);
    };
    assert(!node->last_selected_sub);
    if(node->parent)FreeItem(&node->from_parent);
    if(_selected==node)_selected=0;
    if(_targeted==node)_targeted=0;
    if(node->parent&&node->parent->last_selected_sub==node)node->parent->last_selected_sub=0;
    if(cb_release_user_data&&node->user_data)cb_release_user_data(node->user_data);
}

void PaintTree::Clear(std::function<void(void*)> cb_release_user_data)
{
    Clear(&root,cb_release_user_data);
    assert(!_selected&&!_targeted);
}

void PaintTree::Free()
{
    Clear(&root,nullptr);
}

PaintTreeNode* PaintTreeNode::CreateSub(int n_symbols)
{
    PaintTreeNode* node=(PaintTreeNode*)malloc(sizeof(PaintTreeNode)+n_symbols*2);
    assert(node);
    node->Init(this,n_symbols);
    return node;
}

bool PaintTree::IsHiding(PaintTreeNode* node)
{
    if(!node->hiding||node->subs_seltar||node->parent==_selected||node->parent==_targeted)return false;

    for(PaintTreeNode* p=node->parent;p;p=p->parent){
	if(p->selectable){
	    if(p==_selected||p==_targeted)return false;
	    if(_selected)for(PaintTreeNode* ps=_selected->parent;ps;ps=ps->parent){
		if(ps->selectable){
		    if(p==ps)return false;
		    break;
		};
	    };
	    if(_targeted)for(PaintTreeNode* pt=_targeted->parent;pt;pt=pt->parent){
		if(pt->selectable){
		    if(p==pt)return false;
		    break;
		};
	    };
	    break;
	};
    };
    return true;
}

bool PaintTree::UpdateVisibility(PaintTreeNode* node)
{
    bool updated=false;

    if(IsHiding(node)){
	updated=node->visible;
	node->visible=false;
    }else{
	updated=!node->visible;
	node->visible=true;
	for(Item* item=node->subs.next;item!=&node->subs;item=item->next){
	    PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,item);
	    if(UpdateVisibility(sub))updated=true;
	};
    };
    return updated;
}

bool PaintTree::UpdateVisibility()
{
    return UpdateVisibility(&root);
}


void PaintTree::CalcGeometry(void* _font_face,PaintTreeNode* node,int dx,int dy)
{
    FT_Face font_face=(FT_Face)_font_face;
    node->text_n_pixels=0;
    node->n_lines=0;
    node->xy[0]=dx;
    node->xy[1]=dy;
    node->wh[0]=0;

    if(!IsHiding(node)){
	if(node->n_symbols>0){
	    ++node->n_lines;
	    if(!ForEachGlyph(font_face,node->n_symbols,node->text_chars(),[&](int i,float offset,float advance,uint32_t index){
		float f=offset+advance;
		int n=int(f);
		if(f>float(n))++n;
		if(n>node->text_n_pixels)node->text_n_pixels=n;
	    }))assert(0);
	}else if(node->subs.Empty()){
//	    if(!node->input||node->input&&node->parent&&node->parent->subs.next==node->parent->subs.prev
//		||targeted==node||(targeted&&targeted->parent==node->parent))
	    {
		++node->n_lines;
	    };
	};
	node->wh[0]=node->text_n_pixels;
	int subs_shift_pixels=line_height*node->subs_shift_lines;
	for(Item* item=node->subs.next;item!=&node->subs;item=item->next){
	    PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,item);
	    CalcGeometry(_font_face,sub,dx+subs_shift_pixels,dy+node->n_lines*line_height);
	    node->n_lines+=sub->n_lines;
	    if(node->wh[0]<subs_shift_pixels+sub->wh[0])node->wh[0]=subs_shift_pixels+sub->wh[0];
	};
    };
    node->wh[1]=node->n_lines*line_height;
    assert(node->xy[0]>=0&&node->xy[1]>=0&&node->wh[0]>=0&&node->wh[1]>=0);
}

void PaintTree::CalcGeometry(void* _font_face,int w,int h)
{
    Validate();
    need_calc_geometry=false;
    this->wh[0]=w;
    this->wh[1]=h;
    FT_Face font_face=(FT_Face)_font_face;
    line_height=font_face->size->metrics.height/64;
    UpdateVisibility();
    CalcGeometry(_font_face,&root,0,0);
    UpdateOffsets();
}

void PaintTree::UpdateOffsets()
{
    assert(!need_calc_geometry);
    assert(offset[0]>=0&&offset[1]>=0);
    assert(wh[0]>=0&&wh[1]>=0);
    if(!_targeted){
	offset[0]=0;
	offset[1]=0;
    }else{
	assert(_targeted->xy[0]>=0&&_targeted->xy[1]>=0);
	assert(_targeted->wh[0]>=0&&_targeted->wh[1]>=0);
	if(offset[0]+wh[0]<_targeted->xy[0]+_targeted->wh[0]){
	    offset[0]=_targeted->xy[0]+_targeted->wh[0]-wh[0];
	};
	if(offset[0]>_targeted->xy[0]){
	    offset[0]=_targeted->xy[0];
	};

	int dy0=_targeted->xy[1]-offset[1];
	int dy1=dy0+(_targeted->wh[1]-wh[1]);

	if(dy0<=0&&dy1<=0){
	    offset[1]+=(dy0<dy1?dy1:dy0);
	}else if(dy0>=0&&dy1>=0){
	    offset[1]+=(dy0<dy1?dy0:dy1);
	};
    };
    assert(offset[0]>=0&&offset[1]>=0);
}


void PaintTree::PaintShift(void* _bitmap,int x,int y,int w,int h,int shift_w,int shift_h,
			   uint8_t lt,uint8_t rt,uint8_t ltup,uint8_t rtup,uint8_t ltdn,uint8_t rtdn,int offset_x,int offset_y)
{
    Bitmap* bitmap=(Bitmap*)_bitmap;

//LOG("PaintShift: w=%d,h=%d,rt=%d,rt_up=%d,rtdn=%d,offset_x=%d,offset_y=%d,shift_w=%d,shift_h=%d",w,h,rt,rtup,rtdn,offset_x,offset_y,shift_w,shift_h)ENDL

    assert(w>=0&&w<=shift_w);
    assert(h>=0&&h<=shift_h);
    assert(w>0&&offset_x>=0&&w+offset_x<=shift_w);
    assert(h>0&&offset_y>=0&&h+offset_y<=shift_h);


    uint8_t rgba[3][2][4];
    {
	uint8_t color_ids[3][2]={{ltup,rtup},{lt,rt},{ltdn,rtdn}};
	for(int i=0;i<3;++i)for(int j=0;j<2;++j){
	    SDL_Color* color=&colors[color_ids[i][j]];
	    rgba[i][j][0]=color->r;
	    rgba[i][j][1]=color->g;
	    rgba[i][j][2]=color->b;
	    rgba[i][j][3]=color->a;
	};
    }

    for(int dy=0;dy<h;++dy){
	double t;
	int dy1=offset_y+dy;

	double p0=0,p1=0,p2=0;

	if(dy1<line_height/2){
	    double t=double(dy1)/line_height;
	    p0=1-sin(pi*t);
	    p1=1-p0;
	}else if(dy1<shift_h-line_height/2){
	    p1=1;
	}else{
	    double t=double(shift_h-dy1)/line_height;
	    p2=1-sin(pi*t);
	    p1=1-p2;
	};
	for(int dx=0;dx<w;++dx){
	    double q=double(offset_x+dx)/shift_w;
	    uint8_t bg_rgba[4];
	    for(int c=0;c<4;++c){
		bg_rgba[c]=uint8_t(p0*((1-q)*rgba[0][0][c]+q*rgba[0][1][c])+
				   p1*((1-q)*rgba[1][0][c]+q*rgba[1][1][c])+
				   p2*((1-q)*rgba[2][0][c]+q*rgba[2][1][c])+0.499);
	    };

	    Pixel pixel;
	    bitmap->SetPixel(pixel,bg_rgba[0],bg_rgba[1],bg_rgba[2],bg_rgba[3]);
	    bitmap->SetPixel(x+dx,y+dy,pixel);
	};
    };
}

void PaintTree::PaintLine(void* _font_face,void* _bitmap,int x,int y,int w,int h,PaintTreeNode* node,
			  uint8_t bg,uint8_t up,uint8_t dn,int offset_x,int offset_y)
{
//LOG("PaintLine bg=%d",bg)ENDL
    assert(w>0&&offset_x>=0);
    assert(h>0&&offset_y>=0);


    FT_Face font_face=(FT_Face)_font_face;
    Bitmap* bitmap=(Bitmap*)_bitmap;

    const int item_h=line_height;

    uint8_t rgba[3][4];
    {
	uint8_t color_ids[3]={up,bg,dn};
	for(int i=0;i<3;++i){
	    uint8_t id=color_ids[i];
	    assert(id<n_colors);
	    SDL_Color* color=&colors[color_ids[i]];
	    rgba[i][0]=color->r;
	    rgba[i][1]=color->g;
	    rgba[i][2]=color->b;
	    rgba[i][3]=color->a;
	};
    }
    for(int dy=0;dy<h;++dy){
	double t;
	int dy1=offset_y+dy;

	double p0=0,p1=0,p2=0;

	if(dy1<line_height/2){
	    double t=double(dy1)/line_height;
	    p0=1-sin(pi*t);
	    p1=1-p0;
	}else if(dy1<item_h-line_height/2){
	    p1=1;
	}else{
	    double t=double(item_h-dy1)/line_height;
	    p2=1-sin(pi*t);
	    p1=1-p2;
	};

	uint8_t bg_rgba[4];
	for(int c=0;c<4;++c){
	    bg_rgba[c]=uint8_t(p0*rgba[0][c]+p1*rgba[1][c]+p2*rgba[2][c]+0.499);
	};
	Pixel pixel;
	bitmap->SetPixel(pixel,bg_rgba[0],bg_rgba[1],bg_rgba[2],bg_rgba[3]);

	for(int dx=0;dx<w;++dx){
	    bitmap->SetPixel(x+dx,y+dy,pixel);
	};
    };

    if(node->n_symbols>0){
	assert(node->n_symbols<256);
	bool res=RenderText(font_face,node->n_symbols,node->text_chars(),[&](int i,int dx0,int dy0,uint8_t alpha){
	    int dx=dx0-offset_x;
	    int dy=dy0-offset_y;
	    assert(i>=0&&i<node->n_symbols);
	    uint8_t color_id=node->text_colors()[i];
	    assert(int(color_id)<n_colors);
	    SDL_Color* color=&colors[color_id];
	    uint8_t ink_rgba[4]={color->r,color->g,color->b,color->a};

	    if(dx>=0&&dx<w&&dy>=0&&dy<h){
		Pixel pixel;
		brightness rgba[4];
		bitmap->GetPixel(pixel,x+dx,y+dy);
		bitmap->GetPixel(rgba[0],rgba[1],rgba[2],rgba[3],pixel);
		for(int i=0;i<3;++i){
		    rgba[i]=(double(ink_rgba[i])/255*alpha+rgba[i]*(255-alpha))/255;
		};

		bitmap->SetPixel(pixel,rgba[0],rgba[1],rgba[2],1.0);
		bitmap->SetPixel(x+dx,y+dy,pixel);
	    };

	});
	assert(res);
    };
    //...
}

int PaintTree::Paint(void* font_face,void* bitmap,int x,int y,int w,int h,PaintTreeNode* node,int offset_x,int offset_y,uint8_t up_color,
		     bool selected_ancestor,bool targeted_ancestor)
{
//LOG("PaintNode x=%d,y=%d,w=%d,h=%d,offset_x=%d,offset_y=%d",x,y,w,h,offset_x,offset_y)ENDL
//LOG("%p->n_symbols=%d,node->subs.count=%ld",node,node->n_symbols,GetListSize(&node->subs))ENDL

    if(IsHiding(node))return 0;

    bool as_selected=(node==_selected||selected_ancestor);
    bool as_targeted=(node==_targeted||targeted_ancestor);

    int h0=h;

    const uint8_t lt_color=(node==_selected?node->bg_sel_color:node->bg_color);

    if(node->n_symbols>0||node->subs.Empty()){
	uint8_t dn_color=lt_color;
	if(!node->subs.Empty()){
//	    dn_color=node->subs_boundary_color;
	}else if(node->parent){
	    PaintTreeNode* p=node;
	    while(p->parent&&p->from_parent.next==p->parent->subs_edge())p=p->parent;
	    dn_color=(p->parent?p->parent:p)->subs_boundary_color;
//	    dn_color=p->subs_boundary_color;
	};
	if(offset_y<line_height){
	    int paint_h=line_height-offset_y;
	    if(paint_h>h)paint_h=h;

	    int bg_color=(as_selected?node->bg_sel_color:(as_targeted?node->bg_tar_color:node->bg_color));
	    PaintLine(font_face,bitmap,x,y,w,paint_h,node,bg_color,up_color,dn_color,offset_x,offset_y);
	    y+=paint_h;
	    h-=paint_h;
	    offset_y=0;
	    if(h==0)return h0;
	}else{
	    offset_y-=line_height;
	};
	up_color=dn_color;
    };
    int shift=node->subs_shift_lines*line_height;
    uint8_t ltup_color=up_color;
    uint8_t rtup_color=up_color;

    Item* edge=node->subs_edge();
    for(Item* item=node->subs.next;item!=edge&&h>0;item=item->next){
	PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,item);
	assert(sub->parent==node);
	if(sub->n_lines==0)continue;

	uint8_t ltdn_color=lt_color;
	uint8_t rtdn_color=node->subs_boundary_color;

	if(sub->from_parent.next==edge){
	    PaintTreeNode* p=node;
	    while(p->parent&&p->from_parent.next==p->parent->subs_edge())p=p->parent;
	    rtdn_color=ltdn_color=(p->parent?p->parent:p)->subs_boundary_color;
	};
	int sub_h=sub->n_lines*line_height;
	if(offset_y>=sub_h){
	    offset_y-=sub_h;
	}else{
	    int dy=sub_h;

	    int paint_h=sub_h-offset_y;
	    if(paint_h>h)paint_h=h;

	    int shift1=shift;
	    int offset_x1=offset_x;

	    if(shift>offset_x){

		int paint_w=shift-offset_x;
		if(paint_w>w)paint_w=w;
		int lt_color=(node==_selected?node->bg_sel_color:(node==_targeted?node->bg_tar_color:node->bg_color));
		int rt_color=(sub==_selected?sub->bg_sel_color:(sub==_targeted?sub->bg_tar_color:sub->bg_color));

	        PaintShift(bitmap,x,y,paint_w,paint_h,shift,sub_h,lt_color,rt_color,ltup_color,rtup_color,ltdn_color,rtdn_color,offset_x,offset_y);

		shift1-=offset_x;
		offset_x1=0;
	    }else{
		offset_x1-=shift;
		shift1=0;
	    };
	    if(w>shift1){
		Paint(font_face,bitmap,x+shift1,y,w-shift1,paint_h,sub,offset_x1,offset_y,rtup_color,
		      as_selected&&!sub->selectable,as_targeted&&!sub->selectable);
	    };

	    y+=paint_h;
	    h-=paint_h;
	    offset_y=0;
	    if(h==0)return h0;
	};

	ltup_color=ltdn_color;
	rtup_color=rtdn_color;
    };
    return h0-h;
}

int PaintTree::Paint(void* font_face,void* bitmap,int x,int y,int w,int h)
{
    Validate();
    assert(offset[0]>=0&&offset[1]>=0);
    if(w!=wh[0]||h!=wh[1]||need_calc_geometry){
	CalcGeometry(font_face,w,h);
    };
    return Paint(font_face,bitmap,x,y,w,h,&root,offset[0],offset[1],root.subs_boundary_color);
}

PaintTreeNode* PaintTree::LocateSelectable(int x,int y)
{
    x+=offset[0];
    y+=offset[1];
    PaintTreeNode* tosel=0;
    PaintTreeNode* node=&root;
    if(x>=root.xy[0]&&x<root.xy[0]+root.wh[0]&&y>=root.xy[1]&&y<root.xy[1]+root.wh[1])while(node){
	if(node->selectable)tosel=node;
	if(node->n_symbols>0||node->subs.Empty()){
	    if(y<node->xy[1]+line_height){
		if(x<node->xy[0]+node->text_n_pixels){
		    if(node->selectable)tosel=node;
		};
		break;
	    };
	};
	PaintTreeNode* node1=0;
	for(Item* item=node->subs.next;item!=&node->subs;item=item->next){
	    PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,item);
	    if(y>=sub->xy[1]&&y<sub->xy[1]+sub->wh[1]){
		if(x>=sub->xy[0]){
		    if(x<sub->xy[0]+sub->wh[0]||sub->input)node1=sub;
		};
		break;
	    };
	};
	node=node1;
    };
    return tosel;
}


bool PaintTree::SelectByClick(int x,int y,bool target_only)
{
    PaintTreeNode* tosel=LocateSelectable(x,y);
    bool res=false;
    PaintTreeNode* newsel=_selected;
    PaintTreeNode* newtar=_targeted;
    if(!target_only){
	if(_selected!=tosel){
	    newsel=tosel;
	    res=true;
	};
    };
    if(_targeted!=tosel){
	newtar=tosel;
	res=true;
    };
    if(res)UpdateSelTar(newsel,newtar);

    return res;
}

PaintTreeNode* PaintTree::GetNext(PaintTreeNode* parent,PaintTreeNode* prev,int side)
{
    PaintTreeNode* p=(prev?prev->parent:parent);
    Item* item=(prev?(side?prev->from_parent.prev:prev->from_parent.next):(side?p->subs.prev:p->subs.next));
    while(true){
	if(item==&p->subs){
	    if(p==parent)return 0;
	    assert(p->parent);
	    item=(side?p->from_parent.prev:p->from_parent.next);
	    p=p->parent;
	}else{
	    PaintTreeNode* node=GetAggregateByMember(PaintTreeNode,from_parent,item);
	    if(node->selectable){
		return node;
	    };
	    item=(side?node->subs.prev:node->subs.next);
	    p=node;
	};
    };
    return 0;
}

void PaintTree::UpdateSelTar(PaintTreeNode* new_selected,PaintTreeNode* new_targeted)
{
    if(_selected)for(PaintTreeNode* p=_selected;p;p=p->parent)p->subs_seltar=false;
    if(_targeted)for(PaintTreeNode* p=_targeted;p;p=p->parent)p->subs_seltar=false;
    _selected=new_selected;
    _targeted=new_targeted;
    if(_selected)for(PaintTreeNode* p=_selected;p;p=p->parent){
	p->subs_seltar=true;
    };
    if(_targeted)for(PaintTreeNode* p=_targeted;p;p=p->parent)p->subs_seltar=true;
    if(UpdateVisibility())need_calc_geometry=true;
    else if(!need_calc_geometry)UpdateOffsets();
}

bool PaintTree::MoveUp(bool target_only)
{
    PaintTreeNode* parent=&root;
    PaintTreeNode* src=(target_only?_targeted:_selected);

    if(src){
	assert(src!=&root&&src->parent);
	for(parent=src->parent;parent->parent&&parent->subs_shift_lines<=0;parent=parent->parent);
    };

    PaintTreeNode* dst=GetNext(parent,src,1);

    if(!dst){
	if(src&&parent->cycled_move||parent==&root){
	    dst=GetNext(parent,0,1);
	}else{
	    assert(parent->parent);
	    dst=GetNext(parent->parent,parent,1);
	    if(!dst){
		dst=GetNext(parent->parent,0,1);// a more correct way would be to account for all non-cycled parents. maybe later if need arise
	    };
	    if(dst){
		PaintTreeNode* sub=GetNext(dst,0,1);
		if(sub)dst=sub;
	    };
	};
    };


    if(dst!=src){
	UpdateSelTar(target_only?_selected:dst,dst);
	Validate();
	return true;
    }else{
	return false;
    };
}

bool PaintTree::MoveDn(bool target_only)
{
    PaintTreeNode* parent=&root;
    PaintTreeNode* src=(target_only?_targeted:_selected);

    if(src){
	assert(src!=&root&&src->parent);
	for(parent=src->parent;parent->parent&&parent->subs_shift_lines<=0;parent=parent->parent);
    };

    PaintTreeNode* dst=GetNext(parent,src,0);

    if(!dst){
	if(src&&parent->cycled_move||parent==&root){
	    dst=GetNext(parent,0,0);
	}else{
	    assert(parent->parent);
	    dst=GetNext(parent->parent,parent,0);
	    if(!dst){
		dst=GetNext(parent->parent,0,0);
	    };
	    if(dst){
		PaintTreeNode* sub=GetNext(dst,0,0);
		if(sub)dst=sub;
	    };
	};
    };

    if(dst!=src){
	UpdateSelTar(target_only?_selected:dst,dst);
	Validate();
	return true;
    }else{
	return false;
    };
}

bool PaintTree::MoveLt(bool target_only)
{
    PaintTreeNode* src=(target_only?_targeted:_selected);
    if(!src)return false;
    if(offset[0]>src->xy[0]){
	offset[0]=std::max(offset[0]-line_height,src->xy[0]);
	Validate();
	return true;
    };

    PaintTreeNode* pp=src;
    for(PaintTreeNode* p=src->parent;p&&p!=&root;p=p->parent){
	if(p->selectable){
	    p->last_selected_sub=pp;
	    UpdateSelTar(target_only?_selected:p,p);
	    Validate();
	    return true;
	};
	pp=p;
    };
    root.last_selected_sub=src;

    UpdateSelTar(target_only?_selected:0,0);
    Validate();
    return true;
}

bool PaintTree::MoveRt(bool target_only)
{
    PaintTreeNode* src=(target_only?_targeted:_selected);
    PaintTreeNode* p=src;
    if(!p)p=&root;
    PaintTreeNode* dst=p->last_selected_sub;
    if(dst){
	p->last_selected_sub=0;
    }else{
	dst=GetNext(p,0,0);
    };
    if(dst){
	UpdateSelTar(target_only?_selected:dst,dst);
	Validate();
	return true;
    }else{
	const int rt_aligned=p->xy[0]+p->wh[0]-wh[0];
	if(offset[0]<rt_aligned){
	    offset[0]=std::min(offset[0]+line_height,rt_aligned);
	    Validate();
	    return true;
	};
	return false;
    };
}

void PaintTree::Validate()
{
    bool match_selected=false;
    bool match_targeted=false;

    std::function<void(PaintTreeNode*)> f;f=[&](PaintTreeNode* node){
	if(node==_selected)match_selected=true;
	if(node==_targeted)match_targeted=true;
	bool match_selsub=false;
	for(Item* item=node->subs.next;item!=&node->subs;item=item->next){
	    PaintTreeNode* sub=GetAggregateByMember(PaintTreeNode,from_parent,item);
	    assert(sub->parent==node);
	    f(sub);
	    if(sub==node->last_selected_sub)match_selsub=true;
	};
	assert(!node->last_selected_sub||match_selsub);
    };

    assert(!root.parent);
    f(&root);
    assert(!_selected||match_selected);
    assert(!_targeted||match_targeted);
}
