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
#include "main.h"
#include "generated.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <set>
#include <time.h>

static const int test_size=0x10000;
static const int test_steps=0x1000000;

bool test_bits[test_size];
Node test_nodes[test_size];

std::set<Node*> test1;

int test_cmp(Node* lt,Node* rt)
{
    return lt-rt;
}

int main(int argc,char** argv)
{
    unsigned int seed=time(0);

seed=0;

    for(int stage=0;stage<2;++stage){
	srand(seed);
	printf("Stage %d:\n",stage);

	memset(test_bits,0,sizeof(test_bits));
	size_t tmp_root,tmp_node;

	Node* root=0;

	time_t t0=time(0);
	for(int step=0;step<test_steps;++step){
	    int id=double(rand())*test_size*2/RAND_MAX;
	    assert(id>=0&&id<test_size*2);
	    int op=id&1;
	    id>>=1;

	    if(0==(step&1023))printf("\rstep %d: id=%d (%d)",step,id,test_bits[id]);
//printf("step %d: id=%d %s (%d)\n",step,id,op?"+":"-",test_bits[id]);

	    Node* node=test_nodes+id;

	    if(op){
		if(stage){
		    test1.insert(node);
		}else if(!root){
		    assert(!test_bits[id]);
		    test_bits[id]=true;
		    InitLeaf((size_t)node,&tmp_node);
		    assert(tmp_node==(size_t)node);
		    root=node;
		}else{
		    int ret=Insert((size_t)root,(size_t)node,(size_t)test_cmp,0,(size_t*)&root,&tmp_node);
		    switch(ret){
		    case 0:
			assert(test_bits[id]);
			break;
		    case 1:
		    case 2:
			assert(!test_bits[id]);
			test_bits[id]=true;
			assert(tmp_node==(size_t)node);
			break;
		    default:
			printf("\nreturned %d\n",ret);
			assert(!"Unexpected return value");
		    };
		}
	    }else{
		if(stage){
		    test1.erase(node);
		}else if(!root){
		    assert(!test_bits[id]);
		}else{
		    int ret=Erase((size_t)root,(size_t)node,(size_t)test_cmp,0,(size_t*)&root,&tmp_node);
		    switch(ret){
		    case 0:
			assert(!test_bits[id]);
			break;
		    case 1:
		    case 2:
			assert(test_bits[id]);
			test_bits[id]=false;
			assert(tmp_node==(size_t)node);
			break;
		    default:
			printf("\nreturned %d\n",ret);
			assert(!"Unexpected return value");
		    };
		};
	    };
	};
	int dt=time(0)-t0;
	printf("\n%d seconds\n",dt);
    };

    printf("\nDone\n");
    return 0;
}
