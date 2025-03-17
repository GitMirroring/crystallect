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
#include "Item.h"
#include "workspace.h"

#include <stdlib.h>

#include "utils.h"

static const int initial_boundary_size=10;


void Workspace_private::GetMinSize(Node* node,int (&wh)[2])
{
    wh[0]=0;
    wh[1]=0;
    int use_side=0;
    int dwh[2];
    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	Line* line=(Line*)item;
	while(use_side<2){
	    GetMinSize(line->sides[use_side++],dwh);
	    wh[node->dim]+=dwh[node->dim];
	    if(wh[1-node->dim]<dwh[1-node->dim])wh[1-node->dim]=dwh[1-node->dim];
	};
	use_side=1;
	wh[node->dim]+=line->rect_wh[node->dim];
    };
    node->min_size[0]=wh[0];
    node->min_size[1]=wh[1];
}

void Workspace_private::GetMinSize(int (&wh)[2])
{
    GetMinSize(root_node,wh);

    for(int dim=0;dim<2;++dim)wh[dim]+=root_lines[dim][0].rect_wh[dim]+root_lines[dim][1].rect_wh[dim];
}

bool Workspace_private::Resize()
{
    int min_wh[2];
    GetMinSize(min_wh);
    if(rect.w<min_wh[0]||rect.h<min_wh[1]){
	//...
	return false;
    };

    int rect_xy[2]={rect.x,rect.y};
    int rect_wh[2]={rect.w,rect.h};

    int xy[2];
    int wh[2];

    for(int dim=0;dim<2;++dim){
	for(int d=0;d<2;++d)root_lines[d][0].rect_xy[dim]=rect_xy[dim];

	root_lines[dim][1].rect_xy[dim]=rect_xy[dim]+rect_wh[dim]-root_lines[dim][1].rect_wh[dim];
	root_lines[dim][1].rect_xy[1-dim]=rect_xy[1-dim];

	root_lines[dim][0].rect_wh[1-dim]=root_lines[dim][1].rect_wh[1-dim]=rect_wh[1-dim];

	xy[dim]=rect_xy[dim]+root_lines[dim][0].rect_wh[dim];
	wh[dim]=rect_wh[dim]-root_lines[dim][0].rect_wh[dim]-root_lines[dim][1].rect_wh[dim];

	root_node->rect_xy[dim]=root_lines[dim][0].rect_xy[dim]+root_lines[dim][0].rect_wh[dim];
	root_node->rect_wh[dim]=root_lines[dim][1].rect_xy[dim]-root_node->rect_xy[dim];

    };

    AdjustSpaces(root_node);
    return true;
}


void Workspace_private::Paint(Bitmap* bm,Line* line,bool roots,int side)
{
    int width=line->rect_wh[line->dim];
    int length=line->rect_wh[1-line->dim];
    for(int t=0;t<width;++t){
	Pixel pixel;
	double b;
	int dt;
	if(roots){
	    b=double(side?t+1:width-t)/width;
	    dt=(width-1)*side+(1-side*2)*t;
	}else{
	    b=double(2*t+1-width)/(2*width);
	    if(b<0)b=-b;
	    b=1-b;
	    dt=0;
	};
	bm->SetPixel(pixel,b,b,line->fixed?0:b,1);
	for(int l=dt;l<length-dt;++l){
	    int x=line->rect_xy[0]+(line->dim?l:t);
	    int y=line->rect_xy[1]+(line->dim?t:l);
	    bm->SetPixel(x,y,pixel);
	};
    };
}

void Workspace_private::Paint(Bitmap* bm,Node* node)
{
    if(node->lines.next!=&node->lines){
	int use_side=0;
	for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	    Line* line=(Line*)item;
	    Paint(bm,line);
	    while(use_side<2){
		Paint(bm,line->sides[use_side++]);
	    };
	    use_side=1;
	};
    };
}

void Workspace_private::Paint(Bitmap* bm)
{
    for(int dim=0;dim<2;++dim){
	for(int side=0;side<2;++side){
	    Paint(bm,&root_lines[dim][side],true,side);
	};
    };
    Paint(bm,root_node);
}

void Workspace_private::InitRoots()
{
    root_node=CreateNode(0);
    root_node->tile=((Workspace*)this)->cbCreateTile();
    if(root_node->tile)root_node->tile->node=root_node;

    for(int dim=0;dim<2;++dim){
	for(int side=0;side<2;++side){
	    Line* line=&root_lines[dim][side];
	    line->parent=0;
	    line->dim=dim;
	    line->sides[side]=0;
	    line->sides[1-side]=root_node;
	    line->fixed=false;

	    line->rect_xy[dim]=side*initial_boundary_size;
	    line->rect_xy[1-dim]=0;
	    line->rect_wh[dim]=initial_boundary_size;
	    line->rect_wh[1-dim]=2*initial_boundary_size;

	    root_node->edges[dim][side]=line;
	};
    };
    root_node->dim=0;
    root_node->rect_xy[0]=root_node->rect_xy[1]=initial_boundary_size;
    root_node->rect_wh[0]=root_node->rect_wh[1]=0;
}


void Workspace::Init()
{
    surface=0;
    selected_line=0;
    update_repaint_node=0;
    InitRoots();
    //...
}

void Workspace::Free()
{
    //...
}

void HideTiles(Node* node)
{
    if(node->lines.next==&node->lines){
	if(node->tile)node->tile->cbMove(0,0);
    }else{
	Line* line=(Line*)node->lines.next;
	Node* sub=line->sides[0];
	while(true){
	    HideTiles(sub);
	    if(line->next==&node->lines)break;
	    line=(Line*)line->next;
	    sub=line->sides[1];
	};
    };
}

bool Workspace::Move(SDL_Surface* surface,SDL_Rect* rect)
{
    if(!surface){
	if(this->surface){
	    HideTiles(root_node);
	};
    };
    this->surface=surface;
    this->rect=*rect;
    if(surface){
	Resize();
	UpdateNode(root_node);
	update_repaint_node=0;
	Bitmap bm;
	bm.Init(surface,1);
	Paint(&bm);
	bm.Free();
    };
    return true;
}

