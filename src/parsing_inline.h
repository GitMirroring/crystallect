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
#include <ctype.h>
#include <stdio.h>
#include <string.h>

inline bool ParseChar(const char* &p,const char* end,char c)
{
    if(p>=end||*p!=c)return 0;
    ++p;
    return 1;
}

inline bool ParseEndl(const char* &p,const char* end)
{
    const char* p0=p;
    ParseChar(p,end,'\r');
    ParseChar(p,end,'\n');
    return p>p0;
}

inline bool ParseBlank(const char* &p,const char* end)
{
    const char* p0=p;
    while(p<end&&(*p==' '||*p=='\t'))++p;
    return p>p0;
}

inline bool ParseSpace(const char* &p,const char* end)
{
    const char* p0=p;
    while(p<end&&(*p==' '||*p=='\t'||*p=='\r'||*p=='\n'))++p;
    return p>p0;
}

inline bool ParseLine(const char* &p,const char* end)
{
    const char* p1=p;
    while(!ParseEndl(p1,end)){
	if(p1>=end)return 0;
	++p1;
    };
    p=p1;
    return 1;
}

inline bool ParseSpaceAndComments(const char* &p,const char* end)
{
    const char* p0=p;
    const char* p1=p;
    while(true){
        ParseSpace(p1,end);
	p=p1;
	if(end-p1<2||*p1!='/')break;
	if(p1[1]=='/'){
	    p1+=2;
	    if(!ParseLine(p1,end))p1=end;
	}else if(p1[1]=='*'){
	    p1+=2;
	    while(true){
		if(p1==end)return p>p0;
		if(*(p1++)!='*')continue;
		if(p1==end)return p>p0;
		if(*p1!='/')continue;
		++p1;
		break;
	    };
	}else{
	    break;
	};
    };
    return p>p0;
}

inline bool ParseString(const char* &p,const char* end,const char* s)
{
    int len=strlen(s);
    if(end-p>=len&&0==memcmp(p,s,len)){
	p+=len;
	return 1;
    }else{
	return 0;
    };
}

inline bool ParseDigitBase8(const char* &p,const char* end,int* res)
{
    if(p>=end)return 0;
    if(*p<'0'||*p>'7')return 0;
    if(res)*res=*(p++)-'0';
    return 1;
}

inline bool ParseDigitBase10(const char* &p,const char* end,int* res)
{
    if(p>=end)return 0;
    if(*p<'0'||*p>'9')return 0;
    *res=*(p++)-'0';
    return 1;
}

inline bool ParseDigitBase16(const char* &p,const char* end,int* res)
{
    static bool inited=false;
    static uint8_t table[256];
    if(!inited){
	inited=true;
	memset(table,0xFF,sizeof(table));
	for(int i=0;i<10;++i)table['0'+i]=i;
	for(int i=0;i<6;++i)table['A'+i]=table['a'+i]=10+i;
    };

    if(p>=end)return false;
    uint8_t c=table[*(uint8_t*)p];
    if(c>=0x10)return false;
    *res=c;
    ++p;
    return true;
}

inline bool Parse_uint32_Base10(const char* &p,const char* end,uint32_t* pres)
{
    uint32_t res=0;
    const char* p1=p;
    int digit;
    while(ParseDigitBase10(p1,end,&digit)){
	uint32_t res1=res*10+digit;
	if(res1<res)return 0;
	res=res1;
    };
    if(p1<=p)return 0;
    p=p1;
    if(pres)*pres=res;
    return 1;
}

inline bool Print_int32_Base10(char* &p,const char* end,int32_t n)
{
    char buf[16];snprintf(buf,sizeof(buf),"%d",n);
    return PrintString(p,end,buf);
}

inline bool Parse_uint32(const char* &p,const char* end,uint32_t* pres)
{
    uint32_t res=0;
    const char* p1=p;
    int digit;
    if(ParseChar(p1,end,'0')){
	if(ParseChar(p1,end,'x')||ParseChar(p1,end,'X')){
	    while(ParseDigitBase16(p1,end,&digit)){
		res=(res<<4)|digit;
		if(p1-p>10)return false;
	    };
	    if(p1-p==2)return false;
	}else{
	    while(ParseDigitBase8(p1,end,&digit)){
		uint32_t res1=res*8+digit;
		if(res1<res)return false;
		res=res1;
	    };
	};
	p=p1;
	if(pres)*pres=res;
	return true;
    }else{
	return Parse_uint32_Base10(p,end,pres);
    };
}


inline bool ParseName(const char* &p,const char* end)
{
    if(p>=end)return false;
    if(!isalpha(*p)&&*p!='_')return false;
    ++p;
    while(p<end){
	if(!isalnum(*p)&&*p!='_')break;
	++p;
    };
    return true;
}

inline bool PrintChar(char* &p,const char* end,char c)
{
    if(p>=end)return false;
    *(p++)=c;
    return true;
}
inline bool PrintString(char* &p,const char* end,const char* s)
{
    if(!s)return false;
    int len=strlen(s);
    if(end-p<len)return false;
    memcpy(p,s,len);
    p+=len;
    return true;
}

inline bool ParseData(const char* &p,const char* end,void* data,size_t size)
{
    if(end-p<size)return false;
    memcpy(data,p,size);
    p+=size;
    return true;
}

inline bool PrintData(char* &p,const char* end,const void* data,size_t size)
{
    if(end-p<size)return false;
    memcpy(p,data,size);
    p+=size;
    return true;
}

template<class T>inline bool ParseData(const char* &p,const char* end,T* data)
{
    return ParseData(p,end,data,sizeof(T));
}

template<class T>inline bool ParseArray(const char* &p,const char* end,T* data,size_t count)
{
    return ParseData(p,end,data,sizeof(T)*count);
}

template<class T>inline bool PrintData(char* &p,const char* end,const T* data)
{
    return PrintData(p,end,data,sizeof(T));
}

template<class T>inline bool PrintArray(char* &p,const char* end,const T* data,size_t count)
{
    return PrintData(p,end,data,sizeof(T)*count);
}

template<class T>inline bool PrintValue(char* &p,const char* end,const T& data)
{
    return PrintData(p,end,&data,sizeof(T));
}
