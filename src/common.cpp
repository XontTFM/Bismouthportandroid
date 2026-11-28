#include "common.hpp"
#include "Geode/cocos/CCDirector.h"
#include "renderer/Buffer.hpp"

using namespace geode::prelude;

std::chrono::steady_clock::time_point modStartTime;

$on_mod(Loaded) {
    modStartTime = std::chrono::high_resolution_clock::now();
}

std::string byteSizeToString(usize size) {
    std::string unit = "B";
    double dsize = size;
    if (dsize > 1024.0) { dsize /= 1024.0; unit = "KiB"; }
    if (dsize > 1024.0) { dsize /= 1024.0; unit = "MiB"; }
    if (dsize > 1024.0) { dsize /= 1024.0; unit = "GiB"; }
    return fmt::format("{:.3f}{}", dsize, unit);
}

bool isOpenGLAtLeastVersion(u32 major, u32 minor) {
#if defined(GEODE_IS_ANDROID)
    const char* str = (const char*)glGetString(GL_VERSION);
    if (!str) return true;
    std::string version = str;
    if (version.starts_with("OpenGL ES ")) {
        auto sub = version.substr(10);
        auto rawVersion = sub.substr(0, sub.find_first_of(' '));
        auto ver = VersionInfo::parse(rawVersion + ".0");
        if (ver) {
            return VersionInfo(3, 1, 0) <= ver.unwrap();
        }
        return true;
    }
    return true;
#else
    std::string version = (const char*)glGetString(GL_VERSION);
    if (version.starts_with("OpenGL ES"))
        return false;

    auto rawVersion = version.substr(0, version.find_first_of(' '));

    usize periodCount = 0;
    for (auto ch : rawVersion)
        if (ch == '.') periodCount++;

    if (periodCount < 2)
        rawVersion += ".0";

    auto ver = VersionInfo::parse(rawVersion);
    if (!ver)
        return false;

    return VersionInfo(major, minor, 0) <= ver.unwrap();
#endif
}

using ProcGlObjectLabel = void(*)(GLenum, GLuint, GLsizei, const char*);

ProcGlObjectLabel glObjectLabelProc = nullptr;

void glObjectLabel(GLenum id, GLuint name, GLsizei length, const char* label) {
    #if defined(GEODE_IS_WINDOWS)
    if (!glObjectLabelProc)
        glObjectLabelProc = (ProcGlObjectLabel)wglGetProcAddress("glObjectLabel");
    if (glObjectLabelProc)
        glObjectLabelProc(id, name, length, label);
    #elif defined(GEODE_IS_ANDROID)
    if (!glObjectLabelProc)
        glObjectLabelProc = (ProcGlObjectLabel)eglGetProcAddress("glObjectLabelKHR");
    if (glObjectLabelProc)
        glObjectLabelProc(id, name, length, label);
    #endif
}

static float fullscreenQuad[] = {
    -1.0, -1.0,
    -1.0,  1.0,
     1.0,  1.0,
    -1.0, -1.0,
     1.0,  1.0,
     1.0, -1.0
};

u32 fullscreenQuadVAO = 0;
UPtr<Buffer> fullscreenQuadVBO = nullptr;

void drawFullscreenQuad() {
    if (!fullscreenQuadVAO) {
        if (!fullscreenQuadVBO)
            fullscreenQuadVBO = Buffer::createStaticDraw("Fullscreen quad buffer", fullscreenQuad, sizeof(fullscreenQuad));

        glGenVertexArrays(1, &fullscreenQuadVAO);
        glBindVertexArray(fullscreenQuadVAO);
        fullscreenQuadVBO->bindAs(GL_ARRAY_BUFFER);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, (void*)0);
        glEnableVertexAttribArray(0);
    }

    glBindVertexArray(fullscreenQuadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

#include <geode/modify/CCDirector.hpp>
class $modify(CommonCCDirector, CCDirector) {
    void purgeDirector() {
        if (fullscreenQuadVAO)
            glDeleteVertexArrays(1, &fullscreenQuadVAO);
        
        fullscreenQuadVAO = 0;
        fullscreenQuadVBO = nullptr;

        CCDirector::purgeDirector();
    }
};

std::optional<std::string> readResourceFile(const asp::fs::Path& path) {
    std::ifstream t((Mod::get()->getResourcesDir() / path).string());
    if (!t.is_open())
        return std::nullopt;

    t.seekg(0, std::ios::end);
    size_t size = t.tellg();
    std::string buffer(size, ' ');
    t.seekg(0);
    t.read(buffer.data(), size);
    t.close();

    return buffer;
}

#if defined(GEODE_IS_ANDROID)
extern "C" {
    __attribute__((visibility("default"))) void _ZN9PlayLayer23circleWaveWillBeRemovedEP12CCCircleWave(void*, void*) {}
    __attribute__((visibility("default"))) void _ZThn13992_N9PlayLayer23circleWaveWillBeRemovedEP12CCCircleWave(void*, void*) {}

    __attribute__((visibility("default"))) void _ZN9PlayLayer16currencyWillExitEP19CurrencyRewardLayer(void*, void*) {}
    __attribute__((visibility("default"))) void _ZThn14000_N9PlayLayer16currencyWillExitEP19CurrencyRewardLayer(void*, void*) {}

    __attribute__((visibility("default"))) void _ZN9PlayLayer12dialogClosedEP11DialogLayer(void*, void*) {}
    __attribute__((visibility("default"))) void _ZThn14008_N9PlayLayer12dialogClosedEP11DialogLayer(void*, void*) {}
}
#endif