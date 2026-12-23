#pragma once
#include "movieobjects/dmedag.h"
#include "movieobjects/dmetransform.h"
// Kind 0 = model origin, 1 = skeleton joint, 2 = light, 3 = camera, 4 = particle, 5 = eye target, 6 = rig handle.
static void PublishHandle(CDmeTransform *t,CDmeTransform *parent,const matrix3x4_t &world,
                          const matrix3x4_t &parentWorld,const char *name,int kind,bool constrained){
    if(!t)return;
    auto p=t->GetPosition();auto q=t->GetOrientation();
    float position[]={p.x,p.y,p.z},rotation[]={q.x,q.y,q.z,q.w};
    QtWorldHandle(t,parent,&world[0][0],&parentWorld[0][0],position,rotation,name,kind,constrained);
}
static void PublishDag(CDmeDag *dag,int kind){
    if(!dag || !dag->GetTransform())return;
    matrix3x4_t world,parent;
    dag->GetAbsTransform(world);dag->GetParentWorldMatrix(parent);
    PublishHandle(dag->GetTransform(),nullptr,world,parent,dag->GetName(),kind,false);
}
