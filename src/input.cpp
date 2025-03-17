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
#include "Bitmap.h"
#include "Font.h"
#include "input.h"
#include "parsing.h"
#include "utils.h"

#include <iconv.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

static const int cursor_space=3;


Input* active_input=0;

void Input::Init()
{
}

void Input::Free()
{
    StopInput();
}

bool Input::StartInput()
{
    if(active_input==this){
	return false;
    }else{
	if(!active_input)SDL_StartTextInput();
	active_input=this;

	if(type==Line){
	    InputLine* line=(InputLine*)this;
	    line->Init();
	};

	return true;
    };
}

bool Input::StopInput()
{
    if(active_input==this){
	active_input=0;
	SDL_StopTextInput();
	if(type==Line){
	    InputLine* line=(InputLine*)this;
	    line->Init();
	};
	return true;
    }else{
	assert(!active_input);
	return false;
    };
}

Input* Input::Active()
{
    return active_input;
}

void InputLine::Init()
{
    Input::Init();
    type=Input::Line;
    cursor_col=0;
    cursor_x=0;
    size=0;
}

bool InputLine::Edit_AddText(const char* utf8_text,size_t utf8_size)
{
    assert(cursor_col>=0&&cursor_col<=InputLine_cols);

    iconv_t converter=iconv_open("utf-32le","utf8");
    assert(converter!=(iconv_t)-1);

    char* inbuf=(char*)utf8_text;
    size_t inbytesleft=utf8_size;

    bool has_tail=(cursor_col<size);

    bool res=true;
    bool was_cr=false;
    while(size<InputLine_cols&&inbytesleft>0){
	char32_t symbol;
	char* outbuf=(char*)&symbol;
	size_t outbytesleft=4;
	if(iconv(converter,&inbuf,&inbytesleft,&outbuf,&outbytesleft)<0){
	    perror("iconv");
	    res=false;
	    break;
	};

	assert(symbol!=U'\xD'&&symbol!=U'\xA');

	int shift=1;
	bool space=false;
	if(symbol==U'\t'){
	    space=true;
	    shift=8;
	}else if(symbol==U' '){
	    space=true;
	};

	if(size<=cursor_col){
	    if(cursor_col+shift>InputLine_cols){
		res=false;
		break;
	    };
	    if(!space){
		while(size<cursor_col)symbols[size++]=U' ';
	    };
	}else{
	    if(size+shift>InputCode_cols){
		res=false;
		break;
	    };
	    for(int i=size-1;i>=cursor_col;--i){
	        symbols[i+shift]=symbols[i];
	    };
	};

	if(!space||cursor_col<size){
	    if(shift==1)symbols[cursor_col]=symbol;
	    else for(int i=0;i<shift;++i)symbols[cursor_col+i]=U' ';
	    size+=shift;
	};
	cursor_col+=shift;
	res=true;
    };
    iconv_close(converter);
    return res;
}


bool InputLine::Edit_AddText(const char* utf8_text)
{
    return Edit_AddText(utf8_text,strlen(utf8_text));
}


bool InputLine::Edit_Backspace()
{
    if(cursor_col<=0)return false;
    --cursor_col;
    if(size>cursor_col){
	memmove(symbols+cursor_col,symbols+cursor_col+1,(size-cursor_col)*sizeof(*symbols));
	--size;
    };
    return true;
}

bool InputLine::Edit_Delete()
{
    if(size<=cursor_col)return false;
    memmove(symbols+cursor_col,symbols+cursor_col+1,(size-cursor_col)*sizeof(*symbols));
    --size;
    return true;
}

bool InputLine::Edit_Left()
{
    if(cursor_col<=0)return false;
    --cursor_col;
    return true;
}

bool InputLine::Edit_Right()
{
    if(cursor_col>=size)return false;
    ++cursor_col;
    return true;
}

bool InputLine::PrintLine(char* &p,const char* end)
{
    if(size==0)return true;
    char* p1=p;

    iconv_t converter=iconv_open("utf8","utf-32le");
    assert(converter!=(iconv_t)-1);

    char* inbuf=(char*)symbols;
    size_t inbytesleft=size*4;

    char* outbuf=p1;
    size_t outbytesleft=end-p1;

    while(0<iconv(converter,&inbuf,&inbytesleft,&p1,&outbytesleft));
    if(inbytesleft){
	if(outbytesleft>0)perror("iconv");
	return false;
    };

    iconv_close(converter);
    p=p1;
    return true;
}

