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
#ifndef Graniar_Crystallect_AxiomEditor_H
#define Graniar_Crystallect_AxiomEditor_H
#include "index.h"
#include "input.h"
#include "PaintTree.h"
#include <functional>

struct Step2Link{
    IndexFork* fork;
    IndexPort* port;
    int ibranch;
    bool backward;
    static Step2Link* Create(IndexFork* fork,int ibranch,bool backward);
    static Step2Link* Create(IndexPort* port,bool backward);
    void Delete();
};

struct AxiomEditor{
    Base* base;
    NamedObject* selected_named;
    Index2* index;
    int step;
    PaintTree paint;

    void Init();
    void Free();

    bool Enter(const char* text);
    bool EnterPort(IndexFork* fork,const char* text);
    bool EnterRename(const char* text);
    bool EnterUndefs(IndexFork* fork,int ibranch,const char* text);
    bool EnterDefdeps(const char* text);

    bool GoToSelected();
    bool DelSelected();

    Step2Link* GetSelectedStep2Link();

    IndexPort* GetSelectedPort();

    void FreePaintTree();
    void SetStep0(NamedObject*,bool input);
    void SetStep1(NamedObject*,Index2*,bool input);
    void SetStep2(Index2*,IndexFork*,IndexPort*,int ibranch,bool parent_side,bool input);
    bool input();

    bool Save(char* &p,const char* end);
    bool Load(const char* &p,const char* end);
};


#endif

