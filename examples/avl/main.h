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
#include "../../src/assert.h"
#include "../../src/utils.h"
struct Node{
    size_t lt;
    size_t rt;
};

extern Node test_nodes[];

inline void PrintNode(size_t n)
{
    if(n==0)fprintf(stderr,"<null>");
    else fprintf(stderr,"%ld(%ld)",(Node*)(n&~3)-test_nodes,n&3);
}