void InputLine::PaintCursor(Bitmap* bitmap,SDL_Rect* rect,int x,int line_height)
{
    Pixel bg_pixel;
    Pixel ink_pixel;
    bitmap->SetPixel(bg_pixel,(uint8_t)255,255,255,0);
    bitmap->SetPixel(ink_pixel,(uint8_t)64,64,64,0);
    if(x+cursor_space<rect->w){
	for(int y=0;y<line_height;++y){
	    if(y>=rect->h)break;
	    bitmap->SetPixel(rect->x+x+cursor_space,rect->y+y,ink_pixel);
	};
    };
}

int InputLine::Paint(Bitmap* bitmap,SDL_Rect* rect,void* _font_face,int line_height)
{
    FT_Face font_face=(FT_Face)_font_face;
    assert(font_face);
    SDL_Color ink_input={0,0,128,255};
    Pixel bg_line;
    Pixel bg_cursor;
    bitmap->SetPixel(bg_line,(uint8_t)240,240,240,0);
    bitmap->SetPixel(bg_cursor,(uint8_t)128,128,240,0);

    int len=0;
    bitmap->FillRect(rect->x,rect->y,rect->w,rect->h,bg_line);

    int cursor_x=0;
    const int cursor_w=cursor_space*2+1;

    int offset_x=0;

    bool show_cursor=(active_input==this);

    if(cursor_col>0&&show_cursor){
	bool valid=false;
	for(int i=size;i<cursor_col;++i)symbols[i]=U' ';
	if(ForEachGlyph(font_face,cursor_col,symbols,[&](int i,float offset,float advance,uint32_t index){
	    if(i==cursor_col-1){
		cursor_x=int(offset+advance+float(1)/64);
		valid=true;
	    };
	})){
	    if(valid){
		if(cursor_x+cursor_w>rect->w){
		    offset_x=(cursor_x+cursor_w-rect->w);
		    cursor_x=rect->w-cursor_w;
		};
	    };
	};
	assert(valid);
    };

    brightness ink_rgba[4]={0,0,0,1};

    auto Render=[&](int pos,int count,int offset_x){
	return RenderText(font_face,count,symbols+pos,[&](int i,int dx,int dy,uint8_t alpha){
	    if(dx<offset_x||dx>=rect->w+offset_x||dy<0||dy>=line_height||dy>=rect->h)return;
	    int x=rect->x+dx-offset_x;
	    int y=rect->y+dy;
	    Pixel pixel;
	    brightness rgba[4];
	    bitmap->GetPixel(pixel,x,y);
	    bitmap->GetPixel(rgba[0],rgba[1],rgba[2],rgba[3],pixel);

	    for(int i=0;i<3;++i){
		rgba[i]=(ink_rgba[i]*alpha+rgba[i]*(255-alpha))/255;
	    };

	    bitmap->SetPixel(pixel,rgba[0],rgba[1],rgba[2],1.0);
	    bitmap->SetPixel(x,y,pixel);
        });
    };

    int ret;
    if(active_input==this){
	if(cursor_col>0)Render(0,cursor_col,offset_x);
	PaintCursor(bitmap,rect,cursor_x,line_height);
	ret=cursor_x+cursor_w;
	if(cursor_col<size)ret+=Render(cursor_col,size-cursor_col,-cursor_x-cursor_w);
    }else{
	ret=Render(0,size,0);
    };
    if(ret>rect->w)ret=rect->w;
    return ret;
}




void InputCode::Init()
{
    Input::Init();
    type=Input::Code;
    cursor_col=0;
    cursor_row=0;
    offset_x=0;
    offset_y=0;
    n_rows=0;
}

void InputCode::Free()
{
    Input::Free();
}