void Workspace_private::LocatePointer(Line* (&res_lines)[2],Node* &res_node,Node* node,const int (&xy)[2])
{
    assert(!res_lines[node->dim]);
    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	Line* line=(Line*)item;
	if(xy[node->dim]<line->rect_xy[node->dim]){
	    return LocatePointer(res_lines,res_node,line->sides[0],xy);
	}else if(xy[node->dim]<line->rect_xy[node->dim]+line->rect_wh[node->dim]){
	}else{
	    res_lines[node->dim]=line;
	    //...
	};
	//...
    };
}

void Workspace_private::LocatePointer(Line* (&res_lines)[2],Node* &res_node,const int (&xy)[2])
{
//fprintf(stderr,"LocatePointer(%d,%d)\n",xy[0],xy[1]);
    res_lines[0]=0;
    res_lines[1]=0;
    res_node=0;
    for(int dim=0;dim<2;++dim){
	if(xy[dim]<root_lines[dim][0].rect_xy[dim]||xy[dim]>=root_lines[dim][1].rect_xy[dim]+root_lines[dim][1].rect_wh[1]){
	    fprintf(stderr,"Pointer outside the workspace.\n");
	    return;
	};

	if(xy[dim]<root_lines[dim][0].rect_xy[dim]+root_lines[dim][0].rect_wh[dim]){
	    res_lines[dim]=&root_lines[dim][0];
	}else if(xy[dim]>=root_lines[dim][1].rect_xy[dim]){
	    res_lines[dim]=&root_lines[dim][1];
	};
    };

    if(res_lines[0]&&res_lines[1]){
    }else if(!res_lines[0]&&!res_lines[1]){
	res_node=root_node;
	LocatePointer(res_lines,res_node,root_node,xy);
    }else{
	if(root_node->lines.next!=&root_node->lines&&!res_lines[root_node->dim]){
	    LocatePointer(res_lines,res_node,root_node,xy);
	};
    };
}

Line* Workspace_private::LocatePointerLine(Node* node,const int(&xy)[2])
{
    Line* line=0;

    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	line=(Line*)item;
	if(xy[node->dim]<line->rect_xy[node->dim]){
	    return LocatePointerLine(line->sides[0],xy);
	}else if(xy[node->dim]<line->rect_xy[node->dim]+line->rect_wh[node->dim]){
	    return line;
	};
    };
    if(!line)return 0;
    return LocatePointerLine(line->sides[1],xy);
}

Line* Workspace_private::LocatePointerLine(const int(&xy)[2])
{
    for(int dim=0;dim<2;++dim){
	if(xy[dim]<root_lines[dim][0].rect_xy[dim]||xy[dim]>=root_lines[dim][1].rect_xy[dim]+root_lines[dim][1].rect_wh[1]){
	    fprintf(stderr,"Pointer outside the workspace.\n");
	    return 0;
	};
	if(xy[dim]<root_lines[dim][0].rect_xy[dim]+root_lines[dim][0].rect_wh[dim]){
	    return &root_lines[dim][0];
	}else if(xy[dim]>=root_lines[dim][1].rect_xy[dim]){
	    return &root_lines[dim][1];
	};
    };
    return LocatePointerLine(root_node,xy);
}


Node* Workspace_private::LocatePointerNode(Node* node,const int(&xy)[2])
{
    Line* line=0;

    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	line=(Line*)item;
	if(xy[node->dim]<line->rect_xy[node->dim]){
	    return LocatePointerNode(line->sides[0],xy);
	}else if(xy[node->dim]<line->rect_xy[node->dim]+line->rect_wh[node->dim]){
	    return node;
	};
    };
    if(!line)return node;
    return LocatePointerNode(line->sides[1],xy);
}

Node* Workspace_private::LocatePointerNode(const int(&xy)[2])
{
    for(int dim=0;dim<2;++dim){
	Line* lines=root_lines[dim];
	if(xy[dim]<lines[0].rect_xy[dim]+lines[0].rect_wh[dim]||xy[dim]>=lines[1].rect_xy[dim]){
	    return 0;
	};
    };
    return LocatePointerNode(root_node,xy);
}


void Workspace_private::UpdateMinSize(Node* node,int dim,int new_min_size)
{
    if(new_min_size==node->min_size[dim])return;
    assert(dim==0||dim==1);
    if(!node->parent){
	node->min_size[dim]=new_min_size;
	return;
    };


    if(node->parent->dim==dim){
	UpdateMinSize(node->parent,dim,node->parent->min_size[dim]-node->min_size[dim]+new_min_size);
	node->min_size[dim]=new_min_size;
	int new_space=node->GetSpace(dim);
	int new_parent_space=node->parent->GetSpace(dim);
	double new_weight;
	if(new_parent_space>0&&node->weight<1-1e-9){
	    if(new_space==0){
		new_weight=0;
		node->weight=0;
	    }else if(new_space==new_parent_space){
		new_weight=1;
		node->weight=1e18;
	    }else{
		new_weight=double(new_space)/new_parent_space;
		node->weight=node->weight-1+(node->weight-1)/(new_weight-1);
	    };
	    node->parent->NormalizeWeights();
	    assert(abs(new_weight-node->weight)<1e-9);
	};

    }else{
	int sibl_max=0;
	int use_side=0;
	for(Item* item=node->parent->lines.next;item!=&node->parent->lines;item=item->next){
	    Line* line=(Line*)item;
	    while(use_side<2){
		Node* node1=line->sides[use_side++];
		if(node1==node)continue;
		if(sibl_max<node1->min_size[dim])sibl_max=node1->min_size[dim];
	    };
	    use_side=1;
	};
	int new_parent_min_size=(sibl_max<new_min_size?new_min_size:sibl_max);

	if(new_parent_min_size!=node->parent->min_size[dim]){
	    UpdateMinSize(node->parent,dim,new_parent_min_size);
	};
	node->min_size[dim]=new_min_size;
    };


}

