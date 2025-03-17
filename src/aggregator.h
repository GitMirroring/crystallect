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
#ifndef Graniar_Crystallect_Aggregator_H
#define Graniar_Crystallect_Aggregator_H
#include "CompositorColors.h"
#include "AggregatorHistory.h"
#include "AggregatorPorts.h"
#include "index.h"
#include "names.h"
#include "PaintTree.h"
#include "pattern2.h"
#include "varnamer.h"
#include "VarStage.h"


struct Aggregator;
struct AggregatorCofunc;
struct AggregatorColine;
struct AggregatorFork;
struct AggregatorLine;
struct AggregatorLineMatch;
struct AggregatorMatch;
struct AggregatorMatchCase;
struct AggregatorNode;

struct AggregatorPaintable{
    enum{Node,Fork,Cofunc,Coline,LineMatch,Match,MatchCase,Conind,Antigoal};
    int type;
    PaintTreeNode* paint;
};

struct AggregatorLineMatch:AggregatorPaintable{
    AggregatorMatch* match;
    AggregatorColine* line;
    Item from_match;
    Item from_line;
    void Delete();
};

struct AggregatorCofunc:AggregatorPaintable{
    Func* func;
    Item from_node;
    Item lines;
    int n_params()const{return func?func->n_params():2;}
    void Delete();
};

struct AggregatorConind:AggregatorPaintable{
    Index2* index;
    Item from_node;
    Item matches;
    bool flag;
    bool inconsistent;
    int indpat_varmap[];
    void Delete();
};

struct AggregatorColine:AggregatorPaintable{
    AggregatorCofunc* cofunc;
    Item from_cofunc;
    Item matches;
    bool direct;
    bool portable;
    int pat_params[];
    int n_params()const{return cofunc->n_params();}
    void Delete();
};

struct AggregatorMatchCase:AggregatorPaintable{
    Item from_match;
    AggregatorMatch* match;
    int ibranch;
    int dstpat_varmap[];
    void Delete();
};

struct AggregatorMatch:AggregatorPaintable{
    AggregatorConind* conind;
    Item from_conind;
    IndexFork* fork;
    Item colines;
    bool portable;
    bool flag;
    bool inconsistent;
    struct Branch{
	Item cases;
    };
    Branch branches[];
    int n_branches(){return fork->n_branches;}
};

struct AggregatorAntigoal:AggregatorPaintable{
    AggregatorNode* node;
    Item from_node;
    Pattern2* dst;
    int dst_n_vars;
    bool inconsistent;
    int namdst_varmap[max_pattern_vars];
    int patdst_varmap[max_pattern_vars];
    int dstnam_varmap[max_pattern_vars];
    int dst_pat_n_vars(){return dst?dst->n_vars:0;}
    void Delete();
};

struct AggregatorPatDeps{
    int pat_n_vars;
    bool* patdeps[];
    static AggregatorPatDeps* Create(int pat_n_vars);
    static AggregatorPatDeps* Create(Pattern2*);
    static AggregatorPatDeps* Create(AggregatorPatDeps* old_pd,const int* oldnew_varmap,Pattern2* new_pat);
    void Delete();
    bool SetPatDep(int pat_var,int dep_var);
    void Print();
};

struct AggregatorNodeVar{
    int nam_var;
    AggregatorVarStage stage;
    AggregatorVarUpstage upstage;
    AggregatorPortNodeVar* port_var;
    AggregatorNodeVar(){nam_var=-1;stage.InitUnassigned();upstage.Init(stage);port_var=0;}
};

struct AggregatorNode:AggregatorPaintable{
    AggregatorNode* parent;
    AggregatorFork* parent_fork;
    Item from_parent_fork;
    Item forks;
    Item antis;
    int id;
    int ret_value;
    bool flag;

    AggregatorColine* selected_coline;
    int selected_line;

    AggregatorMatchCase* toggle_mc;

    Pattern2* pat;
    Item cofuncs;

    Item coninds;

    bool inconsistent;
    bool matches_inited;
    bool matches_inconsistent;

    int level;

    int parpat_varmap[max_pattern_vars];
    int nampat_varmap[max_pattern_vars];
    AggregatorNodeVar pat_vars[max_pattern_vars];

