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
#include "VarStage.h"
#include "assert.h"
#include "CompositorColors.h"
#include "utils.h"

void AggregatorVarStage::InitUnassigned()
{
    stage=stageUnassigned;
    lastuse_step=-1;
    defunct_step=-1;
    deleted_step=-1;
}

void AggregatorVarStage::InitFree()
{
    stage=stageFree;
    lastuse_step=-1;
    defunct_step=-1;
    deleted_step=-1;
}

void AggregatorVarStage::InitDefined(int step)
{
    assert(step>=0);
    stage=stageDefined;
    lastuse_step=step;
    defunct_step=-1;
    deleted_step=-1;
}

void AggregatorVarStage::InitDeleted(int step)
{
    assert(step>=0);
    stage=stageDeleted;
    lastuse_step=-1;
    defunct_step=step;
    deleted_step=step;
}


inline int posmin(int step0,int step1)
{
    return step0<step1?(step0<0?step1:step0):(step1<0?step0:step1);
}

void AggregatorVarStage::SetDefunctAsDep(const AggregatorVarStage& s)
{
    assert(s.defunct_deps());
    defunct_step=posmin(defunct_step,s.defunct_step);
    if(stage==stageDefined)stage=stageDefunct;
    if(lastuse_step>defunct_step)stage=stageError;
}


AggregatorVarStage AggregatorVarStage::operator&(const AggregatorVarStage& s)const
{
    if(s.stage==0)return *this;
    else if(stage==0)return s;

    AggregatorVarStage res;
    res.stage=std::max(stage,s.stage);
    res.lastuse_step=std::max(lastuse_step,s.lastuse_step);
    res.defunct_step=posmin(defunct_step,s.defunct_step);
    res.deleted_step=posmin(deleted_step,s.deleted_step);

    if(stage==stageDeleted&&s.stage==stageDeleted){
	if(deleted_step>=0&&s.deleted_step>=0&&deleted_step!=s.deleted_step){LOG()res.stage=stageError;}
    };

    if(res.stage==stageDefined&&res.defunct_step>=0)res.stage=stageDefunct;//(stageFree&defunct_step>=0 from SetDefunctAsDep) vs stageDefined

    if(res.defunct_step>=0&&res.lastuse_step>res.defunct_step){LOG()res.stage=stageError;}

    if(res.stage&stageError){
	LOG("res.stage=%d (%d vs %d)",res.stage,stage,s.stage)ENDL
	LOG("res.defunct_step=%d (%d vs %d)",res.defunct_step,defunct_step,s.defunct_step)ENDL
	LOG("res.deleted_step=%d (%d vs %d)",res.deleted_step,deleted_step,s.deleted_step)ENDL
//char c;read(0,&c,1);
    };

    return res;
}


AggregatorVarStage AggregatorVarStage::operator|(const AggregatorVarStage& s)const
{
    if(stage==0)return *this;
    else if(s.stage==0)return s;

    AggregatorVarStage res;
    res.stage=std::min(stage,s.stage);
    res.lastuse_step=std::min(lastuse_step,s.lastuse_step);
    res.defunct_step=(defunct_step<0||s.defunct_step<0?-1:std::max(defunct_step,s.defunct_step));

    res.deleted_step=(stage==stageDeleted&&s.stage==stageDeleted&&deleted_step==s.deleted_step?deleted_step:-1);

    return res;
}

bool AggregatorVarStage::operator==(const AggregatorVarStage& s)const
{
    return *this<=s&&s<=*this;
}

bool AggregatorVarStage::operator<=(const AggregatorVarStage& s)const
{
//LOG("stages: %d<=%d",stage,s.stage)ENDL
    if(s.stage&stageError)return true;
    if(stage>s.stage)return false;
    if(lastuse_step>s.lastuse_step)return false;
    if(defunct_step>=0&&(s.defunct_step<0||defunct_step<s.defunct_step))return false;

    if(deleted_step>=0&&deleted_step!=s.deleted_step){
	assert(stage==stageDeleted&&s.stage==stageDeleted);
	return false;
    };

    return true;
}


void AggregatorVarUpstage::Init(const AggregatorVarStage& s)
{
    *((VarStageData*)this)=(VarStageData)s;
    if(stage!=stageDeleted)deleted_step=-1;
}


