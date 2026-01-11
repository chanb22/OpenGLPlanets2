#ifndef GL_WINDOW_H
#define GL_WINDOW_H

#include <GL/glew.h>

#include "geometry.h"

class OpenGLWindow
{
public:
    OpenGLWindow();

    void initGL();
    void render();
    bool handleEvent(SDL_Event e);
    void cleanup();
    void eulerCamera(float xoffset, float yoffset);
    void loadTexture(unsigned int& texture, const char* textureFilename);

private:
    SDL_Window* sdlWin;

    GLuint vao;
    GLuint shader;
    GLuint vertexBuffer;
    GLuint textureBuffer;
    GLuint normalBuffer;

    int transformLoc;
    int lightPosition2Loc;
    int projectionLoc;
    int viewLoc;
    int viewPositionLoc;
    int isSunLoc;
    int lightLoc;
    int light2Loc;
    int lightPositionLoc;

    unsigned int textureSun;
    unsigned int textureMercury;
    unsigned int textureVenus;
    unsigned int textureEarth;
    unsigned int textureMoon;
    unsigned int textureMars;
    unsigned int textureClouds;
};

#endif
