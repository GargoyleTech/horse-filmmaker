struct GameEntityKey {
    int frame=0,skin=0,body=0,sequence=0,flags=0;
    bool visible=false;
    QVector<GameEntityPose> poses;
    GameSpriteState sprite;
    GamePortalState portal;bool hasPortal=false;
    QVector<float> flex;
    float target[3]={};bool gaze=false;
};
struct GameEntityTrack {
    int id=0;
    QString path,name;
    bool isSprite=false,brush=false,viewModel=false,player=false,localPlayer=false,localAttachment=false;
    bool isPortal=false; // Some key carries a portal state: write a DmeGamePortal child.
    unsigned int paintRgb=0;
    QVector<QByteArray> paintedMaterials;
    QByteArray weaponPaint,weaponMaterial;
    bool weaponOverride=false;
    QVector<GameEntityKey> keys;
    QStringList boneNames,flexNames;
    QVector<int> parents;
};

struct GameParticleKey {
    int frame=0;
    bool emitting=true;
    QVector<GameEntityPose> points;
    QVector<int> objects;
};
struct GameParticleTrack {
    QString name;
    int id=0,seed=0;
    QVector<GameParticleKey> keys;
};
struct GameTakeTracks {
    QVector<GameEntityTrack> entities;
    QVector<GameParticleTrack> particles;
    QVector<GameTempEvent> events;
    QVector<GameSoundEvent> sounds;
    QMap<int,int> entityIds,particleIds;
    bool empty()const{return entities.isEmpty() && particles.isEmpty() && events.isEmpty() && sounds.isEmpty();}
};
struct GameTakeCounts {
    int models=0,sprites=0,particles=0,events=0,sounds=0;
    int missingCamera=0,stationary=0;
    QString firstMissingCamera;
    int total()const{return models+sprites+particles+events+sounds;}
};