void Workspace_private::UpdateMinSize(Node* node,bool update_up)
{
    int new_min_size[2]={0,0};
    int side=0;
    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	Line* line=(Line*)item;
	for(;side<2;++side){
	    Node* sub=line->sides[side];
	    new_min_size[node->dim]+=sub->min_size[node->dim];
	    if(new_min_size[1-node->dim]<sub->min_size[1-node->dim])new_min_size[1-node->dim]=sub->min_size[1-node->dim];
	};
	new_min_size[node->dim]+=line->rect_wh[node->dim];
	side=1;
    };
    for(int dim=0;dim<2;++dim){
	if(update_up)UpdateMinSize(node,dim,new_min_size[dim]);
	else node->min_size[dim]=new_min_size[dim];
    };
}


void AssertSpaces(Node* node)
{
    for(int dim=0;dim<2;++dim){
	assert(node->rect_xy[dim]==node->edges[dim][0]->rect_xy[dim]+node->edges[dim][0]->rect_wh[dim]);

	assert(node->rect_wh[dim]==node->edges[dim][1]->rect_xy[dim]-node->rect_xy[dim]);
    };


    if(node->lines.next==&node->lines)return;

    int use_side=0;
    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	Line* line=(Line*)item;
	while(use_side<2){
	    Node* subnode=line->sides[use_side++];
	    assert(subnode->weight>0||subnode->GetSpace(node->dim)==0);
	    AssertSpaces(subnode);
	};
	use_side=1;
    };

    int space=0;

    use_side=0;
    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	Line* line=(Line*)item;
	while(use_side<2){
	    Node* subnode=line->sides[use_side++];
	    assert(subnode->weight>0||subnode->GetSpace(node->dim)==0);
	    space+=subnode->GetSpace(node->dim);
	};
	use_side=1;
    };
    assert(space==node->GetSpace(node->dim));
}

void Workspace_private::AssertIntegrity(Node* node)
{
    if(node->parent){
	assert(node->dim==1-node->parent->dim);
	for(int side=0;side<2;++side)assert(node->edges[node->dim][side]==node->parent->edges[node->dim][side]);
    };

    for(int dim=0;dim<2;++dim){
	Line* edge0=node->edges[dim][0];
	Line* edge1=node->edges[dim][1];
	assert(node->rect_xy[dim]==edge0->rect_xy[dim]+edge0->rect_wh[dim]);
	assert(node->rect_wh[dim]==edge1->rect_xy[dim]-node->rect_xy[dim]);
    };

    int min_size[2]={0,0};
    double weights=0;

    if(node->lines.next!=&node->lines){
	assert(!node->tile);
	Line* line0=(Line*)node->lines.next;
	Node* node0=line0->sides[0];
	for(int dim=0;dim<2;++dim)min_size[dim]=node0->min_size[dim];

	assert(node0->edges[node->dim][0]==node->edges[node->dim][0]);

	AssertIntegrity(node0);
	weights+=node0->weight;
	assert(node0->weight>0||node0->GetSpace(node->dim)==0);

	for(Item* item=line0;item!=&node->lines;item=item->next){
	    line0=(Line*)item;
	    assert(line0->parent==node);
	    assert(line0->sides[0]==node0);
	    assert(node0->edges[node->dim][1]==line0);
	    node0=line0->sides[1];
	    assert(node0->edges[node->dim][0]==line0);
	    min_size[node->dim]+=line0->rect_wh[node->dim];
	    min_size[node->dim]+=node0->min_size[node->dim];
	    if(min_size[1-node->dim]<node0->min_size[1-node->dim])min_size[1-node->dim]=node0->min_size[1-node->dim];
	    AssertIntegrity(node0);
	    weights+=node0->weight;
	    assert(node0->weight>0||node0->GetSpace(node->dim)==0);
	};
	assert(node0->edges[node->dim][1]==node->edges[node->dim][1]);
	assert(abs(weights-1)<1e-9);
    };
    for(int dim=0;dim<2;++dim){
	assert(min_size[dim]==node->min_size[dim]);
    };
}

void Workspace_private::AssertIntegrity()
{
    assert(root_node);
    assert(!root_node->parent);
    for(int dim=0;dim<2;++dim){
	for(int side=0;side<2;++side){
	    assert(root_node->edges[dim][side]=&root_lines[dim][side]);
	    assert(root_lines[dim][side].sides[1-side]=root_node);
	};
    };
    AssertIntegrity(root_node);
}

void Node::NormalizeWeights(bool tiny)
{
    if(lines.next==&lines)return;
    double weights=0;
    Line* line0=(Line*)lines.next;
    Node* node0=line0->sides[0];
    weights+=node0->weight;
    for(Item* item=line0;item!=&lines;item=item->next){
	weights+=((Line*)item)->sides[1]->weight;
    };
    assert(weights>0);
    node0->weight/=weights;
    for(Item* item=line0;item!=&lines;item=item->next){
	((Line*)item)->sides[1]->weight/=weights;
    };
}