bool InputCode::Edit_AddText(const char* utf8_text,size_t size)
{
    assert(cursor_row>=0&&cursor_row<InputCode_rows);
    assert(cursor_col>=0&&cursor_col<=InputCode_cols);

    iconv_t converter=iconv_open("utf-32le","utf8");
    assert(converter!=(iconv_t)-1);

    char* inbuf=(char*)utf8_text;
    size_t inbytesleft=size;

    bool has_tail=(cursor_row<n_rows-1||cursor_row==n_rows-1&&cursor_col<sizes[cursor_row]);

    bool res=true;
    bool was_cr=false;
    while(sizes[cursor_row]<InputCode_cols&&inbytesleft>0){
	char32_t symbol;
	char* outbuf=(char*)&symbol;
	size_t outbytesleft=4;
	if(iconv(converter,&inbuf,&inbytesleft,&outbuf,&outbytesleft)<0){
	    perror("iconv");
	    res=false;
	    break;
	};
	if(symbol==U'\xA'&&was_cr){
	    was_cr=false;
	    continue;
	};

	was_cr=false;
	if(symbol==U'\xD'||symbol==U'\xA'){
	    was_cr=(symbol==U'\xD');
	    assert(!has_tail);//expected only while loading
	    if(cursor_row>=InputCode_rows)break;
	    ++cursor_row;
	    cursor_col=0;
	    res=true;
	    continue;
	};

	int shift=1;
	bool space=false;
	if(symbol==U'\t'){
	    space=true;
	    shift=8;
	}else if(symbol==U' '){
	    space=true;
	};

	if(n_rows<=cursor_row||sizes[cursor_row]<=cursor_col){
	    if(cursor_col+shift>InputCode_cols){
		res=false;
		break;
	    };
	    if(!space){
		while(n_rows<=cursor_row)sizes[n_rows++]=0;
		while(sizes[cursor_row]<cursor_col)lines[cursor_row][sizes[cursor_row]++]=U' ';
	    };
	}else{
	    if(sizes[cursor_row]+shift>InputCode_cols){
		res=false;
		break;
	    };
	    for(int i=sizes[cursor_row]-1;i>=cursor_col;--i){
	        lines[cursor_row][i+shift]=lines[cursor_row][i];
	    };
	};

	if(!space||cursor_row<n_rows&&cursor_col<sizes[cursor_row]){
	    if(shift==1)lines[cursor_row][cursor_col]=symbol;
	    else for(int i=0;i<shift;++i)lines[cursor_row][cursor_col+i]=U' ';
	    sizes[cursor_row]+=shift;
	};
	cursor_col+=shift;
	res=true;
    };
    iconv_close(converter);
    return res;
}

bool InputCode::Edit_AddText(const char* utf8_text)
{
LOG("Edit_AddText:%s",utf8_text)ENDL
    return Edit_AddText(utf8_text,strlen(utf8_text));
}

bool InputCode::Edit_Backspace()
{
    if(cursor_col==0){
	if(cursor_row==0)return false;

	int prev_size=0;
	if(cursor_row<n_rows){
	    if(sizes[cursor_row-1]+sizes[cursor_row]>InputCode_cols)return false;
	    prev_size=sizes[cursor_row-1];
	    for(int i=0;i<sizes[cursor_row];++i){
		lines[cursor_row-1][sizes[cursor_row-1]++]=lines[cursor_row][i];
	    };
	    for(int row=cursor_row;row<n_rows-1;++row){
		sizes[row]=sizes[row+1];
		for(int i=0;i<sizes[row];++i)lines[row][i]=lines[row+1][i];
	    };
	    --n_rows;
	};
	--cursor_row;
	cursor_col=prev_size;
	return true;
    };

    if(cursor_row<n_rows&&sizes[cursor_row]>=cursor_col){
	for(int i=cursor_col;i<sizes[cursor_row];++i){
	    lines[cursor_row][i-1]=lines[cursor_row][i];
	};
	--sizes[cursor_row];
	while(sizes[cursor_row]>0&&lines[cursor_row][sizes[cursor_row]-1]==U' ')--sizes[cursor_row];
    };
    while(n_rows>0&&sizes[n_rows-1]==0)--n_rows;
    --cursor_col;
    return true;
}

bool InputCode::Edit_Delete()
{
    if(cursor_row>=n_rows)return false;

    if(cursor_col>=sizes[cursor_row]){
	if(cursor_row==n_rows-1)return false;
	if(cursor_col+sizes[cursor_row+1]>InputCode_cols)return false;

	sizes[cursor_row]=cursor_col;
	for(int i=0;i<sizes[cursor_row+1];++i){
	    lines[cursor_row][sizes[cursor_row]++]=lines[cursor_row+1][i];
	};
	for(int row=cursor_row+1;row<n_rows-1;++row){
	    sizes[row]=sizes[row+1];
	    for(int i=0;i<InputCode_cols;++i)lines[row][i]=lines[row+1][i];
	};
	--n_rows;
    }else{
	for(int i=cursor_col+1;i<sizes[cursor_row];++i){
	    lines[cursor_row][i-1]=lines[cursor_row][i];
	};
	--sizes[cursor_row];
	while(sizes[cursor_row]>0&&lines[cursor_row][sizes[cursor_row]-1]==U' ')--sizes[cursor_row];
    };
    while(n_rows>0&&sizes[n_rows-1]==0)--n_rows;
    return true;
}

