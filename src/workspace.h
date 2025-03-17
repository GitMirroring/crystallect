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
#ifndef Graniar_Crystallect_Workspace_H
#define Graniar_Crystallect_Workspace_H

#include "Bitmap.h"
#include "Item.h"

#include <SDL2/SDL.h>

struct Workspace;
struct WorkspaceTile;

enum{
    BTN_LEFT=SDL_BUTTON_LEFT,
    BTN_RIGHT=SDL_BUTTON_RIGHT,
};

enum{
    mode_None,
    mode_Start,
    mode_Move,
};

struct Node;


struct Line:Item{
    Node* parent;
    Node* sides[2];
    int dim;
    int rect_xy[2];
    int rect_wh[2];
    bool fixed;
    int painted_xy;
};


struct Node{
    WorkspaceTile* tile;
    Node* parent;
    Line* edges[2][2];
    Item lines;
    int dim;
    int min_size[2];
    int rect_xy[2];
    int rect_wh[2];

    double weight;

    int painted_bound;
    bool painted;

    int GetSpace(int dim)const
    {
	return rect_wh[dim]-min_size[dim];
    }

    void SetEdge(int dim,int side,Line* edge)
    {
	edges[dim][side]=edge;
	if(dim==this->dim){
	    Item* item=(side?lines.prev:lines.next);
	    if(item!=&lines){
		Line* line=(Line*)item;
		Node* sub=line->sides[side];
		sub->SetEdge(dim,side,edge);
	    };
	}else{
	    int use_side=0;
	    for(Item* item=lines.next;item!=&lines;item=item->next){
		Line* line=(Line*)item;
		while(use_side<2){
		    Node* sub=line->sides[use_side++];
		    sub->SetEdge(dim,side,edge);
		};
		use_side=1;
	    };
	};
    }

    void NormalizeWeights(bool tiny=false);
};

struct Workspace_private{
    Line root_lines[2][2];
    Node* root_node;
    SDL_Surface* surface;
    SDL_Rect rect;

    Line* selected_line;
    int selected_line_offset;

    int last_pointer_motion[2];

    Node* update_repaint_node;

    bool Resize();
    void Paint(Bitmap*,Line*,bool roots=false,int side=0);
    void Paint(Bitmap*,Node*);
    void Paint(Bitmap*);
    void InitRoots();
    void GetMinSize(Node*,int (&wh)[2]);
    void GetMinSize(int (&wh)[2]);
    void LocatePointer(Line* (&res_lines)[2],Node* &res_node,Node*,const int(&xy)[2]);
    void LocatePointer(Line* ( &res_lines)[2],Node* &res_node,const int(&xy)[2]);
    Line* LocatePointerLine(const int(&xy)[2]);
    Line* LocatePointerLine(Node*,const int(&xy)[2]);
    Node* LocatePointerNode(Node*,const int(&xy)[2]);
    Node* LocatePointerNode(const int(&xy)[2]);

    Node* InsertLine(Node* node,int dim,int side,int xy,int wh);

    void UpdateMinSize(Node* node,int dim,int new_min_size);
    void UpdateMinSize(Node* node,bool update_up=true);
    void AdjustSpaces(Node*);

    void DeleteNode(Node*);
    Node* CreateNode(Node* parent);

    bool SaveNode(Node* node,int shift,char* &p,const char* end);
    bool LoadNode(Node* node,const char* &p,const char* end);

    void AssertIntegrity(Node*);
    void AssertIntegrity();

    void SetRepaintNode(Node* node);

    void UpdateAtNode(Node*);
    void UpdateNode(Node*);
};

struct WorkspaceTile_private{
    SDL_Rect rect;
    Node* node;
};

struct Workspace:Workspace_private{
    void Init();
    void Free();
    bool Move(SDL_Surface*,SDL_Rect* rect);
    void PointerMotion(float x,float y);
    void PointerButton(uint32_t button,uint32_t state);
    void Update();//to flush a batch of insignificant changes
    WorkspaceTile* GetNext(WorkspaceTile*,bool side);//obsolete
    WorkspaceTile* GetNext(WorkspaceTile*,int dim,int side);
    void SwapTiles(WorkspaceTile*,WorkspaceTile*);

    WorkspaceTile* cbCreateTile();
    void cbDeleteTile(WorkspaceTile*);

    bool Save(char* &p,const char* end);
    bool Load(const char* &p,const char* end);

    bool cbSaveTile(char* &p,const char* end,WorkspaceTile*);
    WorkspaceTile* cbLoadTile(const char* &p,const char* end);

    void cbDamage(SDL_Surface*,SDL_Rect*);
};

struct WorkspaceTile:WorkspaceTile_private{
    bool cbMove(SDL_Surface*,SDL_Rect*);//NULLs mean it has to store its image elsewhere if needs, otherwise can simply copy from previous location

    bool cbPaint(Bitmap*,SDL_Rect*);
    void cbPointerMotion(float x,float y);
    void cbPointerButton(uint32_t button,uint32_t state);
};

#endif