void Workspace_private::AdjustSpaces(Node* node)
{
    for(int dim=0;dim<2;++dim){
	node->rect_xy[dim]=node->edges[dim][0]->rect_xy[dim]+node->edges[dim][0]->rect_wh[dim];
	node->rect_wh[dim]=node->edges[dim][1]->rect_xy[dim]-node->rect_xy[dim];
	assert(node->min_size[dim]<=node->rect_wh[dim]);
    };

    if(node->lines.next!=&node->lines){
	int dim=node->dim;
	int yx=node->edges[1-dim][0]->rect_xy[1-dim]+node->edges[1-dim][0]->rect_wh[1-dim];
	int hw=node->edges[1-dim][1]->rect_xy[1-dim]-yx;

	Node* first=((Line*)node->lines.next)->sides[0];

	double weights=first->weight;
	for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	    Line* line=(Line*)item;
	    line->rect_xy[1-dim]=yx;
	    line->rect_wh[1-dim]=hw;
	    Node* sub=line->sides[1];
	    weights+=sub->weight;
	};

	int line_xy=node->rect_xy[dim];

	double unused_weight=weights;
	int unused_space=node->GetSpace(dim);

	Node* prev=first;
	int dsp=0;
	for(Item* item=node->lines.next;;item=item->next){
	    if(unused_weight>0){
		dsp=int(0.5+unused_space*(prev->weight/unused_weight));
assert(prev->weight>0||dsp==0);
		unused_space-=dsp;
		unused_weight-=prev->weight;
	    }else{
		dsp=0;
		assert(unused_space==0);
	    };
	    assert(prev->weight>0||dsp==0);

	    line_xy+=prev->min_size[dim]+dsp;

	    if(item==&node->lines)break;

	    Line* line=(Line*)item;
	    assert(prev->edges[dim][1]==line);


	    line->rect_xy[dim]=line_xy;

	    line_xy+=line->rect_wh[dim];

	    AdjustSpaces(prev);
assert(prev->GetSpace(node->dim)==dsp);

	    prev=line->sides[1];
	};
	AdjustSpaces(prev);
assert(prev->GetSpace(node->dim)==dsp);
	assert(line_xy==node->edges[dim][1]->rect_xy[dim]);
    };
}


void Workspace_private::DeleteNode(Node* node)
{
    if(update_repaint_node==node){
	update_repaint_node=0;
    };
    if(node->lines.next!=&node->lines){
	Line* line0=(Line*)node->lines.next;
	DeleteNode(line0->sides[0]);
	for(Item* item=line0;item!=&node->lines;){
	    line0=(Line*)item;
	    item=item->next;
	    DeleteNode(line0->sides[1]);
	    free(line0);
	};
    };
    if(node->tile){
	((Workspace*)this)->cbDeleteTile(node->tile);
    };
    free(node);
}

Node* Workspace_private::CreateNode(Node* parent)
{
    Node* node=(Node*)malloc(sizeof(Node));
    assert(node);
    node->parent=parent;
    InitList(&node->lines);
    if(parent){
	node->dim=1-parent->dim;
	for(int side=0;side<2;++side){
	    node->edges[node->dim][side]=parent->edges[node->dim][side];
	    node->edges[1-node->dim][side]=0;
	};
    };
    node->tile=0;
    node->min_size[0]=node->min_size[1]=0;
    node->painted=false;
    return node;
}

void Workspace_private::UpdateAtNode(Node* node)
{
    Line* line=node->edges[1-node->dim][1];
    if(line->parent!=node->parent){
	UpdateNode(node);
	return;
    };
    assert(node==line->sides[0]);
    if(!node->painted||node->painted_bound<line->rect_xy[line->dim]+line->rect_wh[line->dim]){
	UpdateAtNode(line->sides[1]);
	UpdateNode(node);
    }else{
	UpdateNode(node);
	UpdateAtNode(line->sides[1]);
    };
}

void Workspace_private::UpdateNode(Node* node)
{
    if(node->lines.next!=&node->lines){
	Line* line=(Line*)node->lines.next;
	UpdateAtNode(line->sides[0]);
    }else{
	SDL_Rect rect;
	rect.x=node->rect_xy[0];
	rect.y=node->rect_xy[1];
	rect.w=node->rect_wh[0];
	rect.h=node->rect_wh[1];
	if(!node->tile||!node->tile->cbMove(surface,&rect)){
	    Bitmap bm;
	    bm.Init(surface);
	    Pixel pixel;
	    bm.SetPixel(pixel,(uint8_t)0,0,0,1);
	    for(int x=0;x<rect.w;++x)for(int y=0;y<rect.h;++y)bm.SetPixel(rect.x+x,rect.y+y,pixel);
	    bm.Free();
	};
    };
    node->painted=true;
    node->painted_bound=node->rect_xy[1-node->dim]+node->rect_wh[1-node->dim];
}

void Workspace::Update()
{
    if(update_repaint_node&&surface){
	UpdateNode(update_repaint_node);

	Bitmap bm;
	bm.Init(surface,1);
	Paint(&bm,update_repaint_node);
	bm.Free();
	SDL_Rect rect;
	rect.x=update_repaint_node->rect_xy[0];
	rect.y=update_repaint_node->rect_xy[1];
	rect.w=update_repaint_node->rect_wh[0];
	rect.h=update_repaint_node->rect_wh[1];
	((Workspace*)this)->cbDamage(surface,&rect);
	update_repaint_node=0;
    };
}

void Workspace_private::SetRepaintNode(Node* node)
{
    if(!node)return;
    if(!update_repaint_node){
	update_repaint_node=node;
	return;
    };

    for(Node* pnode0=update_repaint_node;pnode0;pnode0=pnode0->parent){
	for(Node* pnode1=node;pnode1;pnode1=pnode1->parent){
	    if(pnode0==pnode1){
		update_repaint_node=pnode0;
		return;
	    };
	};
    };
    assert(0);
}

