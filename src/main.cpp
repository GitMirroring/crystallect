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
#include "parsing.h"

#include "aggregator.h"
#include "axiom-editor.h"
#include "Font.h"
#include "workspace.h"

#include <ctype.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include <SDL2/SDL.h>
//#include <SDL2/SDL_image.h>
#include <SDL2/SDL_syswm.h>
#include <SDL2/SDL_ttf.h>

#include "utils.h"

const char* version="0.0.1";
const char* save_filename=0;
const char* filename_code_cpp="generated.cpp";
const char* filename_code_h="generated.h";
const char* filename_code_include=0;
const char* filename_keylog=0;

//const char* fontfile_mono="/usr/share/fonts/liberation-fonts/LiberationMono-Regular.ttf";
//const char* fontfile_sans="/usr/share/fonts/liberation-fonts/LiberationSans-Regular.ttf";
const char* fontfile_mono="fonts/mono.ttf";
const char* fontfile_sans="fonts/sans.ttf";

const char* printscreen_prefix="crystallect-screenshot-";

const bool use_fixed_size=false;
const bool use_test=false;
bool use_keylog=false;
int keylog_skip_last=0;
bool keylog_readonly=false;

const int fixed_size[2]={128,128};

char loaded_notice[0x1000]="";

int prev_font_height=32;
int _font_height=32;
TTF_Font* font_subsystem=0;

int line_height_sans=0;
int line_height_mono=0;

int next_tile_id=0;

bool shift_pressed[2]={0,0};
bool ctrl_pressed[2]={0,0};
bool alt_pressed[2]={0,0};


FT_Face GetFontSans()
{
    static FT_Face font_sans=0;
    if(!font_sans){
	font_sans=LoadFont(fontfile_sans);
	assert(font_sans);
	if(!SetFontSize(font_sans,_font_height,_font_height))assert(0);
	line_height_sans=font_sans->size->metrics.height/64;
    };

    return font_sans;
}

FT_Face GetFontMono()
{
    static FT_Face font_mono=0;
    if(!font_mono){
	font_mono=LoadFont(fontfile_mono);
	assert(font_mono);
	if(!SetFontSize(font_mono,_font_height,_font_height))assert(0);
	line_height_mono=font_mono->size->metrics.height/64;
    };

    return font_mono;
}

void RefreshFont()
{
    if(TTF_WasInit()){
	if(font_subsystem){
	    TTF_CloseFont(font_subsystem);
	    font_subsystem=0;
	};
    };

    FT_Face face=GetFontSans();
    if(!SetFontSize(face,_font_height,_font_height))assert(0);
    line_height_sans=face->size->metrics.height/64;
    face=GetFontMono();
    if(!SetFontSize(face,_font_height,_font_height))assert(0);
    line_height_mono=face->size->metrics.height/64;
}


int PaintText(Bitmap* bitmap,int x,int y,int w,int h,const char* text,const SDL_Color color)
{
    FT_Face font_face=GetFontSans();
    brightness ink_rgba[4]={color.r/255.0,color.g/255.0,color.b/255.0,color.a/255.0};
    int len=strlen(text);
    return RenderText(font_face,len,text,[&](int i,int dx,int dy,uint8_t alpha){
	if(dx>=0&&dx<w&&dy>=0&&dy<h){
	    Pixel pixel;
	    brightness rgba[4];
	    bitmap->GetPixel(pixel,x+dx,y+dy);
	    bitmap->GetPixel(rgba[0],rgba[1],rgba[2],rgba[3],pixel);
	    for(int i=0;i<3;++i){
		rgba[i]=(ink_rgba[i]*alpha+rgba[i]*(255-alpha))/255;
	    };

	    bitmap->SetPixel(pixel,rgba[0],rgba[1],rgba[2],1.0);
	    bitmap->SetPixel(x+dx,y+dy,pixel);
	}else{
//LOG("RenderText: dx=%d/%d,dy=%d/%d",dx,w,dy,h)ENDL
//	    assert(dx>=0&&dy>=0);
//	}else{
//LOG("RenderText: dx=%d/%d,dy=%d/%d",dx,w,dy,h)ENDL
	};
    });
}


int PaintText(Bitmap* bitmap,SDL_Rect* rect,const char* text,const SDL_Color color)
{
    return PaintText(bitmap,rect->x,rect->y,rect->w,rect->h,text,color);
}

enum{
    mode_AxiomEditor,
    mode_Aggregator,
    mode_AggregatorConseqs,
    mode_ChooseMaster,
    mode_PortCode,
    modeCount
};

const char* mode_names[modeCount]={"Axiom","Aggregator","AggregatorConseqs","ChooseMaster","PortCode"};

struct WorkspaceTileImpl:WorkspaceTile,Item{
    int id;
    int last_pointer_motion[2];

    SDL_Surface* surface;
    SDL_Rect rect;

    Aggregator* aggregator;
    AxiomEditor* axiom_editor;

    WorkspaceTileImpl* master;
    Item from_master;
    Item slaves;

    InputLine input;

    int mode;
    int mode_selected;
    bool menu;

    int loaded_master_id;

    int page;
    int port_id;

    bool need_repaint;

    char text[256];

    void Repaint1();
    void NeedRepaintWithSlaves();
};

Workspace workspace;
Item tiles;

SDL_Surface* workspace_surface=0;
SDL_Window* window=0;
int workspace_surface_size[2]={0,0};
int workspace_size[2]={0,0};

bool test_need_delay=false;

WorkspaceTileImpl* focus=0;

WorkspaceTileImpl* master_seeker=0;


void PaintMenu(WorkspaceTileImpl* tile,SDL_Surface* surface,SDL_Rect* rect)
{
    Bitmap bm;
    bm.Init(surface);

    SDL_Color ink_caption={0,0,0,255};

    SDL_Color ink={0,0,0,255};

    Pixel bg_line;
    Pixel bg_foot;
    Pixel bg_caption;
    Pixel bg_selected;


    bm.SetPixel(bg_line,(uint8_t)240,240,240,0);
    bm.SetPixel(bg_foot,(uint8_t)192,192,192,0);
    if(tile==focus){
	bm.SetPixel(bg_caption,(uint8_t)192,192,255,0);
    }else{
	bm.SetPixel(bg_caption,(uint8_t)128,128,192,0);
    };

    bm.SetPixel(bg_selected,(uint8_t)192,192,255,0);

    int offset=0;

    SDL_Rect line_rect=*rect;
    line_rect.h=line_height_sans;

    {
	if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;

	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,line_rect.h,bg_caption);

	char caption[256];
	snprintf(caption,sizeof(caption),"Menu (id=%d)",tile->id);

	SDL_Rect dstrect=line_rect;

	PaintText(&bm,&dstrect,caption,ink_caption);

	line_rect.y+=line_height_sans;
	offset+=line_height_sans;
    }
    line_rect.h=line_height_sans;

    for(int i=0;i<modeCount;++i){

	if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;
	if(line_rect.h<=0)break;

	Pixel bg=(i==tile->mode_selected?bg_selected:bg_line);

	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,line_rect.h,bg);

	SDL_Rect dstrect=line_rect;
	PaintText(&bm,&dstrect,mode_names[i],ink);

	line_rect.y+=line_height_sans;
	offset+=line_height_sans;
    };

    if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;

    if(line_rect.y<rect->y+rect->h){
	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,rect->h-(line_rect.y-rect->y),bg_foot);
    };

    bm.Free();
}


