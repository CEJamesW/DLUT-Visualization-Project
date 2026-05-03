#include "GLLoader.h"

#include <string>

PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;
PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
PFNGLBUFFERDATAPROC glBufferData = nullptr;
PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
PFNGLCREATEPROGRAMPROC glCreateProgram = nullptr;
PFNGLCREATESHADERPROC glCreateShader = nullptr;
PFNGLSHADERSOURCEPROC glShaderSource = nullptr;
PFNGLCOMPILESHADERPROC glCompileShader = nullptr;
PFNGLGETSHADERIVPROC glGetShaderiv = nullptr;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = nullptr;
PFNGLDELETESHADERPROC glDeleteShader = nullptr;
PFNGLATTACHSHADERPROC glAttachShader = nullptr;
PFNGLLINKPROGRAMPROC glLinkProgram = nullptr;
PFNGLGETPROGRAMIVPROC glGetProgramiv = nullptr;
PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = nullptr;
PFNGLDELETEPROGRAMPROC glDeleteProgram = nullptr;
PFNGLUSEPROGRAMPROC glUseProgram = nullptr;
PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation = nullptr;
PFNGLUNIFORM1IPROC glUniform1i = nullptr;
PFNGLUNIFORM3FVPROC glUniform3fv = nullptr;
PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv = nullptr;
PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = nullptr;
PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = nullptr;
PFNGLVERTEXATTRIBIPOINTERPROC glVertexAttribIPointer = nullptr;
PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = nullptr;
PFNGLBINDVERTEXARRAYPROC glBindVertexArray = nullptr;
PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = nullptr;
PFNGLGENERATEMIPMAPPROC glGenerateMipmap = nullptr;

namespace {

template <typename T>
bool loadProc(T& proc, const char* name) {
    proc = reinterpret_cast<T>(getOpenGLProcAddress(name));
    return proc != nullptr;
}

} // namespace

void* getOpenGLProcAddress(const char* name) {
    void* proc = reinterpret_cast<void*>(wglGetProcAddress(name));
    if (proc != nullptr && proc != reinterpret_cast<void*>(0x1) &&
        proc != reinterpret_cast<void*>(0x2) &&
        proc != reinterpret_cast<void*>(0x3) &&
        proc != reinterpret_cast<void*>(-1)) {
        return proc;
    }

    static HMODULE opengl = LoadLibraryA("opengl32.dll");
    return opengl != nullptr ? reinterpret_cast<void*>(GetProcAddress(opengl, name)) : nullptr;
}

bool loadOpenGLFunctions() {
    bool ok = true;
    ok = loadProc(glActiveTexture, "glActiveTexture") && ok;
    ok = loadProc(glGenBuffers, "glGenBuffers") && ok;
    ok = loadProc(glBindBuffer, "glBindBuffer") && ok;
    ok = loadProc(glBufferData, "glBufferData") && ok;
    ok = loadProc(glDeleteBuffers, "glDeleteBuffers") && ok;
    ok = loadProc(glCreateProgram, "glCreateProgram") && ok;
    ok = loadProc(glCreateShader, "glCreateShader") && ok;
    ok = loadProc(glShaderSource, "glShaderSource") && ok;
    ok = loadProc(glCompileShader, "glCompileShader") && ok;
    ok = loadProc(glGetShaderiv, "glGetShaderiv") && ok;
    ok = loadProc(glGetShaderInfoLog, "glGetShaderInfoLog") && ok;
    ok = loadProc(glDeleteShader, "glDeleteShader") && ok;
    ok = loadProc(glAttachShader, "glAttachShader") && ok;
    ok = loadProc(glLinkProgram, "glLinkProgram") && ok;
    ok = loadProc(glGetProgramiv, "glGetProgramiv") && ok;
    ok = loadProc(glGetProgramInfoLog, "glGetProgramInfoLog") && ok;
    ok = loadProc(glDeleteProgram, "glDeleteProgram") && ok;
    ok = loadProc(glUseProgram, "glUseProgram") && ok;
    ok = loadProc(glGetUniformLocation, "glGetUniformLocation") && ok;
    ok = loadProc(glUniform1i, "glUniform1i") && ok;
    ok = loadProc(glUniform3fv, "glUniform3fv") && ok;
    ok = loadProc(glUniformMatrix4fv, "glUniformMatrix4fv") && ok;
    ok = loadProc(glEnableVertexAttribArray, "glEnableVertexAttribArray") && ok;
    ok = loadProc(glVertexAttribPointer, "glVertexAttribPointer") && ok;
    ok = loadProc(glVertexAttribIPointer, "glVertexAttribIPointer") && ok;
    ok = loadProc(glGenVertexArrays, "glGenVertexArrays") && ok;
    ok = loadProc(glBindVertexArray, "glBindVertexArray") && ok;
    ok = loadProc(glDeleteVertexArrays, "glDeleteVertexArrays") && ok;
    ok = loadProc(glGenerateMipmap, "glGenerateMipmap") && ok;
    return ok;
}
