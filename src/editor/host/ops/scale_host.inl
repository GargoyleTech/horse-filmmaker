// The retail scale control is a normalized slider. Its expression
// operator converts 0..1 to 0..10 before writing the transform.
bool QtHasScale(void *ptr){
    return ptr && static_cast<CDmeTransform*>(ptr)->HasAttribute("scale");
}
bool QtInstallScale(void *owner,void *ptr,const char *name,bool attach,LiveChannels &channels,QtLog &log){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(owner);
    auto t=static_cast<CDmeTransform*>(ptr);
    if(!shot || !t || shot->GetFileId()!=t->GetFileId())return false;
    if(!attach){
        DropChannels(shot,channels.group);
        if(t->HasAttribute("scale"))t->RemoveAttribute("scale");
        return true;
    }
    if(QtHasScale(t))return false;
    auto file=shot->GetFileId();
    auto set=CreateElement<CDmeAnimationSet>(name,file);
    auto op=CreateElement<CDmeExpressionOperator>((std::string(name)+"_rescale").c_str(),file);
    if(!set || !op)return false;
    NewChannels animation(shot,set,channels);
    op->SetValue("expr","lerp(value, lo, hi)");
    op->SetValue("lo",0.f);op->SetValue("hi",10.f);op->SetValue("value",.1f);
    set->AddOperator(op);
    if(!animation.scalar(op,"value",name,.1f,log))return false;
    t->SetValue("scale",1.f);
    auto pass=animation.clip->CreatePassThruConnection(("scaled_"+std::string(name)+"_channel").c_str(),op,"result",t,"scale");
    if(!pass || !animation.attach()){t->RemoveAttribute("scale");return false;}
    pass->SetMode(CM_PASS);
    return true;
}
