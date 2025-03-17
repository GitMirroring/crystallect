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
#ifndef Graniar_Compositor_Input_H
#define Graniar_Compositor_Input_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

//extern int line_height;

struct Input{
    int type;
    enum{Line,Code};

    void Init();
    void Free();
    bool StartInput();
    bool StopInput();

    static Input* Active();
};

static const int InputLine_cols=1024;

struct InputLine:Input{
    char32_t symbols[InputLine_cols];
    int cursor_col;
    int cursor_x;
    int size;
    void Init();

    bool PrintLine(char* &p,const char* end);

    void PaintCursor(struct Bitmap*,SDL_Rect* rect,int x,int line_height);
    int Paint(struct Bitmap*,SDL_Rect* rect,void* font_face,int line_height);

    bool Edit_AddText(const char* utf8_text,size_t size);
    bool Edit_AddText(const char* utf8_text);
    bool Edit_Backspace();
    bool Edit_Delete();
    bool Edit_Left();
    bool Edit_Right();
};


static const int InputCode_cols=255;
static const int InputCode_rows=256;

struct InputCode:Input{
    char32_t lines[InputCode_rows][InputCode_cols+1];
    int sizes[InputCode_rows];
    int cursor_col;
    int cursor_row;
    int offset_x;
    int offset_y;
    int n_rows;

    void Init();
    void Free();
    bool Save(char* &p,const char* end);
    bool Load(const char* &p,const char* end);

    bool PrintCode(char* &p,const char* end,int shift);

    void Paint(struct Bitmap*,SDL_Rect* rect,void* font_face,int line_height);

    bool Edit_AddText(const char* utf8_text,size_t size);
    bool Edit_AddText(const char* utf8_text);
    bool Edit_Backspace();
    bool Edit_Delete();
    bool Edit_Left();
    bool Edit_Right();
    bool Edit_Home();
    bool Edit_End();
    bool Edit_Up();
    bool Edit_Down();
    bool Edit_Enter();
};

#endif
