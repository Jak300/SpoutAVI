#include "spout_renderer.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

bool spout_renderer::Receive()
{
    if (!spout) return false;

    if (src_tex == 0) {
        int texture_id = 0;
        XPLMGenerateTextureNumbers(&texture_id, 1);
        src_tex = static_cast<GLuint>(texture_id);
        if (src_tex == 0) return false;
    }

    GLint hostFbo = 0;
    GLint viewport[4] = {0, 0, 0, 0};
    glGetIntegerv(0x8CA6 /* GL_FRAMEBUFFER_BINDING */, &hostFbo);
    glGetIntegerv(GL_VIEWPORT, viewport);

    const bool ok = spout->ReceiveTexture(
        src_tex, GL_TEXTURE_2D, flip_screen, static_cast<GLuint>(hostFbo));
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);

    if (spout->IsUpdated()) {
        src_W = spout->GetSenderWidth();
        src_H = spout->GetSenderHeight();
        if (src_W == 0 || src_H == 0) return false;

        XPLMBindTexture2d(static_cast<int>(src_tex), 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     static_cast<GLsizei>(src_W), static_cast<GLsizei>(src_H),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        return false;
    }

    return ok && src_W > 0 && src_H > 0;
}

void spout_renderer::Render()
{
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, dst_W, dst_H);
    glClearColor(0.5f, 0.0f, 0.5f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    if (src_tex == 0 || src_W == 0 || src_H == 0) return;

    const float scale = std::min(static_cast<float>(dst_W) / src_W,
                                 static_cast<float>(dst_H) / src_H);
    const float width = src_W * scale;
    const float height = src_H * scale;
    const float left = (dst_W - width) * 0.5f;
    const float bottom = (dst_H - height) * 0.5f;
    const float right = left + width;
    const float top = bottom + height;

    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, dst_W, 0, dst_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    XPLMSetGraphicsState(0, 1, 0, 0, 0, 0, 0);
    XPLMBindTexture2d(static_cast<int>(src_tex), 0);

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    glTexCoord2f(0, 0); glVertex2f(left, bottom);
    glTexCoord2f(1, 0); glVertex2f(right, bottom);
    glTexCoord2f(1, 1); glVertex2f(right, top);
    glTexCoord2f(0, 0); glVertex2f(left, bottom);
    glTexCoord2f(1, 1); glVertex2f(right, top);
    glTexCoord2f(0, 1); glVertex2f(left, top);
    glEnd();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
}

bool spout_renderer::Init(int deviceW, int deviceH, bool flip, std::string spout_name)
{
    if (deviceW <= 0 || deviceH <= 0) return false;

    dst_W = deviceW;
    dst_H = deviceH;
    flip_screen = flip;

    if (!spout) {
        spout = GetSpout();
    }

    if (!spout) return false;

    spout->SetReceiverName(spout_name.empty() ? nullptr : spout_name.c_str());
    return true;
}

void spout_renderer::Shutdown()
{
    if (spout) {
        spout->ReleaseReceiver();
        spout->Release();
        spout = nullptr;
    }

    if (src_tex != 0) {
        glDeleteTextures(1, &src_tex);
    }

    src_tex = 0;
    src_W = 0;
    src_H = 0;
    dst_W = 0;
    dst_H = 0;
}

bool spout_renderer::Receive_and_Render()
{
    if (!Receive()) return false;
    Render();
    return true;
}