void PaintAxioms2(WorkspaceTileImpl* tile,SDL_Surface* surface,SDL_Rect* rect)
{
    AxiomEditor* editor=tile->axiom_editor;
    assert(editor);

    FT_Face font_face=GetFontSans();

    Bitmap bm;
    bm.Init(surface);

    SDL_Color ink_caption={0,0,0,255};

    SDL_Color ink={0,0,0,255};
    SDL_Color ink_forked={128,128,255,255};
    SDL_Color ink_someways={128,128,128,255};
    SDL_Color ink_never={255,0,0,255};

    Pixel bg_line;
    Pixel bg_foot;
    Pixel bg_caption;

    bm.SetPixel(bg_line,(uint8_t)240,240,240,0);
    bm.SetPixel(bg_foot,(uint8_t)192,192,192,0);
    if(tile==focus){
	bm.SetPixel(bg_caption,(uint8_t)192,192,255,0);
    }else{
	bm.SetPixel(bg_caption,(uint8_t)128,128,192,0);
    };


    int offset=0;

    SDL_Rect line_rect=*rect;
    line_rect.h=line_height_sans;

    {
	if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;

	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,line_rect.h,bg_caption);


	char caption[256];
	snprintf(caption,sizeof(caption),"Axioms (id=%d,step=%d)",tile->id,editor->step);

	SDL_Rect dstrect=line_rect;

	PaintText(&bm,&dstrect,caption,ink_caption);

	line_rect.y+=line_height_sans;
	offset+=line_height_sans;

    }
    int dy=editor->paint.Paint(font_face,&bm,rect->x,rect->y+line_height_sans,rect->w,rect->h-line_height_sans);

    PaintTreeNode* node=editor->paint.selected();
    if(node&&node==editor->paint.targeted()&&node->input){
	SDL_Rect input_rect;
	assert(node->xy[0]>=editor->paint.offset[0]&&node->xy[1]>=editor->paint.offset[1]);
	input_rect.x=rect->x+node->xy[0]-editor->paint.offset[0];
	input_rect.y=rect->y+line_height_sans+node->xy[1]-editor->paint.offset[1];
	input_rect.w=rect->x+rect->w-input_rect.x;
	input_rect.h=node->wh[1];
//LOG("input: x=%d,y=%d,w=%d,h=%d",input_rect.x,input_rect.y,input_rect.w,input_rect.h)ENDL
	tile->input.Paint(&bm,&input_rect,GetFontSans(),editor->paint.line_height);
//assert(0);
    };

    int foot=line_height_sans+dy;

    if(foot<rect->h){
	bm.FillRect(rect->x,rect->y+foot,rect->w,rect->h-foot,bg_foot);
    };
    bm.Free();

}


void PaintAggregator2(WorkspaceTileImpl* tile,SDL_Surface* surface,SDL_Rect* rect)
{
    Aggregator* aggregator=tile->aggregator;
    assert(aggregator);

    FT_Face font_face=GetFontSans();

    Bitmap bm;
    bm.Init(surface);

    SDL_Color ink_caption={0,0,0,255};

    Pixel bg_line;
    Pixel bg_foot;
    Pixel bg_caption;

    bm.SetPixel(bg_line,(uint8_t)240,240,240,0);
    bm.SetPixel(bg_foot,(uint8_t)192,192,192,0);
    if(tile==focus){
	bm.SetPixel(bg_caption,(uint8_t)192,192,255,0);
    }else{
	bm.SetPixel(bg_caption,(uint8_t)128,128,192,0);
    };


    int offset=0;

    SDL_Rect line_rect=*rect;
    line_rect.h=line_height_sans;

    {
	if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;
	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,line_rect.h,bg_caption);
	char caption[256];
	snprintf(caption,sizeof(caption),"Aggregator (id=%d)",tile->id);

	SDL_Rect dstrect=line_rect;
	PaintText(&bm,&dstrect,caption,ink_caption);

	line_rect.y+=line_height_sans;
	offset+=line_height_sans;
    }

    int dy=aggregator->paint.Paint(font_face,&bm,rect->x,rect->y+line_height_sans,rect->w,rect->h-line_height_sans);
//  int dy=aggregator->paint.root.n_lines*aggregator->paint.line_height-aggregator->paint.offset[1];
//  int dy=aggregator->paint.root.wh[1];
 

    PaintTreeNode* node=aggregator->paint.selected();
    if(node&&node==aggregator->paint.targeted()&&node->input&&aggregator->input){
	SDL_Rect input_rect;
	assert(node->xy[0]>=aggregator->paint.offset[0]&&node->xy[1]>=aggregator->paint.offset[1]);
	input_rect.x=rect->x+node->xy[0]-aggregator->paint.offset[0];
	input_rect.y=rect->y+line_height_sans+node->xy[1]-aggregator->paint.offset[1];
	input_rect.w=rect->x+rect->w-input_rect.x;
	input_rect.h=node->wh[1];
//LOG("input: x=%d,y=%d,w=%d,h=%d",input_rect.x,input_rect.y,input_rect.w,input_rect.h)ENDL
	tile->input.Paint(&bm,&input_rect,GetFontSans(),aggregator->paint.line_height);
//assert(0);
    };

    int foot=line_height_sans+dy;

    if(foot<rect->h){
	bm.FillRect(rect->x,rect->y+foot,rect->w,rect->h-foot,bg_foot);
    };
    bm.Free();
}

void PaintAggregatorConseqs(WorkspaceTileImpl* tile,SDL_Surface* surface,SDL_Rect* rect)
{
    Bitmap bm;
    bm.Init(surface);

    FT_Face font_face=GetFontSans();

    SDL_Color ink_caption={0,0,0,255};

    SDL_Color ink={0,0,0,255};
    SDL_Color ink_forked={128,128,255,255};
    SDL_Color ink_someways={128,128,128,255};
    SDL_Color ink_never={255,0,0,255};

    Pixel bg_line;
    Pixel bg_foot;
    Pixel bg_caption;

    Pixel bg_oscil[2][2];

    uint8_t oscil_bg[2][2][4]={
	{{224,224,224,0},{255,255,255,0}},
	{{196,196,224,0},{224,224,255,0}}
    };

    for(int sel=0;sel<2;++sel)for(int oscil=0;oscil<2;++oscil){
	bm.SetPixel(bg_oscil[sel][oscil],oscil_bg[sel][oscil][0],oscil_bg[sel][oscil][1],oscil_bg[sel][oscil][2],oscil_bg[sel][oscil][3]);
    };


    bm.SetPixel(bg_line,(uint8_t)240,240,240,0);
    bm.SetPixel(bg_foot,(uint8_t)192,192,192,0);
    if(tile==focus){
	bm.SetPixel(bg_caption,(uint8_t)192,192,255,0);
    }else{
	bm.SetPixel(bg_caption,(uint8_t)128,128,192,0);
    };


    int offset=0;

    SDL_Rect line_rect=*rect;
    line_rect.h=line_height_sans;

    Aggregator* aggregator=0;
    {
	if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;
	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,line_rect.h,bg_caption);
	char caption[256];
	if(tile->master&&tile->master->aggregator){
	    snprintf(caption,sizeof(caption),"AggregatorLines: id=%d master=%d",tile->id,tile->master->id);
	    aggregator=tile->master->aggregator;
	}else{
	    snprintf(caption,sizeof(caption),"AggregatorLines: id=%d, No master aggregator choosen",tile->id);
	};

	SDL_Rect dstrect=line_rect;
	PaintText(&bm,&dstrect,caption,ink_caption);
	line_rect.y+=line_height_sans;
	offset+=line_height_sans;
    };


    if(aggregator){
	int dy=aggregator->paint_conseqs.Paint(font_face,&bm,rect->x,rect->y+line_height_sans,rect->w,rect->h-line_height_sans);
	line_rect.y+=dy;
    };


    if(line_rect.y<rect->y+rect->h){
	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,rect->y+rect->h-line_rect.y,bg_foot);
    };
    bm.Free();
}

void PaintPortCode(WorkspaceTileImpl* tile,SDL_Surface* surface,SDL_Rect* rect)
{
    Bitmap bm;
    bm.Init(surface);

    SDL_Color ink_caption={0,0,0,255};

    SDL_Color ink={0,0,0,255};
    SDL_Color ink_forked={128,128,255,255};
    SDL_Color ink_someways={128,128,128,255};
    SDL_Color ink_never={255,0,0,255};

    Pixel bg_line;
    Pixel bg_foot;
    Pixel bg_caption;

    Pixel bg_oscil[2][2];

    uint8_t oscil_bg[2][2][4]={
	{{224,224,224,0},{255,255,255,0}},
	{{196,196,224,0},{224,224,255,0}}
    };

    for(int sel=0;sel<2;++sel)for(int oscil=0;oscil<2;++oscil){
	bm.SetPixel(bg_oscil[sel][oscil],oscil_bg[sel][oscil][0],oscil_bg[sel][oscil][1],oscil_bg[sel][oscil][2],oscil_bg[sel][oscil][3]);
    };


    bm.SetPixel(bg_line,(uint8_t)240,240,240,0);
    bm.SetPixel(bg_foot,(uint8_t)192,192,192,0);
    if(tile==focus){
	bm.SetPixel(bg_caption,(uint8_t)192,192,255,0);
    }else{
	bm.SetPixel(bg_caption,(uint8_t)128,128,192,0);
    };


    int offset=0;

    SDL_Rect line_rect=*rect;
    line_rect.h=line_height_sans;

    InputCode* code=0;
    {
	if(line_rect.y+line_rect.h>rect->y+rect->h)line_rect.h=rect->y+rect->h-line_rect.y;
	bm.FillRect(line_rect.x,line_rect.y,line_rect.w,line_rect.h,bg_caption);
	char caption[256];
	if(tile->master&&tile->master->axiom_editor){
	    IndexPort* port=tile->master->axiom_editor->GetSelectedPort();
	    if(port){
		snprintf(caption,sizeof(caption),"PortCode: id=%d master=%d Editing axiom for %s%s",tile->id,tile->master->id,port->name,port->proof?" (has proof)":"");
		code=port->axiom;
	    }else{
		snprintf(caption,sizeof(caption),"PortCode: id=%d master=%d No port selected",tile->id,tile->master->id);
	    };
	}else{
	    snprintf(caption,sizeof(caption),"PortCode: id=%d, No master AxiomEditor choosen",tile->id);
	};

	SDL_Rect dstrect=line_rect;
	PaintText(&bm,&dstrect,caption,ink_caption);
	line_rect.y+=line_height_sans;
	offset+=line_height_sans;
    };

    if(code){
	line_rect.h=rect->y+rect->h-line_rect.y;
	code->Paint(&bm,&line_rect,GetFontMono(),line_height_mono);
    }else{
	if(line_rect.y<rect->y+rect->h){
	    bm.FillRect(line_rect.x,line_rect.y,line_rect.w,rect->y+rect->h-line_rect.y,bg_foot);
	};
    };
    bm.Free();
}


