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
#ifndef Graniar_Font_H
#define Graniar_Font_H
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_GLYPH_H
#include <errno.h>
#include <iconv.h>
#include <functional>
#include <stdint.h>


FT_Face LoadFont(const char* font_path);
bool SetFontSize(FT_Face,float new_font_width,float new_font_height);

bool ForEachGlyph(FT_Face face,int len,const char32_t* text,std::function<void(int i,float offset,float advance,uint32_t index)> f);
bool ForEachGlyph(FT_Face face,int len,const char* text,std::function<void(int i,float offset,float advance,uint32_t index)> f);

int RenderText(FT_Face face,int len,const char32_t* text,std::function<void(int i,int x,int y,uint8_t alpha)> callback);
int RenderText(FT_Face face,int len,const char* text,std::function<void(int i,int x,int y,uint8_t alpha)> callback);

#endif

