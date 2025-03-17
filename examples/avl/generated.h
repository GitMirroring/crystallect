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
#include <cstddef>
void InvertSide(size_t,size_t*);
void GetSidedLt(size_t,size_t,size_t*);
void GetSidedRt(size_t,size_t,size_t*);
int GetSidedNodeData(size_t,size_t,size_t*,size_t*);
void GetLastSided(size_t,size_t,size_t*);
int CompareSided(size_t,size_t,size_t,size_t);
int Insert(size_t,size_t,size_t,size_t,size_t*,size_t*);
int Erase(size_t,size_t,size_t,size_t,size_t*,size_t*);
int IsNotNull(size_t);
void InitLeaf(size_t,size_t*);
void RenodeEq(size_t,size_t,size_t,size_t,size_t*);
void RenodeLt(size_t,size_t,size_t,size_t,size_t*);
void RenodeRt(size_t,size_t,size_t,size_t,size_t*);
int EraseLast(size_t,size_t,size_t,size_t*,size_t*);
int EraseLast1(size_t,size_t,size_t*,size_t*);