bool WorkspaceTile::cbMove(SDL_Surface* surface,SDL_Rect* rect)
{
    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)this;

    if(!surface){
	tile->surface=0;
	return true;
    };

    if(tile->surface&&rect->w<=tile->rect.w&&rect->h<=tile->rect.h){

	SDL_Rect dstrect=*rect;

	SDL_Rect srcrect=tile->rect;
	if(srcrect.w>dstrect.w)srcrect.w=dstrect.w;
	if(srcrect.h>dstrect.h)srcrect.h=dstrect.h;


	if(0!=SDL_BlitSurface(tile->surface,&srcrect,surface,&dstrect)){//SDL DOESN'T CROP the rect despite the docs!!!!!!!!!!!!
	    fprintf(stderr,"%s %d: %s\n",__FILE__,__LINE__,TTF_GetError());
	    return false;
	};
	tile->surface=surface;
	tile->rect=*rect;
    }else{
	tile->surface=surface;
	tile->rect=*rect;
	tile->need_repaint=true;
    };
    return true;
}


bool WorkspaceTile::cbPaint(Bitmap* bm,SDL_Rect* prect)
{
    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)this;
    char text[256];
    snprintf(text,sizeof(text),"Tile %d?",tile->id);

    return true;
}

void WorkspaceTileImpl::Repaint1()
{
    if(!surface)return;
    need_repaint=false;
    if(menu){
	PaintMenu(this,surface,&rect);
    }else if(mode==mode_AxiomEditor){
	PaintAxioms2(this,surface,&rect);
    }else if(mode==mode_Aggregator){
	PaintAggregator2(this,surface,&rect);
    }else if(mode==mode_AggregatorConseqs){
	PaintAggregatorConseqs(this,surface,&rect);
    }else if(mode==mode_PortCode){
	PaintPortCode(this,surface,&rect);
    }else{
	Bitmap bm;
	bm.Init(surface,1);
	Pixel pixel;
	bm.SetPixel(pixel,(uint8_t)0,0,0,0);
	bm.FillRect(rect.x,rect.y,rect.w,rect.h,pixel);
	bm.Free();
    };
    workspace.cbDamage(surface,&rect);
}

void WorkspaceTileImpl::NeedRepaintWithSlaves()
{
    need_repaint=true;
    for(Item* item=slaves.next;item!=&slaves;item=item->next){
	WorkspaceTileImpl* slave=GetAggregateByMember(WorkspaceTileImpl,from_master,item);
	slave->need_repaint=true;
    };
}

void RepaintAllTiles1()
{
    for(Item* item=tiles.next;item!=&tiles;item=item->next){
	WorkspaceTileImpl* tile=(WorkspaceTileImpl*)item;
	if(tile->need_repaint)tile->Repaint1();
    };
}

void NeedRepaintAllTiles()
{
    for(Item* item=tiles.next;item!=&tiles;item=item->next){
	WorkspaceTileImpl* tile=(WorkspaceTileImpl*)item;
	tile->need_repaint=true;
    };
}

void UpdateAggregatorConseqs()
{
LOG("UpdateAggregatorConseqs()")ENDL
    for(Item* item=tiles.next;item!=&tiles;item=item->next){
	WorkspaceTileImpl* tile=(WorkspaceTileImpl*)item;
	if(tile->aggregator){
	    tile->aggregator->ClearMatches();
	    tile->aggregator->InitMatches();
	    tile->aggregator->UpdateConseqs();
	};
    };
}


void WorkspaceTile::cbPointerMotion(float x,float y)
{
    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)this;
    tile->last_pointer_motion[0]=x;
    tile->last_pointer_motion[1]=y;
}

void LostFocus(WorkspaceTileImpl* tile)
{
    if(Input::Active()==&tile->input){
	tile->input.StopInput();
    };
    if(tile->mode==mode_PortCode){
	if(tile->master&&tile->master->axiom_editor){
	    IndexPort* port=tile->master->axiom_editor->GetSelectedPort();
	    if(port&&port->axiom){
		port->axiom->StopInput();
		if(port->axiom->n_rows<=0){
		    port->axiom->Free();
		    free(port->axiom);
		    port->axiom=0;
		};
	    };
	};
    };
    tile->need_repaint=true;
}

void SetFocus(WorkspaceTileImpl* tile)
{
    if(focus==tile)return;
    WorkspaceTileImpl* old_focus=focus;
    focus=tile;
    if(old_focus)LostFocus(old_focus);
    if(!focus)return;
    focus->need_repaint=true;
    if(focus->mode==mode_AxiomEditor){
	assert(focus->axiom_editor);
	if(focus->axiom_editor->input())focus->input.StartInput();
    }else if(focus->mode==mode_Aggregator){
	assert(focus->aggregator);
	if(focus->aggregator->input)focus->input.StartInput();
    }else if(focus->mode==mode_PortCode){
	if(focus->master&&focus->master->axiom_editor){
	    IndexPort* port=focus->master->axiom_editor->GetSelectedPort();
	    if(port){
		if(!port->axiom&&!port->proof){
		    port->axiom=(InputCode*)malloc(sizeof(InputCode));
		    assert(port->axiom);
		    port->axiom->Init();
		};
		if(port->axiom)port->axiom->StartInput();
	    };
	};
    };
}

void SetFocusMode(int new_mode)
{
    assert(focus);
    if(new_mode==mode_ChooseMaster){
	if(focus->mode<0)focus->mode=-focus->mode-1;
	master_seeker=focus;
	return;
    };
    focus->menu=false;
    if(new_mode==focus->mode){
	focus->need_repaint=true;
	return;
    };
    focus->mode=new_mode;
    focus->input.StopInput();
    if(focus->mode<0||focus->mode>=modeCount){
	focus->need_repaint=true;
	return;
    };
    if(focus->mode==mode_AxiomEditor){
	if(!focus->axiom_editor){
	    focus->axiom_editor=(AxiomEditor*)malloc(sizeof(AxiomEditor));
	    assert(focus->axiom_editor);
	    focus->axiom_editor->Init();
	};
    }else{
	if(focus->axiom_editor){
	    focus->axiom_editor->Free();
	    free(focus->axiom_editor);
	    focus->axiom_editor=0;
	};
    };

    if(focus->mode==mode_Aggregator){
	if(!focus->aggregator){
	    focus->aggregator=(Aggregator*)malloc(sizeof(Aggregator));
	    assert(focus->aggregator);
	    focus->aggregator->Init(&main_base);
	};
    }else{
	if(focus->aggregator){
	    focus->aggregator->Free();
	    free(focus->aggregator);
	    focus->aggregator=0;
	};
    };

    focus->NeedRepaintWithSlaves();
}


void WorkspaceTile::cbPointerButton(uint32_t button,uint32_t state)
{
    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)this;
