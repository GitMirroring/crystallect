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
#ifndef Graniar_Parsing_H
#define Graniar_Parsing_H
#include <stddef.h>
#include <stdint.h>

bool ParseChar(const char* &p,const char* end,char c);

bool ParseEndl(const char* &p,const char* end);

bool ParseBlank(const char* &p,const char* end);
bool ParseSpace(const char* &p,const char* end);

bool ParseSpaceAndComments(const char* &p,const char* end);

bool ParseLine(const char* &p,const char* end);

bool ParseString(const char* &p,const char* end,const char* s);

bool ParseDigitBase8(const char* &p,const char* end,int* res);
bool ParseDigitBase10(const char* &p,const char* end,int* res);
bool ParseDigitBase16(const char* &p,const char* end,int* res);

bool Parse_uint32_Base10(const char* &p,const char* end,uint32_t* pres);
bool Parse_uint32(const char* &p,const char* end,uint32_t* pres);

int ScanSelect(const char* &case_begin,const char* &body_begin,const char* &body_end,
	       const char* &p,const char* end,int n_cases,const char* (*braces)[2]);

bool PrintChar(char* &p,const char* end,char c);
bool PrintString(char* &p,const char* end,const char* s);

//bool Print_int32_Base10(char* &p,const char* end,uint32_t n);
bool Print_int32_Base10(char* &p,const char* end,int32_t n);

bool ParseName(const char* &p,const char* end);

bool ParseData(const char* &p,const char* end,void* data,size_t size);
template<class T>bool ParseData(const char* &p,const char* end,T*);
template<class T>bool ParseArray(const char* &p,const char* end,T*,size_t count);

bool PrintData(char* &p,const char* end,const void* data,size_t size);
template<class T>bool PrintData(char* &p,const char* end,const T*);
template<class T>bool PrintArray(char* &p,const char* end,const T*,size_t count);
template<class T>bool PrintValue(char* &p,const char* end,const T&);


#include "parsing_inline.h"
#endif
