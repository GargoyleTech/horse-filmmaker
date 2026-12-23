    // Return a plain value snapshot so Python colors can survive script runs
    // and window changes. Keep QRgb (unsigned) out of the signed-int bridge.
    if(op.startsWith("color:")){
        if(op=="color:names"){
            auto result=ScriptResult::array();
            for(const auto &name:QColor::colorNames())result<<name;
            return result;
        }
        QColor c;
        if(op=="color:name")c=QColor::fromString(arg(0));
        else if(op!="color:invalid"){
            bool choose=op=="color:choose",shade=op=="color:lighter" || op=="color:darker";
            int first=choose?2:shade?1:0;
            if(args.size()!=first+4)return fail("Expected four color components");
            bool rgb=op=="color:rgb" || op=="color:rgbF" || shade || choose;
            bool hsv=op=="color:hsv" || op=="color:hsvF";
            bool hsl=op=="color:hsl" || op=="color:hslF";
            if(!rgb && !hsv && !hsl)return fail("Unknown color operation");
            bool normalized=choose || shade || op.endsWith('F');
            double v[4];
            bool valid=true;
            for(int i=0;i<4;++i){
                bool ok=false;
                double x=args.at(first+i).toDouble(&ok);
                if(!ok || !std::isfinite(x))return fail("Expected finite color components");
                bool hue=i==0 && !rgb;
                double limit=normalized?1.0:hue?359.0:255.0;
                if((x<0 && !(hue && x==-1)) || x>limit)valid=false;
                v[i]=x;
            }
            if(valid){
                if(normalized){
                    float a=float(v[0]),b=float(v[1]),d=float(v[2]),alpha=float(v[3]);
                    c=rgb?QColor::fromRgbF(a,b,d,alpha):hsv?QColor::fromHsvF(a,b,d,alpha):QColor::fromHslF(a,b,d,alpha);
                }else{
                    int a=int(v[0]),b=int(v[1]),d=int(v[2]),alpha=int(v[3]);
                    c=rgb?QColor::fromRgb(a,b,d,alpha):hsv?QColor::fromHsv(a,b,d,alpha):QColor::fromHsl(a,b,d,alpha);
                }
            }
            if(shade)c=op=="color:lighter"?c.lighter(args.at(0).toInt()):c.darker(args.at(0).toInt());
            if(choose){
                int flags=args.at(1).toInt();
                if(flags&~7)return fail("Unsupported QColorDialog option");
                // A synchronous getColor has no external accept button.
                // Keep the confirmation buttons even if NoButtons was passed.
                auto options=QColorDialog::ColorDialogOptions::fromInt(flags & ~int(QColorDialog::NoButtons));
                c=QColorDialog::getColor(c,parent,arg(0),options);
            }
        }
        auto result=ScriptResult::array();
        result<<int(c.spec())<<c.red()<<c.green()<<c.blue()<<c.alpha();
        result<<double(c.redF())<<double(c.greenF())<<double(c.blueF())<<double(c.alphaF());
        result<<c.hsvHue()<<c.hsvSaturation()<<c.value();
        result<<double(c.hsvHueF())<<double(c.hsvSaturationF())<<double(c.valueF());
        result<<c.hslHue()<<c.hslSaturation()<<c.lightness();
        result<<double(c.hslHueF())<<double(c.hslSaturationF())<<double(c.lightnessF());
        return result;
    }
