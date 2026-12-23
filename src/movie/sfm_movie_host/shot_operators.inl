// Work only on this sample's operators. Do not change framework phase or
// retain a pointer into a shot across undo, a cut, or session replacement.
#include "datamodel/dependencygraph.h"
#include "movieobjects/dmeanimationset.h"
#include "movieobjects/dmeconnectionoperator.h"
#include "movieobjects/dmeexpressionoperator.h"
#include "movieobjects/dmepackoperators.h"
#include "movieobjects/dmerigconstraintoperators.h"
#include "movieobjects/dmetransform.h"

namespace {
struct SampleOperator final : IDmeOperator {
    CDmeOperator *op;
    explicit SampleOperator(CDmeOperator *o):op(o){}
    // Sampling includes non-sequential seeks and shutter samples. An input
    // may have the same value as last time while its destination was just
    // restored by a play channel, so all active operators are roots.
    bool IsDirty()override{return true;}
    void Operate()override{op->Operate();}
    const char *GetOperatorName()const override{return op->GetName();}
    void SetSortKey(int key)override{op->SetSortKey(key);}
    int GetSortKey()const override{return op->GetSortKey();}
    void GetInputAttributes(CUtlVector<CDmAttribute*> &in)override{
        op->GetInputAttributes(in);
        // The older rig operators omit these world-space dependencies.
        const char *field=CastElement<CDmeRigIKConstraintOperator>(op)?"pvTarget":
                          CastElement<CDmeRigAimConstraintOperator>(op)?"upSpaceTarget":nullptr;
        if(!field)return;
        auto dag=op->GetValueElement<CDmeDag>(field);
        for(int n=0;dag && n<256;++n,dag=dag->GetParent())if(auto t=dag->GetTransform()){
            in.AddToTail(t->GetPositionAttribute());
            in.AddToTail(t->GetOrientationAttribute());
        }
    }
    void GetOutputAttributes(CUtlVector<CDmAttribute*> &out)override{op->GetOutputAttributes(out);}
};

static bool ActiveRig(CDmeOperator *op){
    auto rig=CastElement<CDmeRigBaseConstraintOperator>(op);
    if(!rig || !rig->GetValueElement<CDmeConstraintSlave>("slave"))return false;
    auto joint=[&](const char *name)->CDmeDag*{
        auto slave=rig->GetValueElement<CDmeConstraintSlave>(name);
        return slave?slave->GetDag():nullptr;
    };
    if(CastElement<CDmeRigRotationConstraintOperator>(op))return joint("slave")!=nullptr;
    auto &targets=rig->GetTargets();
    if(!targets.Count())return false;
    for(int i=0;i<targets.Count();++i)
        if(!targets[i] || !targets[i]->GetDag() || !targets[i]->GetDag()->GetTransform())return false;
    if(CastElement<CDmeRigIKConstraintOperator>(op)){
        auto start=joint("startJoint"),mid=joint("midJoint"),end=joint("endJoint");
        return targets.Count()==1 && start && mid && end && start->GetTransform() &&
               mid->GetTransform() && end->GetTransform() && end->GetParent()==mid && mid->GetParent()==start;
    }
    if(!joint("slave") || !joint("slave")->GetTransform())return false;
    return CastElement<CDmeRigPointConstraintOperator>(op) || CastElement<CDmeRigOrientConstraintOperator>(op) ||
           CastElement<CDmeRigParentConstraintOperator>(op) || CastElement<CDmeRigAimConstraintOperator>(op);
}
// A connection dereferences every output while building the dependency graph.
// Check the referenced arrays too, since IsValid() only tests field presence.
static bool ActiveConnection(CDmeConnectionOperator *op){
    auto valid=[](CDmeAttributeReference *ref){
        auto attr=ref?ref->GetReferencedAttribute():nullptr;
        if(!attr)return false;
        if(!IsArrayType(attr->GetType()))return true;
        int index=ref->GetValue<int>("index");
        return index>=0 && index<CDmrGenericArrayConst(attr).Count();
    };
    if(!valid(op->GetValueElement<CDmeAttributeReference>("input")))return false;
    CDmrElementArrayConst<CDmeAttributeReference> outputs(op,"outputs");
    if(!outputs.Count())return false;
    for(int i=0;i<outputs.Count();++i)if(!valid(outputs[i]))return false;
    return true;
}
static void SetExpressionTime(CDmeFilmClip *film,DmeTime_t nominal){
    auto update=[&](CDmaElementArray<CDmeOperator> &ops){
        for(int i=0;i<ops.Count();++i)if(auto expr=CastElement<CDmeExpressionOperator>(ops[i])){
            auto attr=expr->GetAttribute("time");
            if(!attr){
                attr=expr->AddAttribute("time",AT_FLOAT);
                if(attr)attr->AddFlag(FATTRIB_DONTSAVE);
            }
            if(attr && attr->GetType()==AT_FLOAT)attr->SetValue(nominal.GetSeconds());
        }
    };
    update(film->GetOperators());
    auto &sets=film->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(sets[i])update(sets[i]->GetOperators());
}
static void CollectShotOperators(const std::vector<CDmeFilmClip*> &owners,const std::vector<CDmeChannel*> &passes,
                                 std::vector<SampleOperator> &jobs){
    std::unordered_set<CDmeOperator*> seen;
    auto add=[&](CDmeOperator *op){
        if(!op || !seen.insert(op).second)return;
        if(auto connection=CastElement<CDmeConnectionOperator>(op))
            if(!ActiveConnection(connection))return;
        jobs.emplace_back(op);
    };
    auto connect=[&](CDmeChannel *ch){
        if(!ch || ch->GetMode()!=CM_PASS || !ch->GetFromElement() || !ch->GetToElement())return;
        auto source=CastElement<CDmeOperator>(ch->GetFromElement());
        if(source && !CastElement<CDmeChannel>(source) && !CastElement<CDmeRigBaseConstraintOperator>(source))add(source);
        add(ch);
    };
    for(auto *ch:passes)connect(ch);
    auto collect=[&](CDmaElementArray<CDmeOperator> &ops){
        for(int i=0;i<ops.Count();++i)if(auto op=ops[i]){
            if(auto ch=CastElement<CDmeChannel>(op))connect(ch);
            // A light kit can feed the packer through expressions on a
            // different animation set. Include explicit pack operators even
            // when their consumer is a connection instead of a pass channel.
            else if(CastElement<CDmeConnectionOperator>(op) || CastElement<CDmeExpressionOperator>(op) ||
                    CastElement<CDmePackColorOperator>(op) ||
                    ActiveRig(op))add(op);
        }
    };
    for(auto shot:owners){
        collect(shot->GetOperators());
        auto &sets=shot->GetAnimationSets();
        for(int i=0;i<sets.Count();++i)if(sets[i])collect(sets[i]->GetOperators());
    }
}
// Cache the order, never the operator values. Some channels can switch
// connections during playback. Compare the exact ordered inputs/outputs
// consumed by CDependencyGraph::Reset, including the implicit rig edges.
struct OperatorPlan {
    struct Signature {
        std::vector<CDmeOperator*> ops;
        std::vector<int> lengths;
        std::vector<CDmAttribute*> fields;
        void clear(){ops.clear();lengths.clear();fields.clear();}
        bool operator==(const Signature &other)const{
            return ops==other.ops && lengths==other.lengths && fields==other.fields;
        }
        void append(CUtlVector<CDmAttribute*> &attributes){
            lengths.push_back(attributes.Count());
            for(int i=0;i<attributes.Count();++i)fields.push_back(attributes[i]);
            attributes.RemoveAll();
        }
    };
    Signature stored,current;
    std::vector<CDmeOperator*> order;
    std::unordered_set<CDmAttribute*> outputAttrs;
    uint64_t serial=0;
    bool enabled=false,hadCycle=false;
    void reset(){stored.clear();current.clear();order.clear();outputAttrs.clear();++serial;enabled=false;hadCycle=false;}
    bool matches(std::vector<SampleOperator> &jobs){
        current.clear();
        CUtlVector<CDmAttribute*> fields;
        for(auto &job:jobs){
            current.ops.push_back(job.op);
            job.GetInputAttributes(fields);current.append(fields);
            job.GetOutputAttributes(fields);current.append(fields);
        }
        return current==stored;
    }
};

static void EvaluateShotOperators(const std::vector<CDmeFilmClip*> &owners,const std::vector<CDmeChannel*> &passes,
                                  OperatorPlan *plan){
    std::vector<CDmeOperator*> transient;
    const bool cache=plan && plan->enabled;
    auto &order=cache?plan->order:transient;
    {
        RenderProfile::Scope planning(RenderProfile::Graph,RenderProfile::sampling);
        std::vector<SampleOperator> jobs;
        CollectShotOperators(owners,passes,jobs);
        if(jobs.empty()){
            if(plan){
                if(!plan->outputAttrs.empty() || plan->hadCycle){plan->outputAttrs.clear();++plan->serial;}
                plan->hadCycle=false;
            }
            return;
        }
        if(cache && plan->matches(jobs)){
            if(RenderProfile::sampling)RenderProfile::add(RenderProfile::GraphHits);
            for(size_t i=0;i<order.size();++i)order[i]->SetSortKey(int(i));
        }else{
            if(RenderProfile::sampling)RenderProfile::add(RenderProfile::GraphBuilds);
            CUtlVector<IDmeOperator*> ops;
            for(auto &job:jobs)ops.AddToTail(&job);
            CDependencyGraph graph;
            graph.Reset(ops);
            bool cycle=graph.CullAndSortOperators();
            auto &sorted=graph.GetSortedOperators();
            order.clear();order.reserve(sorted.Count());
            for(int i=0;i<sorted.Count();++i)order.push_back(static_cast<SampleOperator*>(sorted[i])->op);
            if(plan){
                plan->outputAttrs.clear();
                CUtlVector<CDmAttribute*> outAttrs;
                for(auto op:order){
                    outAttrs.RemoveAll();
                    op->GetOutputAttributes(outAttrs);
                    for(int k=0;k<outAttrs.Count();++k)if(outAttrs[k])plan->outputAttrs.insert(outAttrs[k]);
                }
                plan->hadCycle=cycle;
                ++plan->serial;
            }
            if(cache){
                if(cycle)plan->stored.clear();
                else std::swap(plan->current,plan->stored);
            }
        }
    }
    RenderProfile::Scope execute(RenderProfile::Operate,RenderProfile::sampling);
    if(RenderProfile::sampling)RenderProfile::add(RenderProfile::Operators,order.size());
    for(auto op:order)op->Operate();
}
}

