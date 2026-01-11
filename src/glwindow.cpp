#include <iostream>
#include <stdio.h>

#include "SDL.h"
#include <GL/glew.h>

#include "glwindow.h"
#include "geometry.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;

float rotationDegreesMercury = 0.0f;
float rotationDegreesVenus = 0.0f;
float rotationDegreesEarth = 0.0f;
float rotationDegreesMoon = 0.0f;
float rotationDegreesMars = 0.0f;
float rotationDegreesIncrementAmountMercury = 1.6f;
float rotationDegreesIncrementAmountVenus = 1.2f;
float rotationDegreesIncrementAmountEarth = 1.0f;
float rotationDegreesIncrementAmountMoon = 3.0f;
float rotationDegreesIncrementAmountMars = 0.8f;
bool isPaused = false;

// camera learning resource: learnopengl.com
// initial camera positioning
glm::vec3 cameraPos   = glm::vec3(0.0f, 0.0f,  3.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f,  0.0f);

float yaw   = -90.0f;	// yaw is initialized to -90.0 degrees since a yaw of 0.0 results in a direction vector pointing to the right so we initially rotate a bit to the left.
float pitch =  0.0f;
float radius = 3.0f;

float deltaTime = 0.0f;	// time between current frame and last frame
float lastFrame = 0.0f;

glm::vec3 lightPosition(0.0f, 0.0f, 0.0f);

const char* glGetErrorString(GLenum error)
{
    switch(error)
    {
    case GL_NO_ERROR:
        return "GL_NO_ERROR";
    case GL_INVALID_ENUM:
        return "GL_INVALID_ENUM";
    case GL_INVALID_VALUE:
        return "GL_INVALID_VALUE";
    case GL_INVALID_OPERATION:
        return "GL_INVALID_OPERATION";
    case GL_INVALID_FRAMEBUFFER_OPERATION:
        return "GL_INVALID_FRAMEBUFFER_OPERATION";
    case GL_OUT_OF_MEMORY:
        return "GL_OUT_OF_MEMORY";
    default:
        return "UNRECOGNIZED";
    }
}

void glPrintError(const char* label="Unlabelled Error Checkpoint", bool alwaysPrint=false)
{
    GLenum error = glGetError();
    if(alwaysPrint || (error != GL_NO_ERROR))
    {
        printf("%s: OpenGL error flag is %s\n", label, glGetErrorString(error));
    }
}

GLuint loadShader(const char* shaderFilename, GLenum shaderType)
{
    FILE* shaderFile = fopen(shaderFilename, "r");
    if(!shaderFile)
    {
        return 0;
    }

    fseek(shaderFile, 0, SEEK_END);
    long shaderSize = ftell(shaderFile);
    fseek(shaderFile, 0, SEEK_SET);

    char* shaderText = new char[shaderSize+1];
    size_t readCount = fread(shaderText, 1, shaderSize, shaderFile);
    shaderText[readCount] = '\0';
    fclose(shaderFile);

    GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, (const char**)&shaderText, NULL);
    glCompileShader(shader);

    delete[] shaderText;

    return shader;
}

GLuint loadShaderProgram(const char* vertShaderFilename,
                       const char* fragShaderFilename)
{
    GLuint vertShader = loadShader(vertShaderFilename, GL_VERTEX_SHADER);
    GLuint fragShader = loadShader(fragShaderFilename, GL_FRAGMENT_SHADER);

    GLuint program = glCreateProgram();
    glAttachShader(program, vertShader);
    glAttachShader(program, fragShader);
    glLinkProgram(program);
    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    GLint linkStatus;
    glGetProgramiv(program, GL_LINK_STATUS, &linkStatus);
    if(linkStatus != GL_TRUE)
    {
        GLsizei logLength = 0;
        GLchar message[1024];
        glGetProgramInfoLog(program, 1024, &logLength, message);
        cout << "Shader load error: " << message << endl;
        return 0;
    }

    return program;
}

OpenGLWindow::OpenGLWindow()
{
}

