#include <jni.h>
#include "game/GameplayContext.h"
#include "game/OriginalAssets.h"
#include <vector>
#include <string>
static game::GameplayContext context;
extern "C" JNIEXPORT void JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_reset(JNIEnv *, jclass, jint seed) {
    context.reset(static_cast<unsigned>(seed));
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_fling(JNIEnv *, jclass, jfloat x, jfloat y) {
    return context.fling({x, y});
}
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_frame(JNIEnv *env, jclass, jfloat dt) {
    context.update(dt);
    auto &p = context.player();
    std::vector<float> values = {p.position.x,           p.position.y,
                                 float(context.shots()), float(context.score()),
                                 float(context.level()), float(context.gameOver()),
                                 float(p.flying)};
    for (auto &b : context.bubbles())
        if (!b.collected) {
            values.push_back(b.position.x);
            values.push_back(b.position.y);
        }
    auto a = env->NewFloatArray(values.size());
    if (a)
        env->SetFloatArrayRegion(a, 0, values.size(), values.data());
    return a;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_cell(
    JNIEnv *env, jclass, jstring xml, jstring name) {
    if (!xml || !name)
        return nullptr;
    const char *x = env->GetStringUTFChars(xml, nullptr);
    if (!x)
        return nullptr;
    const char *n = env->GetStringUTFChars(name, nullptr);
    if (!n) {
        env->ReleaseStringUTFChars(xml, x);
        return nullptr;
    }
    std::vector<int> v;
    try {
        v = game::spriteCell(x, n);
    } catch (...) {
    }
    env->ReleaseStringUTFChars(name, n);
    env->ReleaseStringUTFChars(xml, x);
    auto a = env->NewIntArray(v.size());
    if (a && !v.empty())
        env->SetIntArrayRegion(a, 0, v.size(), v.data());
    return a;
}

#include "sys/res/BinarySpriteAnimation.h"
static std::vector<sys::res::BinarySpriteAnimation> playerAnimations;
extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_loadPlayerAnimations(JNIEnv *env, jclass,
                                                                      jbyteArray data) {
    if (!data)
        return false;
    try {
        std::vector<std::uint8_t> bytes(env->GetArrayLength(data));
        env->GetByteArrayRegion(data, 0, bytes.size(), reinterpret_cast<jbyte *>(bytes.data()));
        if (env->ExceptionCheck())
            return false;
        playerAnimations = sys::res::parseBinarySpriteAnimations(bytes);
        return true;
    } catch (...) {
        playerAnimations.clear();
        return false;
    }
}
extern "C" JNIEXPORT jintArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_playerFrame(JNIEnv *env, jclass, jfloat seconds) {
    if (playerAnimations.empty())
        return nullptr;
    const auto &f = playerAnimations.front().frameAt(seconds, true);
    jint r[] = {jint(f.left), jint(f.top), jint(f.right), jint(f.bottom)};
    auto a = env->NewIntArray(4);
    if (a)
        env->SetIntArrayRegion(a, 0, 4, r);
    return a;
}

#include "sys/res/ResourceAEAnim.h"
#include "sys/gfx/CompositionPose.h"
#include "sys/res/AnimationLoader.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <memory>
static std::unique_ptr<sys::res::ResourceAEAnim> titleAnimation;
extern "C" JNIEXPORT jobjectArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_loadTitle(JNIEnv *env, jclass, jbyteArray data) {
    if (!data)
        return nullptr;
    try {
        sys::res::Bytes b(env->GetArrayLength(data));
        env->GetByteArrayRegion(data, 0, b.size(), reinterpret_cast<jbyte *>(b.data()));
        if (env->ExceptionCheck())
            return nullptr;
        titleAnimation = std::make_unique<sys::res::ResourceAEAnim>(
            sys::res::ResourceAEAnim::parse(b, sys::res::AEFormat::Rev0));
        if (titleAnimation->comps.empty())
            return nullptr;
        auto cls = env->FindClass("java/lang/String");
        auto a = env->NewObjectArray(titleAnimation->images.size(), cls, nullptr);
        if (!a)
            return nullptr;
        for (size_t i = 0; i < titleAnimation->images.size(); ++i) {
            auto s = env->NewStringUTF(titleAnimation->images[i].path.c_str());
            if (!s)
                return nullptr;
            env->SetObjectArrayElement(a, i, s);
            env->DeleteLocalRef(s);
        }
        return a;
    } catch (...) {
        titleAnimation.reset();
        return nullptr;
    }
}
extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_titleFrame(JNIEnv *env, jclass, jfloat seconds) {
    if (!titleAnimation || titleAnimation->comps.empty())
        return nullptr;
    try {
        const auto &comp = titleAnimation->comps.front();
        auto d = comp.duration();
        float t = d > 0 ? std::fmod(std::max(0.f, seconds), d) : 0.f;
        sys::gfx::CompositionPose pose(comp, t);
        const auto &layers = pose.layers();
        std::vector<size_t> order(layers.size());
        std::iota(order.begin(), order.end(), 0);
        std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) {
            return layers[a].pose.order > layers[b].pose.order;
        });
        std::vector<float> v;
        for (auto i : order) {
            const auto &l = layers[i];
            const auto &p = l.pose;
            const auto &m = l.transform;
            if (!l.valid || p.type != 1 || p.imageIndex < 0 ||
                size_t(p.imageIndex) >= titleAnimation->images.size() || l.opacity <= 0)
                continue;
            if (!comp.layers[i].frames.empty() && t < comp.layers[i].frames.front().time)
                continue;
            v.insert(v.end(), {float(p.imageIndex), m.a, m.b, m.c, m.d, m.tx, m.ty, l.opacity,
                               p.cropX, p.cropY, p.cropW, p.cropH});
        }
        auto a = env->NewFloatArray(v.size());
        if (a && !v.empty())
            env->SetFloatArrayRegion(a, 0, v.size(), v.data());
        return a;
    } catch (...) {
        return nullptr;
    }
}
