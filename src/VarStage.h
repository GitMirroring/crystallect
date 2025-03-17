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
#ifndef Graniar_Crystallect_VarStage_H
#define Graniar_Crystallect_VarStage_H
#include "Item.h"


struct VarStageData{
enum{stageUnassigned=0,stageFree=1,stageDefined=2,stageDefunct=4,stageDeleted=8,stageError=16};//error is fine when the node itself is inconsistent
    int stage;
    int lastuse_step;
    int defunct_step;
    int deleted_step;// -1 for stageDeleted means a disj of all stageDeleted but at different steps
		     //maybe make it -2 to distinguish from -1=none coming from Stage to Upstage
};

struct AggregatorVarStage:VarStageData{
    void InitUnassigned();
    void InitFree();
    void InitDefined(int step);
    void InitDeleted(int step);

    void SetDefunctAsDep(const AggregatorVarStage&);
//    bool defined()const{return stage==stageDefined;}
    bool deletable()const{return stage==stageDefined||stage==stageDefunct||stage==(stageDefined|stageDefunct);}
    bool defunct_deps()const{return stage&(stageDefunct|stageDeleted|stageError);}
    bool operator==(const AggregatorVarStage&)const;
    bool operator<=(const AggregatorVarStage&)const;
    bool operator!=(const AggregatorVarStage& s)const{return !(*this==s);}
    AggregatorVarStage operator|(const AggregatorVarStage&)const;
    AggregatorVarStage operator&(const AggregatorVarStage&)const;
};

struct AggregatorVarUpstage:VarStageData{
    AggregatorVarUpstage Conj(const VarStageData&,bool uu)const;
    bool Contain(const VarStageData&,bool uu)const;

    void Init(const AggregatorVarStage& s);
    AggregatorVarUpstage operator&(const AggregatorVarStage&)const;
    AggregatorVarUpstage operator&(const AggregatorVarUpstage&)const;
    AggregatorVarUpstage operator^(const AggregatorVarUpstage&)const;
    bool operator>=(const AggregatorVarStage& s)const;
    bool operator<=(const AggregatorVarUpstage& s)const;
    bool operator==(const AggregatorVarUpstage& s)const;
    bool operator!=(const AggregatorVarUpstage& s)const{return !(*this==s);}
    int color()const;
    bool defined()const{return stage==stageDefined;}
    bool deletable()const{return stage==stageDefined||stage==stageDefunct||stage==(stageDefined|stageDefunct);}
//    bool defunct_deps()const{return stage&(stageDefunct|stageDeleted|stageError);}

};

#endif