bool InputCode::Edit_Left()
{
    if(cursor_col<=0){
	if(cursor_row<=0)return false;
	--cursor_row;
	cursor_col=(cursor_row<n_rows?sizes[cursor_row]:0);
    }else{
	--cursor_col;
    };
    return true;
}

bool InputCode::Edit_Right()
{
    if(cursor_col>=InputCode_cols)return false;
    ++cursor_col;
    return true;
}

bool InputCode::Edit_Home()
{
    if(cursor_col==0)return false;
    cursor_col=0;
    return true;
}

bool InputCode::Edit_End()
{
    int row=cursor_row;
    if(cursor_row>=n_rows)row=(n_rows>0?n_rows-1:0);
    int col=(row<n_rows?sizes[row]:0);
    if(cursor_row==row&&cursor_col==col)return false;
    cursor_row=row;
    cursor_col=col;
    return true;
}

bool InputCode::Edit_Up()
{
    if(cursor_row<=0)return false;
    --cursor_row;
    return true;
}

bool InputCode::Edit_Down()
{
    if(cursor_row>=InputCode_rows-1)return false;
    ++cursor_row;
    return true;
}

bool InputCode::Edit_Enter()
{
    if(cursor_row>=InputCode_rows-1||n_rows>=InputCode_rows)return false;
    if(cursor_row<n_rows-1||cursor_row==n_rows-1&&cursor_col<sizes[cursor_row]){
	for(int row=n_rows-1;row>cursor_row;--row){
	    sizes[row+1]=sizes[row];
	    for(int i=0;i<sizes[row];++i)lines[row+1][i]=lines[row][i];
	};
	++n_rows;
	if(sizes[cursor_row]<=cursor_col){
	    sizes[cursor_row+1]=0;
	}else{
	    sizes[cursor_row+1]=sizes[cursor_row]-cursor_col;
	    for(int i=0;i<sizes[cursor_row]-cursor_col;++i){
		lines[cursor_row+1][i]=lines[cursor_row][cursor_col+i];
	    };
	    sizes[cursor_row]=cursor_col;
	    while(sizes[cursor_row]>0&&lines[cursor_row][sizes[cursor_row]-1]==U' ')--sizes[cursor_row];
	};
    };
    ++cursor_row;
    cursor_col=0;
    return true;
}


bool InputCode::PrintCode(char* &p,const char* end,int shift)
{
    assert(shift>=0);
    char* p1=p;

    iconv_t converter=iconv_open("utf8","utf-32le");
    assert(converter!=(iconv_t)-1);

    bool res=true;

    for(int irow=0;irow<n_rows;++irow){
	if(end-p1<=shift){
	    res=false;
	    break;
	};
	memset(p1,' ',shift);
	p1+=shift;

	if(sizes[irow]>0){
	    char* inbuf=(char*)lines[irow];
	    size_t inbytesleft=sizes[irow]*4;

	    char* outbuf=p1;
	    size_t outbytesleft=end-p1;

	    while(0<iconv(converter,&inbuf,&inbytesleft,&p1,&outbytesleft));
	    if(inbytesleft){
		if(outbytesleft>0)perror("iconv");
		res=false;
		break;
	    };
	};
	if(p1>=end){
	    res=false;
	    break;
	};
	*(p1++)='\n';
    };
    iconv_close(converter);
    if(res)p=p1;
    return res;
}

