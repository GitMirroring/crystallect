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
#ifndef Graniar_Crystallect_Varnamer_H
#define Graniar_Crystallect_Varnamer_H
#include "names.h"

struct AggregatorPortVar;

struct Varnamer{
    int n_vars;
    int n_used_vars;
    int old_n_used_vars;
    struct VarInfo{
	Var* var;
	AggregatorPortVar* port_var;
	bool keep_soft;
    };
    VarInfo vars[max_pattern_vars];
    int oldnew_varmap[max_pattern_vars];

    void Init();
    void Free();
    void ReleaseUnusedVars();
//    void ReleaseUnusedVars(int* refs);//refs[n_used_vars]
    void ReleaseUnusedVars(std::function<bool(int)> varset);
    void ReleaseUnusedVar(int pos);
    void DeleteVar(int pos);
    void Update();
    int FindVar(Var* var);
    Var* GetNewNumericVar();
    void AddNumericVar();
    void AddVar(Var* var,int pos);
    int AddVar(Var* var);
    void MoveVar(int old_pos,int new_pos);
    int UseVar();


    void PrintVars();
};

#endif