void OpenGLWindow::loadTexture(unsigned int& texture, const char* textureFilename)
{
    // acknowledgement for some of the stb_image loading code: learnopengl.com
    // acknowledgement for cloud textures: https://opengameart.org/content/clouds-with-transparency
    // acknowledgement for mercury, mars, venus textures: https://www.solarsystemscope.com/textures/

    // load and create a texture 
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture); // all upcoming GL_TEXTURE_2D operations now have effect on this texture object
    // set texture filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // load image, create texture and generate mipmaps
    int width, height, nrChannels;
    unsigned char *data = stbi_load(textureFilename, &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = (nrChannels == 3) ? GL_RGB : GL_RGBA;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture" << std::endl;
    }
    stbi_image_free(data);
}


void OpenGLWindow::initGL()
{
    // We need to first specify what type of OpenGL context we need before we can create the window
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    sdlWin = SDL_CreateWindow("OpenGL Prac 2",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              640, 640, SDL_WINDOW_OPENGL); // set window size to 640x640 - should fit on basically any contemporary display
    if(!sdlWin)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Error", "Unable to create window", 0);
    }
    SDL_GLContext glc = SDL_GL_CreateContext(sdlWin);
    SDL_GL_MakeCurrent(sdlWin, glc);
    SDL_GL_SetSwapInterval(1);

    glewExperimental = true;
    GLenum glewInitResult = glewInit();
    glGetError(); // Consume the error erroneously set by glewInit()
    if(glewInitResult != GLEW_OK)
    {
        const GLubyte* errorString = glewGetErrorString(glewInitResult);
        cout << "Unable to initialize glew: " << errorString;
    }

    int glMajorVersion;
    int glMinorVersion;
    glGetIntegerv(GL_MAJOR_VERSION, &glMajorVersion);
    glGetIntegerv(GL_MINOR_VERSION, &glMinorVersion);
    cout << "Loaded OpenGL " << glMajorVersion << "." << glMinorVersion << " with:" << endl;
    cout << "\tVendor: " << glGetString(GL_VENDOR) << endl;
    cout << "\tRenderer: " << glGetString(GL_RENDERER) << endl;
    cout << "\tVersion: " << glGetString(GL_VERSION) << endl;
    cout << "\tGLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << endl;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glClearColor(0.0f,0.0f,0.0f,1); // set background to black

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Note that this path is relative to your working directory
    // when running the program (IE if you run from within build
    // then you need to place these files in build as well)
    shader = loadShaderProgram("sphere.vert", "sphere.frag"); // sphere.vert handles transformations for spheres
    glUseProgram(shader);
    
    // get locations of uniforms in the vertex shader so we can update them
    transformLoc = glGetUniformLocation(shader, "transform");
    lightPosition2Loc = glGetUniformLocation(shader, "lightPosition2");
    projectionLoc = glGetUniformLocation(shader, "projection");
    viewLoc = glGetUniformLocation(shader, "view");
    viewPositionLoc = glGetUniformLocation(shader, "viewPosition");
    isSunLoc = glGetUniformLocation(shader, "isSun");
    lightLoc = glGetUniformLocation(shader, "lightColor");
    light2Loc = glGetUniformLocation(shader, "lightColor2");
    lightPositionLoc = glGetUniformLocation(shader, "lightPosition");

    glUniform3f(lightLoc, 1.5f, 1.5f, 0.5f); // default light color is yellowish
    glUniform3f(light2Loc, 0.4f, 0.4f, 1.5f); // default light2 color is blue
    glUniform3fv(lightPositionLoc, 1, glm::value_ptr(lightPosition)); // main light is fixed in middle position

    // use GeometryData to load sphere object from OBJ file
    GeometryData geometryData;
    geometryData.loadFromOBJFile("sphere.obj");

    // get locations so we can load this data
    int vertexLoc = glGetAttribLocation(shader, "position");
    int textureLoc = glGetAttribLocation(shader, "texture");
    int normalLoc = glGetAttribLocation(shader, "norm");

    // do vertices of model
    glGenBuffers(1, &vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, geometryData.vertexCount() * 3 * sizeof(float), geometryData.vertexData(), GL_STATIC_DRAW);
    glVertexAttribPointer(vertexLoc, 3, GL_FLOAT, false, 0, 0);
    glEnableVertexAttribArray(vertexLoc);

    // do normals of model (used for lighting)
    glGenBuffers(1, &normalBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, normalBuffer);
    glBufferData(GL_ARRAY_BUFFER, geometryData.vertexCount() * 3 * sizeof(float), geometryData.normalData(), GL_STATIC_DRAW);
    glVertexAttribPointer(normalLoc, 3, GL_FLOAT, false, 0, 0);
    glEnableVertexAttribArray(normalLoc);

    // do textures of model
    glGenBuffers(1, &textureBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, textureBuffer);
    glBufferData(GL_ARRAY_BUFFER, geometryData.vertexCount() * 2 * sizeof(float), geometryData.textureCoordData(), GL_STATIC_DRAW);
    glVertexAttribPointer(textureLoc, 2, GL_FLOAT, false, 0, 0);
    glEnableVertexAttribArray(textureLoc);

    // load the textures for each model from files on disk
    loadTexture(textureSun, "sun-diffuse0.jpg");
    loadTexture(textureMercury, "2k_mercury.jpg");
    loadTexture(textureVenus, "2k_venus_surface.jpg");
    loadTexture(textureEarth, "earth-diffuse.png");
    loadTexture(textureMoon, "moon-diffuse.png");
    loadTexture(textureMars, "2k_mars.jpg");
    loadTexture(textureClouds, "FX_CloudAlpha05.png");

    // calculate initial camera positioning to avoid a sudden jump when first moving the camera
    cameraPos.x = radius * cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraPos.y = radius * sin(glm::radians(pitch));
    cameraPos.z = radius * sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    glPrintError("Setup complete", true);
}

