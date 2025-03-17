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
#ifndef Graniar_Crystallect_PermutationGroup_H
#define Graniar_Crystallect_PermutationGroup_H
#include "Item.h"
#include <functional>

struct VarPermutation:Item{
    int varmap[];
};

struct PermutationGroup{
    int n_vars;
    Item permutations;
    void Init(int n_vars);
    void Init(PermutationGroup*);
    void InitDirectProduct(PermutationGroup*,PermutationGroup*);
    void Free();
    bool Save(char* &p,const char* end);
    bool Load(const char* &p,const char* end);
    bool AddElement(const int*,std::function<void(const int*)> added=nullptr);
//    bool AddElement(const int*,std::function<VarPermutation*(const int*)> alloc=nullptr);//for later
    bool HasElement(const int*);
    bool CompareVarmaps(const int*,const int*);
    bool CompareTuples(int len,const int*,const int*);

    void ConvertAfterPermutations(int new_n_vars,const int* oldnew);
    void Convert(int new_n_vars,const int* oldnew);

    VarPermutation* Product(VarPermutation*,VarPermutation*);
    bool ListElements(std::function<bool(const int*)>,bool include_identity=true);
};

bool CompareVarmaps(PermutationGroup* src,const int*,const int*,PermutationGroup* dst);
bool CompareVarmaps(PermutationGroup* src,const int**,const int**,PermutationGroup* dst);

#endif
