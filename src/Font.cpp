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
#include "Font.h"
#include "utils.h"

#include <stdlib.h>
#include <string.h>


bool ForEachGlyph(FT_Face face,int n_glyphs,const char32_t* text,std::function<void(int i,float offset,float size,uint32_t index)> f)
{
    float offset=0;
    uint32_t prev_index=0;
    bool res=true;
    for(int j=0;j<n_glyphs;++j){
	uint32_t index=FT_Get_Char_Index(face,text[j]);
	if(0==index){
	    fprintf(stderr,"%s %d: FT_Get_Char_Index(%X) returned 0\n",__FILE__,__LINE__,text[j]);
	    res=false;
	    break;
	};
	if(j>0){
	    FT_Vector kerning;
	    int error=FT_Get_Kerning(face,prev_index,index,FT_KERNING_DEFAULT,&kerning);
	    if(error){
		fprintf(stderr,"Line %d: FT_Get_Kerning(0x%X,0x%X) error\n",__LINE__,prev_index,index);
	    }else{
		offset+=kerning.x/64.0;
	    };
	};
	int error=FT_Load_Glyph(face,index,FT_LOAD_DEFAULT);
	if(0!=error){
	    fprintf(stderr,"%s %d: FT_Load_Glyph(%d) error\n",__FILE__,__LINE__,index);
	    res=false;
	    break;
	    return false;
	};
	FT_GlyphSlot slot=face->glyph;
	float advance=slot->metrics.horiAdvance/64.0;

	f(j,offset,advance,index);

	prev_index=index;
	offset+=advance;
    };
    return res;
}

bool ForEachGlyph(FT_Face face,int n_glyphs,const char* text,std::function<void(int i,float offset,float size,uint32_t index)> f)
{//bool obsolete
    iconv_t converter=iconv_open("utf32","koi8r");
    assert(converter!=(iconv_t)-1);

    float offset=0;
    uint32_t prev_index=0;
    bool res=true;
    for(int j=0;j<n_glyphs;++j){
	uint32_t utf32;
	char* inbuf=(char*)text+j;
	size_t inbytesleft=1;
	do{
	    char* outbuf=(char*)&utf32;
	    size_t outbytesleft=4;
	    iconv(converter,&inbuf,&inbytesleft,&outbuf,&outbytesleft);
	}while(inbytesleft>0);
	uint32_t index=FT_Get_Char_Index(face,utf32);
	if(0==index){
	    fprintf(stderr,"%s %d: FT_Get_Char_Index(%X) returned 0\n",__FILE__,__LINE__,utf32);
	    res=false;
	    break;
	};
	if(j>0){
	    FT_Vector kerning;
	    int error=FT_Get_Kerning(face,prev_index,index,FT_KERNING_DEFAULT,&kerning);
	    if(error){
		fprintf(stderr,"Line %d: FT_Get_Kerning(0x%X,0x%X) error\n",__LINE__,prev_index,index);
	    }else{
		offset+=kerning.x/64.0;
	    };
	};
	int error=FT_Load_Glyph(face,index,FT_LOAD_DEFAULT);
	if(0!=error){
	    fprintf(stderr,"%s %d: FT_Load_Glyph(%d) error\n",__FILE__,__LINE__,index);
	    res=false;
	    break;
	    return false;
	};
	FT_GlyphSlot slot=face->glyph;
	float advance=slot->metrics.horiAdvance/64.0;

	f(j,offset,advance,index);

	prev_index=index;
	offset+=advance;
    };
    iconv_close(converter);
    return res;
}

FT_Library ft_library;
int ft_library_ref_count;

FT_Face LoadFont(const char* font_path)
{
    static bool first_call=1;
    if(first_call){
	first_call=0;
	ft_library_ref_count=0;
    };

    FT_Face face=0;
    FT_Face new_face=0;
    bool valid=1;
    if(font_path){
	int error;
	if(ft_library_ref_count==0){
	    error=FT_Init_FreeType(&ft_library);
	    if(error){
		fprintf(stderr,"%s %d: FT_Init_FreeType returned %d\n",__FILE__,__LINE__,error);
		valid=0;
	    };
	};
	if(valid){
	    error=FT_New_Face(ft_library,font_path,0,&new_face);
	    if(error){
		fprintf(stderr,"%s %d: FT_New_Face returned %d\n",__FILE__,__LINE__,error);
		if(ft_library_ref_count==0){
		    FT_Done_FreeType(ft_library);
		};
		valid=false;
	    }else{
		++ft_library_ref_count;
	    };
	};
    };
    if(!valid)return face;

    if(face){
	FT_Done_Face(face);
	assert(ft_library_ref_count>0);
	if(0==--ft_library_ref_count){
	    FT_Done_FreeType(ft_library);
	};
	face=0;
    };
    face=new_face;
    if(!face)return face;

    float new_font_width=face->size->metrics.max_advance;
    float new_font_height=face->size->metrics.height;

//    ResetGlyphIndices();
    if(new_font_width>0&&new_font_height>0){
	assert(0=="Alert on functionality change, it didn't work before");
//        ApplyNewFontSize(new_font_width,new_font_height);
    };
    return face;
}