//LOG("cbPointerButton: tile->id=%d,button=%d,state=%d",tile->id,button,state)ENDL
    if(button==BTN_LEFT&&state==1){

	WorkspaceTileImpl* old_focus=focus;
	SetFocus(tile);
	if(focus!=old_focus){
	    if(master_seeker){
		WorkspaceTileImpl* seeker=master_seeker;
		if(seeker->master){
		     FreeItem(&seeker->from_master);
		     seeker->master=0;
		};
		if(seeker!=focus){
		    WorkspaceTileImpl* recursion;
		    for(recursion=focus;recursion&&recursion!=seeker;recursion=recursion->master);
		    if(!recursion){
			master_seeker=0;
			seeker->master=focus;
			InitItem(&seeker->from_master,&focus->slaves);
			seeker->menu=false;
			seeker->NeedRepaintWithSlaves();
		    };
		};
	    };
	};

	if(focus->menu){
	    int offset=focus->last_pointer_motion[1]-line_height_sans;
	    if(offset>=0&&offset<line_height_sans*modeCount){
		SetFocusMode(offset/line_height_sans);
	    };
	    return;
	};

	bool need_repaint=false;

	int dx=tile->last_pointer_motion[0];
	int dy=tile->last_pointer_motion[1]-line_height_sans;
	PaintTree* pt=0;

	if(tile->mode==mode_AxiomEditor){
	    assert(tile->axiom_editor);
	    pt=&tile->axiom_editor->paint;
	}else if(tile->mode==mode_Aggregator){
	    assert(tile->aggregator);
	    pt=&tile->aggregator->paint;
	}else if(tile->mode==mode_AggregatorConseqs&&tile->master){
	    assert(tile->master->aggregator);
	    pt=&tile->master->aggregator->paint_conseqs;
	};

	if(pt){
	    PaintTreeNode* tosel=pt->LocateSelectable(dx,dy);
	    bool target_only=(tile->mode==mode_Aggregator)&&(shift_pressed[0]||shift_pressed[1]);
	    PaintTreeNode* oldsel=pt->selected();
	    if(tosel!=pt->targeted()){
		pt->UpdateSelTar(target_only?oldsel:tosel,tosel);
		if(&tile->input==Input::Active()){
		    if(!tosel||!tosel->input)tile->input.StopInput();
		}else{
		    if(tosel&&tosel->input)tile->input.StartInput();
		};
		if(!target_only&&tosel!=oldsel){
		    if(tile->mode==mode_Aggregator){
			tile->aggregator->UpdateSelection();
		    };
		};
		need_repaint=true;
	    };
	};

/*
	if(tile->mode==mode_AxiomEditor){
	    assert(tile->axiom_editor);
	    int dx=tile->last_pointer_motion[0];
	    int dy=tile->last_pointer_motion[1]-line_height_sans;
	    bool input_line=false;

	    if(input_line){
		need_repaint|=tile->input.StartInput();
	    }else{
		need_repaint|=tile->input.StopInput();
	    };

	}else if(tile->mode==mode_Aggregator){
	    assert(tile->aggregator);
	    int dx=tile->last_pointer_motion[0];
	    int dy=tile->last_pointer_motion[1]-line_height_sans;
	    PaintTreeNode* tosel=tile->aggregator->paint.LocateSelectable(dx,dy);
	    bool target_only=(shift_pressed[0]||shift_pressed[1]);
	    PaintTreeNode* oldsel=tile->aggregator->paint.selected();
	    if(tosel!=tile->aggregator->paint.targeted()){
		if(!target_only&&tosel!=oldsel){
		    tile->aggregator->UpdateSelection();
		};
		tile->aggregator->paint.UpdateSelTar(target_only?oldsel:tosel,tosel);
		need_repaint=true;
	    };
	};
*/
	if(need_repaint)tile->NeedRepaintWithSlaves();
    };
}


WorkspaceTile* Workspace::cbCreateTile()
{
    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)malloc(sizeof(WorkspaceTileImpl));
    assert(tile);

    InitItem(tile,&tiles);
    tile->id=next_tile_id++;
    tile->surface=0;

    tile->menu=true;
    tile->mode=-1;
    tile->mode_selected=-1;

    tile->axiom_editor=0;
    tile->aggregator=0;
    tile->input.Init();

    tile->master=0;
    InitList(&tile->from_master);
    InitList(&tile->slaves);

    snprintf(tile->text,sizeof(tile->text),"Tile %d",tile->id);

    tile->page=0;
    tile->need_repaint=true;

    if(!focus)focus=tile;

    return tile;
}

void Workspace::cbDeleteTile(WorkspaceTile* _tile)
{
LOG("cbDeleteTile")ENDL

    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)_tile;

    FreeItem(tile);
    if(focus==tile)focus=0;

    if(tile->master){
	FreeItem(&tile->from_master);
	tile->master=0;
    };
    while(!tile->slaves.Empty()){
	WorkspaceTileImpl* slave=GetAggregateByMember(WorkspaceTileImpl,from_master,tile->slaves.next);
	slave->master=0;
	FreeItem(&slave->from_master);
    };

    if(tile->axiom_editor){
	tile->axiom_editor->Free();
	free(tile->axiom_editor);
    };
    if(tile->aggregator){
	tile->aggregator->Free();
	free(tile->aggregator);
    };

    tile->input.Free();
    free(tile);
}


bool Workspace::cbSaveTile(char* &p,const char* end,WorkspaceTile* _tile)
{
    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)_tile;
    char* p1=p;
    char buf[256];snprintf(buf,sizeof(buf),"id=%d mode=%d master=%d",tile->id,tile->mode,tile->master?tile->master->id:tile->id);
    if(!PrintString(p1,end,buf))return false;
    if(tile->mode==mode_Aggregator){
	assert(tile->aggregator);
	if(!PrintString(p1,end," "))return false;
	if(!tile->aggregator->Save(p1,end))return false;
    }else if(tile->mode==mode_AxiomEditor){
	assert(tile->axiom_editor);
	if(!PrintString(p1,end," "))return false;
	if(!tile->axiom_editor->Save(p1,end))return false;
    };
    p=p1;
    return true;
}

WorkspaceTile* Workspace::cbLoadTile(const char* &p,const char* end)
{
LOG("cbLoadTile")ENDL
    const char* p1=p;

    uint32_t load_id,load_mode,load_master;

    if(!ParseString(p1,end,"id="))assert(0);
    if(!Parse_uint32_Base10(p1,end,&load_id))assert(0);
    ParseSpace(p1,end);
    if(!ParseString(p1,end,"mode="))assert(0);
    if(ParseString(p1,end,"-1"))load_mode=-1;
    else if(!Parse_uint32_Base10(p1,end,&load_mode))assert(0);
    ParseSpace(p1,end);
    if(!ParseString(p1,end,"master="))assert(0);
    if(!Parse_uint32_Base10(p1,end,&load_master))assert(0);
LOG("cbLoadTile id=%d mode=%d master=%d",load_id,load_mode,load_master)ENDL

    WorkspaceTileImpl* tile=(WorkspaceTileImpl*)malloc(sizeof(WorkspaceTileImpl));
    assert(tile);
    tile->id=load_id;
    if(next_tile_id<=tile->id)next_tile_id=tile->id+1;
    tile->surface=0;

    tile->mode=load_mode;
    tile->menu=(tile->mode<0||tile->mode>=modeCount);
    tile->loaded_master_id=load_master;

    tile->mode_selected=-1;
    tile->page=0;
    tile->need_repaint=true;

    tile->master=0;
    InitList(&tile->slaves);


    if(tile->mode==mode_AxiomEditor){
	tile->axiom_editor=(AxiomEditor*)malloc(sizeof(AxiomEditor));
	assert(tile->axiom_editor);
	tile->axiom_editor->Init();
	ParseSpace(p1,end);
	tile->axiom_editor->Load(p1,end);
	ParseSpace(p1,end);
    }else{
	tile->axiom_editor=0;
    };
    if(tile->mode==mode_Aggregator){
	ParseSpace(p1,end);
	uint32_t fork_id;
	tile->aggregator=(Aggregator*)malloc(sizeof(Aggregator));
	assert(tile->aggregator);
	tile->aggregator->Init(&main_base);
	tile->aggregator->Load(p1,end);
	ParseSpace(p1,end);
    }else{
	tile->aggregator=0;
    };

    InitItem(tile,&tiles);

    p=p1;
    return tile;
}

void Workspace::cbDamage(SDL_Surface* surface,SDL_Rect* rect)
{
    SDL_Surface* window_surface=SDL_GetWindowSurface(window);
    assert(window_surface);
    if(surface){
	SDL_LowerBlit(surface,rect,window_surface,rect);
    };

    if(0!=SDL_UpdateWindowSurface(window)){
	fprintf(stderr,"%s %d:%s\n",__FILE__,__LINE__,SDL_GetError());
    };
    test_need_delay=true;
}


