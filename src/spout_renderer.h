#pragma once
#include <algorithm>
#include <string>

#include <GL/gl.h>
#include "SpoutLibrary/SpoutLibrary.h"

#include "XPLMDisplay.h"
#include "XPLMGraphics.h"

class spout_renderer {
private:
    bool Receive();
    void Render();

    SPOUTHANDLE spout = nullptr;

    GLuint src_tex = 0;
    unsigned src_W = 0, src_H = 0;
    int dst_W = 0, dst_H = 0;
    bool flip_screen = false;

public:
    bool Init(int deviceW, int deviceH, bool flip, std::string spout_name);
    void Shutdown();
    bool Receive_and_Render();
};