bool SetFontSize(FT_Face face,float new_font_width,float new_font_height)
{
//    if(new_font_width==font_width&&new_font_height==font_height)return true;

    FT_F26Dot6 new_width=int(new_font_width*64);
    FT_F26Dot6 new_height=int(new_font_height*64);
    int error=FT_Set_Char_Size(face,new_width,new_height,0,0);
    if(error){
	fprintf(stderr,"%s %d: FT_Set_Char_Size returned %d\n",__FILE__,__LINE__,error);
	return false;
    };

//LOG("new_font_height=%f",new_font_height)ENDL
//LOG("face->size->metrics.height=%f",face->size->metrics.height/64.0)ENDL

//    ApplyNewFontSize(new_width/64.0,new_height/64.0);
    return 1;
}

int RenderText(FT_Face face,int len,const char32_t* text,std::function<void(int i,int x,int y,uint8_t alpha)> callback)
{
    int ascender=face->size->metrics.ascender;
    int descender=face->size->metrics.descender;
    int height=(ascender-descender+63)>>6;//new_font_height;//face->size->metrics.height;


//LOG("max_advance_width=%d",face->size->metrics.max_advance_width)ENDL
//LOG("max_advance_height=%d",face->size->metrics.max_advance_height)ENDL
/*
LOG("max_advance_width=%f",face->max_advance_width/64.0)ENDL
LOG("max_advance_height=%f",face->max_advance_height/64.0)ENDL
LOG("ascender=%f",face->ascender/64.0)ENDL
LOG("descender=%f",face->descender/64.0)ENDL
LOG("height=%f",face->height/64.0)ENDL
LOG("bbox.x= %f : %f",face->bbox.xMin/64.0,face->bbox.xMax/64.0)ENDL
LOG("bbox.y= %f : %f",face->bbox.yMin/64.0,face->bbox.yMax/64.0)ENDL
*/

    float baseline_dy=ascender/64.0;
    int width=0;
    int error=0;
    bool valid=ForEachGlyph(face,len,text,[&](int i,float offset,float advance,uint32_t index){
	if(error)return;
	float x=offset;
	float y=baseline_dy;
	if(width<=offset+advance)width=offset+advance+1;

	error=FT_Load_Glyph(face,index,FT_LOAD_DEFAULT);
	if(error){fprintf(stderr,"%s %d: FT_Load_Glyph(%X) error %d\n",__FILE__,__LINE__,index,error);return;};

	FT_Glyph glyph;
	error=FT_Get_Glyph(face->glyph,&glyph);
	if(error){
	    fprintf(stderr,"Line %d: FT_Get_Glyph error\n",__LINE__);
	}else{
	    int nx=int(x);
	    int ny=int(y);

	    FT_Vector origin;
	    origin.x=int(x*64+0.5)-nx*64;
	    origin.y=int(y*64+0.5)-ny*64;

	    error=FT_Glyph_To_Bitmap(&glyph,FT_RENDER_MODE_NORMAL,&origin,1);
	    if(error){
		fprintf(stderr,"Line %d: FT_Glyph_To_Bitmap error\n",__LINE__);
	    }else{
		FT_BitmapGlyph bmp_glyph=(FT_BitmapGlyph)glyph;

//LOG("bmp_glyph->left=%d, bmp_glyph->top=%d",bmp_glyph->left,bmp_glyph->top)ENDL

//		float xMin=nx+bmp_glyph->left;
//		float yMin=ny-bmp_glyph->top;
		int xMin=nx+bmp_glyph->left;
		int yMin=ny-bmp_glyph->top;

		for(int dy=0;dy<bmp_glyph->bitmap.rows;++dy){
		    for(int dx=0;dx<bmp_glyph->bitmap.width;++dx){
			uint8_t alpha=bmp_glyph->bitmap.buffer[dy*bmp_glyph->bitmap.width+dx];
			if(alpha>0){
			    int nx=xMin+dx;
			    int ny=yMin+dy;
if(!(nx>=0&&nx<width&&ny>=0&&ny<height)){

LOG("bmp_glyph->left=%d, bmp_glyph->top=%d",bmp_glyph->left,bmp_glyph->top)ENDL
LOG("x=%f",x)ENDL


LOG("width=%d,height=%d,nx=%d,ny=%d",width,height,nx,ny)ENDL
};
//			    assert(nx>=0&&nx<width&&ny>=0&&ny<height);
			    callback(i,nx,ny,alpha);
			};
		    };
		};
	    };
	};

	FT_Done_Glyph(glyph);
    });

    assert(valid&&!error);
    return width;
}