void Workspace::PointerMotion(float x,float y)
{
    int xy[2]={(int)x,(int)y};

    Node* node=LocatePointerNode(last_pointer_motion);
    if(node&&node->tile){
	for(int dim=0;dim<2;++dim)last_pointer_motion[dim]=xy[dim];
	node->tile->cbPointerMotion(x-node->rect_xy[0],y-node->rect_xy[1]);
	return;
    };


    Node* repaint_node=0;
    if(selected_line){
	Line* line=selected_line;
	int dim=line->dim;

	if(xy[1-dim]<line->rect_xy[1-dim]||xy[1-dim]>=line->rect_xy[1-dim]+line->rect_wh[1-dim]){
	    selected_line=0;
	    return;
	};

	int new_xy=xy[dim]-selected_line_offset;

	int offset=new_xy-line->rect_xy[line->dim];
	if(offset==0)return;

	Line* fixers[2]={0,0};
	int old_spaces[2]={0,0};
	double old_weights[2]={0,0};

	Node* node=line->parent;

	if(line->fixed||!node){
	    if(abs(offset)<line->rect_wh[line->dim])return;
	    node=LocatePointerNode(xy);
	    bool valid=false;
	    while(node&&node->edges[dim][0]!=line&&node->edges[dim][1]!=line){
		node=node->parent;
	    };

	    for(Node* p=node;p;p=p->parent){
		if(p->parent==line->parent){
		    valid=true;
		    break;
		};
	    };
	    if(!valid){
		selected_line=0;
		return;
	    };
	};
	assert(node);

	if(node->parent&&node->dim!=dim){
	    node=node->parent;
	};
	for(int side=0;side<2;++side){
	    fixers[side]=node->edges[dim][side];
	};

	Item* line_item=(node==line->parent?line:&node->lines);
	Item* fixer_item[2]={&node->lines,&node->lines};

	int n_side_nodes[2]={1,1};
	if(node->dim!=dim||node->lines.next==&node->lines){
	    assert(!line->parent||line->fixed);
	    old_spaces[0]=old_spaces[1]=node->GetSpace(dim);
	    old_weights[0]=old_weights[1]=1;
	}else{
	    bool use_other_side0=true;
	    bool use_other_side1=true;
	    if(line_item==line){
		old_spaces[0]+=line->sides[0]->GetSpace(dim);
		old_weights[0]+=line->sides[0]->weight;
		old_spaces[1]+=line->sides[1]->GetSpace(dim);
		old_weights[1]+=line->sides[1]->weight;
		use_other_side0=false;
		use_other_side1=false;
	    };
	    if(line_item==line||line==fixers[1])for(Item* item=line_item->prev;item!=&node->lines;item=item->prev){
		Line* line0=(Line*)item;
		if(use_other_side0){
		    old_spaces[0]+=line0->sides[1]->GetSpace(dim);
		    old_weights[0]+=line0->sides[1]->weight;
		    use_other_side0=false;
		};
		if(line0->fixed){
		    fixer_item[0]=line0;
		    fixers[0]=line0;
		    break;
		};
		old_spaces[0]+=line0->sides[0]->GetSpace(dim);
		old_weights[0]+=line0->sides[0]->weight;
		++n_side_nodes[0];
	    };
	    if(line_item==line||line==fixers[0])for(Item* item=line_item->next;item!=&node->lines;item=item->next){
		Line* line1=(Line*)item;
		if(use_other_side1){
		    old_spaces[1]+=line1->sides[0]->GetSpace(dim);
		    old_weights[1]+=line1->sides[0]->weight;
		    use_other_side1=false;
		};
		if(line1->fixed){
		    fixer_item[1]=line1;
		    fixers[1]=line1;
		    break;
		};
		old_spaces[1]+=line1->sides[1]->GetSpace(dim);
		old_weights[1]+=line1->sides[1]->weight;
		++n_side_nodes[1];
	    };
	};

	if(new_xy<fixers[0]->rect_xy[dim]||new_xy>=fixers[1]->rect_xy[dim]+fixers[1]->rect_wh[dim]){
	    selected_line=0;
	    return;
	};

	if(line->fixed||!line->parent){
	    int side;
	    if(offset<0){
		if(old_spaces[0]+offset<line->rect_wh[dim]){
		    selected_line=0;
		    return;
		};
		side=0;
	    }else{
		if(old_spaces[1]-offset<line->rect_wh[dim]){
		    selected_line=0;
		    return;
		};
		side=1;
	    };
AssertIntegrity();
	    assert(node->edges[dim][1-side]==line||line->parent==node);


	    Line* new_line=(Line*)malloc(sizeof(Line));
	    assert(new_line);
	    new_line->dim=dim;
	    new_line->rect_xy[dim]=new_xy;
	    new_line->rect_wh[dim]=line->rect_wh[dim];
	    new_line->rect_xy[1-dim]=node->edges[1-dim][0]->rect_xy[1-dim]+node->edges[1-dim][0]->rect_wh[1-dim];
	    new_line->rect_wh[1-dim]=node->edges[1-dim][1]->rect_xy[1-dim]-new_line->rect_xy[1-dim];
	    new_line->fixed=false;
	    selected_line=new_line;

	    if(node->lines.next==&node->lines){
		if(node->dim!=dim){
		    assert(!node->parent);
		    node->dim=dim;
		};

		Node* node0=CreateNode(node);
		Node* node1=CreateNode(node);

		new_line->parent=node;
		InitItem(new_line,&node->lines);
		new_line->sides[0]=node0;
		new_line->sides[1]=node1;

		node0->edges[dim][0]=node->edges[dim][0];
		node0->edges[dim][1]=new_line;
		node1->edges[dim][0]=new_line;
		node1->edges[dim][1]=node->edges[dim][1];


		(side?node1:node0)->tile=node->tile;
		(side?node0:node1)->tile=cbCreateTile();

		if(node0->tile)node0->tile->node=node0;
		if(node1->tile)node1->tile->node=node1;

		node->tile=0;

		AdjustSpaces(node0);
		AdjustSpaces(node1);
		node0->weight=double(node0->GetSpace(dim))/(node0->GetSpace(dim)+node1->GetSpace(dim));
		node1->weight=double(node1->GetSpace(dim))/(node0->GetSpace(dim)+node1->GetSpace(dim));

		UpdateMinSize(node,dim,new_line->rect_wh[dim]);
		repaint_node=node;
	    }else if(node->dim!=dim){
		assert(node==root_node);

		Node* node0=CreateNode(0);
		node0->dim=dim;
		for(int d=0;d<2;++d)for(int s=0;s<2;++s){
		    root_lines[d][s].sides[1-s]=node0;
		    node0->SetEdge(d,s,&root_lines[d][s]);
		};
		node0->min_size[dim]=node->min_size[dim]+new_line->rect_wh[dim];
		node0->min_size[1-dim]=node->min_size[1-dim];

		Node* node1=CreateNode(node0);
		node1->tile=cbCreateTile();
		if(node1->tile)node1->tile->node=node1;

		new_line->parent=node0;
		InitItem(new_line,&node0->lines);
		new_line->sides[side]=node;
		new_line->sides[1-side]=node1;

		node->parent=node0;

		node1->SetEdge(dim,side,new_line);
		node1->SetEdge(dim,1-side,node0->edges[dim][1-side]);

		node->SetEdge(dim,1-side,new_line);
		node->SetEdge(dim,side,node0->edges[dim][side]);
		for(int side=0;side<2;++side){
		    node->SetEdge(1-dim,side,node0->edges[1-dim][side]);
		};


		root_node=node0;

		AdjustSpaces(node1);
		AdjustSpaces(node);
		node1->weight=double(node1->GetSpace(dim))/(node1->GetSpace(dim)+node->GetSpace(dim));
		node->weight=double(node->GetSpace(dim))/(node1->GetSpace(dim)+node->GetSpace(dim));
		AdjustSpaces(node0);

		repaint_node=root_node;

	    }else{
		double new_weight=old_weights[side]*(abs(offset)-line->rect_wh[dim])/old_spaces[side];
		double multiplier=double(old_spaces[side]-abs(offset))/old_spaces[side];

		Item* fixer=line_item;

		while(true){
		    fixer=(side?fixer->next:fixer->prev);
		    if(fixer==&node->lines)break;
		    Line* line1=(Line*)fixer;
		    if(line1->fixed)break;
		    Node* tail=line1->sides[side];
		    tail->weight*=multiplier;
		};

		Node* node0;
		if(line->parent==node){
		    node0=line->sides[side];
		}else{
		    Line* line1=(Line*)(side?node->lines.next:node->lines.prev);
		    node0=line1->sides[1-side];
		};

		assert(node0->edges[dim][1-side]==line);

		Node* node1=CreateNode(node);
		node1->tile=cbCreateTile();
		if(node1->tile)node1->tile->node=node1;

		node0->weight*=multiplier;
		node1->weight=new_weight;

		new_line->sides[side]=node0;
		new_line->sides[1-side]=node1;
		new_line->parent=node;
		InitItem(new_line,side?line_item->next:line_item);

		node1->edges[dim][side]=new_line;
		node1->edges[dim][1-side]=line;
		node0->SetEdge(dim,1-side,new_line);

		if(line->sides[side]==node0)line->sides[side]=node1;

		UpdateMinSize(node,dim,node->min_size[dim]+new_line->rect_wh[dim]);

		AdjustSpaces(node);
		node->NormalizeWeights();

		repaint_node=node;

	    };

	    line=new_line;

	}else{

	    assert(line->parent==node);

	    bool do_delete=false;
	    int side;

	    if(new_xy<fixers[0]->rect_xy[dim]+fixers[0]->rect_wh[dim]){
		do_delete=true;
		side=0;
	    }else if(new_xy>=fixers[1]->rect_xy[dim]){
		do_delete=true;
		side=1;
	    };


	    if(do_delete){
		selected_line=0;

		int old_space=old_spaces[1-side];
		int new_space=old_space+(1-2*side)*(line->rect_xy[dim]-fixers[side]->rect_xy[dim]);
		assert(new_space>0);
		double multiplier;
		double lot;
		if(old_space>0){
		    multiplier=new_space/old_space;
		}else{
		    Line* line0=(Line*)node->lines.next;
		    double all_weights=line0->sides[0]->weight;
		    int all_spaces=line0->sides[0]->GetSpace(dim);
		    for(Item* item=line0;item!=&node->lines;item=item->next){
			line0=(Line*)item;
			all_weights+=line0->sides[1]->weight;
			all_spaces+=line0->sides[1]->GetSpace(dim);
		    };
		    lot=all_spaces/all_weights;
		};


		for(Item* item=line;item!=fixer_item[1-side];item=item->prevnext(1-side)){
		    Line* line0=(Line*)item;
		    Node* node0=line->sides[1-side];

		    if(old_space>0)node0->weight*=multiplier;
		    else if(lot>0)node0->weight=new_space/lot/n_side_nodes[1-side];
		    else node0->weight=1;
		};

		Node* pull_node=line->sides[1-side];
		pull_node->SetEdge(dim,side,fixers[side]);
		if(fixers[side]->parent==node){
		    fixers[side]->sides[1-side]=pull_node;
		};

		for(Item* item=line;item!=fixer_item[side];){
		    Line* line0=(Line*)item;
		    item=item->prevnext(side);
		    Node* node0=line0->sides[side];

		    DeleteNode(node0);
		    FreeItem(line0);
		    free(line0);
		};

		if(node->lines.next==&node->lines){
		    //pull_node is the last remaining subnode in node
		    UpdateMinSize(node,0,pull_node->min_size[0]);
		    UpdateMinSize(node,1,pull_node->min_size[1]);
		    if(pull_node->lines.next==&pull_node->lines){
			node->tile=pull_node->tile;
			if(node->tile)node->tile->node=node;
			pull_node->tile=0;
			DeleteNode(pull_node);

			AdjustSpaces(node);
			repaint_node=node;

		    }else{
			if(node->parent){
			    //replacing node with pull_node subs
			    Node* pnode=node->parent;
			    Item* insert_lead;
			    Line* upline1=node->edges[1-dim][1];
			    if(upline1->parent==pnode){
				insert_lead=upline1;
			    }else{
				insert_lead=&pnode->lines;
			    };

			    Node* side_nodes[2]={0,0};
			    while(pull_node->lines.next!=&pull_node->lines){
				Line* line0=(Line*)pull_node->lines.next;
				FreeItem(line0);
				InitItem(line0,insert_lead);
				line0->parent=pnode;
				for(int side=0;side<2;++side){
				    if(side==0&&side_nodes[0])continue;
				    side_nodes[side]=line0->sides[side];
				    side_nodes[side]->parent=pnode;
				    side_nodes[side]->weight*=node->weight;
				};
			    };
			    for(int side=0;side<2;++side){
				Line* pline=node->edges[1-dim][side];
				assert(side_nodes[side]->edges[1-dim][side]==pline);
				if(pline->parent==pnode){
				    assert(pline->sides[1-side]==node);
				    pline->sides[1-side]=side_nodes[side];
				};
			    };

			    DeleteNode(pull_node);
			    DeleteNode(node);
			    AdjustSpaces(pnode);
			    repaint_node=pnode;

			}else{
			    assert(node==root_node);
			    root_node=pull_node;
			    root_node->parent=0;
			    for(int d=0;d<2;++d)for(int s=0;s<2;++s){
				root_lines[d][s].sides[1-s]=root_node;
			    };
			    DeleteNode(node);
			    AdjustSpaces(root_node);
			    repaint_node=root_node;
			};

		    };
		}else{
		    UpdateMinSize(node);
		    AdjustSpaces(node);
		    node->NormalizeWeights();
		    repaint_node=node;

		};

	    }else{


		if(offset<-old_spaces[0])offset=-old_spaces[0];
		if(offset>old_spaces[1])offset=old_spaces[1];

		if(offset==0)return;

		assert(old_spaces[0]+old_spaces[1])>0;

		double price=double(old_weights[0]+old_weights[1])/(old_spaces[0]+old_spaces[1]);
		double delta=abs(offset)*price;
		double multiplier;

		for(int side=0;side<2;++side){
		  if(old_spaces[side]>0){
		    multiplier=double(old_spaces[side]+offset*(1-2*side))/old_spaces[side];
		  }else{
		  };
		  for(Item* item=line;item!=&node->lines;item=(side?item->next:item->prev)){
		    Line* line1=(Line*)item;
		    if(line1->fixed)break;
		    Node* node1=line1->sides[side];
		    if(old_spaces[side]>0){
			node1->weight*=multiplier;
		    }else{
			node1->weight+=delta/n_side_nodes[side];
		    };
		  };
		};
		AdjustSpaces(node);
		node->NormalizeWeights(true);
		repaint_node=node;

	    };

	};
    };

if(repaint_node){
    AssertIntegrity();
    SetRepaintNode(repaint_node);
};


    for(int dim=0;dim<2;++dim)last_pointer_motion[dim]=xy[dim];
}

