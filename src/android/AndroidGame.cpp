#include <jni.h>
#include "game/GameplayContext.h"
#include <algorithm>
#include "game/OriginalAssets.h"
#include <vector>
#include <string>
static game::GameplayContext context;
static int creditedFruit = 0;

extern "C" JNIEXPORT void JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_reset(JNIEnv*, jclass, jint seed) {
    context.reset(static_cast<unsigned>(seed));
    creditedFruit = 0;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_fling(JNIEnv*, jclass, jfloat x, jfloat y) {
    return context.fling({x, y});
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_frame(JNIEnv* env, jclass, jfloat dt) {
    context.update(dt);
    auto& p = context.player();
    std::vector<float> values = {p.position.x,
                                 p.position.y,
                                 float(context.shots()),
                                 float(context.score()),
                                 float(context.level()),
                                 float(context.gameOver()),
                                 float(p.flying),
                                 context.cameraOffset(),
                                 context.scrollProgress(),
                                 float(p.climbing),
                                 float(context.platformAvailable()),
                                 context.platform().x,
                                 context.platform().y};
    for (auto& b : context.bubbles())
        if (!b.collected) {
            values.push_back(b.position.x);
            values.push_back(b.position.y);
            values.push_back(b.fruit ? 1.f : 0.f);
            values.push_back(b.scale);
        }
    auto a = env->NewFloatArray(values.size());
    if (a)
        env->SetFloatArrayRegion(a, 0, values.size(), values.data());
    return a;
}

extern "C" JNIEXPORT jintArray JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_cell(
    JNIEnv* env, jclass, jstring xml, jstring name) {
    if (!xml || !name)
        return nullptr;
    const char* x = env->GetStringUTFChars(xml, nullptr);
    if (!x)
        return nullptr;
    const char* n = env->GetStringUTFChars(name, nullptr);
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
Java_com_bigbluebubble_flingathing_FlingActivity_loadPlayerAnimations(JNIEnv* env, jclass,
                                                                      jbyteArray data) {
    if (!data)
        return false;
    try {
        std::vector<std::uint8_t> bytes(env->GetArrayLength(data));
        env->GetByteArrayRegion(data, 0, bytes.size(), reinterpret_cast<jbyte*>(bytes.data()));
        if (env->ExceptionCheck())
            return false;
        playerAnimations = sys::res::parseBinarySpriteAnimations(bytes);
        return true;
    } catch (...) {
        playerAnimations.clear();
        return false;
    }
}

extern "C" JNIEXPORT jintArray JNICALL Java_com_bigbluebubble_flingathing_FlingActivity_playerFrame(
    JNIEnv* env, jclass, jfloat seconds, jint group) {
    if (playerAnimations.empty())
        return nullptr;
    const auto& animation =
        playerAnimations[std::clamp(group, 0, int(playerAnimations.size() - 1))];
    const auto& f = animation.frameAt(seconds, animation.flag != 0);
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
Java_com_bigbluebubble_flingathing_FlingActivity_loadTitle(JNIEnv* env, jclass, jbyteArray data) {
    if (!data)
        return nullptr;
    try {
        sys::res::Bytes b(env->GetArrayLength(data));
        env->GetByteArrayRegion(data, 0, b.size(), reinterpret_cast<jbyte*>(b.data()));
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
Java_com_bigbluebubble_flingathing_FlingActivity_titleFrame(JNIEnv* env, jclass, jfloat seconds) {
    if (!titleAnimation || titleAnimation->comps.empty())
        return nullptr;
    try {
        const auto& comp = titleAnimation->comps.front();
        auto d = comp.duration();
        float t = d > 0 ? std::fmod(std::max(0.f, seconds), d) : 0.f;
        sys::gfx::CompositionPose pose(comp, t);
        const auto& layers = pose.layers();
        std::vector<size_t> order(layers.size());
        std::iota(order.begin(), order.end(), 0);
        std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) {
            return layers[a].pose.order > layers[b].pose.order;
        });
        std::vector<float> v;
        for (auto i : order) {
            const auto& l = layers[i];
            const auto& p = l.pose;
            const auto& m = l.transform;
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

#include "game/OriginalMenu.h"
#include <android/log.h>
static std::unique_ptr<game::OriginalMenu> originalMenu;

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_openOriginalMenu(JNIEnv* env, jclass,
                                                                  jstring root) {
    if (!root)
        return false;
    const char* path = env->GetStringUTFChars(root, nullptr);
    if (!path)
        return false;
    std::string p(path);
    env->ReleaseStringUTFChars(root, path);
    try {
        originalMenu.reset();
        originalMenu = std::make_unique<game::OriginalMenu>(p);
        return true;
    } catch (const std::exception& e) {
        __android_log_print(ANDROID_LOG_ERROR, "FlingMenu", "%s", e.what());
        originalMenu.reset();
        return false;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_renderOriginalMenu(JNIEnv* env, jclass, jfloat dt,
                                                                    jintArray pixels, jint width,
                                                                    jint height) {
    if (!originalMenu || !pixels || width < 320 || height < 480 || width > 2048 || height > 2048 ||
        env->GetArrayLength(pixels) != width * height)
        return false;
    try {
        originalMenu->resize(width, height);
        originalMenu->tick(dt);
        const auto& image = originalMenu->render();
        std::vector<jint> out;
        out.reserve(image.pixels.size());
        for (auto c : image.pixels)
            out.push_back(jint(0xff000000u | (unsigned(c.r) << 16) | (unsigned(c.g) << 8) | c.b));
        env->SetIntArrayRegion(pixels, 0, out.size(), out.data());
        return !env->ExceptionCheck();
    } catch (const std::exception& e) {
        __android_log_print(ANDROID_LOG_ERROR, "FlingMenu", "%s", e.what());
        return false;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_originalMenuTouch(JNIEnv*, jclass, jint action,
                                                                   jfloat x, jfloat y) {
    try {
        if (originalMenu)
            originalMenu->touch(action, x, y);
    } catch (const std::exception& e) {
        __android_log_print(ANDROID_LOG_ERROR, "FlingMenu", "%s", e.what());
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_takeOriginalStart(JNIEnv*, jclass) {
    return originalMenu && originalMenu->takeStart();
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_originalMusicOn(JNIEnv*, jclass) {
    return originalMenu && originalMenu->musicOn();
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_takeOriginalMusic(JNIEnv* env, jclass) {
    auto s = originalMenu ? originalMenu->takeMusic() : std::string{};
    return env->NewStringUTF(s.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_takeOriginalSound(JNIEnv* env, jclass) {
    auto s = originalMenu ? originalMenu->takeSound() : std::string{};
    return env->NewStringUTF(s.c_str());
}

extern "C" JNIEXPORT void JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_originalTitle(JNIEnv*, jclass) {
    try {
        if (originalMenu)
            originalMenu->title();
    } catch (const std::exception& e) {
        __android_log_print(ANDROID_LOG_ERROR, "FlingMenu", "%s", e.what());
    }
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_originalSelection(JNIEnv* env, jclass) {
    jint values[] = {1, 0, 0};
    if (originalMenu) {
        values[0] = originalMenu->character();
        values[1] = originalMenu->world();
        values[2] = originalMenu->extraShots();
    }
    auto out = env->NewIntArray(3);
    if (out)
        env->SetIntArrayRegion(out, 0, 3, values);
    return out;
}

extern "C" JNIEXPORT void JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_resetWithUpgrades(JNIEnv*, jclass, jint seed,
                                                                   jint extra) {
    context.reset(static_cast<unsigned>(seed), extra);
    creditedFruit = 0;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_takeFeed(JNIEnv*, jclass) {
    return originalMenu && originalMenu->takeFeed() ? originalMenu->feedCharacter() : -1;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_feedingStats(JNIEnv* env, jclass) {
    jint data[3] = {0, 0, 0};
    if (originalMenu) {
        auto& p = originalMenu->progress();
        data[0] = p.fruit;
        data[1] = p.stars;
        data[2] = p.hunger[originalMenu->feedCharacter()];
    }
    auto out = env->NewIntArray(3);
    if (out)
        env->SetIntArrayRegion(out, 0, 3, data);
    return out;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_feedFruit(JNIEnv*, jclass) {
    return originalMenu && originalMenu->feed();
}

extern "C" JNIEXPORT void JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_creditFruit(JNIEnv*, jclass) {
    if (!originalMenu)
        return;
    int count = context.fruitCollected() - creditedFruit;
    if (count > 0)
        try {
            originalMenu->creditFruit(count);
            creditedFruit += count;
        } catch (const std::exception& e) {
            __android_log_print(ANDROID_LOG_ERROR, "FlingProgress", "%s", e.what());
        }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_loadWorld(JNIEnv* env, jclass, jbyteArray data) {
    if (!data)
        return nullptr;
    try {
        std::vector<std::uint8_t> bytes(env->GetArrayLength(data));
        env->GetByteArrayRegion(data, 0, bytes.size(), reinterpret_cast<jbyte*>(bytes.data()));
        if (env->ExceptionCheck())
            return nullptr;
        auto level = game::LevelData::parse(bytes);
        if (level.patterns.empty())
            return nullptr;
        auto strings = env->FindClass("java/lang/String");
        auto out = env->NewObjectArray(4, strings, nullptr);
        if (!out)
            return nullptr;
        std::string paths[] = {level.music, level.background, level.seams, level.stars};
        for (int i = 0; i < 4; ++i) {
            auto s = env->NewStringUTF(paths[i].c_str());
            if (!s)
                return nullptr;
            env->SetObjectArrayElement(out, i, s);
            env->DeleteLocalRef(s);
        }
        context.setLevelData(std::move(level));
        return out;
    } catch (const std::exception& e) {
        __android_log_print(ANDROID_LOG_ERROR, "FlingLevel", "%s", e.what());
        return nullptr;
    }
}

#include "sys/LoaderImage.h"

extern "C" JNIEXPORT jintArray JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_decodePvr(JNIEnv* env, jclass, jbyteArray data) {
    if (!data)
        return nullptr;
    try {
        std::vector<std::uint8_t> bytes(env->GetArrayLength(data));
        env->GetByteArrayRegion(data, 0, bytes.size(), reinterpret_cast<jbyte*>(bytes.data()));
        sys::LoaderPVR loader;
        if (env->ExceptionCheck() || !loader.useHeader(bytes, false, false))
            return nullptr;
        auto image = loader.takeImage();
        if (image.width <= 0 || image.height <= 0 || image.pixels.size() > 4194304)
            return nullptr;
        std::vector<jint> pixels;
        pixels.reserve(image.pixels.size() + 2);
        pixels.push_back(image.width);
        pixels.push_back(image.height);
        for (auto c : image.pixels)
            pixels.push_back(
                jint((unsigned(c.a) << 24) | (unsigned(c.r) << 16) | (unsigned(c.g) << 8) | c.b));
        auto out = env->NewIntArray(pixels.size());
        if (out)
            env->SetIntArrayRegion(out, 0, pixels.size(), pixels.data());
        return out;
    } catch (...) {
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_bigbluebubble_flingathing_FlingActivity_originalSoundOn(JNIEnv*, jclass) {
    return !originalMenu || originalMenu->soundOn();
}
