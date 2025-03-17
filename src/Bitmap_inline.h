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
#ifndef Graniar_Bitmap_private
#define Graniar_Bitmap_private
#include "Bitmap.h"

#ifdef USE_SDL

#include <SDL2/SDL.h>

struct Pixel_private{
    uint32_t value;
};

struct Bitmap_private{
    SDL_Surface* surface;
    double gamma_correction;
};


#else
#error "Unsupported environment"
#endif

#else
#ifndef Graniar_Bitmap_inline
#define Graniar_Bitmap_inline
#include "assert.h"
#include "Bitmap.h"
#ifdef USE_SDL


inline int Bitmap::GetWidth()const
{
    return surface?surface->w:0;
}

inline int Bitmap::GetHeight()const
{
    return surface?surface->h:0;
}

inline bool Bitmap::Init(void* context,double gamma_correction)
{
    SDL_Surface* s=(SDL_Surface*)context;
    if(!s||s->format->BitsPerPixel!=32){
	surface=0;
	return 0;
    };
    if(SDL_MUSTLOCK(s)){
	if(0!=SDL_LockSurface(s)){
	    surface=0;
	    return 0;
	};
    };
    surface=s;
    this->gamma_correction=gamma_correction;
    return 1;
}

inline void Bitmap::Free()
{
    if(surface){
	if(SDL_MUSTLOCK(surface)){
	    SDL_UnlockSurface(surface);
	};
	surface=0;
    };
}

inline uint8_t Bitmap_brightness_to_uint8(brightness b)
{
    uint8_t res;
    b*=256;
    if(b<0)res=0;
    else if(b>255)res=255;
    else res = (uint8_t)(b+0.5);
    return res;
}

inline uint8_t Bitmap_brightness_to_uint8(double gamma,brightness b)
{
    uint8_t res;
    brightness b1=pow(b<0?0:b,1/gamma);
    b1*=256;
    if(b1>255)res=255;
    else res = (uint8_t)(b1+0.5);
    return res;
}

inline brightness Bitmap_uint8_to_brightness(uint8_t n)
{
    return (brightness(n)+0.5)/256;
}

inline brightness Bitmap_uint8_to_brightness(double gamma,uint8_t n)
{
    return pow((brightness(n)+0.5)/256,gamma);
}

inline void Bitmap::SetPixel(Pixel& pixel,brightness r,brightness g,brightness b,brightness a)const
{
    if(gamma_correction==1){
	pixel.value=SDL_MapRGBA(surface->format,Bitmap_brightness_to_uint8(r),
						Bitmap_brightness_to_uint8(g),
						Bitmap_brightness_to_uint8(b),
						Bitmap_brightness_to_uint8(a));
    }else{
	pixel.value=SDL_MapRGBA(surface->format,Bitmap_brightness_to_uint8(gamma_correction,r),
						Bitmap_brightness_to_uint8(gamma_correction,g),
						Bitmap_brightness_to_uint8(gamma_correction,b),
						Bitmap_brightness_to_uint8(a));
    };
}

inline void Bitmap::SetPixel(Pixel& pixel,uint8_t r,uint8_t g,uint8_t b,uint8_t a)const
{
    pixel.value=SDL_MapRGBA(surface->format,r,g,b,a);
}

inline void Bitmap::GetPixel(brightness& r,brightness& g,brightness& b,brightness& a,const Pixel& pixel)const
{
    uint8_t r8,g8,b8,a8;

    SDL_GetRGBA(pixel.value,surface->format,&r8,&g8,&b8,&a8);
    if(gamma_correction==1){
	r=Bitmap_uint8_to_brightness(r8);
	g=Bitmap_uint8_to_brightness(g8);
	b=Bitmap_uint8_to_brightness(b8);
    }else{
	r=Bitmap_uint8_to_brightness(gamma_correction,r8);
	g=Bitmap_uint8_to_brightness(gamma_correction,g8);
	b=Bitmap_uint8_to_brightness(gamma_correction,b8);
    };
    a=Bitmap_uint8_to_brightness(a8);
}

inline void Bitmap::SetPixel(int x,int y,const Pixel& pixel)
{
if(x<0||x>=surface->w||y<0||y>=surface->h)return;
    void* row=((uint8_t*)surface->pixels)+surface->pitch*y;
    assert(surface->format->BitsPerPixel==32);
    uint32_t* p=((uint32_t*)row)+x;
    *p = pixel.value;
}

inline void Bitmap::FillRect(int x,int y,int w,int h,const Pixel& pixel)
{
if(x<0)x=0;
if(y<0)y=0;
if(x>=surface->w||y>=surface->h)return;
if(w>surface->w-x)w=surface->w-x;
if(h>surface->h-y)h=surface->h-y;

    assert(surface->format->BitsPerPixel==32);

    uint32_t* row0=(uint32_t*)(((uint8_t*)surface->pixels)+surface->pitch*y)+x;
    for(int dx=0;dx<w;++dx)row0[dx]=pixel.value;
    uint8_t* row1=(uint8_t*)row0;
    for(int dy=1;dy<h;++dy){
	row1+=surface->pitch;
	memcpy(row1,row0,w*4);
    };
}


inline void Bitmap::GetPixel(Pixel& pixel,int x,int y)const
{
if(x<0||x>=surface->w||y<0||y>=surface->h)return;
    void* row=((uint8_t*)surface->pixels)+surface->pitch*y;
    assert(surface->format->BitsPerPixel==32);
    uint32_t* p=((uint32_t*)row)+x;
    pixel.value=*p;
}


#endif
#endif
#endif