void Workspace::PointerButton(uint32_t button,uint32_t state)
{
    Node* node=LocatePointerNode(last_pointer_motion);
    if(node&&node->tile){
	node->tile->cbPointerButton(button,state);
	return;
    };

    Line* repaint_line=0;

    if(button==BTN_LEFT&&state==1){
	selected_line=LocatePointerLine(last_pointer_motion);
	if(selected_line){
	    selected_line_offset=last_pointer_motion[selected_line->dim]-selected_line->rect_xy[selected_line->dim];
	};
    }else if(button==BTN_RIGHT&&state==1){
	//toggles flag 'fixed' on lines
	if(selected_line)return;
	Line* line=LocatePointerLine(last_pointer_motion);
	if(line&&line->parent){
	    line->fixed=!line->fixed;
	    repaint_line=line;
	};
    }else if(button==BTN_LEFT&&state==0){
	selected_line=0;

    };

    if(repaint_line&&update_repaint_node){
	for(Node* pnode=repaint_line->parent;pnode;pnode=pnode->parent){
	    if(pnode==update_repaint_node){
		repaint_line=0;
		break;
	    };
	};
    };

    if(repaint_line&&surface){
	Update();
	Bitmap bm;
	bm.Init(surface,1);
	Paint(&bm,repaint_line);
	bm.Free();
	SDL_Rect rect;
	rect.x=repaint_line->rect_xy[0];
	rect.y=repaint_line->rect_xy[1];
	rect.w=repaint_line->rect_wh[0];
	rect.h=repaint_line->rect_wh[1];
	((Workspace*)this)->cbDamage(surface,&rect);
    };
}