void InputCode::Paint(Bitmap* bitmap,SDL_Rect* rect,void* _font_face,int line_height)
{
    FT_Face font_face=(FT_Face)_font_face;
    assert(font_face);
    SDL_Color ink_input={0,0,128,255};
    Pixel bg_line;
    Pixel bg_cursor;
    bitmap->SetPixel(bg_line,(uint8_t)240,240,240,0);
    bitmap->SetPixel(bg_cursor,(uint8_t)128,128,240,0);

    int len=0;
    bitmap->FillRect(rect->x,rect->y,rect->w,rect->h,bg_line);

    int cursor_y=line_height*cursor_row-offset_y;
    int cursor_h=line_height;

    if(cursor_y+line_height>rect->h){
	offset_y+=(cursor_y+line_height-rect->h);
	cursor_y=rect->h-line_height;
    };
    if(cursor_y<0){
	offset_y+=cursor_y;
	cursor_y=0;
    };

    if(cursor_y<rect->h){
	bool valid=false;
	int cursor_x,cursor_w;

	for(int i=(cursor_row<n_rows?sizes[cursor_row]:0);i<InputCode_cols+1;++i)lines[cursor_row][i]=U' ';
	if(ForEachGlyph(font_face,cursor_col+1,lines[cursor_row],[&](int i,float offset,float advance,uint32_t index){
	    if(i==cursor_col){
		cursor_x=int(offset-1.0/64)-offset_x;
		cursor_w=int(advance+1.0/64);
		valid=true;
	    };
	})){
	    if(valid){
		if(cursor_x+cursor_w>rect->w){
		    offset_x+=(cursor_x+cursor_w-rect->w);
		    cursor_x=rect->w-cursor_w;
		};
		if(cursor_x<0){
		    offset_x+=cursor_x;
		    cursor_x=0;
		};
	        if(cursor_x<rect->w){
		    if(cursor_y+cursor_h>rect->h){
			cursor_h=rect->h-cursor_y;
		    };
		    if(cursor_x+cursor_w>rect->w){
		        cursor_w=rect->w-cursor_x;
		    };
		    bitmap->FillRect(rect->x+cursor_x,rect->y+cursor_y,cursor_w,cursor_h,bg_cursor);
		};
	    };
	};
    }

    brightness ink_rgba[4]={0,0,0,1};

    for(int row=offset_y/line_height;row<n_rows;++row){
	int y0=line_height*row-offset_y;
	if(y0>=rect->h)break;
	int top_cat=(y0<0?-y0:0);
	RenderText(font_face,sizes[row],lines[row],[&](int i,int dx,int dy,uint8_t alpha){
	    if(dx<offset_x||dx>=rect->w+offset_x||dy<top_cat||dy>=line_height||y0+dy>=rect->h)return;
	    int x=rect->x+dx-offset_x;
	    int y=rect->y+y0+dy;
	    Pixel pixel;
	    brightness rgba[4];
	    bitmap->GetPixel(pixel,x,y);
	    bitmap->GetPixel(rgba[0],rgba[1],rgba[2],rgba[3],pixel);

	    for(int i=0;i<3;++i){
		rgba[i]=(ink_rgba[i]*alpha+rgba[i]*(255-alpha))/255;
	    };

	    bitmap->SetPixel(pixel,rgba[0],rgba[1],rgba[2],1.0);
	    bitmap->SetPixel(x,y,pixel);
        });
    };
}

bool InputCode::Save(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"<PortCode size=0x"))return false;
    char* p_size=p1;
    if(!PrintString(p1,end,"0000>\n"))return false;

    iconv_t converter=iconv_open("utf8","utf-32le");
    assert(converter!=(iconv_t)-1);

    char* outbuf=p1;
    for(int row=0;row<n_rows;++row){
	lines[row][sizes[row]]=U'\n';
	char* inbuf=(char*)lines[row];
	size_t inbytesleft=(sizes[row]+1)*4;
	size_t outbytesleft=end-p1;
	while(inbytesleft>0){
	    if(iconv(converter,&inbuf,&inbytesleft,&p1,&outbytesleft)<0){
		perror("iconv");
		iconv_close(converter);
		return false;
	    };
	};
    };
    iconv_close(converter);

    int size=p1-outbuf;
    if(size>=0x10000)return false;
    for(int i=0;i<4;++i){
	int d=((size>>(i*4))&15);
	char c=(d<10?'0'+d:'A'+d-10);
	p_size[3-i]=c;
    };

    if(!PrintString(p1,end,"\n</PortCode>\n"))return false;
    p=p1;
    return true;
}

bool InputCode::Load(const char* &p,const char* end)
{
    const char* p1=p;
    if(!ParseString(p1,end,"<PortCode size="))return false;
    uint32_t size;
    if(!Parse_uint32(p1,end,&size))assert(0);
    if(!ParseString(p1,end,">\n"))assert(0);
    if(end-p1<size)assert(0);
    if(!Edit_AddText(p1,size))assert(0);
    p1+=size;
    if(!ParseString(p1,end,"\n</PortCode>"))assert(0);
    p=p1;
    return true;
}
