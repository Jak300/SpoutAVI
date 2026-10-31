#pragma once
#include <algorithm>
#include <vector>
#include <cstring>
#include <cstdint>
#include <cmath>

#include <GL/gl.h>
#include "SpoutLibrary/SpoutLibrary.h"

#include "XPLMDisplay.h"
#include "XPLMGraphics.h"

#ifndef SPOUT_RX_FLIP_VERTICAL
#define SPOUT_RX_FLIP_VERTICAL 1
#endif

struct Tap  {
    int i0, i1;
    float w;
};

class spout_renderer    {
private:
    bool Receive();
    bool Resize();
    void Render();
    void PrecomputeResize(int outW, int outH);

    SPOUTHANDLE spout = nullptr;
    
    //textures:
    std::vector<uint8_t> src;
    unsigned src_W = 0, src_H = 0;

    std::vector<uint8_t> dst;
    int dst_W = 0, dst_H = 0;

    std::vector<Tap> xpos;
    std::vector<Tap> ypos;
    unsigned resize_src_W = 0, resize_src_H = 0;
    int resize_out_W = 0, resize_out_H = 0;

    GLuint tex = 0;
    int tex_W = 0, tex_H = 0;

    bool req_upload = false;
    bool newFrame = false;
    bool flip_screen = false;
    
public:
    bool Init(int deviceW, int deviceH, bool flip, std::string spout_name);
    void Shutdown();
    bool Receive_and_Render();
};