void PaintWindow(SDL_Window* window)
{
LOG("PaintWindow")ENDL
    SDL_Surface* surface=SDL_GetWindowSurface(window);
LOG()
    assert(surface);
    if(workspace_surface){
	SDL_Rect rect;
	rect.x=0;
	rect.y=0;
	rect.w=workspace_size[0];
	rect.h=workspace_size[1];
	SDL_LowerBlit(workspace_surface,&rect,surface,&rect);
    };
    if(0!=SDL_UpdateWindowSurface(window)){
	fprintf(stderr,"%s %d:%s\n",__FILE__,__LINE__,SDL_GetError());
    };
}

void Resize(SDL_Window* window,int w,int h)
{
    SDL_Surface* old_surface=0;

    if(use_fixed_size){
	w=fixed_size[0];
	h=fixed_size[1];
    };

    if(w>workspace_surface_size[0]||h>workspace_surface_size[1]){
	int w1=workspace_surface_size[0];
	if(w1<w)w1=w;
	int h1=workspace_surface_size[1];
	if(h1<h)h1=h;
	old_surface=workspace_surface;
	workspace_surface=SDL_CreateRGBSurface(0,w1,h1,32,0,0,0,0);
	if(!workspace_surface){
	    fprintf(stderr,"%s %d: %s\n",__FILE__,__LINE__,SDL_GetError());
	    abort();
	};
    };

    SDL_Rect rect;
    rect.x=0;rect.y=0;rect.w=w,rect.h=h;
    if(!workspace.Move(workspace_surface,&rect)){
	abort();
    };
    workspace_size[0]=w;
    workspace_size[1]=h;

    if(old_surface){
	SDL_FreeSurface(old_surface);
    };
    PaintWindow(window);//For wayland, X11 calls exposed itself
}


void Test()
{
    int event=int(double(rand())*20/RAND_MAX);
    if(event<4){
	workspace.PointerButton(event<2?BTN_LEFT:BTN_RIGHT,event&1);
    }else{
	double x=double(rand())*workspace_size[0]/RAND_MAX;
	double y=double(rand())*workspace_size[1]/RAND_MAX;
	workspace.PointerMotion(x,y);
    };
}

bool SaveOptions(char* &p,const char* end)
{
    int focus_id=(focus?focus->id:-1);
    char* p1=p;
    if(!PrintString(p1,end,"<options font_height="))return false;
    if(!Print_int32_Base10(p1,end,_font_height))return false;
    if(!PrintString(p1,end," focus="))return false;
    if(!Print_int32_Base10(p1,end,focus_id))return false;
    if(!PrintString(p1,end,">\n"))return false;
    p=p1;
    return true;
}

int loaded_focus_id=0;

bool LoadOptions(const char* &p,const char* end)
{
    const char* p1=p;
    uint32_t n;
    if(!ParseString(p1,end,"<options font_height="))return false;
    if(!Parse_uint32_Base10(p1,end,&n))return false;
    _font_height=n;
    if(!ParseString(p1,end," focus="))return false;
    if(!Parse_uint32_Base10(p1,end,&n))return false;
    loaded_focus_id=n;
    if(!ParseString(p1,end,">"))return false;
    p=p1;
    prev_font_height=_font_height;
    return true;
}

bool WriteToFile(const char* filename,char* p,const char* end)
{
    int fd=open(filename,O_CREAT|O_WRONLY|O_TRUNC,0644);
    if(fd<0){
	perror(filename);
	return false;
    };
    while(true){
	int len=write(fd,p,end-p);
	assert(len<=end-p);
	if(len==0)break;
	if(len<0){
	    perror("write");
	    close(fd);
	    return false;
	};
	p+=len;
    };

    close(fd);
    return true;
}

void Save(const char* filename)
{
LOG("Save %s",filename)
    char buf[0x100000];
    char* p=buf;
    const char* end=buf+sizeof(buf);
    if(loaded_notice[0]&&!PrintString(p,end,loaded_notice))assert(0);
    if(!SaveOptions(p,end))assert(0);
    if(!SaveAxioms(p,end,&main_base))assert(0);
    if(!workspace.Save(p,end))assert(0);
    end=p;
    p=buf;

    if(!WriteToFile(filename,p,end)){
	abort();
    };
}

bool Load(const char* filename,bool forced=true)
{
    char buf[0x100000];
    char* p=buf;
    const char* end=buf+sizeof(buf);
    int fd=open(filename,O_RDONLY,0);
    if(fd<0){
	perror(filename);
	if(forced)abort();
	return false;
    };
    bool valid=true;
    while(true){
	int len=read(fd,p,end-p);
	assert(len<end-p);
	if(len==0)break;
	if(len<0){
	    perror("read");
	    if(forced)abort();
	    valid=false;
	};
	p+=len;
    };
    close(fd);
    if(!valid)return false;
    end=p;
    const char* p1=buf;
LOG()
    while(ParseChar(p1,end,'#')){
	while(p1<end&&!ParseEndl(p1,end))++p1;
    };
    if(p1>=end||p1-buf>sizeof(loaded_notice)-1)return assert(!"LoadNotice");
    memcpy(loaded_notice,buf,p1-buf);
    loaded_notice[p1-buf]='\0';
LOG()
    ParseSpace(p1,end);
    if(!LoadOptions(p1,end))assert(!"LoadOptions");
LOG()
    RefreshFont();
    ParseSpace(p1,end);
    if(!LoadAxioms(p1,end,&main_base))assert(!"LoadAxioms");
LOG()
    ParseSpace(p1,end);
    next_tile_id=0;
    if(!workspace.Load(p1,end))assert(!"workspace.Load");
    focus=0;
LOG()
    for(Item* item=tiles.next;item!=&tiles;item=item->next){
	WorkspaceTileImpl* tile=(WorkspaceTileImpl*)item;
	if(tile->id==loaded_focus_id)focus=tile;
	if(tile->loaded_master_id!=tile->id){
	    for(Item* item=tiles.next;item!=&tiles;item=item->next){
		WorkspaceTileImpl* master=(WorkspaceTileImpl*)item;
		if(master->id==tile->loaded_master_id){
		    assert(!tile->master);
		    tile->master=master;
		    InitItem(&tile->from_master,&master->slaves);
		};
	    };
	};
    };

if(0)
    if(p1!=end){
LOG("end-p1=%ld",end-p1)ENDL
	assert(!"Remaining data while loading from the file");
    };

    return true;
}

bool GenerateCode(const char* filename_cpp,const char* filename_h,const char* filename_include)
{
    char buf[0x100000];
    char* p=buf;
    const char* end=buf+sizeof(buf);
    if(loaded_notice[0]){
	snprintf(p,buf+sizeof(buf)-p,"/""*\n%s*""/\n",loaded_notice);
	p+=strlen(p);
    };
    if(!PrintString(p,end,"#include <cstddef>\n"))return assert(false);
    if(!PrintCodeH(p,end,&main_base))return assert(false);

    char* p1=p;
    p=buf;
    if(!WriteToFile(filename_h,p,p1))return assert(false);
    if(loaded_notice[0]){
	snprintf(p,buf+sizeof(buf)-p,"/""*\n%s*""/\n",loaded_notice);
	p+=strlen(p);
    };
    snprintf(p,buf+sizeof(buf)-p,"#include \"%s\"\n",filename_h);
    p+=strlen(p);
    if(filename_include){
	snprintf(p,buf+sizeof(buf)-p,"#include \"%s\"\n",filename_include);
	p+=strlen(p);
    };


    if(!PrintCodeC(p,end,&main_base))return assert(false);
    p1=p;
    p=buf;
    if(!WriteToFile(filename_cpp,p,p1))return assert(false);
LOG("Code generated OK")ENDL
    return true;
}

void PrintScreen()
{
LOG("PrintScreen")ENDL
    if(!workspace_surface)return;
    char filename[256];
    time_t t=time(0);
    struct tm* _tm=localtime(&t);
    int len=strlen(printscreen_prefix);
    assert(len<sizeof(filename));
    memcpy(filename,printscreen_prefix,len);
    len=strftime(filename+len,sizeof(filename)-len,"%Y-%m-%d_%H_%M_%S.bmp",_tm);
    if(len<=0){
	perror("strftime");
	return;
    };
LOG("filename=%s",filename)ENDL

    if(0!=SDL_SaveBMP(workspace_surface,filename)){
	LOG("SDL_SaveBMP: %s",SDL_GetError())ENDL;
	return;
    };

}