void SfmMovieDrivenTransforms(CDmeFilmClip *shot,void (*visit)(const void*,bool)){
    if(!shot || !visit)return;
    auto inspect=[&](CDmaElementArray<CDmeOperator> &ops){
        for(int i=0;i<ops.Count();++i)if(ops[i] && ActiveRig(ops[i])){
            CUtlVector<CDmAttribute*> fields;
            ops[i]->GetOutputAttributes(fields);
            for(int j=0;j<fields.Count();++j)if(auto a=fields[j]){
                auto t=CastElement<CDmeTransform>(a->GetOwner());
                if(t && (a==t->GetPositionAttribute() || a==t->GetOrientationAttribute()))
                    visit(&t->GetId(),a==t->GetOrientationAttribute());
            }
        }
    };
    inspect(shot->GetOperators());
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(sets[i])inspect(sets[i]->GetOperators());
}

// Keep only operators contributing to the requested outputs, in the same
// order as playback. The caller owns the channel clocks and field snapshots.
bool SfmMovieRigOrder(CDmeFilmClip *shot,const std::vector<CDmeChannel*> &passes,
                      std::vector<CDmAttribute*> &fields,std::vector<CDmeOperator*> &solve){
    std::vector<SampleOperator> jobs;
    CollectShotOperators({shot},passes,jobs);
    if(jobs.empty() || fields.empty())return false;
    CUtlVector<IDmeOperator*> ops;
    std::vector<int> keys;
    for(auto &job:jobs){ops.AddToTail(&job);keys.push_back(job.GetSortKey());}
    CDependencyGraph graph;
    graph.Reset(ops);
    const bool cycle=graph.CullAndSortOperators();
    for(size_t i=0;i<jobs.size();++i)jobs[i].SetSortKey(keys[i]);
    if(cycle)return false;
    auto &order=graph.GetSortedOperators();
    std::unordered_set<CDmAttribute*> needed(fields.begin(),fields.end()),missing=needed;
    for(int i=order.Count()-1;i>=0;--i){
        auto job=static_cast<SampleOperator*>(order[i]);
        CUtlVector<CDmAttribute*> out,in;
        job->GetOutputAttributes(out);
        bool keep=false;
        for(int k=0;k<out.Count();++k)if(needed.count(out[k])){
            keep=true;missing.erase(out[k]);
        }
        if(!keep)continue;
        solve.push_back(job->op);
        job->GetInputAttributes(in);
        if(auto ik=CastElement<CDmeRigIKConstraintOperator>(job->op)){
            // IK blend bases and authored offsets are played before the
            // operator graph. They are omitted from GetInputAttributes.
            for(auto key:{"startJoint","midJoint"})
                in.AddToTail(ik->GetValueElement<CDmeConstraintSlave>(key)->GetAttribute("orientation"));
            for(auto key:{"startOffset","midOffset"})in.AddToTail(ik->GetAttribute(key));
        }
        for(int k=0;k<in.Count();++k)if(in[k] && needed.insert(in[k]).second)fields.push_back(in[k]);
    }
    return missing.empty();
}