    AggregatorPatDeps* patdeps;

    AggregatorPortNode* port;

//    AggregatorPortNode* _port;
//    AggregatorPortNode* port(){return _port;}
//    Item from_port;

    int pat_n_vars(){return pat?pat->n_vars:0;}
    void Delete();

    AggregatorColine* GetColine(Func* func,const int* pat_params);
    AggregatorConind* GetConind(IndexFork*,const int* indpat_varmap,int* resind_perm);

    void ListCaseLines(AggregatorMatch*,AggregatorMatchCase*,std::function<void(Func*,int,const int* pat_params)>);
    void ListConseqLines(AggregatorMatch* match,int ibranch,std::function<void(Func*,int,const int* pat_params)>);


    bool CanApplyPort(const int* indpat_varmap,IndexPort*);
    bool CanApplyPort(const int* indpat_varmap,IndexFork*);
    bool UsesNamVar(int);
};


struct AggregatorFork:AggregatorPaintable{
    AggregatorNode* parent;
    Item from_parent;
    Item branches;
    bool flag;
    int id;

    AggregatorVarUpstage tmp_upstages[max_pattern_vars];//for debug only

    void Delete();
    bool abstract()const;
};

AggregatorNode* CreateAggregatorNode(Pattern2* pat,Base* base,int n_vars);
AggregatorFork* CreateAggregatorFork(AggregatorNode*);


struct Aggregator{
    Base* base;
    AggregatorNode* src;
    AggregatorNode* dst;
    Varnamer namer;
    bool input;

    int ret_com_n_vars;
    int ret_n_branches;
    int* ret_comnam_varmap;

    int n_vars(){return namer.n_used_vars;}
//    int n_vars;
//    int max_n_vars;//will be using max_pattern_vars for now

    AggregatorNode* selected_node;
    AggregatorFork* selected_fork;
    AggregatorFork* return_fork;
    int selected_line;
    AggregatorAntigoal* selected_anti;

    AggregatorHistory* history;
    AggregatorHistoryStep* undo;
    bool matches_inited;

    Item port_vars;
    Item port_steps;
    Item port_nodes;

    PaintTree paint;
    PaintTree paint_conseqs;

    AggregatorNode* nambirth[max_pattern_vars];

    void Init(Base* base,AggregatorHistory* history,AggregatorHistoryStep* undo=0);
    void Init(Base* base,IndexPort* port=0);
    void ClearHistoryTail();
    bool DelSelected();
    bool ToggleSelected();

    void DeleteTree(AggregatorNode* &,bool origin=true);


    AggregatorNode* CreateChild(AggregatorNode* parent,Pattern2* chi_pat,const int* parchi_varmap);



    void RelevelTree(AggregatorNode*);

    void ClearMatches(AggregatorNode*);
    void InitMatches(AggregatorNode*);
    void InitMatchesForTree(AggregatorNode*);
    void InitMatchesForTree(AggregatorFork*);
    void ClearMatches();
    void InitMatches();

    void AddConseqs(AggregatorNode*,AggregatorMatch* match,int ibranch);


    void InitDstVarmaps(AggregatorAntigoal*);
    void UpdateDstVarmaps(AggregatorNode*);

    void UpdateNamPriorities(AggregatorNode*);

    AggregatorNodeVar ConjugateNodeVars(const AggregatorNodeVar&,const AggregatorNodeVar&);
//   void SetNamVar(AggregatorNodeVar&,int nam_var);


    bool UpgradeNodeMerging(AggregatorNode*,
			    int src_n_vars,const int* srcnam_varmap,int dst_n_vars,const int* srcdst_varmap,Pattern2* dst,
			    std::function<AggregatorNodeVar*(int)> dst_anv=nullptr,
			    std::function<int(int)> dstnam_varmap=nullptr,
			    std::function<AggregatorVarStage(int)> dstdefs=nullptr);

    bool AddAntigoal(AggregatorNode*,int src_n_vars,const int* srcnam_varmap,int dst_n_vars,const int* srcdst_varmap,Pattern2* dst);

    bool AddAntigoal(AggregatorNode* chi_node,AggregatorAntigoal* par_anti);