int RenderText(FT_Face face,int len,const char* text,std::function<void(int i,int x,int y,uint8_t alpha)> callback)
{//obsolete
    int ascender=face->size->metrics.ascender;
    int descender=face->size->metrics.descender;
    int height=(ascender-descender+63)>>6;//new_font_height;//face->size->metrics.height;


//LOG("max_advance_width=%d",face->size->metrics.max_advance_width)ENDL
//LOG("max_advance_height=%d",face->size->metrics.max_advance_height)ENDL
/*
LOG("max_advance_width=%f",face->max_advance_width/64.0)ENDL
LOG("max_advance_height=%f",face->max_advance_height/64.0)ENDL
LOG("ascender=%f",face->ascender/64.0)ENDL
LOG("descender=%f",face->descender/64.0)ENDL
LOG("height=%f",face->height/64.0)ENDL
LOG("bbox.x= %f : %f",face->bbox.xMin/64.0,face->bbox.xMax/64.0)ENDL
LOG("bbox.y= %f : %f",face->bbox.yMin/64.0,face->bbox.yMax/64.0)ENDL
*/

    float baseline_dy=ascender/64.0;
    int width=0;
    int error=0;
    bool valid=ForEachGlyph(face,len,text,[&](int i,float offset,float advance,uint32_t index){
	if(error)return;
	float x=offset;
	float y=baseline_dy;
	if(width<=offset+advance)width=offset+advance+1;

	error=FT_Load_Glyph(face,index,FT_LOAD_DEFAULT);
	if(error){fprintf(stderr,"%s %d: FT_Load_Glyph(%X) error %d\n",__FILE__,__LINE__,index,error);return;};

	FT_Glyph glyph;
	error=FT_Get_Glyph(face->glyph,&glyph);
	if(error){
	    fprintf(stderr,"Line %d: FT_Get_Glyph error\n",__LINE__);
	}else{
	    int nx=int(x);
	    int ny=int(y);

	    FT_Vector origin;
	    origin.x=int(x*64+0.5)-nx*64;
	    origin.y=int(y*64+0.5)-ny*64;

	    error=FT_Glyph_To_Bitmap(&glyph,FT_RENDER_MODE_NORMAL,&origin,1);
	    if(error){
		fprintf(stderr,"Line %d: FT_Glyph_To_Bitmap error\n",__LINE__);
	    }else{
		FT_BitmapGlyph bmp_glyph=(FT_BitmapGlyph)glyph;

//LOG("bmp_glyph->left=%d, bmp_glyph->top=%d",bmp_glyph->left,bmp_glyph->top)ENDL

//		float xMin=nx+bmp_glyph->left;
//		float yMin=ny-bmp_glyph->top;
		int xMin=nx+bmp_glyph->left;
		int yMin=ny-bmp_glyph->top;

		for(int dy=0;dy<bmp_glyph->bitmap.rows;++dy){
		    for(int dx=0;dx<bmp_glyph->bitmap.width;++dx){
			uint8_t alpha=bmp_glyph->bitmap.buffer[dy*bmp_glyph->bitmap.width+dx];
			if(alpha>0){
			    int nx=xMin+dx;
			    int ny=yMin+dy;
if(0)
if(!(nx>=0&&nx<width&&ny>=0&&ny<height)){

LOG("bmp_glyph->left=%d, bmp_glyph->top=%d",bmp_glyph->left,bmp_glyph->top)ENDL
LOG("x=%f",x)ENDL
LOG("width=%d,height=%d,nx=%d,ny=%d",width,height,nx,ny)ENDL
};
//			    assert(nx>=0&&nx<width&&ny>=0&&ny<height);
			    callback(i,nx,ny,alpha);
			};
		    };
		};
	    };
	};

	FT_Done_Glyph(glyph);
    });

    assert(valid&&!error);
    return width;
}