void OpenGLWindow::render()
{
    float currentFrame = static_cast<float>(SDL_GetTicks()) / 1000.0f;
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // reset rotationDegrees to the increment amount (so that it smoothly starts on next time step) once it loops around
    if (rotationDegreesMercury >= 360.0f) { rotationDegreesMercury = rotationDegreesIncrementAmountMercury; }
    if (rotationDegreesVenus >= 360.0f) { rotationDegreesVenus = rotationDegreesIncrementAmountVenus; }
    if (rotationDegreesEarth >= 360.0f) { rotationDegreesEarth = rotationDegreesIncrementAmountEarth; }
    if (rotationDegreesMoon >= 360.0f) { rotationDegreesMoon = rotationDegreesIncrementAmountMoon; }
    if (rotationDegreesMars >= 360.0f) { rotationDegreesMars = rotationDegreesIncrementAmountMars; }

    if (!isPaused) { // only increment if we aren't paused
        // rotate by certain amount, allows for speed control
        rotationDegreesMercury += rotationDegreesIncrementAmountMercury;
        rotationDegreesVenus += rotationDegreesIncrementAmountVenus;
        rotationDegreesEarth += rotationDegreesIncrementAmountEarth;
        rotationDegreesMoon += rotationDegreesIncrementAmountMoon;
        rotationDegreesMars += rotationDegreesIncrementAmountMars;
    }

    // scale matrix for sun, centered and not rotating so no need for translation or rotation
    glm::mat4 transformSun = glm::scale(glm::mat4(1.0f), glm::vec3(0.25f));

    // mercury rotates around the sun
    glm::mat4 transformMercury = transformSun; // use transformation of sun as base
    transformMercury = glm::rotate(glm::mat4(1.0f), glm::radians(rotationDegreesMercury), glm::vec3(0.0f, 0.0f, 1.0f)); // rotate first so that we use the sun as the origin
    transformMercury = glm::translate(transformMercury, glm::vec3(0.425f, 0.0f, 0.0f)); // then translate out/away from the sun
    transformMercury = glm::scale(transformMercury, glm::vec3(0.1f)); // finally reduce the size

    // blue light rotates with mercury
    glm::mat4 transformLight2 = transformMercury; // use transformation of mercury as base
    transformLight2 = glm::rotate(transformLight2, glm::radians(rotationDegreesMoon), glm::vec3(0.0f, 1.0f, 1.0f)); // rotate first
    transformLight2 = glm::translate(transformLight2, glm::vec3(1.7f, 0.0f, 0.0f)); // then translate out/away
    transformLight2 = glm::scale(transformLight2, glm::vec3(0.25f)); // finally reduce the size
    glm::vec3 light2Position = glm::vec3(transformLight2 * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

    // venus rotates around the sun
    glm::mat4 transformVenus = transformSun; // use transformation of sun as base
    transformVenus = glm::rotate(glm::mat4(1.0f), glm::radians(rotationDegreesVenus), glm::vec3(0.0f, 0.2f, 1.0f)); // rotate first so that we use the sun as the origin
    transformVenus = glm::translate(transformVenus, glm::vec3(0.7f, 0.0f, 0.0f)); // then translate out/away from the sun
    transformVenus = glm::scale(transformVenus, glm::vec3(0.11f)); // finally reduce the size

    // earth rotates around the sun
    glm::mat4 transformEarth = transformSun; // use transformation of sun as base
    transformEarth = glm::rotate(glm::mat4(1.0f), glm::radians(rotationDegreesEarth), glm::vec3(0.0f, 0.0f, 1.0f)); // rotate first so that we use the sun as the origin
    transformEarth = glm::translate(transformEarth, glm::vec3(1.1f, 0.0f, 0.0f)); // then translate out/away from the sun
    transformEarth = glm::scale(transformEarth, glm::vec3(0.12f)); // finally reduce the size

    // clouds around earth
    glm::mat4 transformClouds = transformEarth;
    transformClouds = glm::rotate(transformClouds, glm::radians(rotationDegreesMercury), glm::vec3(0.0f, 0.0f, 1.0f));
    transformClouds = glm::scale(transformClouds, glm::vec3(1.2f)); // finally increase the size

    // moon rotates around the earth
    glm::mat4 transformMoon = transformEarth; // use transformation of earth as base
    transformMoon = glm::rotate(transformMoon, glm::radians(rotationDegreesMoon), glm::vec3(0.0f, 0.0f, 1.0f)); // rotate first so that we use the earth as the origin
    transformMoon = glm::translate(transformMoon, glm::vec3(1.7f, 0.0f, 0.0f)); // then translate out/away from the earth
    transformMoon = glm::scale(transformMoon, glm::vec3(0.25f)); // finally reduce the size

    // mars rotates around the sun
    glm::mat4 transformMars = transformSun; // use transformation of sun as base
    transformMars = glm::rotate(glm::mat4(1.0f), glm::radians(rotationDegreesMars), glm::vec3(0.0f, 0.1f, 1.0f)); // rotate first so that we use the sun as the origin
    transformMars = glm::translate(transformMars, glm::vec3(1.5f, 0.0f, 0.0f)); // then translate out/away from the sun
    transformMars = glm::scale(transformMars, glm::vec3(0.08f)); // finally reduce the size

    glm::mat4 projection = glm::perspective(glm::radians(60.0f), (float)640 / (float)640, 0.1f, 100.0f);
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // Always look at the origin
    glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), cameraUp);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    glUniform3fv(lightPosition2Loc, 1, glm::value_ptr(light2Position));
    glUniform3fv(viewPositionLoc, 1, glm::value_ptr(cameraPos));

    // set the transformation for the sun
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformSun));
    glUniform1i(isSunLoc, 1); // make this emit light
    // bind Texture
    glBindTexture(GL_TEXTURE_2D, textureSun);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw the sun
    glUniform1i(isSunLoc, 0); // don't emit light anymore for rest of objects

    // set the transformation for mercury
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformMercury));
    // bind Texture
    glBindTexture(GL_TEXTURE_2D, textureMercury);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw mercury

    // set the transformation for venus
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformVenus));
    // bind Texture
    glBindTexture(GL_TEXTURE_2D, textureVenus);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw venus

    // set the transformation for the earth
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformEarth));
    // bind Texture
    glBindTexture(GL_TEXTURE_2D, textureEarth);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw the earth

    // set the transformation for clouds
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformClouds));
    // bind Texture
    glEnable(GL_BLEND); // enable alpha blending because clouds are transparent
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, textureClouds);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw clouds

    // set the transformation for the moon
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformMoon));
    // bind Texture
    glBindTexture(GL_TEXTURE_2D, textureMoon);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw the moon

    // set the transformation for mars
    glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformMars));
    // bind Texture
    glBindTexture(GL_TEXTURE_2D, textureMars);
    glDrawArrays(GL_TRIANGLES, 0, 9216); // draw mars

    // Swap the front and back buffers on the window, effectively putting what we just "drew"
    // onto the screen (whereas previously it only existed in memory)
    SDL_GL_SwapWindow(sdlWin); // finally, flip the buffers now that we've drawn all the spheres
}

