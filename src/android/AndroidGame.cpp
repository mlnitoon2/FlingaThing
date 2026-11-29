#include <jni.h>
#include "game/GameplayContext.h"
#include "game/OriginalAssets.h"
#include <vector>
#include <string>
static game::GameplayContext context;
extern "C" JNIEXPORT void JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_reset(JNIEnv*,jclass,jint seed){context.reset(static_cast<unsigned>(seed));}
extern "C" JNIEXPORT jboolean JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_fling(JNIEnv*,jclass,jfloat x,jfloat y){return context.fling({x,y});}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_frame(JNIEnv* env,jclass,jfloat dt){
    context.update(dt);auto& p=context.player();
    std::vector<float> values={p.position.x,p.position.y,float(context.shots()),float(context.score()),float(context.level()),float(context.gameOver()),float(p.flying)};
    for(auto& b:context.bubbles()) if(!b.collected){values.push_back(b.position.x);values.push_back(b.position.y);}
    auto a=env->NewFloatArray(values.size());
    if(a)env->SetFloatArrayRegion(a,0,values.size(),values.data());
    return a;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_cell(JNIEnv* env,jclass,jstring xml,jstring name){
    if(!xml||!name)return nullptr;
    const char* x=env->GetStringUTFChars(xml,nullptr);
    if(!x)return nullptr;
    const char* n=env->GetStringUTFChars(name,nullptr);
    if(!n){env->ReleaseStringUTFChars(xml,x);return nullptr;}
    std::vector<int> v;
    try { v=game::spriteCell(x,n); }catch(...){}
    env->ReleaseStringUTFChars(name,n);env->ReleaseStringUTFChars(xml,x);
    auto a=env->NewIntArray(v.size());
    if(a&&!v.empty())env->SetIntArrayRegion(a,0,v.size(),v.data());
    return a;
}