    AggregatorHistoryLink* CreateLink(AggregatorAntigoal*);

    bool SetVarsDeleted(int n,const int* pat_vars);

    AggregatorPortVar* CreatePortVar();
    AggregatorPortVar* ObtainNamedPortVar(int nam_var);
    AggregatorPortNode* CreatePort();

    void HidePort(AggregatorPortNode*,bool del=true);
    void DeletePort(AggregatorPortNode*);
    void DeletePortFork(AggregatorPortFork*);
    void HidePortVar(AggregatorPortVar*);

    void CreatePortFromParent(AggregatorNode*);//replacing SetNodePort
    void JoinPortFromParent(AggregatorNode*);//removing parent port

    AggregatorPortFork* CreatePortFork(AggregatorPortNode* parent,IndexPort*,int branchset);
    AggregatorPortUpdef* CreatePortUpdef(AggregatorFork* agfork,int n_vars,const int* par_vars);
    AggregatorPortFunc* CreatePortFunc(AggregatorPortNode*,bool conj,int,AggregatorPortNode**);



    void JoinWithoutVars(AggregatorPortNode* old,AggregatorPortNode* res);//deletes old

    void Join(AggregatorPortNodeVar* src_pnv,AggregatorPortNodeVar* dst_pnv);//deletes src_pnv

    void RemovePredicate0(AggregatorNode* node,int fact_itab,int fact_irow);//Not affecting ancestry
    void RemovePredicate1(AggregatorNode* node,int fact_itab,int fact_irow);
    void RemovePredicate(AggregatorNode* node,int fact_itab,int fact_irow);

    AggregatorNode* MergeNodes(AggregatorNode* src,AggregatorNode* dst);


    void Clear();
    void Free();
    void FreeLines();
    void InitLines();

    PaintTreeNode* AddLine(PaintTreeNode*,const char* prefix,int color_prefix,const char* func_name,int color_func,
			   int func_argc,int n_params,const int* nam_params,const int* param_colors,bool toggled=false);
    PaintTreeNode* AddLine(PaintTreeNode*,Func* func,int n_params,const int* nam_params,const int* param_colors,int color_func,bool toggled=false);

    void InitPaintTree(PaintTreeNode* parent_pnode,AggregatorNode*);
    void InitPaintTree();
    void FreePaintTree();
    void LoadPaintConseqs();
    void ClearPaintConseqs();

    bool IsTargetable(AggregatorPaintable* tar,AggregatorPaintable* sel);
    bool IsTargetable(AggregatorPaintable*);
    bool UpdateTargetability(PaintTreeNode* =0);

    bool Enter(const char* text);

    bool EnterConseqs();

    void Apply(AggregatorNode*,AggregatorMatch*,IndexPort*);
    void ApplyInconsistency(AggregatorNode*,AggregatorMatchCase*,AggregatorMatchCase*);

    bool ListChilds(AggregatorNode*,std::function<bool(AggregatorNode*)>);
    bool ListTree(AggregatorNode*,std::function<bool(AggregatorNode*)>,std::function<bool(AggregatorFork*)>,bool including_root=false);
    bool ListTree(AggregatorFork*,std::function<bool(AggregatorNode*)>,std::function<bool(AggregatorFork*)>);
    bool TreeUsesNamVar(AggregatorNode*,int);
    bool TreeUsesNamVar(AggregatorFork*,int);

    void GetPatAliases(AggregatorNode*,int* patnam_dups,int* patnam_data,int** patnam_vars);//patnam_data[n_vars()]
    int ListEquations(AggregatorNode*,std::function<bool(int n_params,const int* nam_params)>);
    int ListPredicates(AggregatorNode*,std::function<bool(int fact_itab,int fact_irow)>);
    int CountLines(AggregatorNode* node,bool selectable_only);
    bool _GetLine(AggregatorNode*,int,std::function<bool(Func*,int,const int*)>);