#include "parsing.h"

bool Workspace_private::SaveNode(Node* node,int shift,char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"<node weight="))return false;
    int len=strfromd(p1,end-p1,"%.8f",node->weight);
    if(len>=end-p1)return false;
    p1+=len;
    if(!PrintString(p1,end,">"))return false;
    if(node->tile){
	if(!PrintString(p1,end,"<tile>"))return false;
	if(!((Workspace*)this)->cbSaveTile(p1,end,node->tile))return false;
	if(!PrintString(p1,end,"</tile>"))return false;
    }else{
	bool use_side0=1;
	for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
	    Line* line=(Line*)item;
	    if(use_side0&&!SaveNode(line->sides[0],shift+1,p1,end))return false;
	    if(!PrintString(p1,end,"<line rect_wh="))return false;
	    if(!Print_int32_Base10(p1,end,line->rect_wh[node->dim]))return false;
	    if(line->fixed&&!PrintString(p1,end," fixed"))return false;
	    if(!PrintString(p1,end,">"))return false;
	    use_side0=0;
	    if(!SaveNode(line->sides[1],shift+1,p1,end))return false;
	};
    };
    if(!PrintString(p1,end,"</node>"))return false;
    p=p1;
    return true;
}

bool Workspace::Save(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"<workspace root_dim="))return false;
    if(!PrintString(p1,end,root_node->dim?"1>":"0>"))return false;
    if(!SaveNode(root_node,0,p1,end))return false;
    if(!PrintString(p1,end,"</workspace>\n"))return false;
    p=p1;
    return true;
}

