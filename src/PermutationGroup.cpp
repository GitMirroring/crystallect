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
#include "names.h"
#include "parsing.h"
#include "PermutationGroup.h"
#include "utils.h"

void PermutationGroup::Init(int n_vars)
{
    assert(n_vars>=0&&n_vars<=64);
    this->n_vars=n_vars;
    InitList(&permutations);
}

void PermutationGroup::Init(PermutationGroup* group)
{
    assert(group);
    n_vars=group->n_vars;
    InitList(&permutations);
    for(Item* item=group->permutations.next;item!=&group->permutations;item=item->next){
	VarPermutation* vp0=(VarPermutation*)item;
	VarPermutation* vp1=(VarPermutation*)malloc(sizeof(VarPermutation)+sizeof(int)*n_vars);
	assert(vp1);
	InitItem(vp1,&permutations);
	for(int i=0;i<n_vars;++i)vp1->varmap[i]=vp0->varmap[i];
    };
}

void PermutationGroup::InitDirectProduct(PermutationGroup* g0,PermutationGroup* g1)
{
    Init(g0->n_vars+g1->n_vars);
    const int* varmap0=GetIdentityVarmap();
    bool is_identity=true;
    for(Item* item=g0->permutations.next;;item=item->next){
	const int* varmap1=GetIdentityVarmap();
	for(Item* item=g1->permutations.next;;item=item->next){
	    if(is_identity){
		is_identity=false;
	    }else{
		VarPermutation* vp2=(VarPermutation*)malloc(sizeof(VarPermutation)+sizeof(int)*n_vars);
		assert(vp2);
		InitItem(vp2,&permutations);
		for(int i=0;i<g0->n_vars;++i)vp2->varmap[i]=varmap0[i];
		for(int i=0;i<g1->n_vars;++i)vp2->varmap[g0->n_vars+i]=g0->n_vars+varmap1[i];
	    };
	    if(item==&g1->permutations)break;
	    varmap1=((VarPermutation*)item)->varmap;
	};
	if(item==&g0->permutations)break;
	varmap0=((VarPermutation*)item)->varmap;
    };
}

void PermutationGroup::Free()
{
    while(permutations.next!=&permutations){
	VarPermutation* vp=(VarPermutation*)permutations.next;
	FreeItem(vp);
	free(vp);
    };
}

bool PermutationGroup::HasElement(const int* varmap)
{
    bool compatible=true;
    for(int i=0;i<n_vars&&compatible;++i){
        if(varmap[i]<0||varmap[i]>=n_vars)return false;
        compatible=(varmap[i]==i);
    };
    VarPermutation* vp=0;
    for(Item* item=permutations.next;item!=&permutations&&!compatible;item=item->next){
        vp=(VarPermutation*)item;
        compatible=true;
        for(int i=0;i<n_vars&&compatible;++i)compatible=(varmap[i]==vp->varmap[i]);

    };
    return compatible;
}

bool PermutationGroup::AddElement(const int* varmap,std::function<void(const int*)> added)
{
    VarPermutation* vp=0;
    bool has=true;
    for(int i=0;i<n_vars;++i){
	if(varmap[i]<0||varmap[i]>=n_vars)return false;
	if(varmap[i]!=i)has=false;
    };
    if(has||HasElement(varmap))return false;

    Item orbit;
    InitList(&orbit);
    int perm[n_vars];for(int i=0;i<n_vars;++i)perm[i]=i;
    while(true){
	for(int i=0;i<n_vars;++i)perm[i]=varmap[perm[i]];
	if(HasElement(perm))break;
	VarPermutation* vp1=(VarPermutation*)malloc(sizeof(VarPermutation)+sizeof(int)*n_vars);
	InitItem(vp1,&orbit);
	for(int i=0;i<n_vars;++i)vp1->varmap[i]=perm[i];
	if(added)added(vp1->varmap);
    };

    for(Item* old_item=permutations.next;old_item!=&permutations;old_item=old_item->next){
	VarPermutation* old_vp=(VarPermutation*)old_item;
	for(Item* orb_item=orbit.next;orb_item!=&orbit;orb_item=orb_item->next){
	    VarPermutation* orb_vp=(VarPermutation*)orb_item;
	    VarPermutation* new_vp=(VarPermutation*)malloc(sizeof(VarPermutation)+sizeof(int)*n_vars);
	    InitItem(new_vp,old_item);
	    for(int i=0;i<n_vars;++i){
		new_vp->varmap[i]=orb_vp->varmap[old_vp->varmap[i]];
	    };
	    if(added)added(new_vp->varmap);
	};
    };
    while(!orbit.Empty()){
	Item* item=orbit.prev;
	FreeItem(item);
	InitItem(item,permutations.next);
    };
    return true;
}