    void UpdateSelection();
    bool MoveSelectedToTargeted();
    AggregatorFork* MoveNodeToParentFork(AggregatorNode*);
    void MoveNodeToAncestorFork(AggregatorNode*,AggregatorFork*);
    AggregatorNode* UniteNodes(AggregatorNode*,AggregatorNode*);
    AggregatorNode* UniteNodeWithAncestorExclusion(AggregatorNode*,AggregatorNode*);
    AggregatorFork* CloneForkToUpgradedNode(AggregatorFork*,AggregatorNode*,
					    std::function<void(AggregatorNode* old_node,AggregatorNode* new_node)>,
					    std::function<void(AggregatorFork* old_fork,AggregatorFork* new_fork)>);
    AggregatorFork* CloneForkToDescendantOfParent(AggregatorFork*,AggregatorNode*,
						  std::function<void(AggregatorNode* old_node,AggregatorNode* new_node)>,
						  std::function<void(AggregatorFork* old_fork,AggregatorFork* new_fork)>);
    AggregatorNode* MergeChildIntoParent(AggregatorNode* pnode,AggregatorNode* cnode,bool join);
    AggregatorNode* MergeSingleBranchIntoParent(AggregatorFork*);

    bool GatherCommons(AggregatorFork*,bool recurse_up=true);
    bool GatherCommonInconsistency(AggregatorFork*);

    void UpdateNames(bool append_only=false);
    void ReleaseUnusedVars();
    void Validate();
    void ValidateMatches(AggregatorNode*);
    void SelectNode(AggregatorNode*);

    AggregatorNode* GetNodeById(int);
    AggregatorFork* GetForkById(int);

    bool Save(char* &p,const char*);
    bool Load(const char* &p,const char* end);

    void UpdateConseqs();

    int CompareNamPriorities(int nam_var0,int nam_var1);
    int GetNamLevel(int nam_var){assert(nam_var>=0&&nam_var<n_vars());assert(nambirth[nam_var]);return nambirth[nam_var]->level;}


    void ClearPorts();

    void SpreadInconsistency(AggregatorNode*,bool goal_only,bool origin=true);//keep goal_only to avoid confusion with default param while refactoring goals out

    bool SetReturn();
    void GenerateCode();
    bool PrintCode(char* &p,const char* end);

    AggregatorFork* CreateMinimalFork(AggregatorNode*,int n_branches,AggregatorNode** ret_brans);

    void UpdateUpstages(AggregatorNode*);
    void UpdateUpstages();//for entire tree after every step

    bool Undo();
    bool Redo();

    bool TestAntigoal(AggregatorAntigoal*,AggregatorHistoryLink*);

    bool CanUnref(AggregatorNode* node,int nam_var);
    void Unref(AggregatorNode* node,int nam_var);
    void Rename(AggregatorNode* node,int old_nam,int new_nam);
    void Alias(AggregatorNode* node,int old_nam,int new_nam);


    bool ApplyStep0(AggregatorHistoryStep_Assume* step);
    bool ApplyStep0(AggregatorHistoryStep_CloneFork* step);
    bool ApplyStep0(AggregatorHistoryStep_DelAntigoal* step);
    bool ApplyStep0(AggregatorHistoryStep_DelPredicate* step);
    bool ApplyStep0(AggregatorHistoryStep_DelTree* step);
    bool ApplyStep0(AggregatorHistoryStep_Fork* step);
    bool ApplyStep0(AggregatorHistoryStep_Inconsistency* step);
    bool ApplyStep0(AggregatorHistoryStep_InheritAntigoal* step);
    bool ApplyStep0(AggregatorHistoryStep_MoveNode* step);
    bool ApplyStep0(AggregatorHistoryStep_Rename* step);
    bool ApplyStep0(AggregatorHistoryStep_Return* step);
    bool ApplyStep0(AggregatorHistoryStep_SrcLine* step);
    bool ApplyStep0(AggregatorHistoryStep_SrcUpgrade* step);
    bool ApplyStep0(AggregatorHistoryStep_SwapForks* step);
    bool ApplyStep0(AggregatorHistoryStep_UniteNodes* step);
    bool ApplyStep(AggregatorHistoryStep* step);

    void PrintTree(AggregatorNode* node,int level=0);
    void PrintTreeBrief(AggregatorNode* node,int level=0);
    void PrintVarStages(int nam_var,AggregatorNode* =0);

void ValidatePortUpdefs();

};

void GenerateCode(Base* base);

#endif
