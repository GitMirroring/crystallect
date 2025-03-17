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
#ifndef Graniar_assert_H
#define Graniar_assert_H

#if defined(_WIN32) && defined(_DEBUG)
#define assert(expr) ((expr)?1:(__debugbreak(),0))
#define isdebug 1
#elif defined(DEBUG)
#include <stdio.h>
#include <stdlib.h>
#define wassert(expr) ((expr)?1:(fprintf(stderr,"%s %d: wassert(%s)\n",__FILE__,__LINE__,#expr),0))
#define assert(expr) ((expr)?1:(fprintf(stderr,"%s %d: assert(%s)\n",__FILE__,__LINE__,#expr),abort(),0))
#define logpoint(text) fprintf(stderr,"%s %d: logpoint %s\n",__FILE__,__LINE__,text)
#define isdebug 1
#else
#define wassert(expr) ((expr),1)
#define assert(expr) ((expr),1)
#define isdebug 0
#endif

#endif