bool Workspace_private::LoadNode(Node* node,const char* &p,const char* end)
{
    const char* p1=p;
    if(!ParseString(p1,end,"<node weight="))return false;
    char* p2=(char*)p1;
    node->weight=strtod(p1,&p2);
    if(p2==p1)return false;
    p1=p2;
    if(!ParseString(p1,end,">"))return false;
    ParseSpace(p1,end);
    if(ParseString(p1,end,"<tile>")){
	node->tile=((Workspace*)this)->cbLoadTile(p1,end);
	if(!node->tile)return false;
	node->tile->node=node;
	node->min_size[0]=0;
	node->min_size[1]=0;
	ParseSpace(p1,end);
	if(!ParseString(p1,end,"</tile>"))return false;
    }else{
	Node* node0=CreateNode(node);
	bool inserted_node0=false;
	if(!LoadNode(node0,p1,end)){DeleteNode(node0);return false;}
	ParseSpace(p1,end);
	const char* p0=p1;
	while(ParseString(p1,end,"<line rect_wh=")){
	    uint32_t line_size;
	    bool line_fixed=false;
	    if(Parse_uint32_Base10(p1,end,&line_size)){
		ParseSpace(p1,end);
		if(ParseString(p1,end,"fixed"))line_fixed=true;
		ParseSpace(p1,end);
		if(ParseString(p1,end,">")){
		    ParseSpace(p1,end);
		    Node* node1=CreateNode(node);
		    if(LoadNode(node1,p1,end)){
			Line* line=(Line*)malloc(sizeof(Line));
			assert(line);
			line->dim=node->dim;
			line->rect_wh[line->dim]=line_size;
			line->fixed=line_fixed;
			line->sides[0]=node0;
			line->sides[1]=node1;
			line->parent=node;
			InitItem(line,&node->lines);
			node0->SetEdge(node->dim,1,line);
			node1->SetEdge(node->dim,0,line);
			inserted_node0=true;
			node0=node1;
			//...
			continue;
		    };
		    DeleteNode(node1);
		    if(!inserted_node0)DeleteNode(node0);
		    return false;
		};
	    };
	    assert(false);
	};
	assert(inserted_node0);
    };
    if(!ParseString(p1,end,"</node>"))return false;
    p=p1;
    return true;
}

bool Workspace::Load(const char* &p,const char* end)
{
    const char* p1=p;
    Workspace tmp;
    int root_dim;
    if(!ParseString(p1,end,"<workspace root_dim="))return false;
    if(ParseString(p1,end,"1>")){
	root_dim=1;
    }else{
	if(!ParseString(p1,end,"0>"))return false;
	root_dim=0;
    };
    ParseSpace(p1,end);
    Node* new_root=CreateNode(0);
    new_root->dim=root_dim;
    if(LoadNode(new_root,p1,end)){
	ParseSpace(p1,end);
	if(ParseString(p1,end,"</workspace>")){
	    DeleteNode(root_node);
	    selected_line=0;
	    root_node=new_root;
	    update_repaint_node=root_node;
	    for(int dim=0;dim<2;++dim)for(int side=0;side<2;++side){
		root_node->SetEdge(dim,side,&root_lines[dim][side]);
	    };
	    if(Resize()){
		AssertIntegrity();
	    };
	    p=p1;
	    return true;
	};
    };
    DeleteNode(new_root);
    return false;
};

WorkspaceTile* Workspace::GetNext(WorkspaceTile* tile,bool side)
{
    Node* node=(tile?tile->node:0);
    if(!node){
	node=root_node;
	goto GetFirst;
    };
    while(true){
	while(true){
	    if(!node->parent)return 0;
	    Line* line=node->edges[1-node->dim][side];
	    if(line->parent==node->parent){
		node=line->sides[side];
		break;
	    };
	    node=node->parent;
	};
	GetFirst:
	while(node->lines.next!=&node->lines){
	    Line* line=(Line*)(side?node->lines.next:node->lines.prev);
	    node=line->sides[1-side];
	};
	if(node->tile)return node->tile;
    };
}

WorkspaceTile* Workspace::GetNext(WorkspaceTile* tile,int dim,int side)
{
    assert((dim==0||dim==1)&&(side==0||side==1));
    if(!tile)return GetNext(0,side);
    Node* node=tile->node;

    int origin=node->rect_xy[1-dim]+node->rect_wh[1-dim]/2;
    while(true){
        if(!node->parent)return 0;
	if(node->parent->dim==dim)break;
	node=node->parent;
    };
    assert(node->dim==1-dim);

    Line* line=node->edges[dim][side];
    node=line->sides[side];
    if(!node)return 0;

    while(!node->lines.Empty()){
	Line* line;
	if(node->dim==dim){
	    line=(Line*)(side?node->lines.next:node->lines.prev);
	    node=line->sides[1-side];
	}else{
	    line=0;
	    for(Item* item=node->lines.next;item!=&node->lines;item=item->next){
		Line* line0=(Line*)item;
		if(line0->rect_xy[1-dim]+initial_boundary_size/2<origin)line=line0;
	    };
	    if(line){
		node=line->sides[1];
	    }else{
		line=(Line*)node->lines.next;
		node=line->sides[0];
	    };
	};
    };
    return node->tile;
}

void Workspace::SwapTiles(WorkspaceTile* tile0,WorkspaceTile* tile1)
{
    if(tile0==tile1)return;
    assert(tile0&&tile1);

    Node* node0=tile0->node;
    Node* node1=tile1->node;

    assert(node0&&node1&&node0->tile==tile0&&node1->tile==tile1);
    node0->tile=tile1;
    node1->tile=tile0;
    tile0->node=node1;
    tile1->node=node0;

    SDL_Rect rect0,rect1;
    rect0.x=node0->rect_xy[0];
    rect0.y=node0->rect_xy[1];
    rect0.w=node0->rect_wh[0];
    rect0.h=node0->rect_wh[1];
    rect1.x=node1->rect_xy[0];
    rect1.y=node1->rect_xy[1];
    rect1.w=node1->rect_wh[0];
    rect1.h=node1->rect_wh[1];
    tile0->cbMove(0,0);
    tile1->cbMove(surface,&rect0);
    tile0->cbMove(surface,&rect1);
}