void PermutationGroup::Convert(int new_n_vars,const int* oldnew)
{
LOG("PermutationGroup::Convert(%d,",new_n_vars)PrintVarmap(n_vars,oldnew);LOG(")")ENDL
    int old_n_vars=n_vars;

    int newold_dups[new_n_vars];
    int newold_data[new_n_vars*old_n_vars];
    int* newold_vars[new_n_vars];
    InvertVarmap(old_n_vars,new_n_vars,oldnew,newold_dups,newold_data,newold_vars);
for(int i=0;i<new_n_vars;++i){
LOG("newold[%d]=",i);PrintVarmap(newold_dups[i],newold_vars[i]);ENDL
};


    Item old_permutations;
    InitItem(&old_permutations,&permutations);
    FreeItem(&permutations);
    InitList(&permutations);
    n_vars=new_n_vars;
    while(!old_permutations.Empty()){
	VarPermutation* old_vp=(VarPermutation*)old_permutations.next;
LOG("old_vp=")PrintVarmap(old_n_vars,old_vp->varmap);ENDL
	FreeItem(old_vp);
	int perm[n_vars];

	ForAllCombinations(new_n_vars,newold_dups,[&](const int* combo){
	    int perm[new_n_vars];
	    for(int new_var0=0;new_var0<new_n_vars;++new_var0){
		int old_var0=newold_vars[new_var0][combo[new_var0]];
		int old_var1=old_vp->varmap[old_var0];
		int new_var1=oldnew[old_var1];
		perm[new_var0]=new_var1;
	    };
	    if(!IsPermutation(new_n_vars,perm))return false;
LOG("combo=")PrintVarmap(new_n_vars,combo);LOG(" perm=")PrintVarmap(new_n_vars,perm);ENDL
	    if(!HasElement(perm)){
		VarPermutation* new_vp=(VarPermutation*)malloc(sizeof(VarPermutation)+sizeof(int)*n_vars);
		InitItem(new_vp,&permutations);
		for(int i=0;i<n_vars;++i)new_vp->varmap[i]=perm[i];
	    };
	    return false;
	});
	free(old_vp);
    };
}

bool PermutationGroup::CompareVarmaps(const int* varmap0,const int* varmap1)
{
    bool compatible=true;
    for(int i=0;i<n_vars&&compatible;++i){
        compatible=(varmap1[i]==varmap0[i]);
    };
    for(Item* item=permutations.next;item!=&permutations&&!compatible;item=item->next){
        VarPermutation* permutation=(VarPermutation*)item;
        compatible=true;
        for(int i=0;i<n_vars&&compatible;++i)compatible=(varmap1[i]==varmap0[permutation->varmap[i]]);
    };
    return compatible;
}

bool PermutationGroup::CompareTuples(int len,const int* varmap0,const int* varmap1)
{
    bool compatible=true;
    for(int i=0;i<len&&compatible;++i){
	assert(varmap0[i]>=0&&varmap0[i]<n_vars);
	assert(varmap1[i]>=0&&varmap1[i]<n_vars);
        compatible=(varmap1[i]==varmap0[i]);
    };
    for(Item* item=permutations.next;item!=&permutations&&!compatible;item=item->next){
        VarPermutation* permutation=(VarPermutation*)item;
        compatible=true;
        for(int i=0;i<len&&compatible;++i)compatible=(varmap1[i]==permutation->varmap[varmap0[i]]);
    };
    return compatible;
}

bool CompareVarmaps(PermutationGroup* src,const int* varmap0,const int* varmap1,PermutationGroup* dst)
//		    VarPermutation* &src_vp,VarPermutation* &dst_vp)
{
    assert(src&&dst&&varmap0&&varmap1);
    bool compatible=true;
    for(int i=0;i<src->n_vars;++i){
//	assert(varmap0[i]>=0&&varmap0[i]<dst->n_vars);
//	assert(varmap1[i]>=0&&varmap0[i]<dst->n_vars);
	if(varmap0[i]!=varmap1[i])compatible=false;
    };
    VarPermutation* src_vp=0;
    VarPermutation* dst_vp=0;
    if(compatible)return true;
    const int* src_perm=GetIdentityVarmap();
    for(Item* item=src->permutations.next;;item=item->next){
	const int* dst_perm=GetIdentityVarmap();
	dst_vp=0;
	for(Item* item=dst->permutations.next;;item=item->next){
	    compatible=true;
	    for(int src_var0=0;src_var0<src->n_vars&&compatible;++src_var0){
		int src_var1=src_perm[src_var0];
		int dst_var0=varmap0[src_var0];
		int dst_var1=varmap1[src_var1];
		if(dst_var0>=0&&dst_var0<dst->n_vars){
		    compatible=(dst_var1==dst_perm[dst_var0]);
		}else{
		    compatible=(dst_var1==dst_var0);
		};
	    };
	    if(item==&dst->permutations||compatible)break;
	    dst_vp=(VarPermutation*)item;
	    dst_perm=dst_vp->varmap;
	};
	if(item==&src->permutations||compatible)break;
	src_vp=(VarPermutation*)item;
	src_perm=src_vp->varmap;
    };
    return compatible;
}

