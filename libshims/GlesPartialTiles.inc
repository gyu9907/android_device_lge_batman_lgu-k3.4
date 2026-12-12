/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Preserve an in-progress repair pass across framebuffer switches.
 */
extern "C" void batmanPartialBeforeBind(GLenum, GLuint);
extern "C" void batmanPartialAfterBind();
extern "C" void batmanPartialBeforeDelete(GLsizei);
namespace {
void* partialGlEntry(const char* name) {
    static void* vendor = dlopen("libGLESv2_adreno200.so", RTLD_NOW | RTLD_LOCAL);
    void* entry = vendor ? dlsym(vendor, name) : nullptr;
    LOG_ALWAYS_FATAL_IF(!entry, "Missing partial-update GL entry %s", name);
    return entry;
}
}
extern "C" GL_APICALL void GL_APIENTRY glBindFramebuffer(GLenum target, GLuint framebuffer) {
    static auto fn = reinterpret_cast<decltype(&glBindFramebuffer)>(partialGlEntry("glBindFramebuffer"));
    batmanPartialBeforeBind(target, framebuffer);
    fn(target, framebuffer);
    batmanPartialAfterBind();
}

extern "C" GL_APICALL void GL_APIENTRY glDeleteFramebuffers(GLsizei count, const GLuint* framebuffers) {
    static auto fn = reinterpret_cast<decltype(&glDeleteFramebuffers)>(partialGlEntry("glDeleteFramebuffers"));
    batmanPartialBeforeDelete(count);
    fn(count, framebuffers);
    batmanPartialAfterBind();
}

extern "C" void batmanPartialNoteWrite(GLbitfield mask);

extern "C" GL_APICALL void GL_APIENTRY glEnable(GLenum cap) {
    static auto fn = reinterpret_cast<decltype(&glEnable)>(partialGlEntry("glEnable"));
    if (cap == GL_DEPTH_TEST) batmanPartialNoteWrite(GL_DEPTH_BUFFER_BIT);
    if (cap == GL_STENCIL_TEST) batmanPartialNoteWrite(GL_STENCIL_BUFFER_BIT);
    fn(cap);
}

extern "C" GL_APICALL void GL_APIENTRY glClear(GLbitfield mask) {
    static auto fn = reinterpret_cast<decltype(&glClear)>(partialGlEntry("glClear"));
    batmanPartialNoteWrite(mask);
    fn(mask);
}
