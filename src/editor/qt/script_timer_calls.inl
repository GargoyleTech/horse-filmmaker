        if(auto timer=qobject_cast<QTimer*>(object)){
            if(op=="timerStart"){
                if(args.size()>1)return fail("Expected an optional timer interval");
                if(args.isEmpty())timer->start();
                else{
                    int interval=args[0].toInt();
                    if(interval<0)return fail("Timer interval must be nonnegative");
                    timer->start(interval);
                }
                return {};
            }
            if(op=="timerStop"){timer->stop();return {};}
            if(op=="timerIsActive")return timer->isActive();
            if(op=="timerSetInterval"){
                int interval=args.value(0).toInt();
                if(interval<0)return fail("Timer interval must be nonnegative");
                timer->setInterval(interval);return {};
            }
            if(op=="timerInterval")return timer->interval();
            if(op=="timerRemainingTime")return timer->remainingTime();
            if(op=="timerSetSingleShot"){timer->setSingleShot(args.value(0).toBool());return {};}
            if(op=="timerIsSingleShot")return timer->isSingleShot();
            return fail("Unsupported timer operation: "+op);
        }
