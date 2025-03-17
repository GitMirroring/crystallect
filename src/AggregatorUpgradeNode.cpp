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
#include "aggregator.h"
#include "AggregatorHistory.h"
#include "input.h"
#include "parsing.h"
#include "utils.h"

AggregatorPatDeps* AggregatorPatDeps::Create(int pat_n_vars)
{
    assert(pat_n_vars>=0&&pat_n_vars<=max_pattern_vars);
    AggregatorPatDeps* pd=(AggregatorPatDeps*)malloc(sizeof(AggregatorPatDeps)+sizeof(bool*)*pat_n_vars);
    assert(pd);
    pd->pat_n_vars=pat_n_vars;
    for(int i=0;i<pat_n_vars;++i)pd->patdeps[i]=0;
    return pd;
}

void AggregatorPatDeps::Delete()
{
    for(int i=0;i<pat_n_vars;++i){
	if(patdeps[i]){
	    free(patdeps[i]);
	};
    };
    free(this);
}

bool AggregatorPatDeps::SetPatDep(int pat_var,int dep_var)
{
    bool updated=false;
    assert(pat_var>=0&&pat_var<pat_n_vars);
    assert(dep_var>=0&&dep_var<pat_n_vars);
    if(pat_var==dep_var)return false;
    if(!patdeps[pat_var]){
	patdeps[pat_var]=(bool*)malloc(sizeof(bool)*pat_n_vars);
	assert(patdeps[pat_var]);
	memset(patdeps[pat_var],0,sizeof(bool)*pat_n_vars);
    };

    if(!patdeps[pat_var][dep_var]){

	updated=true;
	patdeps[pat_var][dep_var]=true;
	if(patdeps[dep_var])for(int i=0;i<pat_n_vars;++i){
	    if(patdeps[dep_var][i]&&i!=pat_var){
		patdeps[pat_var][i]=true;
	    };
	};
    };

    return updated;
}

AggregatorPatDeps* AggregatorPatDeps::Create(Pattern2* new_pat)
{
    AggregatorPatDeps* new_pd=Create(new_pat?new_pat->n_vars:0);

    new_pat->ListPredicates([&](Func* func,const int* params){
	for(int i=0;i<func->n_params();++i){
	    int pat_var=params[i];
	    assert(pat_var>=0&&pat_var<new_pat->n_vars);
	};

	for(Item* item=func->defdeps.next;item!=&func->defdeps;item=item->next){
	    FuncDefdep* fd=GetAggregateByMember(FuncDefdep,from_func,item);
	    for(int i=0;i<func->n_params();++i){
		if(0==(fd->src_varset&(1<<i)))continue;
		int dep_var=params[i];
		for(int j=0;j<func->n_params();++j){
		    if(0==(fd->dst_varset&(1<<j)))continue;
		    int pat_var=params[j];
		    if(pat_var!=dep_var)new_pd->SetPatDep(pat_var,dep_var);
		};
	    };
	};
	return false;
    });
    return new_pd;
}

AggregatorPatDeps* AggregatorPatDeps::Create(AggregatorPatDeps* old_pd,const int* oldnew_varmap,Pattern2* new_pat)
{
    assert(old_pd&&oldnew_varmap&&new_pat);
    AggregatorPatDeps* new_pd=Create(new_pat);

    for(int old_var=0;old_var<old_pd->pat_n_vars;++old_var){
	int new_var=oldnew_varmap[old_var];
	if(!old_pd->patdeps[old_var])continue;
	if(new_var==-1)continue;
	assert(new_var>=0&&new_var<new_pd->pat_n_vars);
	for(int old_dep=0;old_dep<old_pd->pat_n_vars;++old_dep){
	    if(!old_pd->patdeps[old_var][old_dep])continue;
	    int new_dep=oldnew_varmap[old_dep];
	    if(new_dep==-1)continue;
	    assert(new_dep>=0&&new_dep<new_pd->pat_n_vars);
	    new_pd->SetPatDep(new_var,new_dep);
	};
    };

    return new_pd;
}

void AggregatorPatDeps::Print()
{
    fprintf(stderr,"<AggregatorPatDeps this=%p>\n",this);
    for(int pat_var=0;pat_var<pat_n_vars;++pat_var){
	if(patdeps[pat_var]){
	    fprintf(stderr,"    patdeps[%d]=",pat_var);
	    PrintVarmap(pat_n_vars,patdeps[pat_var]);
	    fprintf(stderr,"\n");
	};
    };
    fprintf(stderr,"</AggregatorPatDeps>\n",this);
}


