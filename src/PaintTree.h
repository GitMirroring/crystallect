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
#ifndef Graniar_PaintTree_H
#define Graniar_PaintTree_H
#include "Item.h"

#include <SDL2/SDL.h>

struct PaintTree;

struct PaintTreeNode{
    PaintTreeNode* parent;
    PaintTreeNode* last_selected_sub;
    Item from_parent;
    Item subs;
    int n_symbols;
    int text_n_pixels;
    int subs_shift_lines;
    int n_lines;
    int xy[2];
    int wh[2];
    void* user_data;
    bool input;
    uint8_t bg_color;
    uint8_t bg_sel_color;
    uint8_t bg_tar_color;
    uint8_t subs_boundary_color;
    bool cycled_move;
    bool hiding;
    bool selectable;
    bool subs_seltar;
    bool visible;//depends on hiding and current selection
    char* text_chars(){return (char*)(void*)(this+1);}
    uint8_t* text_colors(){return (uint8_t*)text_chars()+n_symbols;}
    void Init(PaintTreeNode*,int n_symbols);
    PaintTreeNode* CreateSub(int n_symbols);
//    bool selectable()const;
    Item* subs_edge();
};

void Delete(PaintTreeNode* &);

struct PaintTree{
    PaintTreeNode root;
    PaintTreeNode* _selected;
    PaintTreeNode* _targeted;
    PaintTreeNode* selected(){return _selected;}
    PaintTreeNode* targeted(){return _targeted;}
    int line_height;
    int offset[2];
    int wh[2];
    int n_colors;
    SDL_Color* colors;
    bool need_calc_geometry;
    void Init();
    void Clear(PaintTreeNode*,std::function<void(void*)> cb_release_user_data);
    void Clear(std::function<void(void*)> cb_release_user_data=nullptr);
    void Free();
    PaintTreeNode* CreateNode(PaintTreeNode* parent,int n_symbols);

    bool IsHiding(PaintTreeNode*);
    void CalcGeometry(void* font_face,PaintTreeNode*,int dx,int dy);
    void CalcGeometry(void* font_face,int w,int h);
    void UpdateOffsets();
    bool UpdateVisibility(PaintTreeNode*);
    bool UpdateVisibility();

    void PaintShift(void* bitmap,int x,int y,int w,int h,int shift_w,int shift_h,
		    uint8_t lt,uint8_t rt,uint8_t ltup,uint8_t rtup,uint8_t ltdn,uint8_t rtdn,int offset_x,int offset_y);
    void PaintLine(void* font_face,void* bitmap,int x,int y,int w,int h,PaintTreeNode*,
		   uint8_t bg,uint8_t up,uint8_t dn,int offset_x,int offset_y);
    int Paint(void* font_face,void* bitmap,int x,int y,int w,int h,PaintTreeNode*,int offset_x,int offset_y,uint8_t up_color,
	      bool selected_ancestor=false,bool targeted_ancestor=false);
    int Paint(void* font_face,void* bitmap,int x,int y,int w,int h);

    PaintTreeNode* GetNext(PaintTreeNode* parent,PaintTreeNode* prev,int side);

    void UpdateSelTar(PaintTreeNode* new_selected,PaintTreeNode* new_targeted);
    void UpdateSelTar(PaintTreeNode* node){UpdateSelTar(node,node);}

    bool MoveUp(bool target_only=false);
    bool MoveDn(bool target_only=false);
    bool MoveLt(bool target_only=false);
    bool MoveRt(bool target_only=false);
    bool SelectByClick(int x,int y,bool target_only=false);
    PaintTreeNode* LocateSelectable(int x,int y);
    void Validate();
};

#endif
