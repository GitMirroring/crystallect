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
#ifndef Graniar_Crystallect_Utils_H
#define Graniar_Crystallect_Utils_H
#include <cstdint>
#include <functional>
#include <stdio.h>
#include <unistd.h>

extern const char* log_last_file;
extern int log_last_line;
#define LOG(...){ \
    if(__FILE__!=log_last_file||__LINE__!=log_last_line){\
	fprintf(stderr,"%s%s %d: ",log_last_file?"\n":"",__FILE__,__LINE__);\
	log_last_file=__FILE__;\
	log_last_line=__LINE__;\
    };\
    __VA_OPT__(fprintf(stderr,__VA_ARGS__));}

#define ENDL {log_last_file=0;log_last_line=0;fprintf(stderr,"\n");}


bool ForAllPermutations(int n_vars,int n_vals,std::function<bool(const int* vals)>);
bool ForAllCombinations(int n_vars,int n_vals,std::function<bool(const int* vals)>);
bool ForAllCombinations(int n_vars,const int* n_vals,std::function<bool(const int* vals)>);

template<class T>inline T GetMax(const T& x,const T& y){return x<y?y:x;}
template<class T>inline T GetMin(const T& x,const T& y){return x<y?x:y;}

void PrintVarmap(int size,const int* varmap);
void PrintVarmap(int size,const bool* varmap);

inline void test_free(const char* file,int line,void* p)
{
    fprintf(stderr,"%s %d: memory free(%p)\n",file,line,p);
    free(p);
}

inline void* test_malloc(const char* file,int line,size_t size)
{
    void* res=malloc(size);
    fprintf(stderr,"%s %d: memory malloc(%ld) returned %p\n",file,line,size,res);
    return res;
}

bool SaveVarmap(char* &p,const char* end,int size,const int* data);
bool SaveVarmap(char* &p,const char* end,int size,const bool* data);
bool LoadVarmap(const char* &p,const char* end,int& size,int* res);
bool LoadVarmap(const char* &p,const char* end,int& size,bool* res);
bool LoadSizedVarmap(const char* &p,const char* end,int size,int* res);
bool LoadSizedVarmap(const char* &p,const char* end,int size,bool* res);

template<class T>inline int CompareArrays(int size,const T* lt,const T* rt)
{
    for(int i=0;i<size;++i){
	if(lt[i]<rt[i])return -1;
	if(rt[i]<lt[i])return 1;
    };
    return 0;
}

//#define free(p) test_free(__FILE__,__LINE__,p)
//#define malloc(size) test_malloc(__FILE__,__LINE__,size)

//int MergeVarmaps(int src0_size,const int* src0_data,int src1_size,const int* src1_data,
//		 int* res,int src0_n_vars,int* src0res_varmap,int src1_n_vars,int* src1res_varmap,
//		 bool create_for_missing=true/*obsolete, makes sense to do elsewhere*/);

int MergeVarmaps(int src_n_vars,const int* srcdst0,const int* srcdst1,
		 int dst0_pat_n_vars,int dst0_opt_n_vars,int dst1_pat_n_vars,int dst1_opt_n_vars,
		 int* srcres,int* dst0res_varmap,int* dst1res_varmap);

void InvertVarmap(int src_n_vars,int dst_n_vars,const int* srcdst,int* dstsrc_dups,int* table,int** dstsrc_vars);


void UpdateVarmap(int size,const int* src,int* dst,int old_n_vars,int new_n_vars,const int* oldnew_varmap,bool allow_nulls=true);
void UpdateVarmap(int size,int* varmap,int old_n_vars,int new_n_vars,const int* oldnew_varmap,bool allow_nulls=true);



bool IsPermutation(int n_vars,const int* varmap);
bool IsIdentity(int n_vars,const int* varmap);

void TestMallocs(int n);//allocating and freeing n chunks of memory to catch a case when something corrupted the heap data

template<class T>inline int SortTinyArray(int size,const T* src,T* dst)
{
    int ret_size=0;
    for(int i=0;i<size;++i){
	int j;
	for(j=0;j<ret_size&&dst[j]<src[i];++j);
	if(j==ret_size||dst[j]!=src[i]){
	    for(int k=ret_size;k>j;--k)dst[k]=dst[k-1];
	    dst[j]=src[i];
	    ++ret_size;
	};
    };
    return ret_size;
}

template<class T>inline void CopyArray(int size,const T* src,T* dst)
{
    for(int i=0;i<size;++i)dst[i]=src[i];
}


#endif