AggregatorVarUpstage AggregatorVarUpstage::Conj(const VarStageData& s,bool uu)const
{
//LOG("Upstage&Upstage")ENDL
    AggregatorVarUpstage res;

    if(s.stage==0)return *this;
    else if(stage==0){
	*(VarStageData*)&res=s;
	return res;
    };

    res.stage=(stageFree&stage&s.stage)|(stageDeleted|stageError)&(stage|s.stage);

    res.lastuse_step=std::max(lastuse_step,s.lastuse_step);

    res.defunct_step=(defunct_step<0||s.defunct_step<0?std::max(defunct_step,s.defunct_step)
						      :std::min(defunct_step,s.defunct_step));

//    res.deleted_step=posmin(deleted_step,s.deleted_step);

    if((stage&stageDeleted) && deleted_step!=-1){
	res.deleted_step=deleted_step;
	if((stage&s.stageDeleted) && s.deleted_step!=-1){
	    if(deleted_step==-2||deleted_step!=s.deleted_step){
		res.deleted_step=-2;
		res.stage|=stageError;
	    };
	};
    }else if((s.stage&stageDeleted) && s.deleted_step!=-1){
	res.deleted_step=s.deleted_step;
    }else{
	res.deleted_step=-1;
    };

//    if(uu && stage&s.stage&stageDeleted){
//	if(deleted_step==-1||deleted_step!=s.deleted_step)res.stage|=stageError;
//    };

    auto f=[&](const VarStageData& lt,const VarStageData& rt){
	if(rt.defunct_step>=0&&lt.lastuse_step>rt.defunct_step)res.stage|=stageError;

	if((lt.stage&(stageFree|stageDefined))&&(rt.stage&stageDefined))res.stage|=stageDefined;
	if((lt.stage&(stageFree|stageDefined|stageDefunct))&&(rt.stage&stageDefunct))res.stage|=stageDefunct;
    };

    f(*this,s);
    f(s,*this);


    if(res.stage&stageError){
	LOG("res.stage=%d (%d vs %d)   uu=%d",res.stage,stage,s.stage,uu)ENDL
	LOG("res.lastuse=%d (%d vs %d)",res.lastuse_step,lastuse_step,s.lastuse_step)ENDL
	LOG("res.defunct_step=%d (%d vs %d)",res.defunct_step,defunct_step,s.defunct_step)ENDL
	LOG("res.deleted_step=%d (%d vs %d)",res.deleted_step,deleted_step,s.deleted_step)ENDL

//char c;read(0,&c,1);
    };

    return res;
}


AggregatorVarUpstage AggregatorVarUpstage::operator&(const AggregatorVarStage& s)const
{
//LOG("Upstage&Stage")ENDL

    return Conj(s,false);
}

AggregatorVarUpstage AggregatorVarUpstage::operator&(const AggregatorVarUpstage& u)const
{
//LOG("Upstage&Upstage")ENDL

    return Conj(u,true);
}

AggregatorVarUpstage AggregatorVarUpstage::operator^(const AggregatorVarUpstage& s)const
{
    if(stage==0)return *this;
    else if(s.stage==0)return s;

    AggregatorVarUpstage res;
    res.stage=stage|s.stage;
    res.lastuse_step=std::max(lastuse_step,s.lastuse_step);

    res.defunct_step=(defunct_step<0||s.defunct_step<0?std::max(defunct_step,s.defunct_step):std::min(defunct_step,s.defunct_step));


    if((stage&stageDeleted) && deleted_step!=-1){
	if((stage&s.stageDeleted) && s.deleted_step!=-1){
	    if(deleted_step==s.deleted_step)res.deleted_step=deleted_step;
	    else res.deleted_step=-2;
	}else{
	    res.deleted_step=deleted_step;
	};
    }else if((s.stage&stageDeleted) && s.deleted_step!=-1){
	res.deleted_step=s.deleted_step;
    }else{
	res.deleted_step=-1;
    };

    return res;
}

bool AggregatorVarUpstage::Contain(const VarStageData& s,bool uu)const
{
    if(s.stage&stageError){
	return (stage&stageError)!=0;
    };

    if(s.stage&~stage)return false;

    if(lastuse_step<s.lastuse_step)return false;
    if(s.defunct_step>=0&&(defunct_step<0||s.defunct_step<defunct_step))return false;

    if(s.stage&stageDeleted){
	assert(stage&stageDeleted);
	if(deleted_step!=-2&&s.deleted_step!=-1&&deleted_step!=s.deleted_step)return false;
    };

    return true;
}

bool AggregatorVarUpstage::operator>=(const AggregatorVarStage& s)const
{
    return Contain(s,false);
}

bool AggregatorVarUpstage::operator==(const AggregatorVarUpstage& u)const
{
    return *this<=u&&u<=*this;
}

bool AggregatorVarUpstage::operator<=(const AggregatorVarUpstage& u)const
{
    return u.Contain(*this,true);
}


int AggregatorVarUpstage::color()const
{
    if(stage&stageError)return AggregatorColor_var_error;
    else if(stage&stageDeleted)return AggregatorColor_var_deleted;
    else if(stage&stageDefunct)return AggregatorColor_var_defunct;
    else if(stage==stageDefined)return AggregatorColor_var_defined;
    else if(stage!=0)return AggregatorColor_var_free;
    else return AggregatorColor_var_unassigned;
}
