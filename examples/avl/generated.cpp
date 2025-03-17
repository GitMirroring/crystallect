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
#include "examples/avl/generated.h"
#include "main.h"

void InvertSide(size_t _0,size_t* _1)
{
    *_1=_0^1;

}

void GetSidedRt(size_t _0,size_t _1,size_t* _2)
{
    assert(0==(_1&3));
    Node* node=(Node*)_1;
    *_2=(_0&1?node->lt&~size_t(3):node->rt);

}

int GetSidedNodeData(size_t _0,size_t _1,size_t* _2,size_t* _3)
{
    Node* node=(Node*)_1;
    *(_0&1?_3:_2)=node->lt&~(size_t)3;
    *(_0&1?_2:_3)=node->rt;
    switch(node->lt&3){
    case 1: return _0&1?2:1;
    case 2: return _0&1?1:2;
    default: return 0;
    };

}

void GetLastSided(size_t _side,size_t _tree,size_t* _item)
{
    bool nodes[3]={1,0,0};
    size_t _rt,_cmp;
    bool defined_side=1,defined_tree=1,defined_item=0,defined_rt=0,defined_cmp=0;
    size_t unnamed_vars[1];
    bool defined_unnamed[1]={0};
//port_fork 0x55bc12950e80
    if(nodes[0]){
//anode->id=1
        size_t tmp2;
        assert(defined_side);
        assert(defined_tree);
        GetSidedRt(_side,_tree,&tmp2);
        assert(!defined_rt||_rt==tmp2);
        _rt=tmp2;
        defined_rt=true;
    };
//port_fork 0x55bc1286eb00
    if(nodes[0]){
//anode->id=1
        assert(defined_rt);
        int ret=IsNotNull(_rt);
        switch(ret){
        case 0:
            nodes[1]=true;
            break;
        case 1:
            nodes[2]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12871270
    if(nodes[2]){
//anode->id=10
        size_t tmp2;
        assert(defined_side);
        assert(defined_rt);
        GetLastSided(_side,_rt,&tmp2);
        assert(!defined_unnamed[0]||unnamed_vars[0]==tmp2);
        unnamed_vars[0]=tmp2;
        defined_unnamed[0]=true;
    };
    if(nodes[0]){
        if(nodes[1]){
            assert(defined_tree);
            assert(!defined_item||_tree==*_item);
            *_item=_tree;
            defined_item=true;
        }else if(nodes[2]){
            assert(defined_unnamed[0]);
            assert(!defined_item||unnamed_vars[0]==*_item);
            *_item=unnamed_vars[0];
            defined_item=true;
        };
    };
}

int CompareSided(size_t _0,size_t _1,size_t _2,size_t _3)
{
    typedef int (*cmp_t)(Node*,Node*);
    cmp_t cmp=(cmp_t)_2;
    Node* lt=(Node*)_0;
    Node* rt=(Node*)_1;
    int res=(*cmp)(lt,rt);
    if(_3&1)res=-res;
    if(res<0)return 1;
    else if(res>0)return 2;
    else return 0;

}

int Insert(size_t _old_tree,size_t _old_item,size_t _cmp,size_t _side,size_t* _new_tree,size_t* _new_item)
{
    bool nodes[34]={1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    size_t _sub_side,_old_lt,_old_rt,_mid_lt,_mid_ll,_mid_lr,_new_rt,_mid_lrl,_mid_lrr,_new_lt;
    bool defined_side=1,defined_old_tree=1,defined_cmp=1,defined_old_item=1,defined_new_tree=0,defined_new_item=0,defined_sub_side=0,defined_old_lt=0,defined_old_rt=0,defined_mid_lt=0,defined_mid_ll=0,defined_mid_lr=0,defined_new_rt=0,defined_mid_lrl=0,defined_mid_lrr=0,defined_new_lt=0;
    size_t unnamed_vars[18];
    bool defined_unnamed[18]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
//port_fork 0x55bc1291bc90
    if(nodes[0]){
//anode->id=0
        assert(defined_old_tree);
        assert(defined_old_item);
        assert(defined_cmp);
        assert(defined_side);
        int ret=CompareSided(_old_tree,_old_item,_cmp,_side);
        switch(ret){
        case 0:
            nodes[1]=true;
            break;
        case 1:
            nodes[2]=true;
            break;
        case 2:
            nodes[3]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc128e3ac0
    if(nodes[2]){
//anode->id=8
        size_t tmp1;
        assert(defined_side);
        InvertSide(_side,&tmp1);
        assert(!defined_sub_side||_sub_side==tmp1);
        _sub_side=tmp1;
        defined_sub_side=true;
    };
    nodes[4]=(nodes[3]||nodes[2]);
    if(nodes[4]){
        if(nodes[3]){
            assert(defined_side);
            assert(!defined_sub_side||_side==_sub_side);
            _sub_side=_side;
            defined_sub_side=true;
        };
    };
//port_fork 0x55bc1291ba50
    if(nodes[4]){
        size_t tmp2,tmp3;
        assert(defined_sub_side);
        assert(defined_old_tree);
        int ret=GetSidedNodeData(_sub_side,_old_tree,&tmp2,&tmp3);
        assert(!defined_old_lt||_old_lt==tmp2);
        _old_lt=tmp2;
        defined_old_lt=true;
        assert(!defined_old_rt||_old_rt==tmp3);
        _old_rt=tmp3;
        defined_old_rt=true;
        switch(ret){
        case 0:
            nodes[5]=true;
            break;
        case 1:
            nodes[6]=true;
            break;
        case 2:
            nodes[7]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12a9a530
    if(nodes[4]){
        assert(defined_old_lt);
        int ret=IsNotNull(_old_lt);
        switch(ret){
        case 0:
            nodes[8]=true;
            break;
        case 1:
            nodes[9]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12871270
    if(nodes[8]){
//anode->id=31
        size_t tmp2;
        assert(defined_old_item);
        InitLeaf(_old_item,&tmp2);
        assert(!defined_unnamed[0]||unnamed_vars[0]==tmp2);
        unnamed_vars[0]=tmp2;
        defined_unnamed[0]=true;
    };
//port_fork 0x55bc12a1bc60
    nodes[10]=(nodes[5]&&nodes[8]);
    if(nodes[10]){
//anode->id=45
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[0]);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeLt(_old_tree,unnamed_vars[0],_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[1]||unnamed_vars[1]==tmp5);
        unnamed_vars[1]=tmp5;
        defined_unnamed[1]=true;
    };
//port_fork 0x55bc12b04bb0
    nodes[11]=(nodes[7]&&nodes[8]);
    if(nodes[11]){
//anode->id=43
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[0]);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,unnamed_vars[0],_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[2]||unnamed_vars[2]==tmp5);
        unnamed_vars[2]=tmp5;
        defined_unnamed[2]=true;
    };
    if(nodes[8]){
        if(nodes[10]){
            assert(defined_unnamed[1]);
            assert(!defined_new_tree||unnamed_vars[1]==*_new_tree);
            *_new_tree=unnamed_vars[1];
            defined_new_tree=true;
        }else if(nodes[11]){
            assert(defined_unnamed[2]);
            assert(!defined_new_tree||unnamed_vars[2]==*_new_tree);
            *_new_tree=unnamed_vars[2];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc12941a90
    if(nodes[9]){
        size_t tmp4,tmp5;
        assert(defined_old_lt);
        assert(defined_old_item);
        assert(defined_cmp);
        assert(defined_sub_side);
        int ret=Insert(_old_lt,_old_item,_cmp,_sub_side,&tmp4,&tmp5);
        switch(ret){
        case 0:
            nodes[12]=true;
            break;
        case 1:
            nodes[13]=true;
            assert(!defined_mid_lt||_mid_lt==tmp4);
            _mid_lt=tmp4;
            defined_mid_lt=true;
            assert(!defined_unnamed[3]||unnamed_vars[3]==tmp5);
            unnamed_vars[3]=tmp5;
            defined_unnamed[3]=true;
            break;
        case 2:
            nodes[14]=true;
            assert(!defined_mid_lt||_mid_lt==tmp4);
            _mid_lt=tmp4;
            defined_mid_lt=true;
            assert(!defined_unnamed[3]||unnamed_vars[3]==tmp5);
            unnamed_vars[3]=tmp5;
            defined_unnamed[3]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12e28a60
    nodes[15]=(nodes[7]&&nodes[13]);
    if(nodes[15]){
//anode->id=69
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeRt(_old_tree,_mid_lt,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[4]||unnamed_vars[4]==tmp5);
        unnamed_vars[4]=tmp5;
        defined_unnamed[4]=true;
    };
//port_fork 0x55bc12e40110
    nodes[16]=(nodes[6]&&nodes[13]);
    if(nodes[16]){
//anode->id=68
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeLt(_old_tree,_mid_lt,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[5]||unnamed_vars[5]==tmp5);
        unnamed_vars[5]=tmp5;
        defined_unnamed[5]=true;
    };
//port_fork 0x55bc12e57dc0
    nodes[17]=(nodes[5]&&nodes[13]);
    if(nodes[17]){
//anode->id=67
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,_mid_lt,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[6]||unnamed_vars[6]==tmp5);
        unnamed_vars[6]=tmp5;
        defined_unnamed[6]=true;
    };
    if(nodes[13]){
        if(nodes[17]){
            assert(defined_unnamed[6]);
            assert(!defined_new_tree||unnamed_vars[6]==*_new_tree);
            *_new_tree=unnamed_vars[6];
            defined_new_tree=true;
        }else if(nodes[16]){
            assert(defined_unnamed[5]);
            assert(!defined_new_tree||unnamed_vars[5]==*_new_tree);
            *_new_tree=unnamed_vars[5];
            defined_new_tree=true;
        }else if(nodes[15]){
            assert(defined_unnamed[4]);
            assert(!defined_new_tree||unnamed_vars[4]==*_new_tree);
            *_new_tree=unnamed_vars[4];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc12eacf00
    nodes[18]=(nodes[5]&&nodes[14]);
    if(nodes[18]){
//anode->id=91
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeLt(_old_tree,_mid_lt,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[7]||unnamed_vars[7]==tmp5);
        unnamed_vars[7]=tmp5;
        defined_unnamed[7]=true;
    };
//port_fork 0x55bc12ec4b50
    nodes[19]=(nodes[7]&&nodes[14]);
    if(nodes[19]){
//anode->id=55
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,_mid_lt,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[8]||unnamed_vars[8]==tmp5);
        unnamed_vars[8]=tmp5;
        defined_unnamed[8]=true;
    };
    nodes[20]=(nodes[18]||nodes[19]);
    if(nodes[20]){
        if(nodes[18]){
            assert(defined_unnamed[7]);
            assert(!defined_new_tree||unnamed_vars[7]==*_new_tree);
            *_new_tree=unnamed_vars[7];
            defined_new_tree=true;
        }else if(nodes[19]){
            assert(defined_unnamed[8]);
            assert(!defined_new_tree||unnamed_vars[8]==*_new_tree);
            *_new_tree=unnamed_vars[8];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc12919840
    nodes[21]=(nodes[6]&&nodes[14]);
    if(nodes[21]){
//anode->id=54
        size_t tmp2,tmp3;
        assert(defined_sub_side);
        assert(defined_mid_lt);
        int ret=GetSidedNodeData(_sub_side,_mid_lt,&tmp2,&tmp3);
        assert(!defined_mid_ll||_mid_ll==tmp2);
        _mid_ll=tmp2;
        defined_mid_ll=true;
        assert(!defined_mid_lr||_mid_lr==tmp3);
        _mid_lr=tmp3;
        defined_mid_lr=true;
        switch(ret){
        case 0:
            nodes[22]=true;
            break;
        case 1:
            nodes[23]=true;
            break;
        case 2:
            nodes[24]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc13582d80
    if(nodes[22]){
//anode->id=150
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lr);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeLt(_old_tree,_mid_lr,_old_rt,_sub_side,&tmp5);
        assert(!defined_new_rt||_new_rt==tmp5);
        _new_rt=tmp5;
        defined_new_rt=true;
    };
//port_fork 0x55bc13595b30
    if(nodes[23]){
//anode->id=148
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lr);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,_mid_lr,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[9]||unnamed_vars[9]==tmp5);
        unnamed_vars[9]=tmp5;
        defined_unnamed[9]=true;
    };
    nodes[25]=(nodes[22]||nodes[23]);
    if(nodes[25]){
        if(nodes[23]){
            assert(defined_unnamed[9]);
            assert(!defined_new_rt||unnamed_vars[9]==_new_rt);
            _new_rt=unnamed_vars[9];
            defined_new_rt=true;
        };
    };
//port_fork 0x55bc12919600
    if(nodes[24]){
//anode->id=206
        size_t tmp2,tmp3;
        assert(defined_sub_side);
        assert(defined_mid_lr);
        int ret=GetSidedNodeData(_sub_side,_mid_lr,&tmp2,&tmp3);
        assert(!defined_mid_lrl||_mid_lrl==tmp2);
        _mid_lrl=tmp2;
        defined_mid_lrl=true;
        assert(!defined_mid_lrr||_mid_lrr==tmp3);
        _mid_lrr=tmp3;
        defined_mid_lrr=true;
        switch(ret){
        case 0:
            nodes[26]=true;
            break;
        case 1:
            nodes[27]=true;
            break;
        case 2:
            nodes[28]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc137209c0
    if(nodes[22]){
//anode->id=150
        size_t tmp5;
        assert(defined_mid_lt);
        assert(defined_mid_ll);
        assert(defined_new_rt);
        assert(defined_sub_side);
        RenodeRt(_mid_lt,_mid_ll,_new_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[10]||unnamed_vars[10]==tmp5);
        unnamed_vars[10]=tmp5;
        defined_unnamed[10]=true;
    };
//port_fork 0x55bc1380ae10
    if(nodes[23]){
//anode->id=148
        size_t tmp5;
        assert(defined_mid_lt);
        assert(defined_mid_ll);
        assert(defined_unnamed[9]);
        assert(defined_sub_side);
        RenodeEq(_mid_lt,_mid_ll,unnamed_vars[9],_sub_side,&tmp5);
        assert(!defined_unnamed[11]||unnamed_vars[11]==tmp5);
        unnamed_vars[11]=tmp5;
        defined_unnamed[11]=true;
    };
    if(nodes[25]){
        if(nodes[22]){
            assert(defined_unnamed[10]);
            assert(!defined_new_tree||unnamed_vars[10]==*_new_tree);
            *_new_tree=unnamed_vars[10];
            defined_new_tree=true;
        }else if(nodes[23]){
            assert(defined_unnamed[11]);
            assert(!defined_new_tree||unnamed_vars[11]==*_new_tree);
            *_new_tree=unnamed_vars[11];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc1415a3a0
    if(nodes[26]){
//anode->id=113
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lrr);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,_mid_lrr,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[12]||unnamed_vars[12]==tmp5);
        unnamed_vars[12]=tmp5;
        defined_unnamed[12]=true;
    };
//port_fork 0x55bc14182b50
    if(nodes[26]){
//anode->id=113
        size_t tmp5;
        assert(defined_mid_lt);
        assert(defined_mid_ll);
        assert(defined_mid_lrl);
        assert(defined_sub_side);
        RenodeEq(_mid_lt,_mid_ll,_mid_lrl,_sub_side,&tmp5);
        assert(!defined_new_lt||_new_lt==tmp5);
        _new_lt=tmp5;
        defined_new_lt=true;
    };
//port_fork 0x55bc141d51d0
    if(nodes[27]){
//anode->id=114
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lrr);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeRt(_old_tree,_mid_lrr,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[13]||unnamed_vars[13]==tmp5);
        unnamed_vars[13]=tmp5;
        defined_unnamed[13]=true;
    };
//port_fork 0x55bc141fdde0
    if(nodes[27]){
//anode->id=114
        size_t tmp5;
        assert(defined_mid_lt);
        assert(defined_mid_ll);
        assert(defined_mid_lrl);
        assert(defined_sub_side);
        RenodeEq(_mid_lt,_mid_ll,_mid_lrl,_sub_side,&tmp5);
        assert(!defined_unnamed[14]||unnamed_vars[14]==tmp5);
        unnamed_vars[14]=tmp5;
        defined_unnamed[14]=true;
    };
//port_fork 0x55bc14264e70
    if(nodes[28]){
//anode->id=115
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_mid_lrr);
        assert(defined_old_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,_mid_lrr,_old_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[15]||unnamed_vars[15]==tmp5);
        unnamed_vars[15]=tmp5;
        defined_unnamed[15]=true;
    };
    if(nodes[24]){
        if(nodes[26]){
            assert(defined_unnamed[12]);
            assert(!defined_new_rt||unnamed_vars[12]==_new_rt);
            _new_rt=unnamed_vars[12];
            defined_new_rt=true;
        }else if(nodes[27]){
            assert(defined_unnamed[13]);
            assert(!defined_new_rt||unnamed_vars[13]==_new_rt);
            _new_rt=unnamed_vars[13];
            defined_new_rt=true;
        }else if(nodes[28]){
            assert(defined_unnamed[15]);
            assert(!defined_new_rt||unnamed_vars[15]==_new_rt);
            _new_rt=unnamed_vars[15];
            defined_new_rt=true;
        };
    };
//port_fork 0x55bc1428e130
    if(nodes[28]){
//anode->id=115
        size_t tmp5;
        assert(defined_mid_lt);
        assert(defined_mid_ll);
        assert(defined_mid_lrl);
        assert(defined_sub_side);
        RenodeLt(_mid_lt,_mid_ll,_mid_lrl,_sub_side,&tmp5);
        assert(!defined_unnamed[16]||unnamed_vars[16]==tmp5);
        unnamed_vars[16]=tmp5;
        defined_unnamed[16]=true;
    };
    if(nodes[24]){
        if(nodes[27]){
            assert(defined_unnamed[14]);
            assert(!defined_new_lt||unnamed_vars[14]==_new_lt);
            _new_lt=unnamed_vars[14];
            defined_new_lt=true;
        }else if(nodes[28]){
            assert(defined_unnamed[16]);
            assert(!defined_new_lt||unnamed_vars[16]==_new_lt);
            _new_lt=unnamed_vars[16];
            defined_new_lt=true;
        };
    };
//port_fork 0x55bc147d3280
    if(nodes[24]){
//anode->id=206
        size_t tmp5;
        assert(defined_mid_lr);
        assert(defined_new_lt);
        assert(defined_new_rt);
        assert(defined_sub_side);
        RenodeEq(_mid_lr,_new_lt,_new_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[17]||unnamed_vars[17]==tmp5);
        unnamed_vars[17]=tmp5;
        defined_unnamed[17]=true;
    };
    if(nodes[21]){
        if(nodes[24]){
            assert(defined_unnamed[17]);
            assert(!defined_new_tree||unnamed_vars[17]==*_new_tree);
            *_new_tree=unnamed_vars[17];
            defined_new_tree=true;
        };
    };
    nodes[29]=(nodes[13]||nodes[14]);
    nodes[30]=(nodes[8]||nodes[29]);
    if(nodes[30]){
        if(nodes[8]){
            assert(defined_unnamed[0]);
            assert(!defined_new_item||unnamed_vars[0]==*_new_item);
            *_new_item=unnamed_vars[0];
            defined_new_item=true;
        }else if(nodes[29]){
            assert(defined_unnamed[3]);
            assert(!defined_new_item||unnamed_vars[3]==*_new_item);
            *_new_item=unnamed_vars[3];
            defined_new_item=true;
        };
    };
    nodes[31]=(nodes[1]||nodes[12]);
    if(nodes[31]){
        return 0;
    };
    if(nodes[10]){
        assert(defined_unnamed[1]);
        assert(!defined_new_tree||unnamed_vars[1]==*_new_tree);
        *_new_tree=unnamed_vars[1];
        defined_new_tree=true;
        assert(defined_unnamed[0]);
        assert(!defined_new_item||unnamed_vars[0]==*_new_item);
        *_new_item=unnamed_vars[0];
        defined_new_item=true;
        return 2;
    };
    if(nodes[11]){
        assert(defined_unnamed[2]);
        assert(!defined_new_tree||unnamed_vars[2]==*_new_tree);
        *_new_tree=unnamed_vars[2];
        defined_new_tree=true;
        assert(defined_unnamed[0]);
        assert(!defined_new_item||unnamed_vars[0]==*_new_item);
        *_new_item=unnamed_vars[0];
        defined_new_item=true;
        return 1;
    };
    if(nodes[18]){
        assert(defined_unnamed[7]);
        assert(!defined_new_tree||unnamed_vars[7]==*_new_tree);
        *_new_tree=unnamed_vars[7];
        defined_new_tree=true;
        assert(defined_unnamed[3]);
        assert(!defined_new_item||unnamed_vars[3]==*_new_item);
        *_new_item=unnamed_vars[3];
        defined_new_item=true;
        return 2;
    };
    nodes[32]=(nodes[13]||nodes[19]);
    if(nodes[32]){
        assert(defined_unnamed[3]);
        assert(!defined_new_item||unnamed_vars[3]==*_new_item);
        *_new_item=unnamed_vars[3];
        defined_new_item=true;
        return 1;
    };
    if(nodes[22]){
        assert(defined_unnamed[10]);
        assert(!defined_new_tree||unnamed_vars[10]==*_new_tree);
        *_new_tree=unnamed_vars[10];
        defined_new_tree=true;
        assert(defined_unnamed[3]);
        assert(!defined_new_item||unnamed_vars[3]==*_new_item);
        *_new_item=unnamed_vars[3];
        defined_new_item=true;
        return 2;
    };
    if(nodes[23]){
        assert(defined_unnamed[11]);
        assert(!defined_new_tree||unnamed_vars[11]==*_new_tree);
        *_new_tree=unnamed_vars[11];
        defined_new_tree=true;
        assert(defined_unnamed[3]);
        assert(!defined_new_item||unnamed_vars[3]==*_new_item);
        *_new_item=unnamed_vars[3];
        defined_new_item=true;
        return 1;
    };
    if(nodes[24]){
        assert(defined_unnamed[17]);
        assert(!defined_new_tree||unnamed_vars[17]==*_new_tree);
        *_new_tree=unnamed_vars[17];
        defined_new_tree=true;
        assert(defined_unnamed[3]);
        assert(!defined_new_item||unnamed_vars[3]==*_new_item);
        *_new_item=unnamed_vars[3];
        defined_new_item=true;
        return 1;
    };
    return -1;
}

int Erase(size_t _old_tree,size_t _old_item,size_t _cmp,size_t _side,size_t* _new_tree,size_t* _new_item)
{
    bool nodes[73]={1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    size_t _old_lt,_old_rt,_sub_side,_sided_lt,_sided_rt,_mid_lt,_mid_up,_2,_sided_rl,_sided_rr,_new_lt,_new_rt,_sided_rll,_sided_rlr;
    bool defined_side=1,defined_old_tree=1,defined_cmp=1,defined_old_item=1,defined_new_tree=0,defined_new_item=0,defined_old_lt=0,defined_old_rt=0,defined_sub_side=0,defined_sided_lt=0,defined_sided_rt=0,defined_mid_lt=0,defined_mid_up=0,defined_2=0,defined_sided_rl=0,defined_sided_rr=0,defined_new_lt=0,defined_new_rt=0,defined_sided_rll=0,defined_sided_rlr=0;
    size_t unnamed_vars[20];
    bool defined_unnamed[20]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
//port_fork 0x55bc1291bc90
    if(nodes[0]){
//anode->id=0
        size_t tmp2,tmp3;
        assert(defined_side);
        assert(defined_old_tree);
        int ret=GetSidedNodeData(_side,_old_tree,&tmp2,&tmp3);
        assert(!defined_old_lt||_old_lt==tmp2);
        _old_lt=tmp2;
        defined_old_lt=true;
        assert(!defined_old_rt||_old_rt==tmp3);
        _old_rt=tmp3;
        defined_old_rt=true;
        switch(ret){
        case 0:
            nodes[1]=true;
            break;
        case 1:
            nodes[2]=true;
            break;
        case 2:
            nodes[3]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc1291ba50
    if(nodes[0]){
//anode->id=0
        assert(defined_old_tree);
        assert(defined_old_item);
        assert(defined_cmp);
        assert(defined_side);
        int ret=CompareSided(_old_tree,_old_item,_cmp,_side);
        switch(ret){
        case 0:
            nodes[4]=true;
            break;
        case 1:
            nodes[5]=true;
            break;
        case 2:
            nodes[6]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc160f85b0
    if(nodes[5]){
        size_t tmp1;
        assert(defined_side);
        InvertSide(_side,&tmp1);
        assert(!defined_sub_side||_sub_side==tmp1);
        _sub_side=tmp1;
        defined_sub_side=true;
    };
//port_fork 0x55bc160f84e0
    nodes[7]=(nodes[3]&&nodes[4]);
    if(nodes[7]){
        size_t tmp1;
        assert(defined_side);
        InvertSide(_side,&tmp1);
        assert(!defined_unnamed[0]||unnamed_vars[0]==tmp1);
        unnamed_vars[0]=tmp1;
        defined_unnamed[0]=true;
    };
    nodes[8]=(nodes[1]&&nodes[4]);
    nodes[9]=(nodes[2]&&nodes[4]);
    if(nodes[4]){
        if(nodes[8]){
            assert(defined_side);
            assert(!defined_sub_side||_side==_sub_side);
            _sub_side=_side;
            defined_sub_side=true;
        }else if(nodes[9]){
            assert(defined_side);
            assert(!defined_sub_side||_side==_sub_side);
            _sub_side=_side;
            defined_sub_side=true;
        }else if(nodes[7]){
            assert(defined_unnamed[0]);
            assert(!defined_sub_side||unnamed_vars[0]==_sub_side);
            _sub_side=unnamed_vars[0];
            defined_sub_side=true;
        };
    };
    if(nodes[0]){
        if(nodes[6]){
            assert(defined_side);
            assert(!defined_sub_side||_side==_sub_side);
            _sub_side=_side;
            defined_sub_side=true;
        };
    };
    nodes[10]=(nodes[6]||nodes[5]);
    if(nodes[10]){
        if(nodes[5]){
            assert(defined_old_lt);
            assert(!defined_sided_rt||_old_lt==_sided_rt);
            _sided_rt=_old_lt;
            defined_sided_rt=true;
        }else if(nodes[6]){
            assert(defined_old_rt);
            assert(!defined_sided_rt||_old_rt==_sided_rt);
            _sided_rt=_old_rt;
            defined_sided_rt=true;
        };
    };
    if(nodes[10]){
        if(nodes[5]){
            assert(defined_old_rt);
            assert(!defined_sided_lt||_old_rt==_sided_lt);
            _sided_lt=_old_rt;
            defined_sided_lt=true;
        }else if(nodes[6]){
            assert(defined_old_lt);
            assert(!defined_sided_lt||_old_lt==_sided_lt);
            _sided_lt=_old_lt;
            defined_sided_lt=true;
        };
    };
    if(nodes[4]){
        if(nodes[8]){
            assert(defined_old_rt);
            assert(!defined_sided_rt||_old_rt==_sided_rt);
            _sided_rt=_old_rt;
            defined_sided_rt=true;
        }else if(nodes[9]){
            assert(defined_old_rt);
            assert(!defined_sided_rt||_old_rt==_sided_rt);
            _sided_rt=_old_rt;
            defined_sided_rt=true;
        }else if(nodes[7]){
            assert(defined_old_lt);
            assert(!defined_sided_rt||_old_lt==_sided_rt);
            _sided_rt=_old_lt;
            defined_sided_rt=true;
        };
    };
    if(nodes[4]){
        if(nodes[8]){
            assert(defined_old_lt);
            assert(!defined_sided_lt||_old_lt==_sided_lt);
            _sided_lt=_old_lt;
            defined_sided_lt=true;
        }else if(nodes[9]){
            assert(defined_old_lt);
            assert(!defined_sided_lt||_old_lt==_sided_lt);
            _sided_lt=_old_lt;
            defined_sided_lt=true;
        }else if(nodes[7]){
            assert(defined_old_rt);
            assert(!defined_sided_lt||_old_rt==_sided_lt);
            _sided_lt=_old_rt;
            defined_sided_lt=true;
        };
    };
//port_fork 0x55bc12a27720
    if(nodes[4]){
        assert(defined_sided_lt);
        int ret=IsNotNull(_sided_lt);
        switch(ret){
        case 0:
            nodes[11]=true;
            break;
        case 1:
            nodes[12]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12919840
    if(nodes[12]){
//anode->id=206
        size_t tmp3,tmp4;
        assert(defined_sided_lt);
        assert(defined_cmp);
        assert(defined_sub_side);
        int ret=EraseLast(_sided_lt,_cmp,_sub_side,&tmp3,&tmp4);
        assert(!defined_mid_lt||_mid_lt==tmp3);
        _mid_lt=tmp3;
        defined_mid_lt=true;
        assert(!defined_mid_up||_mid_up==tmp4);
        _mid_up=tmp4;
        defined_mid_up=true;
        switch(ret){
        case 0:
            nodes[13]=true;
            break;
        case 1:
            nodes[14]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc1380ae10
    nodes[15]=(nodes[7]||nodes[9]);
    nodes[16]=(nodes[15]&&nodes[14]);
    if(nodes[16]){
//anode->id=225
        size_t tmp5;
        assert(defined_mid_up);
        assert(defined_mid_lt);
        assert(defined_sided_rt);
        assert(defined_sub_side);
        RenodeEq(_mid_up,_mid_lt,_sided_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[1]||unnamed_vars[1]==tmp5);
        unnamed_vars[1]=tmp5;
        defined_unnamed[1]=true;
    };
//port_fork 0x55bc13595b30
    nodes[17]=(nodes[8]&&nodes[14]);
    if(nodes[17]){
        size_t tmp5;
        assert(defined_mid_up);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_side);
        RenodeRt(_mid_up,_mid_lt,_old_rt,_side,&tmp5);
        assert(!defined_unnamed[2]||unnamed_vars[2]==tmp5);
        unnamed_vars[2]=tmp5;
        defined_unnamed[2]=true;
    };
    if(nodes[14]){
        if(nodes[17]){
            assert(defined_unnamed[2]);
            assert(!defined_new_tree||unnamed_vars[2]==*_new_tree);
            *_new_tree=unnamed_vars[2];
            defined_new_tree=true;
        }else if(nodes[16]){
            assert(defined_unnamed[1]);
            assert(!defined_new_tree||unnamed_vars[1]==*_new_tree);
            *_new_tree=unnamed_vars[1];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc137209c0
    nodes[18]=(nodes[13]&&nodes[8]);
    if(nodes[18]){
        size_t tmp5;
        assert(defined_mid_up);
        assert(defined_mid_lt);
        assert(defined_old_rt);
        assert(defined_side);
        RenodeEq(_mid_up,_mid_lt,_old_rt,_side,&tmp5);
        assert(!defined_unnamed[3]||unnamed_vars[3]==tmp5);
        unnamed_vars[3]=tmp5;
        defined_unnamed[3]=true;
    };
//port_fork 0x55bc13582d80
    nodes[19]=(nodes[15]&&nodes[13]);
    if(nodes[19]){
        size_t tmp5;
        assert(defined_mid_up);
        assert(defined_mid_lt);
        assert(defined_sided_rt);
        assert(defined_sub_side);
        RenodeLt(_mid_up,_mid_lt,_sided_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[4]||unnamed_vars[4]==tmp5);
        unnamed_vars[4]=tmp5;
        defined_unnamed[4]=true;
    };
    if(nodes[13]){
        if(nodes[18]){
            assert(defined_unnamed[3]);
            assert(!defined_new_tree||unnamed_vars[3]==*_new_tree);
            *_new_tree=unnamed_vars[3];
            defined_new_tree=true;
        }else if(nodes[19]){
            assert(defined_unnamed[4]);
            assert(!defined_new_tree||unnamed_vars[4]==*_new_tree);
            *_new_tree=unnamed_vars[4];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc159a8120
    if(nodes[10]){
        assert(defined_sided_lt);
        int ret=IsNotNull(_sided_lt);
        switch(ret){
        case 0:
            nodes[20]=true;
            break;
        case 1:
            nodes[21]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12941a90
    if(nodes[21]){
        size_t tmp4,tmp5;
        assert(defined_sided_lt);
        assert(defined_old_item);
        assert(defined_cmp);
        assert(defined_sub_side);
        int ret=Erase(_sided_lt,_old_item,_cmp,_sub_side,&tmp4,&tmp5);
        switch(ret){
        case 0:
            nodes[22]=true;
            break;
        case 1:
            nodes[23]=true;
            assert(!defined_unnamed[5]||unnamed_vars[5]==tmp4);
            unnamed_vars[5]=tmp4;
            defined_unnamed[5]=true;
            assert(!defined_unnamed[6]||unnamed_vars[6]==tmp5);
            unnamed_vars[6]=tmp5;
            defined_unnamed[6]=true;
            break;
        case 2:
            nodes[24]=true;
            assert(!defined_unnamed[5]||unnamed_vars[5]==tmp4);
            unnamed_vars[5]=tmp4;
            defined_unnamed[5]=true;
            assert(!defined_unnamed[6]||unnamed_vars[6]==tmp5);
            unnamed_vars[6]=tmp5;
            defined_unnamed[6]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12919600
    nodes[25]=(nodes[2]&&nodes[5]);
    nodes[26]=(nodes[3]&&nodes[6]);
    nodes[27]=(nodes[25]||nodes[26]);
    nodes[28]=(nodes[24]&&nodes[27]);
    if(nodes[28]){
//anode->id=244
        size_t tmp2,tmp3;
        assert(defined_sub_side);
        assert(defined_sided_rt);
        int ret=GetSidedNodeData(_sub_side,_sided_rt,&tmp2,&tmp3);
        assert(!defined_sided_rl||_sided_rl==tmp2);
        _sided_rl=tmp2;
        defined_sided_rl=true;
        assert(!defined_sided_rr||_sided_rr==tmp3);
        _sided_rr=tmp3;
        defined_sided_rr=true;
        switch(ret){
        case 0:
            nodes[29]=true;
            break;
        case 1:
            nodes[30]=true;
            break;
        case 2:
            nodes[31]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc12e57dc0
    if(nodes[31]){
//anode->id=346
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rl);
        assert(defined_sub_side);
        RenodeEq(_old_tree,unnamed_vars[5],_sided_rl,_sub_side,&tmp5);
        assert(!defined_new_lt||_new_lt==tmp5);
        _new_lt=tmp5;
        defined_new_lt=true;
    };
//port_fork 0x55bc12eacf00
    if(nodes[29]){
//anode->id=344
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rl);
        assert(defined_sub_side);
        RenodeRt(_old_tree,unnamed_vars[5],_sided_rl,_sub_side,&tmp5);
        assert(!defined_unnamed[7]||unnamed_vars[7]==tmp5);
        unnamed_vars[7]=tmp5;
        defined_unnamed[7]=true;
    };
    nodes[32]=(nodes[29]||nodes[31]);
    if(nodes[32]){
        if(nodes[29]){
            assert(defined_unnamed[7]);
            assert(!defined_new_lt||unnamed_vars[7]==_new_lt);
            _new_lt=unnamed_vars[7];
            defined_new_lt=true;
        };
    };
//port_fork 0x55bc12a1bc60
    if(nodes[31]){
//anode->id=346
        size_t tmp5;
        assert(defined_sided_rt);
        assert(defined_new_lt);
        assert(defined_sided_rr);
        assert(defined_sub_side);
        RenodeEq(_sided_rt,_new_lt,_sided_rr,_sub_side,&tmp5);
        assert(!defined_unnamed[8]||unnamed_vars[8]==tmp5);
        unnamed_vars[8]=tmp5;
        defined_unnamed[8]=true;
    };
//port_fork 0x55bc1605fb00
    if(nodes[29]){
//anode->id=344
        size_t tmp5;
        assert(defined_sided_rt);
        assert(defined_unnamed[7]);
        assert(defined_sided_rr);
        assert(defined_sub_side);
        RenodeLt(_sided_rt,unnamed_vars[7],_sided_rr,_sub_side,&tmp5);
        assert(!defined_unnamed[9]||unnamed_vars[9]==tmp5);
        unnamed_vars[9]=tmp5;
        defined_unnamed[9]=true;
    };
    if(nodes[32]){
        if(nodes[31]){
            assert(defined_unnamed[8]);
            assert(!defined_new_tree||unnamed_vars[8]==*_new_tree);
            *_new_tree=unnamed_vars[8];
            defined_new_tree=true;
        }else if(nodes[29]){
            assert(defined_unnamed[9]);
            assert(!defined_new_tree||unnamed_vars[9]==*_new_tree);
            *_new_tree=unnamed_vars[9];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc12916340
    if(nodes[30]){
//anode->id=348
        size_t tmp2,tmp3;
        assert(defined_sub_side);
        assert(defined_sided_rl);
        int ret=GetSidedNodeData(_sub_side,_sided_rl,&tmp2,&tmp3);
        assert(!defined_sided_rll||_sided_rll==tmp2);
        _sided_rll=tmp2;
        defined_sided_rll=true;
        assert(!defined_sided_rlr||_sided_rlr==tmp3);
        _sided_rlr=tmp3;
        defined_sided_rlr=true;
        switch(ret){
        case 0:
            nodes[33]=true;
            break;
        case 1:
            nodes[34]=true;
            break;
        case 2:
            nodes[35]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
//port_fork 0x55bc162cab10
    if(nodes[33]){
//anode->id=154
        size_t tmp5;
        assert(defined_sided_rt);
        assert(defined_sided_rlr);
        assert(defined_sided_rr);
        assert(defined_sub_side);
        RenodeEq(_sided_rt,_sided_rlr,_sided_rr,_sub_side,&tmp5);
        assert(!defined_unnamed[10]||unnamed_vars[10]==tmp5);
        unnamed_vars[10]=tmp5;
        defined_unnamed[10]=true;
    };
//port_fork 0x55bc162f62f0
    if(nodes[34]){
//anode->id=155
        size_t tmp5;
        assert(defined_sided_rt);
        assert(defined_sided_rlr);
        assert(defined_sided_rr);
        assert(defined_sub_side);
        RenodeRt(_sided_rt,_sided_rlr,_sided_rr,_sub_side,&tmp5);
        assert(!defined_unnamed[11]||unnamed_vars[11]==tmp5);
        unnamed_vars[11]=tmp5;
        defined_unnamed[11]=true;
    };
//port_fork 0x55bc16321ee0
    if(nodes[35]){
//anode->id=156
        size_t tmp5;
        assert(defined_sided_rt);
        assert(defined_sided_rlr);
        assert(defined_sided_rr);
        assert(defined_sub_side);
        RenodeEq(_sided_rt,_sided_rlr,_sided_rr,_sub_side,&tmp5);
        assert(!defined_unnamed[12]||unnamed_vars[12]==tmp5);
        unnamed_vars[12]=tmp5;
        defined_unnamed[12]=true;
    };
    if(nodes[30]){
        if(nodes[33]){
            assert(defined_unnamed[10]);
            assert(!defined_new_rt||unnamed_vars[10]==_new_rt);
            _new_rt=unnamed_vars[10];
            defined_new_rt=true;
        }else if(nodes[34]){
            assert(defined_unnamed[11]);
            assert(!defined_new_rt||unnamed_vars[11]==_new_rt);
            _new_rt=unnamed_vars[11];
            defined_new_rt=true;
        }else if(nodes[35]){
            assert(defined_unnamed[12]);
            assert(!defined_new_rt||unnamed_vars[12]==_new_rt);
            _new_rt=unnamed_vars[12];
            defined_new_rt=true;
        };
    };
//port_fork 0x55bc16392e90
    if(nodes[33]){
//anode->id=154
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rll);
        assert(defined_sub_side);
        RenodeEq(_old_tree,unnamed_vars[5],_sided_rll,_sub_side,&tmp5);
        assert(!defined_unnamed[13]||unnamed_vars[13]==tmp5);
        unnamed_vars[13]=tmp5;
        defined_unnamed[13]=true;
    };
//port_fork 0x55bc163bf780
    if(nodes[34]){
//anode->id=155
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rll);
        assert(defined_sub_side);
        RenodeEq(_old_tree,unnamed_vars[5],_sided_rll,_sub_side,&tmp5);
        assert(!defined_unnamed[14]||unnamed_vars[14]==tmp5);
        unnamed_vars[14]=tmp5;
        defined_unnamed[14]=true;
    };
//port_fork 0x55bc163ec050
    if(nodes[35]){
//anode->id=156
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rll);
        assert(defined_sub_side);
        RenodeLt(_old_tree,unnamed_vars[5],_sided_rll,_sub_side,&tmp5);
        assert(!defined_unnamed[15]||unnamed_vars[15]==tmp5);
        unnamed_vars[15]=tmp5;
        defined_unnamed[15]=true;
    };
    if(nodes[30]){
        if(nodes[33]){
            assert(defined_unnamed[13]);
            assert(!defined_new_lt||unnamed_vars[13]==_new_lt);
            _new_lt=unnamed_vars[13];
            defined_new_lt=true;
        }else if(nodes[34]){
            assert(defined_unnamed[14]);
            assert(!defined_new_lt||unnamed_vars[14]==_new_lt);
            _new_lt=unnamed_vars[14];
            defined_new_lt=true;
        }else if(nodes[35]){
            assert(defined_unnamed[15]);
            assert(!defined_new_lt||unnamed_vars[15]==_new_lt);
            _new_lt=unnamed_vars[15];
            defined_new_lt=true;
        };
    };
//port_fork 0x55bc1684af80
    if(nodes[30]){
//anode->id=348
        size_t tmp5;
        assert(defined_sided_rl);
        assert(defined_new_lt);
        assert(defined_new_rt);
        assert(defined_sub_side);
        RenodeEq(_sided_rl,_new_lt,_new_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[16]||unnamed_vars[16]==tmp5);
        unnamed_vars[16]=tmp5;
        defined_unnamed[16]=true;
    };
    if(nodes[28]){
        if(nodes[32]){
            assert(defined_sided_rr);
            assert(!defined_new_rt||_sided_rr==_new_rt);
            _new_rt=_sided_rr;
            defined_new_rt=true;
        }else if(nodes[30]){
            assert(defined_unnamed[16]);
            assert(!defined_new_tree||unnamed_vars[16]==*_new_tree);
            *_new_tree=unnamed_vars[16];
            defined_new_tree=true;
        };
    };
//port_fork 0x55bc168ae810
    nodes[36]=(nodes[23]&&nodes[27]);
    nodes[37]=(nodes[1]&&nodes[5]);
    nodes[38]=(nodes[6]&&nodes[1]);
    nodes[39]=(nodes[37]||nodes[38]);
    nodes[40]=(nodes[24]&&nodes[39]);
    nodes[41]=(nodes[36]||nodes[40]);
    if(nodes[41]){
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rt);
        assert(defined_sub_side);
        RenodeRt(_old_tree,unnamed_vars[5],_sided_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[17]||unnamed_vars[17]==tmp5);
        unnamed_vars[17]=tmp5;
        defined_unnamed[17]=true;
    };
//port_fork 0x55bc168d02a0
    nodes[42]=(nodes[23]&&nodes[39]);
    nodes[43]=(nodes[3]&&nodes[5]);
    nodes[44]=(nodes[6]&&nodes[2]);
    nodes[45]=(nodes[43]||nodes[44]);
    nodes[46]=(nodes[45]&&nodes[24]);
    nodes[47]=(nodes[42]||nodes[46]);
    if(nodes[47]){
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rt);
        assert(defined_sub_side);
        RenodeEq(_old_tree,unnamed_vars[5],_sided_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[18]||unnamed_vars[18]==tmp5);
        unnamed_vars[18]=tmp5;
        defined_unnamed[18]=true;
    };
//port_fork 0x55bc168f1e50
    nodes[48]=(nodes[45]&&nodes[23]);
    if(nodes[48]){
        size_t tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[5]);
        assert(defined_sided_rt);
        assert(defined_sub_side);
        RenodeLt(_old_tree,unnamed_vars[5],_sided_rt,_sub_side,&tmp5);
        assert(!defined_unnamed[19]||unnamed_vars[19]==tmp5);
        unnamed_vars[19]=tmp5;
        defined_unnamed[19]=true;
    };
    nodes[49]=(nodes[47]||nodes[41]||nodes[48]);
    if(nodes[49]){
        if(nodes[41]){
            assert(defined_unnamed[17]);
            assert(!defined_new_tree||unnamed_vars[17]==*_new_tree);
            *_new_tree=unnamed_vars[17];
            defined_new_tree=true;
        }else if(nodes[47]){
            assert(defined_unnamed[18]);
            assert(!defined_new_tree||unnamed_vars[18]==*_new_tree);
            *_new_tree=unnamed_vars[18];
            defined_new_tree=true;
        }else if(nodes[48]){
            assert(defined_unnamed[19]);
            assert(!defined_new_tree||unnamed_vars[19]==*_new_tree);
            *_new_tree=unnamed_vars[19];
            defined_new_tree=true;
        };
    };
    nodes[50]=(nodes[49]||nodes[12]);
    if(nodes[50]){
        if(nodes[49]){
            assert(defined_unnamed[5]);
            assert(!defined_mid_lt||unnamed_vars[5]==_mid_lt);
            _mid_lt=unnamed_vars[5];
            defined_mid_lt=true;
        };
    };
    if(nodes[50]){
        if(nodes[49]){
            assert(defined_unnamed[6]);
            assert(!defined_new_item||unnamed_vars[6]==*_new_item);
            *_new_item=unnamed_vars[6];
            defined_new_item=true;
        }else if(nodes[12]){
            assert(defined_old_tree);
            assert(!defined_new_item||_old_tree==*_new_item);
            *_new_item=_old_tree;
            defined_new_item=true;
        };
    };
    if(nodes[31]){
        assert(defined_unnamed[8]);
        assert(!defined_new_tree||unnamed_vars[8]==*_new_tree);
        *_new_tree=unnamed_vars[8];
        defined_new_tree=true;
        assert(defined_unnamed[6]);
        assert(!defined_new_item||unnamed_vars[6]==*_new_item);
        *_new_item=unnamed_vars[6];
        defined_new_item=true;
        return 2;
    };
    if(nodes[29]){
        assert(defined_unnamed[9]);
        assert(!defined_new_tree||unnamed_vars[9]==*_new_tree);
        *_new_tree=unnamed_vars[9];
        defined_new_tree=true;
        assert(defined_unnamed[6]);
        assert(!defined_new_item||unnamed_vars[6]==*_new_item);
        *_new_item=unnamed_vars[6];
        defined_new_item=true;
        return 1;
    };
    if(nodes[30]){
        assert(defined_unnamed[16]);
        assert(!defined_new_tree||unnamed_vars[16]==*_new_tree);
        *_new_tree=unnamed_vars[16];
        defined_new_tree=true;
        assert(defined_unnamed[6]);
        assert(!defined_new_item||unnamed_vars[6]==*_new_item);
        *_new_item=unnamed_vars[6];
        defined_new_item=true;
        return 2;
    };
    if(nodes[46]){
        assert(defined_unnamed[18]);
        assert(!defined_new_tree||unnamed_vars[18]==*_new_tree);
        *_new_tree=unnamed_vars[18];
        defined_new_tree=true;
        assert(defined_unnamed[6]);
        assert(!defined_new_item||unnamed_vars[6]==*_new_item);
        *_new_item=unnamed_vars[6];
        defined_new_item=true;
        return 2;
    };
    nodes[51]=(nodes[41]||nodes[42]||nodes[48]);
    if(nodes[51]){
        assert(defined_unnamed[6]);
        assert(!defined_new_item||unnamed_vars[6]==*_new_item);
        *_new_item=unnamed_vars[6];
        defined_new_item=true;
        return 1;
    };
    if(nodes[16]){
        assert(defined_unnamed[1]);
        assert(!defined_new_tree||unnamed_vars[1]==*_new_tree);
        *_new_tree=unnamed_vars[1];
        defined_new_tree=true;
        assert(defined_old_tree);
        assert(!defined_new_item||_old_tree==*_new_item);
        *_new_item=_old_tree;
        defined_new_item=true;
        return 2;
    };
    nodes[52]=(nodes[13]||nodes[17]);
    if(nodes[52]){
        assert(defined_old_tree);
        assert(!defined_new_item||_old_tree==*_new_item);
        *_new_item=_old_tree;
        defined_new_item=true;
        return 1;
    };
    nodes[53]=(nodes[20]||nodes[22]);
    if(nodes[53]){
        return 0;
    };
    if(nodes[11]){
        assert(defined_old_lt);
        assert(!defined_new_tree||_old_lt==*_new_tree);
        *_new_tree=_old_lt;
        defined_new_tree=true;
        assert(defined_old_item);
        assert(!defined_new_item||_old_item==*_new_item);
        *_new_item=_old_item;
        defined_new_item=true;
        return 2;
    };
    return -1;
}

int IsNotNull(size_t _0)
{
    return _0==0?0:1;

}

void InitLeaf(size_t _1,size_t* _2)
{
    *_2=_1;
    Node* node=(Node*)_1;
    node->lt=0;
    node->rt=0;

}

void RenodeEq(size_t _0,size_t _1,size_t _2,size_t _4,size_t* _5)
{
    Node* node=(Node*)_0;
    node->lt=(size_t)(_4&1?_2:_1);
    node->rt=(size_t)(_4&1?_1:_2);
    *_5=_0;

}

void RenodeLt(size_t _0,size_t _1,size_t _2,size_t _4,size_t* _5)
{
    Node* node=(Node*)_0;
    node->lt=(_4&1?_2|2:_1|1);
    node->rt=(_4&1?_1:_2);
    *_5=_0;

}

void RenodeRt(size_t _0,size_t _1,size_t _2,size_t _4,size_t* _5)
{
    Node* node=(Node*)_0;
    node->lt=(_4&1?_2|1:_1|2);
    node->rt=(_4&1?_1:_2);
    *_5=_0;

}

int EraseLast(size_t _old_tree,size_t _cmp,size_t _side,size_t* _new_tree,size_t* _item)
{
    bool nodes[3]={1,0,0};
    bool defined_side=1,defined_old_tree=1,defined_cmp=1,defined_new_tree=0,defined_item=0,defined_5=0;
    size_t unnamed_vars[3];
    bool defined_unnamed[3]={0,0,0};
//port_fork 0x55bc12871e30
    if(nodes[0]){
//anode->id=0
        size_t tmp2;
        assert(defined_side);
        assert(defined_old_tree);
        GetLastSided(_side,_old_tree,&tmp2);
        assert(!defined_unnamed[0]||unnamed_vars[0]==tmp2);
        unnamed_vars[0]=tmp2;
        defined_unnamed[0]=true;
    };
//port_fork 0x55bc12941a90
    if(nodes[0]){
//anode->id=0
        size_t tmp4,tmp5;
        assert(defined_old_tree);
        assert(defined_unnamed[0]);
        assert(defined_cmp);
        assert(defined_side);
        int ret=Erase(_old_tree,unnamed_vars[0],_cmp,_side,&tmp4,&tmp5);
        switch(ret){
        case 1:
            nodes[1]=true;
            assert(!defined_unnamed[1]||unnamed_vars[1]==tmp4);
            unnamed_vars[1]=tmp4;
            defined_unnamed[1]=true;
            assert(!defined_unnamed[2]||unnamed_vars[2]==tmp5);
            unnamed_vars[2]=tmp5;
            defined_unnamed[2]=true;
            break;
        case 2:
            nodes[2]=true;
            assert(!defined_unnamed[1]||unnamed_vars[1]==tmp4);
            unnamed_vars[1]=tmp4;
            defined_unnamed[1]=true;
            assert(!defined_unnamed[2]||unnamed_vars[2]==tmp5);
            unnamed_vars[2]=tmp5;
            defined_unnamed[2]=true;
            break;
        default: assert(!"Unexpected return value");
        };
    };
    if(nodes[1]){
        assert(defined_unnamed[1]);
        assert(!defined_new_tree||unnamed_vars[1]==*_new_tree);
        *_new_tree=unnamed_vars[1];
        defined_new_tree=true;
        assert(defined_unnamed[2]);
        assert(!defined_item||unnamed_vars[2]==*_item);
        *_item=unnamed_vars[2];
        defined_item=true;
        return 0;
    };
    if(nodes[2]){
        assert(defined_unnamed[1]);
        assert(!defined_new_tree||unnamed_vars[1]==*_new_tree);
        *_new_tree=unnamed_vars[1];
        defined_new_tree=true;
        assert(defined_unnamed[2]);
        assert(!defined_item||unnamed_vars[2]==*_item);
        *_item=unnamed_vars[2];
        defined_item=true;
        return 1;
    };
    return -1;
}

int EraseLast1(size_t _old_tree,size_t _old_item,size_t* _new_tree,size_t* _new_item)
{
    bool nodes[1]={1};
    bool defined_old_item=1,defined_old_tree=1,defined_cmp=0;
    return -1;
}
