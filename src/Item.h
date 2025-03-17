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
#ifndef Graniar_Item_H
#define Graniar_Item_H
#include <cstddef>

struct Item{
    Item* prev;
    Item* next;
    Item* prevnext(bool side)const{return side?next:prev;}
    void Realloc(Item* addr)
    {
	if(next==this){
	    addr->next=addr;
	    addr->prev=addr;
	}else{
	    addr->next=next;
	    addr->prev=prev;
	    addr->next->prev=addr;
	    addr->prev->next=addr;
	};
    }
    bool Empty()const{return next==this;};
};

inline void InitList(Item* list){list->prev=list->next=list;}
inline void InitItem(Item* item,Item* next)
{
    item->prev=next->prev;
    item->next=next;
    item->prev->next=item;
    item->next->prev=item;
}

inline void FreeItem(Item* item)
{
    item->prev->next=item->next;
    item->next->prev=item->prev;
}

inline size_t GetListSize(Item* list)
{
    size_t size=0;
    for(Item* item=list->next;item!=list;item=item->next)++size;
    return size;
}

inline void Xchg(Item* list0,Item* list1)
{
    Item tmp;
    InitItem(&tmp,list0);
    FreeItem(list0);
    InitItem(list0,list1);
    FreeItem(list1);
    InitItem(list1,&tmp);
    FreeItem(&tmp);
}

//#define GetAggregateByMember(Aggregate,MemberName,MemberLink) \
//	((Aggregate*)(((size_t)(MemberLink))-((size_t)&((Aggregate*)(size_t)0)->MemberName)))


#define GetAggregateByMember(Aggregate,MemberName,MemberLink) \
	((Aggregate*)(((size_t)(typeof(((Aggregate*)(size_t)0)->MemberName)*)(MemberLink))-((size_t)&((Aggregate*)(size_t)0)->MemberName)))

template<class T>inline void xchg(T& lt,T& rt)
{
    T tmp=lt;
    lt=rt;
    rt=tmp;
}

#endif