bool CompareVarmaps(PermutationGroup* src,const int** varmap0,const int** varmap1,PermutationGroup* dst)
{
    assert(src&&dst&&varmap0&&varmap1);
    bool compatible=false;
    VarPermutation* src_vp=0;
    VarPermutation* dst_vp=0;
    const int* src_perm=GetIdentityVarmap();
    for(Item* item=src->permutations.next;;item=item->next){
	const int* dst_perm=GetIdentityVarmap();
	dst_vp=0;
	for(Item* item=dst->permutations.next;;item=item->next){
	    compatible=true;
	    for(int src_var0=0;src_var0<src->n_vars&&compatible;++src_var0){
		int src_var1=src_perm[src_var0];
		int n0=varmap0[src_var0+1]-varmap0[src_var0];
		int n1=varmap1[src_var1+1]-varmap1[src_var1];
		compatible=(n0==n1);
		for(int i0=0;i0<n0&&compatible;++i0){
		    int dst_var0=varmap0[src_var0][i0];
		    assert(dst_var0>=0&&dst_var0<dst->n_vars);
		    compatible=false;
		    for(int i1=0;i1<n1&&!compatible;++i1){
			int dst_var1=varmap1[src_var1][i1];
			compatible=(dst_var1==dst_perm[dst_var0]);
		    };
		};
	    };
	    if(item==&dst->permutations||compatible)break;
	    dst_vp=(VarPermutation*)item;
	    dst_perm=dst_vp->varmap;
	};
	if(item==&src->permutations||compatible)break;
	src_vp=(VarPermutation*)item;
	src_perm=src_vp->varmap;
    };
    return compatible;
}

VarPermutation* PermutationGroup::Product(VarPermutation* vp0,VarPermutation* vp1)
{
    if(!vp0)return vp1;
    else if(!vp1)return vp0;
    int varmap[n_vars];
    bool identity=true;
    for(int i=0;i<n_vars;++i){
	int j=vp0->varmap[i];
	assert(j>=0&&j<n_vars);
	int k=vp1->varmap[j];
	assert(k>=0&&k<n_vars);
	if(k!=i)identity=false;
	varmap[i]=k;
    };
    if(identity)return 0;
    for(Item* item=permutations.next;item!=&permutations;item=item->next){
	VarPermutation* vp=(VarPermutation*)item;
	bool compatible=true;
	for(int i=0;i<n_vars&&compatible;++i)compatible=(varmap[i]==vp->varmap[i]);
	if(compatible)return vp;
    };
    assert(!"Product outside the group");
    return 0;
}

bool PermutationGroup::ListElements(std::function<bool(const int*)> callback,bool include_identity)
{
    if(include_identity&&callback(GetIdentityVarmap()))return true;
    for(Item* item=permutations.next;item!=&permutations;item=item->next){
	VarPermutation* vp=(VarPermutation*)item;
	if(callback(vp->varmap)){
	    return true;
	};
    };
    return false;
}

bool PermutationGroup::Save(char* &p,const char* end)
{
    char* p1=p;
    if(!PrintString(p1,end,"<PermutationGroup n_vars="))return false;
    if(!Print_int32_Base10(p1,end,n_vars))return false;
    if(!PrintString(p1,end,">"))return false;
    if(ListElements([&](const int* perm){return !SaveVarmap(p1,end,n_vars,perm);},false))return false;
    if(!PrintString(p1,end,"</PermutationGroup>"))return false;
    p=p1;
    return true;
}

bool PermutationGroup::Load(const char* &p,const char* end)
{
    const char* p1=p;
    uint32_t n_vars;
    if(!ParseString(p1,end,"<PermutationGroup n_vars="))return false;
    if(!Parse_uint32_Base10(p1,end,&n_vars))return assert(false);
    if(!ParseString(p1,end,">"))return assert(false);
    this->n_vars=n_vars;
    int perm[n_vars];
    InitList(&permutations);
    while(LoadSizedVarmap(p1,end,n_vars,perm)){
	assert(IsPermutation(n_vars,perm));
	VarPermutation* vp=(VarPermutation*)malloc(sizeof(VarPermutation)+sizeof(int)*n_vars);
	assert(vp);
	for(int i=0;i<n_vars;++i)vp->varmap[i]=perm[i];
	InitItem(vp,&permutations);
    };
    if(!ParseString(p1,end,"</PermutationGroup>"))return assert(false);
    p=p1;
    return true;
}