AggregatorNodeVar Aggregator::ConjugateNodeVars(const AggregatorNodeVar& lt,const AggregatorNodeVar& rt)
{
    AggregatorNodeVar res;
    res.stage=lt.stage&rt.stage;
//    res.upstage=lt.upstage&rt.upstage;
    if(CompareNamPriorities(lt.nam_var,rt.nam_var)>=0){
	res.nam_var=lt.nam_var;
	res.port_var=lt.port_var;
    }else{
	res.nam_var=rt.nam_var;
	res.port_var=rt.port_var;
    };
    return res;
}


bool Aggregator::UpgradeNodeMerging(AggregatorNode* node,
				    int src_n_vars,const int* srcnam_varmap,int dst_n_vars,const int* srcdst_varmap,Pattern2* dst,
				    std::function<AggregatorNodeVar*(int)> dst_anv,
				    std::function<int(int)> _dstnam_varmap,std::function<AggregatorVarStage(int)> dstdefs)
{
    if(dst_anv)assert(!_dstnam_varmap&&!dstdefs);
/*
LOG("UpgradeNodeMerging node->id=%d",node->id)ENDL
namer.PrintVars();ENDL
//PrintTree(this->dst);
//PrintTree(node);
LOG("node->parent=%p",node->parent)ENDL
//LOG("dstdefs=")PrintVarmap(dst_n_vars,dstdefs);ENDL
//LOG("_dstnam_varmap=")PrintVarmap(dst_n_vars,_dstnam_varmap);ENDL
LOG("srcnam_varmap=")PrintVarmap(src_n_vars,srcnam_varmap);ENDL
LOG("srcdst_varmap=")PrintVarmap(src_n_vars,srcdst_varmap);ENDL
LOG("dst=")Print(dst);ENDL
LOG("dst_n_vars=%d",dst_n_vars)ENDL


if(dstdefs)for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
LOG("dstdefs[%d].stage=%d defunct=%d deleted=%d",dst_var,dstdefs(dst_var).stage,
	dstdefs(dst_var).defunct_step,dstdefs(dst_var).deleted_step)ENDL
};
*/

    const int dst_pat_n_vars=(dst?dst->n_vars:0);

    assert(src_n_vars>=0&&src_n_vars<=max_pattern_vars);
    assert(dst_n_vars>=dst_pat_n_vars&&dst_n_vars<=max_pattern_vars);

    int srcold_varmap[src_n_vars];

    int upanam_varmap[dst_pat_n_vars];//u for upgrade

    int upa_n_vars=0;

//    bool modifies=false;

    int dstnam_varmap[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstnam_varmap[i]=-1;
    bool dstref[dst_n_vars];for(int i=0;i<dst_n_vars;++i)dstref[i]=false;
    for(int src_var=0;src_var<src_n_vars;++src_var){
	int& pat_var=srcold_varmap[src_var];
	pat_var=-1;

	int nam_var=srcnam_varmap[src_var];
	if(nam_var==-1)continue;
	assert(nam_var>=0&&nam_var<n_vars());
	pat_var=node->nampat_varmap[nam_var];
	assert(pat_var==-1||pat_var>=0&&pat_var<node->pat_n_vars());

	int dst_var=srcdst_varmap[src_var];
	if(dst_var>=0){
	    assert(dst_var<dst_n_vars);
	    dstref[dst_var]=true;
	    if(dst_var<dst_pat_n_vars){
		if(pat_var<0){
		    int upa_var;
		    for(upa_var=0;upa_var<upa_n_vars;++upa_var)if(upanam_varmap[upa_var]==nam_var)break;
		    if(upa_var==upa_n_vars){
			assert(upa_n_vars<dst_pat_n_vars);
			upanam_varmap[upa_n_vars++]=nam_var;
		    };
		    pat_var=node->pat_n_vars()+upa_var;
//		    modifies=true;
		};
	    };
	    if(CompareNamPriorities(nam_var,dstnam_varmap[dst_var])>0)dstnam_varmap[dst_var]=nam_var;
	};
    };

    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	if(!dstref[dst_var]){
	    assert((dst_anv||dstnam_varmap)&&dst);
	    assert(dst_var<dst_pat_n_vars);
	    int& nam_var=dstnam_varmap[dst_var];
	    nam_var=(dst_anv?dst_anv(dst_var)->nam_var:_dstnam_varmap(dst_var));
	    assert(nam_var>=0&&nam_var<n_vars());
	    assert(node->nampat_varmap[nam_var]==-1);
	    for(int i=0;i<src_n_vars;++i)assert(nam_var!=srcnam_varmap[i]);
	    for(int i=0;i<dst_var;++i)assert(dstref[i]||nam_var!=dstnam_varmap[i]);
//	    modifies=true;
	};
    };

/*
    if(!modifies){
	int dstold_varmap[dst_n_vars];
	for(int i=0;i<dst_n_vars;++i)dstold_varmap[i]=-1;
	for(int src_var=0;src_var<src_n_vars;++src_var){
	    int dst_var=srcdst_varmap[src_var];
	    int src_old=srcold_varmap[src_var];
	    int& dst_old=dstold_varmap[dst_var];
	    if(dst_old!=-1&&dst_old!=src_old)modifies=true;
	    dst_old=src_old;
	};
	if(!modifies&&(dst_anv||dstdefs)){
	    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
		int pat_var=dstold_varmap[dst_var];
		if(pat_var>=0){
		    assert(pat_var<node->pat_n_vars());
		    AggregatorVarStage stage=(dst_anv?dst_anv(dst_var)->stage:dstdefs(dst_var));
		    if(!(stage<=node->pat_vars[pat_var].stage))modifies=true;
		};
	    };
	};
	if(!modifies)dst->ListPredicates([&](Func* func,const int* dst_params){
	    const int n_params=func->n_params();
	    int params[func->n_params()];
	    UpdateVarmap(n_params,dst_params,params,dst_n_vars,node->pat_n_vars(),dstold_varmap);
	    if(!node->pat->FindPredicate(func,params))modifies=true;
	    return modifies;
	});
	if(!modifies)return false;
    };
*/
    AggregatorNodeVar new_pat_vars[max_pattern_vars];


    int oldnew_varmap[node->pat_n_vars()+upa_n_vars];
    int srcnew_varmap[src_n_vars];
    int dstnew_varmap[dst_n_vars];
    int new_n_vars;
    AggregatorPatDeps* new_patdeps=0;

    Pattern2* new_fact=CreatePattern2Merge(src_n_vars,srcold_varmap,node->pat_n_vars()+upa_n_vars,node->pat,
					   srcdst_varmap,dst_n_vars,dst,
					   srcnew_varmap,oldnew_varmap,dstnew_varmap,new_n_vars);
    assert(CheckForSurjection(node->pat,oldnew_varmap,new_fact));
    assert(new_n_vars<=max_pattern_vars);

//LOG("new_fact=")Print(new_fact);ENDL

//LOG("srcnew_varmap=")PrintVarmap(src_n_vars,srcnew_varmap);ENDL
//LOG("dstnew_varmap=")PrintVarmap(dst_n_vars,dstnew_varmap);ENDL

    assert(new_fact);

    if(node->pat_n_vars()>0){
	new_patdeps=AggregatorPatDeps::Create(node->patdeps,oldnew_varmap,new_fact);
    }else{
	new_patdeps=AggregatorPatDeps::Create(new_fact);
    };

    for(int i=0;i<new_n_vars;++i)new_pat_vars[i]=AggregatorNodeVar();
    for(int old_var=0;old_var<node->pat_n_vars();++old_var){
	int new_var=oldnew_varmap[old_var];
	assert(new_var>=0&&new_var<new_n_vars);

	new_pat_vars[new_var]=ConjugateNodeVars(new_pat_vars[new_var],node->pat_vars[old_var]);
    };

    bool dndefs[dst_n_vars];
    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	dndefs[dst_var]=false;
	assert(dstnam_varmap);
	int nam_var=dstnam_varmap[dst_var];
	int new_var=dstnew_varmap[dst_var];
	if(new_var==-1)continue;
	assert(new_var>=0&&new_var<new_n_vars);
	if(dst_anv||dstdefs){
	    AggregatorVarStage stage=(dst_anv?dst_anv(dst_var)->stage:dstdefs(dst_var));
	    bool bd0=new_pat_vars[new_var].stage.deletable();
	    new_pat_vars[new_var].stage=new_pat_vars[new_var].stage&stage;
	    bool bd1=new_pat_vars[new_var].stage.deletable();
	    dndefs[dst_var]=(!bd0&&bd1);
	};
	if(CompareNamPriorities(nam_var,new_pat_vars[new_var].nam_var)>0)new_pat_vars[new_var].nam_var=nam_var;
    };

    for(int new_var=0;new_var<new_n_vars;++new_var){
	if(new_pat_vars[new_var].stage.defunct_deps()&&new_patdeps->patdeps[new_var]){
	    for(int dep_var=0;dep_var<new_n_vars;++dep_var){
		if(new_patdeps->patdeps[new_var][dep_var]){
		    assert(dep_var!=new_var);
		    new_pat_vars[dep_var].stage.SetDefunctAsDep(new_pat_vars[new_var].stage);
		};
	    };
	};
    };
    ListChilds(node,[&](AggregatorNode* cnode){
	UpgradeNodeMerging(cnode,
			   src_n_vars,srcnam_varmap,dst_n_vars,srcdst_varmap,dst,
			   dst_anv,_dstnam_varmap,dstdefs);

	int newchi_varmap[new_n_vars];for(int i=0;i<new_n_vars;++i)newchi_varmap[i]=-1;

	for(int old_var=0;old_var<node->pat_n_vars();++old_var){
	    int new_var=oldnew_varmap[old_var];
	    int chi_var=cnode->parpat_varmap[old_var];
	    assert(chi_var>=0&&chi_var<cnode->pat_n_vars());
	    assert(newchi_varmap[new_var]==-1||newchi_varmap[new_var]==chi_var);
	    newchi_varmap[new_var]=chi_var;
	};


	auto f=[&](int nam_var,int new_var){
	    if(nam_var<0)return;
	    if(new_var>=0){
		int chi_var=cnode->nampat_varmap[nam_var];
		assert(newchi_varmap[new_var]==-1||newchi_varmap[new_var]==chi_var);
		newchi_varmap[new_var]=chi_var;
	    };
	};

	for(int src_var=0;src_var<src_n_vars;++src_var){
	    if(srcdst_varmap[src_var]==-1)continue;
	    f(srcnam_varmap[src_var],srcnew_varmap[src_var]);
	};
	for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	    if(!dstref[dst_var]){
		assert(dstnam_varmap);
		f(dstnam_varmap[dst_var],dstnew_varmap[dst_var]);
	    };
	};

	for(int i=0;i<new_n_vars;++i){
	    assert(newchi_varmap[i]>=0);
	    cnode->parpat_varmap[i]=newchi_varmap[i];
	};
	assert(CheckForSurjection(new_fact,cnode->parpat_varmap,cnode->pat));
	return false;
    });
    ClearMatches(node);
    if(node->parent){
	UpdateVarmap(node->parent->pat_n_vars(),node->parpat_varmap,node->pat_n_vars(),new_n_vars,oldnew_varmap);
    };
    for(Item* item=node->antis.next;item!=&node->antis;){
	AggregatorAntigoal* anti=GetAggregateByMember(AggregatorAntigoal,from_node,item);
	item=item->next;

	int srcant_varmap[src_n_vars];
	UpdateVarmap(src_n_vars,srcnam_varmap,srcant_varmap,n_vars(),anti->dst_n_vars,anti->namdst_varmap);
	for(int src_var=0;src_var<src_n_vars;++src_var){
	    if(srcdst_varmap[src_var]<0)srcant_varmap[src_var]=-1;
	};

	int srcmid_varmap[src_n_vars];
	int dstmid_varmap[dst_n_vars];
	int antmid_varmap[anti->dst_n_vars];

//LOG("srcant_varmap=")PrintVarmap(src_n_vars,srcant_varmap);ENDL
//LOG("srcdst_varmap=")PrintVarmap(src_n_vars,srcdst_varmap);ENDL

	int mid_n_vars=MergeVarmaps(src_n_vars,srcant_varmap,srcdst_varmap,
				    anti->dst_n_vars,anti->dst_n_vars,dst_n_vars,dst_n_vars,
				    srcmid_varmap,antmid_varmap,dstmid_varmap);

//LOG("srcmid_varmap=")PrintVarmap(src_n_vars,srcmid_varmap);ENDL
//LOG("antmid_varmap=")PrintVarmap(anti->dst_n_vars,antmid_varmap);ENDL
//LOG("dstmid_varmap=")PrintVarmap(dst_n_vars,dstmid_varmap);ENDL


	int newmid_varmap[new_n_vars];for(int i=0;i<new_n_vars;++i)newmid_varmap[i]=-1;

	for(int old_var=0;old_var<node->pat_n_vars();++old_var){
	    int new_var=oldnew_varmap[old_var];
	    assert(new_var>=0&&new_var<new_n_vars);
	    int ant_var=anti->patdst_varmap[old_var];
	    assert(ant_var>=0&&ant_var<anti->dst_n_vars);
	    int mid_var=antmid_varmap[ant_var];
	    assert(mid_var>=0&&mid_var<mid_n_vars);
	    assert(newmid_varmap[new_var]==-1||newmid_varmap[new_var]==mid_var);
	    newmid_varmap[new_var]=mid_var;
	};

	for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	    int new_var=dstnew_varmap[dst_var];
	    if(new_var==-1)continue;
	    assert(new_var>=0&&new_var<new_n_vars);
	    int mid_var=dstmid_varmap[dst_var];
	    assert(mid_var>=0&&mid_var<mid_n_vars);
	    assert(newmid_varmap[new_var]==-1||newmid_varmap[new_var]==mid_var);
	    newmid_varmap[new_var]=mid_var;
	};

	int midres_varmap[mid_n_vars];
	int res_n_vars=0;

	Pattern2* new_ant=0;
	if(anti->dst)new_ant=CreatePattern2([&](std::function<void(Func*,const int*)> cb){
	    res_n_vars=0;
	    for(int i=0;i<mid_n_vars;++i)midres_varmap[i]=-1;
	    for(int ant_itab=0;ant_itab<anti->dst->n_tabs;++ant_itab){
		Pattern2Table* ant_tab=&anti->dst->tabs[ant_itab];
		const int n_cols=ant_tab->n_cols;
		Pattern2Table* fac_tab=0;
		if(new_fact)for(int i=0;i<new_fact->n_tabs;++i)if(new_fact->tabs[i].func==ant_tab->func)fac_tab=&new_fact->tabs[i];
		for(int ant_irow=0;ant_irow<ant_tab->n_rows;++ant_irow){
		    int mid_params[n_cols];
		    for(int col=0;col<n_cols;++col){
			int ant_var=ant_tab->rows[ant_irow*n_cols+col];
			assert(ant_var>=0&&ant_var<anti->dst_n_vars);
			mid_params[col]=antmid_varmap[ant_var];
		    };
		    bool has=false;
		    if(fac_tab)for(int fac_irow=0;fac_irow<fac_tab->n_rows&&!has;++fac_irow){
			has=true;
			for(int col=0;col<n_cols&&has;++col){
			    int fac_var=fac_tab->rows[fac_irow*n_cols+col];
			    assert(fac_var>=0&&fac_var<new_n_vars);
			    has=(mid_params[col]==newmid_varmap[fac_var]);
			};
		    };
		    if(!has){
			int res_params[n_cols];
			for(int i=0;i<n_cols;++i){
			    int& res_var=midres_varmap[mid_params[i]];
			    if(res_var==-1)res_var=res_n_vars++;
			    res_params[i]=res_var;
			};
			cb(ant_tab->func,res_params);
		    };
		};
	    };
	});
	if(new_ant){
	    assert(res_n_vars==new_ant->n_vars);
	    for(int mid_var=0;mid_var<mid_n_vars;++mid_var){
		if(midres_varmap[mid_var]==-1)midres_varmap[mid_var]=res_n_vars++;
	    };
	    assert(res_n_vars==mid_n_vars);
	}else{
	    for(int i=0;i<mid_n_vars;++i)midres_varmap[i]=i;
	    res_n_vars=mid_n_vars;
	};

	Release(anti->dst);
	anti->dst=new_ant;

	int antres_varmap[anti->dst_n_vars];
	int dstres_varmap[dst_n_vars];
	UpdateVarmap(anti->dst_n_vars,antmid_varmap,antres_varmap,mid_n_vars,mid_n_vars,midres_varmap,false);
	UpdateVarmap(dst_n_vars,dstmid_varmap,dstres_varmap,mid_n_vars,mid_n_vars,midres_varmap,false);

	UpdateVarmap(n_vars(),anti->namdst_varmap,anti->dst_n_vars,mid_n_vars,antres_varmap,true);

	for(int src_var=0;src_var<src_n_vars;++src_var){
	    int dst_var=srcdst_varmap[src_var];
	    if(dst_var<0)continue;
	    int nam_var=srcnam_varmap[src_var];
	    if(nam_var==-1)continue;
	    assert(nam_var>=0&&nam_var<n_vars());
	    int res_var=dstres_varmap[dst_var];
	    if(anti->namdst_varmap[nam_var]==-1)anti->namdst_varmap[nam_var]=res_var;
	    else assert(anti->namdst_varmap[nam_var]==res_var);
	};
	for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	    int nam_var=dstnam_varmap[dst_var];
	    if(nam_var==-1)continue;
	    assert(nam_var>=0&&nam_var<n_vars());
	    int res_var=dstres_varmap[dst_var];
	    if(anti->namdst_varmap[nam_var]==-1)anti->namdst_varmap[nam_var]=res_var;
	    else assert(anti->namdst_varmap[nam_var]==res_var);
	};
	UpdateVarmap(new_n_vars,newmid_varmap,anti->patdst_varmap,mid_n_vars,mid_n_vars,midres_varmap,false);

	anti->dst_n_vars=mid_n_vars;

	InitDstVarmaps(anti);

	if(!anti->dst&&IsPermutation(new_n_vars,anti->patdst_varmap)){
	    anti->Delete();
	    //Potential bug if Upgrade called on inconsistent tree, should revise.
	    SpreadInconsistency(node,false,true);
	};
    };
    if(node->patdeps)node->patdeps->Delete();
    node->patdeps=new_patdeps;
    if(node->port){
	for(int old_var=0;old_var<node->pat_n_vars();++old_var){
	    int new_var=oldnew_varmap[old_var];
	    if(node->pat_vars[old_var].port_var!=new_pat_vars[new_var].port_var){
		Join(node->pat_vars[old_var].port_var,new_pat_vars[new_var].port_var);
	    };
	};
	for(int new_var=0;new_var<new_n_vars;++new_var){
	    int nam_var=new_pat_vars[new_var].nam_var;
	    assert(nam_var>=0&&nam_var<n_vars());
	    if(!new_pat_vars[new_var].port_var){
		new_pat_vars[new_var].port_var=node->port->CreateVar();
		new_pat_vars[new_var].port_var->owner_pat_var=new_var;
	    };
	};
	for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	    int nam_var=dstnam_varmap[dst_var];
	    int new_var=dstnew_varmap[dst_var];
	    if(nam_var<0||new_var<0)continue;
	    if(!namer.vars[nam_var].port_var){
		ObtainNamedPortVar(nam_var);
	    };
	    if(dndefs[dst_var]){
		AggregatorPortNodeVar* pnv1=new_pat_vars[new_var].port_var;
		assert(pnv1);
		if(dst_anv){
		    AggregatorPortNodeVar* pnv0=dst_anv(dst_var)->port_var;
		    assert(pnv0);
		    if(pnv0->definer.var){
			if(!pnv1->definer.var||CompareNamPriorities(pnv0->definer.var->nam_var,pnv1->definer.var->nam_var)>0){
			    pnv1->definer.Free();
			    pnv1->definer.Init(pnv0->definer.var);
			};
		    };
		}else{
		    if(!pnv1->definer.var||CompareNamPriorities(nam_var,pnv1->definer.var->nam_var)>0){
			pnv1->definer.Free();
			pnv1->definer.Init(ObtainNamedPortVar(nam_var));
		    };
		};
	    };
	};
    };
    for(int i=0;i<new_n_vars;++i){
	node->pat_vars[i]=new_pat_vars[i];
	if(node->pat_vars[i].port_var)node->pat_vars[i].port_var->owner_pat_var=i;
    };
    UpdateVarmap(n_vars(),node->nampat_varmap,node->pat_n_vars(),new_n_vars,oldnew_varmap);
    for(int src_var=0;src_var<src_n_vars;++src_var){
	int nam_var=srcnam_varmap[src_var];
	if(nam_var<0)continue;
	int& pat_var=node->nampat_varmap[nam_var];
	if(pat_var==-1)pat_var=srcnew_varmap[src_var];
	else assert(pat_var==srcnew_varmap[src_var]);
    };

    for(int dst_var=0;dst_var<dst_n_vars;++dst_var){
	if(!dstref[dst_var]){
	    assert(dst_var<dst_pat_n_vars);
	    assert(dstnam_varmap);
	    int nam_var=dstnam_varmap[dst_var];
	    node->nampat_varmap[nam_var]=dstnew_varmap[dst_var];
	};
    };
    AddRef(new_fact);
    Release(node->pat);
    node->pat=new_fact;

    node->selected_line=-1;

    return true;
}