void OpenGLWindow::eulerCamera(float xoffset, float yoffset)
{
    // camera learning resource: learnopengl.com
    // this camera is an orbital camera, it always looks at 0,0,0
    yaw += xoffset;
    pitch += yoffset;

    // make sure that when pitch is out of bounds, screen doesn't get flipped
    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;
    
    cameraPos.x = radius * cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraPos.y = radius * sin(glm::radians(pitch));
    cameraPos.z = radius * sin(glm::radians(yaw)) * cos(glm::radians(pitch));
}

// The program will exit if this function returns false
bool OpenGLWindow::handleEvent(SDL_Event e)
{
    // A list of keycode constants is available here: https://wiki.libsdl.org/SDL_Keycode
    // Note that SDL provides both Scancodes (which correspond to physical positions on the keyboard)
    // and Keycodes (which correspond to symbols on the keyboard, and might differ across layouts)
    if(e.type == SDL_KEYDOWN)
    {
        if(e.key.keysym.sym == SDLK_ESCAPE)
        {
            return false;
        }

        float cameraSpeed = static_cast<float>(2.5 * deltaTime);

        switch(e.key.keysym.sym) {
            case SDLK_SPACE: // pause or unpause
                if (isPaused) { isPaused = false; } else { isPaused = true; }
                break;
            case SDLK_z: // slow down earth
                if (rotationDegreesIncrementAmountEarth >= 0.5f) { rotationDegreesIncrementAmountEarth *= 0.8f; }
                break;
            case SDLK_a: // speed up earth
                if (rotationDegreesIncrementAmountEarth <= 20.0f) { rotationDegreesIncrementAmountEarth *= 1.2f; }
                break;
            case SDLK_x: // slow down moon
                if (rotationDegreesIncrementAmountMoon >= 0.5f) { rotationDegreesIncrementAmountMoon *= 0.8f; }
                break;
            case SDLK_s: // speed up moon
                if (rotationDegreesIncrementAmountMoon <= 20.0f) { rotationDegreesIncrementAmountMoon *= 1.2f; }
                break;
            case SDLK_RIGHT: // move camera right
                eulerCamera(1.0f, 0.0f);
                break;
            case SDLK_LEFT: // move camera left
                eulerCamera(-1.0f, 0.0f);
                break;
            case SDLK_UP: // move camera up
                eulerCamera(0.0f, 1.0f);
                break;
            case SDLK_DOWN: // move camera down
                eulerCamera(0.0f, -1.0f);
                break;
        }
    }
    return true;
}

void OpenGLWindow::cleanup()
{
    glDeleteBuffers(1, &vertexBuffer);
    glDeleteVertexArrays(1, &vao);
    SDL_DestroyWindow(sdlWin);
}
