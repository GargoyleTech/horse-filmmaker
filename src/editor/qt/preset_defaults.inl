    int removePresetDefaults(UserPresets::Group &g,const FaceLibrary &lib){
        int removed=0;
        for(auto &pose:g.poses){
            // Retail skips animated presets. Anchored presets carry a
            // coupled reference pose, so leave those intact as well.
            if(pose.animated() || pose.anchored())continue;
            auto next=pose;
            QSet<QString> visited;
            int count=0;
            for(auto it=pose.weights.cbegin();it!=pose.weights.cend();++it){
                const QString key=it.key(),lower=key.toLower();
                if(visited.contains(lower) || lower.startsWith("multi_"))continue;
                // Removing a side could reveal a different inherited value.
                if(pose.balances.contains(key))continue;
                const bool left=lower.startsWith("left_"),right=lower.startsWith("right_");
                if(left || right){
                    const QString stem=key.mid(left?5:6),leftName="left_"+stem,rightName="right_"+stem;
                    if(pose.balances.contains(stem))continue;
                    QString lk,rk;
                    for(auto p=pose.weights.cbegin();p!=pose.weights.cend();++p){
                        if(!p.key().compare(leftName,Qt::CaseInsensitive))lk=p.key();
                        if(!p.key().compare(rightName,Qt::CaseInsensitive))rk=p.key();
                    }
                    visited.insert(leftName.toLower());visited.insert(rightName.toLower());
                    auto l=curveFor(lib.channels.value(leftName.toLower()));
                    auto r=curveFor(lib.channels.value(rightName.toLower()));
                    // Partial stereo masks cannot establish the complete
                    // control value and are intentionally retained.
                    if(!pose.weights.contains("multi_"+stem) && !lk.isEmpty() && !rk.isEmpty() && l && r &&
                       pose.weights.value(lk)==l->neutral && pose.weights.value(rk)==r->neutral){
                        next.weights.remove(lk);next.weights.remove(rk);++count;
                    }
                }else{
                    visited.insert(lower);
                    auto curve=curveFor(lib.channels.value(lower));
                    if(!curve || pose.weights.contains("multi_"+key))continue;
                    float neutral=curve->neutral;
                    if(curve->model==-1 && !normalizedScenePreset(*curve,neutral))continue;
                    if(it.value()==neutral){next.weights.remove(key);++count;}
                }
            }
            if(count && UserPresets::validPose(next)){pose=next;removed+=count;}
        }
        return removed;
    }
