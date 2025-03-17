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

/*
    Currently it works only with 32bit SDL_Surface

    Takes care about storage of pixels whether for display or archiving purposes.

    Pixel: Abstraction level for storage of individual pixel data, optimized for
           operation with particular Bitmap
	   Set,Get( int rgb = {0=red,1=green,2=blue})
	   Settting and Getting value may change it due to precision decrease

    Bitmap: Abstraction level for storage of entire bitmap data.
	    Initialization is context-depended and vary on platform.
	    With and height are constant and for optimization purposes
	    boundary checks are left to user

    context: Represent whatever actually need that stored data.
	     Platform dependent and behaviour is conditional-compiled
*/

#ifndef Graniar_Bitmap_H
#define Graniar_Bitmap_H
#include "Bitmap_inline.h"

typedef double brightness;

struct Bitmap;

struct Pixel:Pixel_private{
};


struct Bitmap:Bitmap_private{
    bool Init(void* context,double gamma_correction=1);
    void Free();

    void SetPixel(Pixel&,brightness r,brightness g,brightness b,brightness a)const;
    void SetPixel(Pixel&,uint8_t r,uint8_t g,uint8_t b,uint8_t a)const;
    void SetPixel(int x,int y,const Pixel&);

    void FillRect(int x,int y,int w,int h,const Pixel&);

    void GetPixel(Pixel&,int x,int y)const;
    void GetPixel(brightness& r,brightness& g,brightness& b,brightness& a,const Pixel&)const;

    int GetWidth()const;
    int GetHeight()const;
};



#include "Bitmap_inline.h"
#endif
