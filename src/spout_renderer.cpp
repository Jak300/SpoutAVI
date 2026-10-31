#include "spout_renderer.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

bool spout_renderer::Receive()  //returns whether new frame is available...
{
    if (!spout) return false;

    GLint hostFbo = 0;
    glGetIntegerv(0x8CA6 /* GL_FRAMEBUFFER_BINDING */, &hostFbo);
    GLint vp[4] = { 0, 0, 0, 0 };
    glGetIntegerv(GL_VIEWPORT, vp);

    const bool ok = spout->ReceiveImage(src.empty() ? nullptr : src.data(),
                                        GL_RGBA,
                                        flip_screen,
                                        (GLuint)hostFbo);

    glViewport(vp[0], vp[1], vp[2], vp[3]);

    if (spout->IsUpdated()) {
        src_W = spout->GetSenderWidth();
        src_H = spout->GetSenderHeight();

        if (src_W == 0 || src_H == 0) {
            src.clear();
            return false;
        }

        src.assign((size_t)src_W * src_H * 4, 0);
        return false;
    }

    return ok && src_W > 0 && src_H > 0 && !src.empty();
}

bool spout_renderer::Resize()
{
    if(src_W == 0 || src_H == 0 || dst_W <= 0 || dst_H <= 0 || src.empty()) return false;

    const float scale   = std::min((float)dst_W / src_W, (float)dst_H / src_H);
    const int out_W     = std::max(1, (int)std::lround(src_W * scale));
    const int out_H     = std::max(1, (int)std::lround(src_H * scale));
    const int off_X = (dst_W - out_W) / 2;
    const int off_Y = (dst_H - out_H) / 2;

    if (resize_src_W != src_W || resize_src_H != src_H ||
        resize_out_W != out_W || resize_out_H != out_H) {
        PrecomputeResize(out_W, out_H);
        resize_src_W = src_W;
        resize_src_H = src_H;
        resize_out_W = out_W;
        resize_out_H = out_H;
    }

    for (int y = 0; y < out_H; ++y) {
        const int y0 = ypos[y].i0;
        const int y1 = ypos[y].i1;
        const float wy = (float)ypos[y].w;

        for (int x = 0; x < out_W; ++x) {
            const int x0 = xpos[x].i0;
            const int x1 = xpos[x].i1;
            const float wx = (float)xpos[x].w;
            const size_t dst_index = ((size_t)(off_Y + y) * dst_W + off_X + x) * 4;

            for (int channel = 0; channel < 4; ++channel) {
                const float top = src[((size_t)y0 * src_W + x0) * 4 + channel] * (1.0f - wx) +
                                  src[((size_t)y0 * src_W + x1) * 4 + channel] * wx;
                const float bottom = src[((size_t)y1 * src_W + x0) * 4 + channel] * (1.0f - wx) +
                                     src[((size_t)y1 * src_W + x1) * 4 + channel] * wx;
                dst[dst_index + channel] = (unsigned char)std::lround(top * (1.0f - wy) + bottom * wy);
            }
        }
    }

    req_upload = true;
    return true;
}

void spout_renderer::Render()
{
    if (dst.empty())    {
        glEnable(GL_SCISSOR_TEST);
        glScissor(0, 0, dst_W, dst_H);
        glClearColor(0.5f, 0.0f, 0.5f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);
        return;
    }

    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);    
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, dst_W, 0, dst_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    if (tex == 0) {
        int id = 0;
        XPLMGenerateTextureNumbers(&id, 1);
        tex = (GLuint)id;
    }
    
    XPLMSetGraphicsState(0, 1, 0, 0, 0, 0, 0);
    XPLMBindTexture2d((int)tex, 0);

    if(req_upload)  {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if(dst_W != tex_W || dst_H != tex_H)    {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, dst_W, dst_H, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, dst.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            tex_W = dst_W;
            tex_H = dst_H;
        }
        else    {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, dst_W, dst_H, GL_RGBA, GL_UNSIGNED_BYTE, dst.data());
        }

        req_upload = false;
    }

    const float w = (float)dst_W, h = (float)dst_H;

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);

    glTexCoord2f(0, 0); glVertex2f(0, 0);
    glTexCoord2f(1, 0); glVertex2f(w, 0);
    glTexCoord2f(1, 1); glVertex2f(w, h);

    glTexCoord2f(0, 0); glVertex2f(0, 0);
    glTexCoord2f(1, 1); glVertex2f(w, h);
    glTexCoord2f(0, 1); glVertex2f(0, h);

    glEnd();
    
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
}

void spout_renderer::PrecomputeResize(int outW, int outH)
{
    xpos.resize(outW);
    ypos.resize(outH);

    for (int x = 0; x < outW; ++x)  {
        float fx = (x + 0.5f) * src_W / outW - 0.5f;
        fx = std::max(0.0f, std::min(fx, (float)src_W - 1));
        int i0 = (int)fx;
        int i1 = std::min((int)fx + 1, (int)src_W - 1);
        xpos[x] = {i0, i1, fx - i0};
    }
    
    for (int y = 0; y < outH; ++y)  {
        float fy = (y + 0.5f) * src_H / outH - 0.5f;
        fy = std::max(0.0f, std::min(fy, (float)src_H - 1));
        int i0 = (int)fy;
        int i1 = std::min((int)fy + 1, (int)src_H - 1);
        ypos[y] = {i0, i1, fy - i0};
    }
}

bool spout_renderer::Init(int deviceW, int deviceH, bool flip, std::string spout_name)
{
    dst_W = deviceW;
    dst_H = deviceH;
    dst.resize(dst_W * dst_H * 4);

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

    src.clear();
    src_W = 0;
    src_H = 0;
    dst.clear();
    dst_W = 0;
    dst_H = 0;
    xpos.clear();
    ypos.clear();
    resize_src_W = 0;
    resize_src_H = 0;
    resize_out_W = 0;
    resize_out_H = 0;
    req_upload = false;
    newFrame = false;
}

bool spout_renderer::Receive_and_Render()
{
    if(!Receive())  return false;
    if(!Resize())   return false;
    Render();
    return true;
};