void WindowLoop(SDL_Window* window)
{
    static const int max_keylog_count=0x10000;
    SDL_Event keylog_loaded[max_keylog_count];

    int keylog_loaded_count=0;
    int fd_keylog=-1;

    if(use_keylog){
	if(keylog_readonly){
	    fd_keylog=open(filename_keylog,O_RDONLY,0);
	}else{
	    fd_keylog=open(filename_keylog,O_CREAT|O_RDWR|O_SYNC,0644);
	};
	assert(fd_keylog>=0);
	char* p=(char*)keylog_loaded;
	const char* end=p+sizeof(keylog_loaded);
	while(p<end){
	    int len=read(fd_keylog,p,end-p);
	    if(len==0)break;
	    if(len<0){
		perror("read");
		abort();
	    };
	    p+=len;
	};
	size_t sz=p-(char*)keylog_loaded;
	keylog_loaded_count=sz/sizeof(SDL_Event);
	LOG("Loaded %d SDL_Event entries from %s",keylog_loaded_count,filename_keylog);
	assert(sz%sizeof(SDL_Event)==0);
	if(keylog_readonly){
	    close(fd_keylog);
	    fd_keylog=-1;
	};
    };


    SDL_Event ev;
    bool want_quit=false;
    int keylog_loaded_i=0;
    while(!want_quit){
	bool had_event=0;
	bool is_keylog_event;
	while(true){

	    if(keylog_loaded_i<keylog_loaded_count){
		ev=keylog_loaded[keylog_loaded_i++];
		if(keylog_loaded_i>keylog_loaded_count-keylog_skip_last)continue;
		if(ev.type==SDL_QUIT){
		    alt_pressed[0]=alt_pressed[1]=ctrl_pressed[0]=ctrl_pressed[1]=shift_pressed[0]=shift_pressed[1]=0;
		    continue;
		};
		if(ev.type!=SDL_KEYDOWN&&ev.type!=SDL_KEYUP&&ev.type!=SDL_TEXTINPUT)continue;
		is_keylog_event=true;
	    }else if(SDL_PollEvent(&ev)>0){
		is_keylog_event=false;
		if(fd_keylog>=0){
		    char* p=(char*)(void*)&ev;
		    const char* end=(const char*)(void*)(&ev+1);
		    while(p<end){
			int len=write(fd_keylog,p,end-p);
			assert(len<=end-p);
			if(len<=0){
			    perror("write");
			    close(fd_keylog);
			    fd_keylog=-1;
			    abort();
			    break;
			};
			p+=len;
		    };
		};
	    }else{
		break;
	    };
	    had_event=1;
	    Input* input=Input::Active();
	    InputLine* input_line=(input&&input->type==Input::Line?(InputLine*)input:0);
	    InputCode* input_code=(input&&input->type==Input::Code?(InputCode*)input:0);
	    switch(ev.type){
	    case SDL_QUIT:
		want_quit=true;
		break;
            case SDL_WINDOWEVENT:
                {
		    assert(SDL_GetWindowID(window)==ev.window.windowID);
                    switch(ev.window.event){
                    case SDL_WINDOWEVENT_SHOWN:
                    case SDL_WINDOWEVENT_EXPOSED:
			PaintWindow(window);
                        break;
                    case SDL_WINDOWEVENT_SIZE_CHANGED:
			break;
                    case SDL_WINDOWEVENT_RESIZED:
			Resize(window,ev.window.data1,ev.window.data2);
                        break;
                    };
                    break;
                }
            case SDL_KEYDOWN:
//LOG("SDL_KEYDOWN sym=%d '%c'",ev.key.keysym.sym,ev.key.keysym.sym&255)ENDL
		if(ev.key.keysym.sym==SDLK_LCTRL){
		    ctrl_pressed[0]=1;
		}else if(ev.key.keysym.sym==SDLK_RCTRL){
		    ctrl_pressed[1]=1;
		}else if(ev.key.keysym.sym==SDLK_LALT){
		    alt_pressed[0]=1;
		}else if(ev.key.keysym.sym==SDLK_RALT){
		    alt_pressed[1]=1;
		}else if(ev.key.keysym.sym==SDLK_LSHIFT){
		    shift_pressed[0]=1;
		}else if(ev.key.keysym.sym==SDLK_RSHIFT){
		    shift_pressed[1]=1;
		}else if(ctrl_pressed[0]||ctrl_pressed[1]){
		    if(ev.key.keysym.sym==SDLK_s){
			Save(save_filename);
			if(fd_keylog>=0){
			    close(fd_keylog);
			    fd_keylog=open(filename_keylog,O_CREAT|O_TRUNC|O_WRONLY,0644);
			    if(fd_keylog<0){
				perror(filename_keylog);
				abort();
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_l){
			if(fd_keylog>=0)assert(!"Not implemented with active keylog");
			Load(save_filename);
		    }else if(ev.key.keysym.sym==SDLK_a){
			if(!focus)break;
			if(focus->mode==mode_AxiomEditor){
			    assert(focus->axiom_editor);
			    AxiomEditor* editor=focus->axiom_editor;
			    IndexPort* port=editor->GetSelectedPort();
			    if(port){
				editor->Free();
				free(editor);
				focus->axiom_editor=0;
				focus->mode=mode_Aggregator;
				focus->aggregator=(Aggregator*)malloc(sizeof(Aggregator));
				assert(focus->aggregator);
				focus->aggregator->Init(&main_base,port);
				focus->NeedRepaintWithSlaves();
			    };
			};

		    }else if(ev.key.keysym.sym==SDLK_x){
////			if(!is_keylog_event){
//			    want_quit=true;
//			    break;
////			};
////			abort();
		    }else if(ev.key.keysym.sym==SDLK_DELETE){
			if(focus){
			    if(focus->mode==mode_Aggregator){
				assert(focus->aggregator);

				Base* base=focus->aggregator->base;
				IndexPort* port=focus->aggregator->history->port;//AddRef(focus->aggregator->history->port);
				focus->aggregator->Free();
				if(port&&port->proof){
				    port->proof->Free();
				    port->proof->Init(port);
				};
				focus->aggregator->Init(base,port);

				focus->NeedRepaintWithSlaves();
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_LEFT||ev.key.keysym.sym==SDLK_RIGHT){
			bool side=(ev.key.keysym.sym==SDLK_RIGHT);
			if(!focus)break;
			WorkspaceTile* _tile=workspace.GetNext(focus,side);
			if(!_tile)break;
			WorkspaceTileImpl* tile=(WorkspaceTileImpl*)_tile;
			workspace.SwapTiles(focus,tile);
			focus->need_repaint=true;
			tile->need_repaint=true;
		    }else if(ev.key.keysym.sym==SDLK_MINUS||ev.key.keysym.sym==SDLK_KP_MINUS){
			int ds=_font_height-prev_font_height;
			if(ds<0)ds*=2;
			else if(ds>0)ds=-ds/2;
			if(ds==0)ds=-1;
			int next_font_height=_font_height+ds;
			if(next_font_height<_font_height/2)next_font_height=_font_height/2;

			prev_font_height=_font_height;
			_font_height=next_font_height;
			RefreshFont();
			NeedRepaintAllTiles();

		    }else if(ev.key.keysym.sym==SDLK_EQUALS||ev.key.keysym.sym==SDLK_KP_PLUS){
			int ds=_font_height-prev_font_height;
			if(ds>0)ds*=2;
			else if(ds<0)ds=-ds/2;
			if(ds==0)ds=1;
			int next_font_height=_font_height+ds;
			if(next_font_height>_font_height*2)next_font_height=_font_height*2;

			prev_font_height=_font_height;
			_font_height=next_font_height;
			RefreshFont();
			NeedRepaintAllTiles();

		    }else if(ev.key.keysym.sym==SDLK_m){
			if(focus){
			    focus->menu=!focus->menu;
			    focus->need_repaint=true;
			};
		    }else if(ev.key.keysym.sym==SDLK_p){
			GenerateCode(filename_code_cpp,filename_code_h,filename_code_include);
		    }else if(ev.key.keysym.sym==SDLK_r){
			if(focus){
			    if(focus->mode==mode_Aggregator){
				assert(focus->aggregator);
				if(focus->aggregator->SetReturn()){
				    focus->NeedRepaintWithSlaves();
				};
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_e){
			if(focus){
			    if(focus->mode==mode_Aggregator){
				assert(focus->aggregator);
				if(focus->aggregator->Redo()){
				    focus->NeedRepaintWithSlaves();
				    assert(!focus->aggregator->input);
				    if(input){
					input->StopInput();
				    };
				};
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_u){
			if(focus){
			    if(focus->mode==mode_Aggregator){
				assert(focus->aggregator);
				if(focus->aggregator->Undo()){
				    focus->NeedRepaintWithSlaves();
				    assert(!focus->aggregator->input);
				    if(input){
					input->StopInput();
				    };
				};
			    };
			};
		    };
		}else if(alt_pressed[0]||alt_pressed[1]){
		    bool arrow=true;
		    int arrow_dim,arrow_side;
		    if(ev.key.keysym.sym==SDLK_LEFT){arrow_dim=0;arrow_side=0;}
		    else if(ev.key.keysym.sym==SDLK_RIGHT){arrow_dim=0;arrow_side=1;}
		    else if(ev.key.keysym.sym==SDLK_UP){arrow_dim=1;arrow_side=0;}
		    else if(ev.key.keysym.sym==SDLK_DOWN){arrow_dim=1;arrow_side=1;}
		    else arrow=false;

		    if(arrow){
			WorkspaceTile* tile=workspace.GetNext(focus,arrow_dim,arrow_side);
			if(tile){
			    WorkspaceTileImpl* new_focus=(WorkspaceTileImpl*)tile;
			    LOG("focus=%p,new_focus=%p",focus,new_focus)ENDL
			    SetFocus(new_focus);
			};
		    }else if(ev.key.keysym.sym==SDLK_PRINTSCREEN){
			PrintScreen();
		    };
		}else if(focus){
		    //temporary to catch a glitch:
		    if(focus->mode==mode_Aggregator){
			assert(focus->aggregator);
			assert(focus->aggregator->input==(input_line!=0));
		    };

		    if(ev.key.keysym.sym==SDLK_BACKSPACE){
			if(input_line){
			    if(input_line->Edit_Backspace()){
				focus->need_repaint=true;
			    };
			}else if(input_code){
			    if(input_code->Edit_Backspace()){
				focus->need_repaint=true;
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_DELETE){
			if(input_line){
			    if(input_line->Edit_Delete()){
				focus->need_repaint=true;
			    };
			}else if(input_code){
			    if(input_code->Edit_Delete()){
				focus->need_repaint=true;
			    };
			}else if(focus->axiom_editor){
			    if(focus->axiom_editor->DelSelected()){
				focus->NeedRepaintWithSlaves();
				UpdateAggregatorConseqs();
				NeedRepaintAllTiles();
			    };
			}else if(focus->aggregator){
			    if(focus->aggregator->DelSelected()){
				focus->NeedRepaintWithSlaves();
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_INSERT){
			if(focus->mode==mode_Aggregator){
			    Aggregator* ag=focus->aggregator;
			};
		    }else if(ev.key.keysym.sym==SDLK_RETURN){
			if(focus->menu){
			    if(focus->mode_selected>=0&&focus->mode_selected<modeCount){
				SetFocusMode(focus->mode_selected);
			    };
			}else if(input_line){
			    char text[1024];
			    char* p=text;
			    const char* end=text+sizeof(text)-1;
			    if(input_line->PrintLine(p,end)){
				*p='\0';
				if(focus->mode==mode_AxiomEditor){
				    if(focus->axiom_editor->Enter(text)){
					input_line->StopInput();
					UpdateAggregatorConseqs();
					NeedRepaintAllTiles();
				    };
				}else if(focus->aggregator){
				    if(focus->aggregator->Enter(text)){
					input_line->StopInput();
					focus->NeedRepaintWithSlaves();
				    };
				};
			    };
			}else if(input_code){
			    if(input_code->Edit_Enter()){
				focus->need_repaint=true;
			    };
			}else if(focus->mode==mode_AxiomEditor){
			    assert(focus->axiom_editor);
			    if(focus->axiom_editor->GoToSelected()){
				if(focus->axiom_editor->input())focus->input.StartInput();
				focus->NeedRepaintWithSlaves();
			    };
			}else if(focus->mode==mode_Aggregator){
			    assert(focus->aggregator);
			    if(focus->aggregator->ToggleSelected()){
				focus->NeedRepaintWithSlaves();
			    };
			}else if(focus->mode==mode_AggregatorConseqs){
			    if(focus->master&&focus->master->aggregator){
				Aggregator* ag=focus->master->aggregator;
				if(ag->EnterConseqs()){
				    focus->master->NeedRepaintWithSlaves();
				};
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_ESCAPE){
			if(input_line){
			    input_line->StopInput();
			    if(focus->axiom_editor&&focus->axiom_editor->input()){
				focus->axiom_editor->paint.UpdateSelTar(0); //some old ugly hack
			    };
			    focus->need_repaint=true;
			}else if(focus->mode==mode_AxiomEditor){
			    AxiomEditor* editor=focus->axiom_editor;
			    assert(editor);
			    if(editor->step==2){
				if(editor->selected_named){
				    editor->SetStep1(editor->selected_named,editor->index,false);
				}else{
				    editor->SetStep0(0,false);
				};
				focus->NeedRepaintWithSlaves();
			    }else if(editor->step==1){
				editor->SetStep0(editor->selected_named,false);
				focus->NeedRepaintWithSlaves();
			    };
			};
		    }else if(ev.key.keysym.sym==SDLK_HOME){
			if(input_code){
			    if(input_code->Edit_Home())focus->need_repaint=true;
			};
		    }else if(ev.key.keysym.sym==SDLK_END){
			if(input_code){
			    if(input_code->Edit_End())focus->need_repaint=true;
			};
		    }else if(ev.key.keysym.sym==SDLK_LEFT||ev.key.keysym.sym==SDLK_RIGHT||
			     ev.key.keysym.sym==SDLK_UP||ev.key.keysym.sym==SDLK_DOWN){

			bool done=false;
			if(input_line){
			    if(ev.key.keysym.sym==SDLK_LEFT){
				if(input_line->Edit_Left()){
				    focus->need_repaint=true;
				    done=true;
				};
			    }else if(ev.key.keysym.sym==SDLK_RIGHT){
				if(input_line->Edit_Right()){
				    focus->need_repaint=true;//NeedRepaintWithSlaves(); why was it with slaves??
				    done=true;
				};
			    };
			}else if(input_code){
			    bool moved=false;
			    if(ev.key.keysym.sym==SDLK_LEFT){
				moved=input_code->Edit_Left();
			    }else if(ev.key.keysym.sym==SDLK_RIGHT){
				moved=input_code->Edit_Right();
			    }else if(ev.key.keysym.sym==SDLK_UP){
				moved=input_code->Edit_Up();
			    }else if(ev.key.keysym.sym==SDLK_DOWN){
				moved=input_code->Edit_Down();
			    };
			    if(moved)focus->need_repaint=true;
			    done=true;
			};
//LOG("focus->mode=%d",focus->mode)ENDL
			if(done){
			}else if(focus->menu){
			    if(ev.key.keysym.sym==SDLK_UP){
				if(focus->mode_selected<0||focus->mode_selected>=modeCount){
				    focus->mode_selected=modeCount-1;
				}else{
				    --focus->mode_selected;
				};
				focus->need_repaint=true;
			    }else if(ev.key.keysym.sym==SDLK_DOWN){
				if(focus->mode_selected<0||focus->mode_selected>=modeCount){
				    focus->mode_selected=0;
				}else{
				    ++focus->mode_selected;
				};
				focus->need_repaint=true;
			    };

			}else if(focus->mode==mode_AxiomEditor){
			    AxiomEditor* editor=focus->axiom_editor;
			    assert(editor);
			    bool moved=false;
			    if(ev.key.keysym.sym==SDLK_LEFT){
				moved=editor->paint.MoveLt();
			    }else if(ev.key.keysym.sym==SDLK_RIGHT){
				moved=editor->paint.MoveRt();
			    }else if(ev.key.keysym.sym==SDLK_UP){
				moved=editor->paint.MoveUp();
			    }else if(ev.key.keysym.sym==SDLK_DOWN){
				moved=editor->paint.MoveDn();
			    };
			    if(moved){
				if(input_line&&!editor->input())input_line->StopInput();
				else if(!input_line&&editor->input())focus->input.StartInput();
				focus->NeedRepaintWithSlaves();
			    };
			}else if(focus->mode==mode_Aggregator){
			    Aggregator* ag=focus->aggregator;
			    assert(ag);
			    bool moved=false;
			    bool target_only=(shift_pressed[0]||shift_pressed[1]);
			    if(ev.key.keysym.sym==SDLK_LEFT){
				moved=ag->paint.MoveLt(target_only);
			    }else if(ev.key.keysym.sym==SDLK_RIGHT){
				moved=ag->paint.MoveRt(target_only);
			    }else if(ev.key.keysym.sym==SDLK_UP){
				moved=ag->paint.MoveUp(target_only);
			    }else if(ev.key.keysym.sym==SDLK_DOWN){
				moved=ag->paint.MoveDn(target_only);
			    };
			    if(moved){
				if(!target_only){
				    ag->UpdateSelection();
				    if(input_line&&!ag->input)input_line->StopInput();
				    else if(!input_line&&ag->input)focus->input.StartInput();
				    focus->NeedRepaintWithSlaves();
				}else{
				    if(ag->paint.targeted()!=ag->paint.selected()&&input_line){
					input_line->StopInput();
					ag->input=false;
				    };
				    focus->need_repaint=true;
				};
			    };
			}else if(focus->mode==mode_AggregatorConseqs){

			    if(focus->master&&focus->master->aggregator){
				Aggregator* ag=focus->master->aggregator;
				assert(ag);
				bool moved=false;
				if(ev.key.keysym.sym==SDLK_LEFT){
				    moved=ag->paint_conseqs.MoveLt();
				}else if(ev.key.keysym.sym==SDLK_RIGHT){
				    moved=ag->paint_conseqs.MoveRt();
				}else if(ev.key.keysym.sym==SDLK_UP){
				    moved=ag->paint_conseqs.MoveUp();
				}else if(ev.key.keysym.sym==SDLK_DOWN){
				    moved=ag->paint_conseqs.MoveDn();
				};
				if(moved){
				    focus->NeedRepaintWithSlaves();
				};
			    };
			};

		    }else if(ev.key.keysym.sym==SDLK_PAGEDOWN){
			++focus->page;
			focus->need_repaint=true;
		    }else if(ev.key.keysym.sym==SDLK_PAGEUP){
			if(focus->page>0){
			    --focus->page;
			    focus->need_repaint=true;
			};
			//...
		    };
		};
                break;
            case SDL_KEYUP:
	    {
		bool unshifted=false;
		if(ev.key.keysym.sym==SDLK_LCTRL){
		    ctrl_pressed[0]=0;
		}else if(ev.key.keysym.sym==SDLK_RCTRL){
		    ctrl_pressed[1]=0;
		}else if(ev.key.keysym.sym==SDLK_LALT){
		    alt_pressed[0]=0;
		}else if(ev.key.keysym.sym==SDLK_RALT){
		    alt_pressed[1]=0;
		}else if(ev.key.keysym.sym==SDLK_LSHIFT){
		    shift_pressed[0]=0;
		    unshifted=!shift_pressed[1];
		}else if(ev.key.keysym.sym==SDLK_RSHIFT){
		    shift_pressed[1]=0;
		    unshifted=!shift_pressed[0];
		};

		if(unshifted&&focus->mode==mode_Aggregator){
		    Aggregator* ag=focus->aggregator;
		    assert(ag);
		    if(ag->paint.targeted()!=ag->paint.selected()){
			if(ag->MoveSelectedToTargeted()){

			    if(ag->input)focus->input.StartInput();
			    else focus->input.StopInput();
			    focus->NeedRepaintWithSlaves();
			};
		    };
		};

                break;
	    }
            case SDL_MOUSEMOTION:
		workspace.PointerMotion(ev.motion.x,ev.motion.y);
                break;
            case SDL_MOUSEBUTTONDOWN:
		assert(SDL_GetWindowID(window)==ev.button.windowID);
		workspace.PointerButton(ev.button.button,1);
                break;
            case SDL_MOUSEBUTTONUP:
		assert(SDL_GetWindowID(window)==ev.button.windowID);
		workspace.PointerButton(ev.button.button,0);
                break;
	    case SDL_TEXTINPUT:
		if(focus){
		    Input* input=Input::Active();
		    if(input&&input->type==Input::Line){
			InputLine* line=(InputLine*)input;
			if(line&&line->Edit_AddText(ev.text.text)){
			    focus->need_repaint=true;
			};
		    }else{
			InputCode* code=(InputCode*)input;
			if(code&&code->Edit_AddText(ev.text.text)){
			    focus->need_repaint=true;
			};
		    };
		};
		break;
	    case SDL_TEXTEDITING:
		break;
	    };
	};
	RepaintAllTiles1();
	if(had_event){
	    workspace.Update();
	}else{
	    if(!use_test){
		SDL_Delay(40);
	    };
time_t t0=time(0);
int count=0;
while(use_test){
    if(workspace_surface){
	Test();
	Save(save_filename);
	if((++count&3)==0)Load(save_filename);
	workspace.Update();
    };

    if(time(0)!=t0)break;
};
	};
    };
    if(fd_keylog>=0){
	close(fd_keylog);
	fd_keylog=-1;
	assert(!keylog_readonly);
	if(0!=unlink(filename_keylog)){
	    perror("unlink");
	};
    };

}

const char* startup_message=
"Crystallect v%s\n"
"Copyright (C) 2025 Yaroslav Granowski\n"
"License GPLv3+: GNU GPL version 3 or later <https:/""/gnu.org/licenses/gpl.html>.\n"
"This is free software: you are free to change and redistribute it.\n"
"There is NO WARRANTY, to the extent permitted by law.\n\n"
;

int main(int argc,char** argv)
{
    fprintf(stderr,startup_message,version);

    InitList(&tiles);
    workspace.Init();
    main_base.Init();

    for(int i=1;i<argc;++i){
	const char* p=argv[i];
	const char* end=p+strlen(p);
	if(ParseString(p,end,"--data=")){
	    save_filename=p;
	}else if(ParseString(p,end,"--keylog=")){
	    filename_keylog=p;
	    use_keylog=true;
	}else if(ParseString(p,end,"--keylog-skip-last=")){
	    keylog_skip_last=atoi(p);
	}else if(ParseString(p,end,"--keylog-readonly")){
	    keylog_readonly=true;
	}else if(ParseString(p,end,"--code-cpp=")){
	    filename_code_cpp=p;
	}else if(ParseString(p,end,"--code-h=")){
	    filename_code_h=p;
	}else if(ParseString(p,end,"--code-include=")){
	    filename_code_include=p;
	}else{
	    fprintf(stderr,"Unrecognized argument: %s\n"
			   "USAGE: %s [options]\n"
			   "\t--data=filename\n"
			   "\t--keylog=filename\n"
			   "\t--keylog-skip-last=count\n"
			   "\t--keylog-readonly\n"
			   "\t--code-cpp=cppfile\n"
			   "\t--code-h=header\n"
			   "\t--code-include=filename: cppfile will have #include \"filename\"\n"
		,argv[i],argv[0]);
	    abort();
	};
    };



    if(save_filename){
	if(Load(save_filename,false)){
	    fprintf(stderr,"%s %d: Loaded from %s\n",__FILE__,__LINE__,save_filename);
	}else{
	    RefreshFont();
	};
    }else{
	RefreshFont();
    };

    setenv("SDL_VIDEODRIVER","wayland",0);

    fprintf(stderr,"SDL Version: %d.%d\n",SDL_MAJOR_VERSION,SDL_MINOR_VERSION);

    if(0!=SDL_Init(SDL_INIT_VIDEO)){
	fprintf(stderr,"%s %d:%s\n",__FILE__,__LINE__,SDL_GetError());
	return -1;
    };

    char title[256];
    snprintf(title,sizeof(title),"Crystallect%s%s",save_filename?": ":"",save_filename?save_filename:"");

    window=SDL_CreateWindow(title,SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,0,0,SDL_WINDOW_RESIZABLE);
    if(!window){
	fprintf(stderr,"%s %d: %s\n",__FILE__,__LINE__,SDL_GetError());
    }else{

	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if(!SDL_GetWindowWMInfo(window,&info)){
	    fprintf(stderr,"%s %d: %s\n",__FILE__,__LINE__,SDL_GetError());
	}else if(info.subsystem==SDL_SYSWM_WAYLAND){
	    fprintf(stderr,"Using subsystem %d (Wayland)\n",info.subsystem);
	}else if(info.subsystem==SDL_SYSWM_X11){
	    fprintf(stderr,"Using subsystem %d (X11)\n",info.subsystem);
	}else{
	    fprintf(stderr,"Using subsystem %d (Unknown)\n",info.subsystem);
	};


	WindowLoop(window);
	SDL_DestroyWindow(window);
    };

    SDL_Quit();

    return 0;
}
