// ================================================================
//  PING PONG A LA ROYALE
//  OpenGL 3.3 core, C++17
//
//  HOW TO READ THIS FILE
//  The file goes from "simple" to "complex", top to bottom:
//  settings -> variables -> small tools -> drawing -> game -> main().
//  main() only calls the functions written above it.
//
//  FILE MAP
//   1.  Includes
//   2.  Settings (numbers you can change)
//   3.  Global state (variables that change while playing)
//   4.  Small utilities
//   5.  Model loading
//   6.  Shaders
//   7.  Textures
//   8.  Geometry (cube, sphere)
//   9.  Drawing helpers
//   10. Cyan frame path and running segment
//   11. Game logic (ball, rackets, score)
//   12. Lamp animation (scene graph)
//   13. Camera
//   14. Transparent panels
//   15. Input and commands
//   16. Main (setup, render loop, cleanup)
// ================================================================


// ================================================================
// 1. INCLUDES
// ================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>

#include <glad/glad.h>        // loads the OpenGL functions
#include <GLFW/glfw3.h>       // window, keyboard, mouse

#include <glm/glm.hpp>        // vectors and matrices
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"        // loads png / jpg images

#include "AssimpLoader.h"     // loads .obj models (Assimp)
#include "TransformNode.h"    // scene graph node (used by the lamp)
#include "HelpOverlay.h"      // "how to play" panel drawn in 2D

using namespace std;


// ================================================================
// 2. SETTINGS
//    Change a number here, rebuild, and see the effect.
//    Units: meters, seconds, degrees.
// ================================================================

// ---------------- 2.1 Window ----------------
const int WIDTH = 1280;
const int HEIGHT = 720;

// ---------------- 2.2 Game rules ----------------
const float TABLE_HALF_LENGTH = 1.37f;      // half length of the table (x axis)
const float TABLE_HALF_WIDTH = 0.7625f;     // half width of the table (z axis)

const float BALL_RADIUS = 0.06f;
const float BALL_Y = 0.96f;                 // ball height while playing
const float FLOOR_BALL_Y = 0.04f;           // ball height when lying on the floor

const float RACKET_HALF_X = 0.035f;         // collision box of a racket
const float RACKET_HALF_Z = 0.115f;

const float SERVE_SPEED = 2.0f;             // speed of the first ball
const float MAX_SPEED = 4.5f;               // the ball never goes faster
const float SPEED_UP = 1.04f;               // speed x1.04 after each hit
const float OPPONENT_REACT = 8.0f;          // how fast the computer follows the ball
const float RESPAWN_DELAY = 0.8f;           // seconds on the floor before a new ball
const float PLAYER_SPEED = 2.4f;            // speed of the player racket
const float HIT_MARGIN = 0.04f;             // small tolerance when hitting

// ---------------- 2.3 Camera (arrows = orbit, Q/E = zoom) ----------------
const float CAMERA_TURN_SPEED = 90.0f;      // degrees per second
const float CAMERA_ZOOM_SPEED = 4.0f;       // units per second
const float CAMERA_MIN_DISTANCE = 3.0f;
const float CAMERA_MAX_DISTANCE = 15.0f;
const float CAMERA_MIN_PITCH = -10.0f;      // limits of the up / down angle
const float CAMERA_MAX_PITCH = 75.0f;

// ---------------- 2.4 Light 1: spot (hanging lamp) ----------------
const glm::vec3 LIGHT_COLOR(1.0f, 0.92f, 0.70f);
const float LIGHT_INTENSITY = 1.7f;         // 1.0 = soft, 2.6 = strong

const float LIGHT_INNER_ANGLE = 38.0f;      // full light inside this cone
const float LIGHT_OUTER_ANGLE = 54.0f;      // light fades to 0 at this angle

// The light gets weaker with distance d:  1 / (constant + linear*d + quadratic*d*d)
const float LIGHT_CONSTANT = 1.0f;
const float LIGHT_LINEAR = 0.055f;
const float LIGHT_QUADRATIC = 0.014f;

// Lamp scene graph (3 levels):
//   level 1 lampMount : pivot at the top, holds the cable
//   level 2 lampHead  : shade, at the end of the cable
//   level 3 lampBulb  : bulb hanging on a short cord
const float LAMP_PIVOT_Y = 4.0f;            // height of the pivot
const float LAMP_CABLE_LENGTH = 1.1f;       // pivot -> head
const float BULB_JOINT_DROP = 0.25f;        // head -> start of the cord
const float BULB_CORD_LENGTH = 0.20f;       // length of the cord

// Swing of each level (amplitude in degrees, speed in radians per second)
const float SWING1_AMPLITUDE = 6.0f;
const float SWING1_SPEED = 1.4f;
const float SWING2_AMPLITUDE = 4.0f;
const float SWING2_SPEED = 2.1f;
const float SWING3_AMPLITUDE = 12.0f;
const float SWING3_SPEED = 3.2f;

// ---------------- 2.5 Light 2: violet neon strip (on the walls) ----------------
const float NEON_Y = 1.9f;                  // height (try 1.7 to 2.1 to match the wooden rail)
const float NEON_EXTENT = 3.9f;             // tubes at z = -E (back), x = -E (left), x = +E (right)
const float NEON_THICKNESS = 0.04f;

const glm::vec3 NEON_LIGHT_COLOR(0.70f, 0.25f, 1.00f);   // color of the light
const float NEON_INTENSITY = 1.4f;
const glm::vec3 NEON_TUBE_COLOR(0.85f, 0.45f, 1.00f);    // color of the visible tube
const glm::vec3 NEON_ATTENUATION(1.0f, 1.5f, 3.0f);      // constant, linear, quadratic

// ---------------- 2.6 Light 3: cyan frame + running segment ----------------
// A hollow rectangle around the table. A bright segment runs around it
// and the cyan light follows that segment.
const float FRAME_GAP = 0.10f;                              // space between table and frame
const float FRAME_HALF_X = TABLE_HALF_LENGTH + FRAME_GAP;
const float FRAME_HALF_Z = TABLE_HALF_WIDTH + FRAME_GAP;
const float FRAME_Y = 0.82f;                                // table top is at 0.84
const float FRAME_THICKNESS = 0.03f;

const float RUNNER_LENGTH = 0.80f;          // length of the bright segment
const int   RUNNER_PIECES = 14;             // small cubes that make the segment
const float RUNNER_SPEED = 1.5f;            // meters per second
const float RUNNER_LIGHT_HEIGHT = 0.12f;    // the light is a bit above the segment

const glm::vec3 FRAME_COLOR(0.10f, 0.60f, 0.75f);        // dim cyan tube
const glm::vec3 RUNNER_COLOR(0.75f, 1.00f, 1.00f);       // bright segment
const glm::vec3 MOVE_LIGHT_COLOR(0.20f, 0.85f, 1.00f);
const float MOVE_INTENSITY = 1.5f;
const glm::vec3 MOVE_ATTENUATION(1.0f, 0.22f, 0.26f);

// ---------------- 2.7 Fog (advanced technique A2) ----------------
const glm::vec3 FOG_COLOR(0.08f, 0.06f, 0.12f);   // also the background color
const float FOG_DEFAULT_DENSITY = 0.05f;
const float FOG_MAX_DENSITY = 0.30f;
const float FOG_CHANGE_SPEED = 0.06f;             // change per second (keys R / T)

// ---------------- 2.8 Transparent glass panels (advanced technique A3) ----------------
// Three glass screens standing on the floor around the table
// (player's end, computer's end, back side). The front stays open.
const float GLASS_OFFSET = 0.20f;           // distance between the cyan frame and the glass
const float GLASS_HEIGHT = 1.30f;
const float GLASS_THICKNESS = 0.03f;
const float GLASS_ALPHA = 0.28f;            // 0 = invisible, 1 = opaque

struct GlassPanel
{
    glm::vec3 position;
    glm::vec3 scale;
    glm::vec3 color;
    float alpha;
};

const float GLASS_X = FRAME_HALF_X + GLASS_OFFSET;
const float GLASS_Z = FRAME_HALF_Z + GLASS_OFFSET;

const GlassPanel GLASS_PANELS[3] =
{
    // player's end (violet)
    { glm::vec3(-GLASS_X, GLASS_HEIGHT / 2, 0), glm::vec3(GLASS_THICKNESS, GLASS_HEIGHT, GLASS_Z * 2),
      glm::vec3(0.75f, 0.35f, 1.00f), GLASS_ALPHA },

      // computer's end (cyan)
      { glm::vec3(GLASS_X, GLASS_HEIGHT / 2, 0), glm::vec3(GLASS_THICKNESS, GLASS_HEIGHT, GLASS_Z * 2),
        glm::vec3(0.30f, 0.90f, 1.00f), GLASS_ALPHA },

        // back long side (amber)
        { glm::vec3(0, GLASS_HEIGHT / 2, -GLASS_Z), glm::vec3(GLASS_X * 2, GLASS_HEIGHT, GLASS_THICKNESS),
          glm::vec3(1.00f, 0.70f, 0.30f), GLASS_ALPHA }
};

// ---------------- 2.9 Colors ----------------
const bool USE_COLORS = true;               // false = everything gray

const glm::vec3 COL_DEFAULT(0.65f);
const glm::vec3 COL_GRAY_FLOOR(0.65f);
const glm::vec3 COL_GRAY_WALL(0.65f);
const glm::vec3 COL_METAL(0.65f);

// Used when a model fails to load
const glm::vec3 COL_TABLE(0.10f, 0.25f, 0.75f);
const glm::vec3 COL_PLAYER(0.85f, 0.10f, 0.10f);
const glm::vec3 COL_COMPUTER(0.08f, 0.08f, 0.08f);
const glm::vec3 COL_BALL(1.00f, 0.85f, 0.10f);

// ---------------- 2.10 3D models ----------------
// Size of the table after fitting. The model's long Z axis is rotated onto the world X axis.
const glm::vec3 TABLE_FIT(1.525f, 0.84f, 2.74f);
const glm::vec3 TABLE_ROT(0.0f, 90.0f, 0.0f);

const float RACKET_WIDTH = 0.20f;
const float RACKET_PLAYER_Y = 0.96f;
const float RACKET_COMPUTER_Y = 0.92f;
const glm::vec3 RACKET_PLAYER_ROT(0.0f, 90.0f, 0.0f);
const glm::vec3 RACKET_COMPUTER_ROT(0.0f, 90.0f, 0.0f);


// ================================================================
// 3. GLOBAL STATE
//    Variables that change while the game runs.
// ================================================================

// ---------------- 3.1 Game ----------------
enum GameState
{
    WAITING,     // ball at the center, waiting for SPACE
    PLAYING,     // rally in progress
    OUT          // ball fell off the table
};

GameState state = WAITING;

float playerX = -1.05f;      // player racket position
float playerZ = 0.0f;
float opponentX = 1.05f;     // computer racket position
float opponentZ = 0.0f;

glm::vec3 ballStart(0.0f, BALL_Y, 0.0f);
glm::vec3 ballPosition = ballStart;
glm::vec3 ballVelocity(0.0f);

float outTimer = 0.0f;       // time spent on the floor

int rally = 0;               // hits in a row
int bestRally = 0;

// ---------------- 3.2 Camera and mouse ----------------
float cameraYaw = 52.0f;         // left / right angle
float cameraPitch = 22.0f;       // up / down angle
float cameraDistance = 8.0f;
glm::vec3 cameraTarget(0.0f, 0.5f, 0.0f);   // the point the camera looks at

float lastMouseX = WIDTH / 2.0f;
float lastMouseY = HEIGHT / 2.0f;
bool firstMouse = true;

// ---------------- 3.3 Lamp (scene graph) ----------------
TransformNode lampMount;     // level 1
TransformNode lampHead;      // level 2 (child of lampMount)
TransformNode lampBulb;      // level 3 (child of lampHead)

bool lampOn = true;
bool lampSwing = true;
float swingTime = 0.0f;      // only advances while the lamp swings

// ---------------- 3.4 Effects ----------------
bool fogOn = true;
float fogDensity = FOG_DEFAULT_DENSITY;
bool glassOn = true;
int specMode = 0;            // 0 = normal, 1 = map ignored, 2 = map displayed

float gAlpha = 1.0f;         // opacity of the next object drawn (1 = solid)

// ---------------- 3.5 Keys: "was this key down last frame?" ----------------
// Used to react only once per key press (see keyJustPressed).
bool hKeyWasDown = false;
bool lKeyWasDown = false;
bool gKeyWasDown = false;
bool fKeyWasDown = false;
bool oKeyWasDown = false;
bool vKeyWasDown = false;

// ---------------- 3.6 Resources ----------------
// OpenGL objects are just numbers (ids). 0 means "not loaded".
unsigned int shader = 0;         // the shader program
unsigned int cubeVAO = 0;        // the cube shape
unsigned int sphereVAO = 0;      // the sphere shape
int sphereCount = 0;             // number of vertices of the sphere
const int CUBE_COUNT = 36;       // a cube = 6 faces x 2 triangles x 3 vertices

unsigned int texFloor = 0;
unsigned int texFloorSpec = 0;   // specular map of the floor
unsigned int texWallBack = 0;
unsigned int texWallLeft = 0;
unsigned int texWallRight = 0;

Model tableModel;
Model racketPlayerModel;
Model racketComputerModel;

HelpOverlay helpOverlay;         // in-game help panel (key H)


// ================================================================
// 4. SMALL UTILITIES
// ================================================================

// True if the file can be opened.
bool fileExists(const string& path)
{
    ifstream file(path, ios::binary);
    return file.good();
}

// Random float between a and b.
float randomRange(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

// Rotation from three angles in degrees (applied in the order y, x, z).
glm::mat4 rotationMatrix(glm::vec3 angles)
{
    glm::mat4 r(1.0f);

    r = glm::rotate(r, glm::radians(angles.y), glm::vec3(0, 1, 0));
    r = glm::rotate(r, glm::radians(angles.x), glm::vec3(1, 0, 0));
    r = glm::rotate(r, glm::radians(angles.z), glm::vec3(0, 0, 1));

    return r;
}


// ================================================================
// 5. MODEL LOADING
// ================================================================

// Looks for the model file in several folders, so it is found
// whatever the working directory of the program is.
bool loadModelFromPaths(const string& filename, Model& model)
{
    const char* folders[] = { "assets/", "../assets/", "../../assets/", "Assets/", "../Assets/" };

    cout << "\nSearching for model: " << filename << endl;

    for (const char* folder : folders)
    {
        string path = string(folder) + filename;

        if (!fileExists(path))
            continue;

        if (chargerModele(path, model))      // from AssimpLoader.h
        {
            cout << "SUCCESS: " << path << endl;
            return true;
        }
    }

    cout << "ERROR: could not load " << filename << " (check the assets folder)" << endl;
    return false;
}


// ================================================================
// 6. SHADERS
//    A shader is a small program that runs on the graphics card.
//    - vertex shader   (base.vert): places each point on the screen
//    - fragment shader (base.frag): computes the color of each pixel (lighting)
// ================================================================

// Reads a text file (the shader source code).
string readFile(const char* path)
{
    ifstream file(path);

    if (!file.is_open())
    {
        cout << "Cannot open shader file: " << path << endl;
        return "";
    }

    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Compiles one shader. Prints the error if there is one.
unsigned int makeShader(unsigned int type, string source)
{
    unsigned int id = glCreateShader(type);
    const char* code = source.c_str();

    glShaderSource(id, 1, &code, NULL);
    glCompileShader(id);

    int ok = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);

    if (!ok)
    {
        char log[512];
        glGetShaderInfoLog(id, 512, NULL, log);
        cout << "Shader error: " << log << endl;
    }

    return id;
}

// Joins the vertex and fragment shaders into one program.
unsigned int makeProgram()
{
    unsigned int vs = makeShader(GL_VERTEX_SHADER, readFile("shaders/base.vert"));
    unsigned int fs = makeShader(GL_FRAGMENT_SHADER, readFile("shaders/base.frag"));

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    int ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);

    if (!ok)
    {
        char log[512];
        glGetProgramInfoLog(program, 512, NULL, log);
        cout << "Program link error: " << log << endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

// ---- Send values ("uniforms") from C++ to the shader, by name ----
void setVec3(const char* name, glm::vec3 value)
{
    glUniform3fv(glGetUniformLocation(shader, name), 1, glm::value_ptr(value));
}

void setMat4(const char* name, glm::mat4 value)
{
    glUniformMatrix4fv(glGetUniformLocation(shader, name), 1, GL_FALSE, glm::value_ptr(value));
}

void setFloat(const char* name, float value)
{
    glUniform1f(glGetUniformLocation(shader, name), value);
}

void setInt(const char* name, int value)
{
    glUniform1i(glGetUniformLocation(shader, name), value);
}

void setBool(const char* name, bool value)
{
    glUniform1i(glGetUniformLocation(shader, name), value ? 1 : 0);
}


// ================================================================
// 7. TEXTURES
//    A texture is an image glued on a 3D surface.
// ================================================================

// Loads a png / jpg file and returns an OpenGL texture (0 if it fails).
unsigned int loadTexture(const char* path)
{
    // Images start at the top-left, OpenGL starts at the bottom-left.
    stbi_set_flip_vertically_on_load(true);

    int width, height, channels;
    unsigned char* data = stbi_load(path, &width, &height, &channels, 0);

    // Gray + alpha images (2 channels) are not supported: reload as RGB.
    if (data && channels == 2)
    {
        stbi_image_free(data);
        data = stbi_load(path, &width, &height, &channels, 3);
        channels = 3;
    }

    if (!data)
    {
        cout << "Texture not found: " << path << endl;
        return 0;
    }

    // Pixel format depends on the number of channels.
    GLenum format = GL_RGB;
    if (channels == 1) format = GL_RED;
    if (channels == 4) format = GL_RGBA;

    // Create the texture and send the pixels to the graphics card.
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);      // works for any image width
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);            // smaller copies, used when far away

    // CLAMP: the image is placed once, it does not repeat.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // LINEAR: smooth image, with mipmaps when small on screen.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);

    cout << "Texture loaded: " << path << " (" << width << "x" << height << ")" << endl;
    return texture;
}

// Looks for the image in several folders, like the models.
unsigned int loadTextureFromPaths(const string& filename)
{
    const char* folders[] = { "assets/", "../assets/", "../../assets/",
                              "../../../assets/", "../../../../assets/", "Assets/" };

    for (const char* folder : folders)
    {
        string path = string(folder) + filename;

        if (!fileExists(path))
            continue;

        unsigned int texture = loadTexture(path.c_str());

        if (texture != 0)
            return texture;
    }

    cout << "ERROR: texture not found anywhere: " << filename << endl;
    return 0;
}


// ================================================================
// 8. GEOMETRY
// ================================================================

// ---------------- 8.1 Cube ----------------
// Each vertex = 8 numbers:  x y z   (position)
//                           nx ny nz (normal: where the face looks, for lighting)
//                           u v     (texture coordinate: which pixel of the image)
// 6 faces x 2 triangles x 3 vertices = 36 vertices.
float cubeVertices[] =
{
    // Back
    -0.5f,-0.5f,-0.5f,  0,0,-1,  1,0,
     0.5f, 0.5f,-0.5f,  0,0,-1,  0,1,
     0.5f,-0.5f,-0.5f,  0,0,-1,  0,0,
     0.5f, 0.5f,-0.5f,  0,0,-1,  0,1,
    -0.5f,-0.5f,-0.5f,  0,0,-1,  1,0,
    -0.5f, 0.5f,-0.5f,  0,0,-1,  1,1,

    // Front
    -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,
     0.5f,-0.5f, 0.5f,  0,0,1,   1,0,
     0.5f, 0.5f, 0.5f,  0,0,1,   1,1,
     0.5f, 0.5f, 0.5f,  0,0,1,   1,1,
    -0.5f, 0.5f, 0.5f,  0,0,1,   0,1,
    -0.5f,-0.5f, 0.5f,  0,0,1,   0,0,

    // Left
    -0.5f, 0.5f, 0.5f, -1,0,0,   1,1,
    -0.5f, 0.5f,-0.5f, -1,0,0,   0,1,
    -0.5f,-0.5f,-0.5f, -1,0,0,   0,0,
    -0.5f,-0.5f,-0.5f, -1,0,0,   0,0,
    -0.5f,-0.5f, 0.5f, -1,0,0,   1,0,
    -0.5f, 0.5f, 0.5f, -1,0,0,   1,1,

    // Right
     0.5f, 0.5f, 0.5f,  1,0,0,   0,1,
     0.5f,-0.5f,-0.5f,  1,0,0,   1,0,
     0.5f, 0.5f,-0.5f,  1,0,0,   1,1,
     0.5f,-0.5f,-0.5f,  1,0,0,   1,0,
     0.5f, 0.5f, 0.5f,  1,0,0,   0,1,
     0.5f,-0.5f, 0.5f,  1,0,0,   0,0,

     // Bottom
     -0.5f,-0.5f,-0.5f,  0,-1,0,  0,0,
      0.5f,-0.5f,-0.5f,  0,-1,0,  1,0,
      0.5f,-0.5f, 0.5f,  0,-1,0,  1,1,
      0.5f,-0.5f, 0.5f,  0,-1,0,  1,1,
     -0.5f,-0.5f, 0.5f,  0,-1,0,  0,1,
     -0.5f,-0.5f,-0.5f,  0,-1,0,  0,0,

     // Top
     -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,
      0.5f, 0.5f, 0.5f,  0,1,0,   1,0,
      0.5f, 0.5f,-0.5f,  0,1,0,   1,1,
      0.5f, 0.5f, 0.5f,  0,1,0,   1,0,
     -0.5f, 0.5f,-0.5f,  0,1,0,   0,1,
     -0.5f, 0.5f, 0.5f,  0,1,0,   0,0
};

// ---------------- 8.2 VAO ----------------
// Sends a list of vertices to the graphics card and describes its layout.
// A VAO ("vertex array object") remembers that description.
unsigned int makeVAO(float* data, int sizeInBytes)
{
    unsigned int VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeInBytes, data, GL_STATIC_DRAW);

    int stride = 8 * sizeof(float);     // one vertex = 8 floats

    // Attribute 0: position (3 floats, starts at 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);

    // Attribute 1: normal (3 floats, starts after 3 floats)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Attribute 2: texture coordinate (2 floats, starts after 6 floats)
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    return VAO;
}

// ---------------- 8.3 Sphere ----------------
// A sphere of radius 1, cut into bands like a globe
// (stacks = horizontal bands, sectors = slices).
unsigned int makeSphere()
{
    vector<float> vertices;

    const int sectors = 24;
    const int stacks = 16;
    const float PI = 3.14159265f;

    // Point on the sphere for a "latitude" angle a and a "longitude" angle b.
    auto point = [](float a, float b)
        {
            return glm::vec3(sin(a) * cos(b), cos(a), sin(a) * sin(b));
        };

    // Adds one vertex: position, normal, texture coordinate.
    // On a unit sphere the normal is the same as the position.
    auto addVertex = [&vertices](glm::vec3 p)
        {
            vertices.push_back(p.x);  vertices.push_back(p.y);  vertices.push_back(p.z);
            vertices.push_back(p.x);  vertices.push_back(p.y);  vertices.push_back(p.z);
            vertices.push_back(0.0f); vertices.push_back(0.0f);   // texture not used on the sphere
        };

    for (int i = 0; i < stacks; i++)
    {
        float a1 = PI * i / stacks;
        float a2 = PI * (i + 1) / stacks;

        for (int j = 0; j < sectors; j++)
        {
            float b1 = 2 * PI * j / sectors;
            float b2 = 2 * PI * (j + 1) / sectors;

            // The 4 corners of one small square of the sphere...
            glm::vec3 p1 = point(a1, b1);
            glm::vec3 p2 = point(a2, b1);
            glm::vec3 p3 = point(a2, b2);
            glm::vec3 p4 = point(a1, b2);

            // ...made of 2 triangles.
            addVertex(p1); addVertex(p2); addVertex(p3);
            addVertex(p1); addVertex(p3); addVertex(p4);
        }
    }

    sphereCount = (int)vertices.size() / 8;

    return makeVAO(vertices.data(), (int)(vertices.size() * sizeof(float)));
}


// ================================================================
// 9. DRAWING HELPERS
//    Every object of the scene is drawn with these functions.
//    A "model matrix" places an object in the world:
//    translate (position) x rotate x scale (size).
// ================================================================

// The one function that really draws: sends the material and the
// model matrix to the shader, then draws the triangles.
void drawMatrix(unsigned int VAO, int count, glm::mat4 model, glm::vec3 color,
    bool emissive = false, unsigned int texture = 0, unsigned int specTexture = 0)
{
    if (!USE_COLORS)
        color = COL_DEFAULT;

    setMat4("model", model);
    setVec3("uColor", color);
    setFloat("uAlpha", gAlpha);
    setBool("uEmissive", emissive);          // emissive = glows, ignores the lighting

    // Texture unit 0: the image (diffuse map).
    setBool("uUseTexture", texture != 0);

    if (texture != 0)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
    }

    // Texture unit 1: the specular map (which parts of the floor are shiny).
    setBool("uUseSpec", specTexture != 0);

    if (specTexture != 0)
    {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specTexture);
    }

    glActiveTexture(GL_TEXTURE0);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, count);
}

// Draws a cube at a position, with a size (scale) and a color.
void drawCube(glm::vec3 pos, glm::vec3 scale, glm::vec3 color, bool emissive = false,
    unsigned int texture = 0, unsigned int specTexture = 0)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, pos);
    model = glm::scale(model, scale);

    drawMatrix(cubeVAO, CUBE_COUNT, model, color, emissive, texture, specTexture);
}

// Draws a sphere at a position, with a size (scale) and a color.
void drawSphere(glm::vec3 pos, glm::vec3 scale, glm::vec3 color, bool emissive = false)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, pos);
    model = glm::scale(model, scale);

    drawMatrix(sphereVAO, sphereCount, model, color, emissive);
}

// Draws a cube or a sphere placed INSIDE a parent (used by the lamp).
// The parent's matrix moves and rotates it, so it follows the parent.
void drawCubePart(glm::mat4 parent, glm::vec3 localPos, glm::vec3 localScale, glm::vec3 color)
{
    glm::mat4 model = parent;
    model = glm::translate(model, localPos);
    model = glm::scale(model, localScale);

    drawMatrix(cubeVAO, CUBE_COUNT, model, color);
}

void drawSpherePart(glm::mat4 parent, glm::vec3 localPos, glm::vec3 localScale,
    glm::vec3 color, bool emissive)
{
    glm::mat4 model = parent;
    model = glm::translate(model, localPos);
    model = glm::scale(model, localScale);

    drawMatrix(sphereVAO, sphereCount, model, color, emissive);
}

// Draws an OBJ model (loaded with Assimp). The order matters:
//   1. translate to the world position
//   2. rotate
//   3. scale
//   4. move the model's own center to the origin (so it turns around its center)
void drawModel(const Model& modelData, glm::vec3 pos, glm::vec3 scale, glm::vec3 rotation)
{
    if (!modelData.loaded || modelData.parts.empty())
        return;

    glm::mat4 model(1.0f);
    model = glm::translate(model, pos);
    model = model * rotationMatrix(rotation);
    model = glm::scale(model, scale);
    model = glm::translate(model, -modelData.center);

    // A model can have several parts (several materials).
    for (const SubMesh& part : modelData.parts)
    {
        if (part.mesh == nullptr)
            continue;

        int vertexCount = (int)part.mesh->sommets.size();

        if (vertexCount > 0)
            drawMatrix(part.mesh->identifiantVAO(), vertexCount, model, part.color);
    }

    glBindVertexArray(0);
}

// Simple racket made of two cubes, used only if the model fails to load.
void drawRacket(float x, float z, glm::vec3 color)
{
    drawCube(glm::vec3(x, 0.98f, z), glm::vec3(0.07f, 0.20f, 0.23f), color);       // head
    drawCube(glm::vec3(x, 0.82f, z), glm::vec3(0.055f, 0.12f, 0.075f), color);     // handle
}


// ================================================================
// 10. CYAN FRAME PATH AND RUNNING SEGMENT
// ================================================================

struct PathPoint
{
    glm::vec3 position;
    bool alongX;          // true if this side of the rectangle runs along x
};

// Position on the rectangle after walking "distance" meters along it.
// The 4 sides are visited in order: back, right, front, left.
PathPoint framePoint(float distance)
{
    float lengthX = FRAME_HALF_X * 2.0f;
    float lengthZ = FRAME_HALF_Z * 2.0f;
    float perimeter = 2.0f * (lengthX + lengthZ);

    // Wrap around: after a full turn we start again.
    float s = fmod(distance, perimeter);
    if (s < 0.0f)
        s += perimeter;

    PathPoint p;

    if (s < lengthX)                    // side 1: back, going to +x
    {
        p.position = glm::vec3(-FRAME_HALF_X + s, FRAME_Y, -FRAME_HALF_Z);
        p.alongX = true;
        return p;
    }
    s -= lengthX;

    if (s < lengthZ)                    // side 2: right, going to +z
    {
        p.position = glm::vec3(FRAME_HALF_X, FRAME_Y, -FRAME_HALF_Z + s);
        p.alongX = false;
        return p;
    }
    s -= lengthZ;

    if (s < lengthX)                    // side 3: front, going to -x
    {
        p.position = glm::vec3(FRAME_HALF_X - s, FRAME_Y, FRAME_HALF_Z);
        p.alongX = true;
        return p;
    }
    s -= lengthX;

    p.position = glm::vec3(-FRAME_HALF_X, FRAME_Y, FRAME_HALF_Z - s);   // side 4: left, going to -z
    p.alongX = false;
    return p;
}

// The bright segment is made of small cubes placed one behind the other
// along the rectangle, so it follows the corners.
void drawRunner(float headDistance)
{
    float step = RUNNER_LENGTH / RUNNER_PIECES;
    float t = FRAME_THICKNESS * 1.6f;           // a bit thicker than the tube

    for (int i = 0; i < RUNNER_PIECES; i++)
    {
        PathPoint p = framePoint(headDistance - i * step);

        glm::vec3 scale = p.alongX ? glm::vec3(step * 1.4f, t, t)
            : glm::vec3(t, t, step * 1.4f);

        drawCube(p.position, scale, RUNNER_COLOR, true);
    }
}


// ================================================================
// 11. GAME LOGIC
// ================================================================

// Window title: score and a hint.
void updateTitle(GLFWwindow* window)
{
    char title[160];

    if (state == WAITING)
        snprintf(title, sizeof(title),
            "Ping Pong a la Royale | Echange: %d | Record: %d | ESPACE pour servir | H = aide",
            rally, bestRally);
    else
        snprintf(title, sizeof(title),
            "Ping Pong a la Royale | Echange: %d | Record: %d",
            rally, bestRally);

    glfwSetWindowTitle(window, title);
}

// Ball back at the center, waiting for a serve.
void respawnBall()
{
    ballPosition = ballStart;
    ballVelocity = glm::vec3(0.0f);
    outTimer = 0.0f;
    rally = 0;
    state = WAITING;
}

// Serve: the ball goes straight to the computer.
void serveBall()
{
    ballPosition = ballStart;
    ballVelocity = glm::vec3(SERVE_SPEED, 0.0f, 0.0f);
    rally = 0;
    state = PLAYING;
}

// One step of the game. "dt" = duration of the last frame in seconds.
// Moving by (speed x dt) makes the game run at the same speed on any computer.
void updateGame(float dt)
{
    // ---- Computer racket slowly follows the ball (z axis only) ----
    float target = 0.0f;

    if (state == PLAYING && ballVelocity.x > 0.0f)
        target = ballPosition.z;

    opponentZ += (target - opponentZ) * glm::min(1.0f, OPPONENT_REACT * dt);
    opponentZ = glm::clamp(opponentZ, -0.65f, 0.65f);      // stay on the table

    // ---- WAITING: the ball stays at the center ----
    if (state == WAITING)
    {
        ballPosition = ballStart;
        return;
    }

    // ---- OUT: the ball falls with gravity, then respawns ----
    if (state == OUT)
    {
        if (ballPosition.y > FLOOR_BALL_Y)
        {
            ballVelocity.y -= 9.8f * dt;
            ballPosition += ballVelocity * dt;
        }
        else
        {
            ballPosition.y = FLOOR_BALL_Y;
            ballVelocity = glm::vec3(0.0f);
            outTimer += dt;

            if (outTimer > RESPAWN_DELAY)
                respawnBall();
        }
        return;
    }

    // ---- PLAYING: move the ball ----
    ballPosition.x += ballVelocity.x * dt;
    ballPosition.z += ballVelocity.z * dt;
    ballPosition.y = BALL_Y;

    // ---- Bounce on the two long sides of the table ----
    float limitZ = TABLE_HALF_WIDTH - BALL_RADIUS;

    if (ballPosition.z > limitZ)
    {
        ballPosition.z = limitZ;
        ballVelocity.z = -ballVelocity.z;
    }

    if (ballPosition.z < -limitZ)
    {
        ballPosition.z = -limitZ;
        ballVelocity.z = -ballVelocity.z;
    }

    // ---- Computer racket: always hits the ball back, a bit faster ----
    if (ballVelocity.x > 0.0f &&
        ballPosition.x + BALL_RADIUS >= opponentX - RACKET_HALF_X)
    {
        ballPosition.x = opponentX - RACKET_HALF_X - BALL_RADIUS;

        float speed = glm::min(glm::abs(ballVelocity.x) * SPEED_UP, MAX_SPEED);

        ballVelocity.x = -speed;
        ballVelocity.z = randomRange(-0.9f, 0.9f);       // random angle
    }

    // ---- Player racket: the ball must touch it ----
    bool ballGoesToPlayer = ballVelocity.x < 0.0f;
    bool touchesInX = ballPosition.x - BALL_RADIUS <= playerX + RACKET_HALF_X &&
        ballPosition.x + BALL_RADIUS >= playerX - RACKET_HALF_X;
    bool touchesInZ = glm::abs(ballPosition.z - playerZ) <=
        RACKET_HALF_Z + BALL_RADIUS + HIT_MARGIN;

    if (ballGoesToPlayer && touchesInX && touchesInZ)
    {
        ballPosition.x = playerX + RACKET_HALF_X + BALL_RADIUS;

        float speed = glm::min(glm::abs(ballVelocity.x) * SPEED_UP, MAX_SPEED);
        ballVelocity.x = speed;

        // The angle depends on where the ball touches the racket.
        float offset = ballPosition.z - playerZ;
        ballVelocity.z = glm::clamp(offset * 6.0f, -1.8f, 1.8f);

        rally++;

        if (rally > bestRally)
            bestRally = rally;
    }

    // ---- Player missed: the ball leaves the table ----
    if (ballPosition.x < -TABLE_HALF_LENGTH)
    {
        state = OUT;
        outTimer = 0.0f;
        ballVelocity.x *= 0.3f;      // slow down so it does not fly through the wall
        ballVelocity.y = 0.0f;
    }
}


// ================================================================
// 12. LAMP ANIMATION (scene graph)
//     The three levels are linked (see TransformNode.h):
//     world(bulb) = world(mount) x local(head) x local(bulb)
//     So when the mount swings, the head and the bulb swing with it.
// ================================================================

void updateLamp(float dt)
{
    if (lampSwing)
        swingTime += dt;

    // Level 1: the whole lamp swings left / right around its pivot.
    lampMount.rotation.z = SWING1_AMPLITUDE * sin(swingTime * SWING1_SPEED);

    // Level 2: the head tilts a little (front / back).
    lampHead.rotation.x = SWING2_AMPLITUDE * sin(swingTime * SWING2_SPEED + 1.0f);

    // Level 3: the bulb swings on its cord.
    lampBulb.rotation.z = SWING3_AMPLITUDE * sin(swingTime * SWING3_SPEED + 2.0f);
}


// ================================================================
// 13. CAMERA (orbits around the table)
//     The camera sits on a sphere around a target point and looks at it.
// ================================================================

glm::vec3 getCameraPos()
{
    float yaw = glm::radians(cameraYaw);
    float pitch = glm::radians(cameraPitch);

    glm::vec3 pos;
    pos.x = cameraTarget.x + cameraDistance * cos(pitch) * sin(yaw);
    pos.y = cameraTarget.y + cameraDistance * sin(pitch);
    pos.z = cameraTarget.z + cameraDistance * cos(pitch) * cos(yaw);

    return pos;
}

// The "view matrix" puts the whole world in front of the camera.
glm::mat4 getView()
{
    return glm::lookAt(getCameraPos(), cameraTarget, glm::vec3(0, 1, 0));
}

// Called by GLFW each time the mouse moves.
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)                 // avoids a jump at the first move
    {
        lastMouseX = (float)xpos;
        lastMouseY = (float)ypos;
        firstMouse = false;
    }

    float dx = (float)xpos - lastMouseX;
    float dy = lastMouseY - (float)ypos;

    lastMouseX = (float)xpos;
    lastMouseY = (float)ypos;

    cameraYaw += dx * 0.15f;
    cameraPitch += dy * 0.15f;
    cameraPitch = glm::clamp(cameraPitch, CAMERA_MIN_PITCH, CAMERA_MAX_PITCH);
}

// Called by GLFW when the mouse wheel turns: zoom.
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    cameraDistance -= (float)yoffset * 0.4f;
    cameraDistance = glm::clamp(cameraDistance, CAMERA_MIN_DISTANCE, CAMERA_MAX_DISTANCE);
}


// ================================================================
// 14. TRANSPARENT PANELS
//     Rules for transparency:
//     1. draw them AFTER everything solid,
//     2. draw them from the farthest to the nearest,
//     3. turn depth writing off so a panel does not hide the one behind it.
//     "Blending" mixes the panel color with what is already on screen.
// ================================================================

void drawGlassPanels()
{
    glm::vec3 cam = getCameraPos();

    // List of the panels, sorted from the farthest to the nearest.
    vector<const GlassPanel*> order;

    for (int i = 0; i < 3; i++)
        order.push_back(&GLASS_PANELS[i]);

    sort(order.begin(), order.end(),
        [&cam](const GlassPanel* a, const GlassPanel* b)
        {
            return glm::distance(cam, a->position) > glm::distance(cam, b->position);
        });

    // Blending on, depth writing off.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (const GlassPanel* panel : order)
    {
        gAlpha = panel->alpha;
        drawCube(panel->position, panel->scale, panel->color);
    }

    // Back to normal: solid objects.
    gAlpha = 1.0f;
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}


// ================================================================
// 15. INPUT AND COMMANDS
// ================================================================

// ---------------- 15.1 List of commands ----------------
// Used by the console AND by the in-game panel, so both show the same keys.
struct Command
{
    const char* keys;
    const char* action;
};

const Command COMMANDS[] =
{
    { "Espace",           "servir la balle" },
    { "W / A / S / D",    "deplacer la raquette" },
    { "Fleches",          "tourner la camera" },
    { "Souris",           "tourner la camera" },
    { "Molette ou Q / E", "zoom avant / arriere" },
    { "L",                "allumer / eteindre la lampe" },
    { "G",                "arreter / relancer le balancement" },
    { "F",                "brouillard on / off" },
    { "R / T",            "moins / plus de brouillard" },
    { "O",                "afficher / cacher les panneaux" },
    { "V",                "carte speculaire (3 modes)" },
    { "H",                "afficher / cacher cette aide" },
    { "Echap",            "quitter" }
};

const char* const AZERTY_NOTE = "(AZERTY : W = Z, A = Q, Q = A)";

// Prints the list of commands in the console.
void printCommands()
{
    cout << "\n=========== COMMANDES ===========" << endl;

    for (const Command& c : COMMANDS)
        cout << c.keys << " : " << c.action << endl;

    cout << AZERTY_NOTE << endl;
    cout << "=================================\n" << endl;
}

// ---------------- 15.2 One action per key press ----------------
// glfwGetKey says "the key is down" on EVERY frame while it is held.
// This function returns true only on the frame where the key goes down.
bool keyJustPressed(GLFWwindow* window, int key, bool& wasDown)
{
    bool down = (glfwGetKey(window, key) == GLFW_PRESS);
    bool pressed = down && !wasDown;

    wasDown = down;
    return pressed;
}

// ---------------- 15.3 Input processing (once per frame) ----------------
// Held keys move things (x dt). Single presses switch things on / off.
void processInput(GLFWwindow* window, float dt)
{
    // ---- Quit ----
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // ---- SPACE: serve ----
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && state == WAITING)
        serveBall();

    // ---- Switches (one action per key press) ----

    // H: help panel + list of commands in the console
    if (keyJustPressed(window, GLFW_KEY_H, hKeyWasDown))
    {
        helpOverlay.toggle();
        printCommands();
    }

    // L: lamp on / off
    if (keyJustPressed(window, GLFW_KEY_L, lKeyWasDown))
    {
        lampOn = !lampOn;
        cout << "Lampe : " << (lampOn ? "allumee" : "eteinte") << endl;
    }

    // G: stop / resume the lamp swing
    if (keyJustPressed(window, GLFW_KEY_G, gKeyWasDown))
    {
        lampSwing = !lampSwing;
        cout << "Balancement de la lampe : " << (lampSwing ? "actif" : "arrete") << endl;
    }

    // F: fog on / off
    if (keyJustPressed(window, GLFW_KEY_F, fKeyWasDown))
    {
        fogOn = !fogOn;
        cout << "Brouillard : " << (fogOn ? "actif" : "coupe")
            << " (densite " << fogDensity << ")" << endl;
    }

    // O: transparent panels on / off
    if (keyJustPressed(window, GLFW_KEY_O, oKeyWasDown))
    {
        glassOn = !glassOn;
        cout << "Panneaux transparents : " << (glassOn ? "affiches" : "caches") << endl;
    }

    // V: specular map display (0 normal, 1 ignored, 2 displayed)
    if (keyJustPressed(window, GLFW_KEY_V, vKeyWasDown))
    {
        specMode = (specMode + 1) % 3;

        if (specMode == 0)
            cout << "Carte speculaire : normale" << endl;
        else if (specMode == 1)
            cout << "Carte speculaire : ignoree (reflet uniforme)" << endl;
        else
            cout << "Carte speculaire : affichee en noir et blanc" << endl;
    }

    // ---- Fog density: R = less, T = more ----
    float fogStep = FOG_CHANGE_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        fogDensity -= fogStep;

    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS)
        fogDensity += fogStep;

    fogDensity = glm::clamp(fogDensity, 0.0f, FOG_MAX_DENSITY);

    // ---- Player racket: W A S D ----
    float move = PLAYER_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) playerZ -= move;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) playerZ += move;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) playerX += move;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) playerX -= move;

    // Keep the racket on its side of the table.
    playerZ = glm::clamp(playerZ, -0.65f, 0.65f);
    playerX = glm::clamp(playerX, -1.20f, -0.78f);

    // ---- Camera: arrow keys orbit around the table ----
    float turn = CAMERA_TURN_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  cameraYaw -= turn;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cameraYaw += turn;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    cameraPitch += turn;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  cameraPitch -= turn;

    cameraPitch = glm::clamp(cameraPitch, CAMERA_MIN_PITCH, CAMERA_MAX_PITCH);

    // ---- Camera zoom: Q = closer, E = farther ----
    float zoom = CAMERA_ZOOM_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) cameraDistance -= zoom;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) cameraDistance += zoom;

    cameraDistance = glm::clamp(cameraDistance, CAMERA_MIN_DISTANCE, CAMERA_MAX_DISTANCE);
}


// ================================================================
// 16. MAIN
//     Part A: setup (runs once)
//     Part B: render loop (runs every frame, ~60 times per second)
//     Part C: cleanup
// ================================================================

int main()
{
    srand((unsigned int)time(NULL));

    // ============================================================
    // PART A: SETUP
    // ============================================================

    // ---- A1. Window and OpenGL context (GLFW) ----
    if (!glfwInit())
    {
        cout << "Failed to initialize GLFW." << endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);      // OpenGL 3.3 core
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Ping Pong a la Royale", NULL, NULL);

    if (window == NULL)
    {
        cout << "Failed to create window." << endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // ---- A2. OpenGL function loader (GLAD) ----
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD." << endl;
        glfwTerminate();
        return -1;
    }

    // ---- A3. OpenGL state and input callbacks ----
    glViewport(0, 0, WIDTH, HEIGHT);
    glEnable(GL_DEPTH_TEST);        // near objects hide far objects

    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);   // hide the mouse cursor

    // ---- A4. Welcome message and list of commands ----
    cout << "\n====================================" << endl;
    cout << "PING PONG A LA ROYALE" << endl;
    cout << "====================================" << endl;
    printCommands();

    // ---- A5. Lamp scene graph: mount -> head -> bulb ----
    // Each level has a position RELATIVE to its parent.
    lampMount.position = glm::vec3(0.0f, LAMP_PIVOT_Y, 0.0f);       // level 1: pivot

    lampHead.parent = &lampMount;                                   // level 2
    lampHead.position = glm::vec3(0.0f, -LAMP_CABLE_LENGTH, 0.0f);

    lampBulb.parent = &lampHead;                                    // level 3
    lampBulb.position = glm::vec3(0.0f, -BULB_JOINT_DROP, 0.0f);

    // ---- A6. Shader program and basic shapes ----
    shader = makeProgram();
    cubeVAO = makeVAO(cubeVertices, sizeof(cubeVertices));
    sphereVAO = makeSphere();

    // ---- A7. In-game help panel ("how to play") ----
    vector<string> helpLines;

    for (const Command& c : COMMANDS)
        helpLines.push_back(string(c.keys) + " : " + c.action);

    helpLines.push_back(AZERTY_NOTE);

    helpOverlay.init(WIDTH, HEIGHT, "HOW TO PLAY", helpLines);

    // ---- A8. Room textures ----
    cout << "\n========== TEXTURE LOADING ==========" << endl;

    texFloor = loadTextureFromPaths("floor.png");
    texFloorSpec = loadTextureFromPaths("floor_spec.png");
    texWallBack = loadTextureFromPaths("wall_back.png");
    texWallLeft = loadTextureFromPaths("wall_left.png");
    texWallRight = loadTextureFromPaths("wall_right.png");

    cout << "Specular map of the floor: " << (texFloorSpec != 0 ? "LOADED" : "MISSING") << endl;

    // ---- A9. 3D models (Assimp) ----
    cout << "\n========== MODEL LOADING ==========" << endl;

    loadModelFromPaths("table.obj", tableModel);
    loadModelFromPaths("Raqqette_player.obj", racketPlayerModel);
    loadModelFromPaths("raqquette_Computer.obj", racketComputerModel);

    cout << "Table: " << (tableModel.loaded ? "OK" : "NOT LOADED")
        << " | Player racket: " << (racketPlayerModel.loaded ? "OK" : "NOT LOADED")
        << " | Computer racket: " << (racketComputerModel.loaded ? "OK" : "NOT LOADED") << endl;

    if (tableModel.loaded)
        cout << "Table size: " << tableModel.size.x << " x "
        << tableModel.size.y << " x " << tableModel.size.z << endl;

    // ---- A10. Model scales (computed once) ----
    // scale = wanted size / real size of the model
    glm::vec3 tableScale = TABLE_FIT / tableModel.size;
    float playerRacketScale = RACKET_WIDTH / racketPlayerModel.size.x;
    float computerRacketScale = RACKET_WIDTH / racketComputerModel.size.x;

    // ---- A11. Loop variables ----
    float lastFrame = 0.0f;

    int lastRally = -1;              // to update the title only when needed
    GameState lastState = OUT;

    // ============================================================
    // PART B: RENDER LOOP (one pass = one frame)
    // ============================================================

    while (!glfwWindowShouldClose(window))
    {
        // ---- B1. Time: duration of the last frame (dt) ----
        float now = (float)glfwGetTime();
        float dt = now - lastFrame;
        lastFrame = now;

        if (dt > 0.05f)              // avoid huge steps (window drag, lag)
            dt = 0.05f;

        // ---- B2. Update: input, game, lamp, window title ----
        processInput(window, dt);
        updateGame(dt);
        updateLamp(dt);

        if (rally != lastRally || state != lastState)
        {
            updateTitle(window);
            lastRally = rally;
            lastState = state;
        }

        // ---- B3. Clear the screen (background = fog color) ----
        glClearColor(FOG_COLOR.r, FOG_COLOR.g, FOG_COLOR.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader);

        // ---- B4. Shader settings that are the same for the whole frame ----
        setInt("uTexture", 0);              // texture unit 0 = image
        setInt("uSpecTexture", 1);          // texture unit 1 = specular map
        setInt("uSpecMode", specMode);

        setBool("uFogEnabled", fogOn);
        setFloat("uFogDensity", fogDensity);
        setVec3("uFogColor", FOG_COLOR);

        // View matrix (camera) and projection matrix (perspective, 45 degrees).
        glm::mat4 view = getView();
        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
            (float)WIDTH / (float)HEIGHT,
            0.1f, 100.0f);

        setMat4("view", view);
        setMat4("projection", projection);
        setVec3("viewPos", getCameraPos());     // needed for the specular highlight

        // ---- B5. Lamp matrices (world matrix of each level) ----
        glm::mat4 mountWorld = lampMount.worldMatrix();   // level 1
        glm::mat4 headWorld = lampHead.worldMatrix();     // level 1 x 2
        glm::mat4 bulbWorld = lampBulb.worldMatrix();     // level 1 x 2 x 3

        // The light is at the center of the bulb and points "down" in the
        // bulb's frame, so it follows all three swings.
        glm::vec3 lampLightPos = glm::vec3(bulbWorld * glm::vec4(0.0f, -BULB_CORD_LENGTH, 0.0f, 1.0f));
        glm::vec3 lampLightDir = glm::normalize(glm::vec3(bulbWorld * glm::vec4(0.0f, -1.0f, 0.0f, 0.0f)));

        // ---- B6. LIGHT 1: spot (lamp) ----
        float lampPower = lampOn ? LIGHT_INTENSITY : 0.0f;

        setVec3("lightPos", lampLightPos);
        setVec3("lightDir", lampLightDir);
        setVec3("lightColor", LIGHT_COLOR * lampPower);

        setFloat("lightInnerCos", cos(glm::radians(LIGHT_INNER_ANGLE)));
        setFloat("lightOuterCos", cos(glm::radians(LIGHT_OUTER_ANGLE)));

        setFloat("lightConstant", LIGHT_CONSTANT);
        setFloat("lightLinear", LIGHT_LINEAR);
        setFloat("lightQuadratic", LIGHT_QUADRATIC);

        // ---- B7. LIGHT 2: violet neon strip ----
        setVec3("neonColor", NEON_LIGHT_COLOR * NEON_INTENSITY);
        setVec3("neonAtt", NEON_ATTENUATION);
        setFloat("neonY", NEON_Y);
        setFloat("neonExtent", NEON_EXTENT);

        // ---- B8. LIGHT 3: cyan segment running around the table ----
        // Position from the absolute time, so the speed does not depend on the frame rate.
        float runnerHead = now * RUNNER_SPEED;

        // The light is at the center of the bright segment, a bit above it.
        glm::vec3 runnerCenter = framePoint(runnerHead - RUNNER_LENGTH / 2.0f).position;
        glm::vec3 runnerLightPos = runnerCenter + glm::vec3(0.0f, RUNNER_LIGHT_HEIGHT, 0.0f);

        setVec3("moveLightPos", runnerLightPos);
        setVec3("moveLightColor", MOVE_LIGHT_COLOR * MOVE_INTENSITY);
        setVec3("moveAtt", MOVE_ATTENUATION);

        // ========================================================
        // SOLID OBJECTS
        // ========================================================

        // ---- B9. Room: floor and 3 walls ----
        // "uTexFace" = direction of the only face that gets the image
        // (the inner face), so the image is not on the outside of the walls.

        // Floor: texture on the top face (+Y), with its specular map.
        setVec3("uTexFace", glm::vec3(0, 1, 0));
        drawCube(glm::vec3(0, -0.12f, 0), glm::vec3(8, 0.2f, 8),
            COL_GRAY_FLOOR, false, texFloor, texFloorSpec);

        // Back wall: inner face looks toward +Z.
        setVec3("uTexFace", glm::vec3(0, 0, 1));
        drawCube(glm::vec3(0, 2, -4), glm::vec3(8, 4, 0.15f),
            COL_GRAY_WALL, false, texWallBack);

        // Left wall: inner face looks toward +X.
        setVec3("uTexFace", glm::vec3(1, 0, 0));
        drawCube(glm::vec3(-4, 2, 0), glm::vec3(0.15f, 4, 8),
            COL_GRAY_WALL, false, texWallLeft);

        // Right wall: inner face looks toward -X.
        setVec3("uTexFace", glm::vec3(-1, 0, 0));
        drawCube(glm::vec3(4, 2, 0), glm::vec3(0.15f, 4, 8),
            COL_GRAY_WALL, false, texWallRight);

        // No textured face for the rest of the scene.
        setVec3("uTexFace", glm::vec3(0, 0, 0));

        // ---- B10. Violet neon tubes (visible part of light 2) ----
        float neonLength = NEON_EXTENT * 2.0f;

        drawCube(glm::vec3(0, NEON_Y, -NEON_EXTENT),                          // back wall
            glm::vec3(neonLength, NEON_THICKNESS, NEON_THICKNESS), NEON_TUBE_COLOR, true);

        drawCube(glm::vec3(-NEON_EXTENT, NEON_Y, 0),                          // left wall
            glm::vec3(NEON_THICKNESS, NEON_THICKNESS, neonLength), NEON_TUBE_COLOR, true);

        drawCube(glm::vec3(NEON_EXTENT, NEON_Y, 0),                           // right wall
            glm::vec3(NEON_THICKNESS, NEON_THICKNESS, neonLength), NEON_TUBE_COLOR, true);

        // ---- B11. Cyan neon frame (hollow rectangle at table height) ----
        float frameLengthX = FRAME_HALF_X * 2.0f + FRAME_THICKNESS;
        float frameLengthZ = FRAME_HALF_Z * 2.0f + FRAME_THICKNESS;

        glm::vec3 sideAlongX(frameLengthX, FRAME_THICKNESS, FRAME_THICKNESS);
        glm::vec3 sideAlongZ(FRAME_THICKNESS, FRAME_THICKNESS, frameLengthZ);

        drawCube(glm::vec3(0, FRAME_Y, -FRAME_HALF_Z), sideAlongX, FRAME_COLOR, true);   // back
        drawCube(glm::vec3(0, FRAME_Y, FRAME_HALF_Z), sideAlongX, FRAME_COLOR, true);    // front
        drawCube(glm::vec3(-FRAME_HALF_X, FRAME_Y, 0), sideAlongZ, FRAME_COLOR, true);   // left
        drawCube(glm::vec3(FRAME_HALF_X, FRAME_Y, 0), sideAlongZ, FRAME_COLOR, true);    // right

        // The bright segment running around the rectangle.
        drawRunner(runnerHead);

        // ---- B12. Lamp (3 levels, each part drawn in its parent's space) ----

        // Level 1: the cable.
        drawCubePart(mountWorld, glm::vec3(0, -LAMP_CABLE_LENGTH / 2.0f, 0),
            glm::vec3(0.025f, LAMP_CABLE_LENGTH, 0.025f), COL_METAL);

        // Level 2: shade and body, at the end of the cable.
        drawCubePart(headWorld, glm::vec3(0, -0.05f, 0), glm::vec3(0.65f, 0.12f, 0.65f), COL_METAL);
        drawCubePart(headWorld, glm::vec3(0, -0.18f, 0), glm::vec3(0.45f, 0.15f, 0.45f), COL_METAL);

        // Level 3: the cord and the bulb.
        drawCubePart(bulbWorld, glm::vec3(0, -BULB_CORD_LENGTH / 2.0f, 0),
            glm::vec3(0.012f, BULB_CORD_LENGTH, 0.012f), COL_METAL);

        // The bulb glows (emissive) when on, dark gray when off.
        glm::vec3 bulbColor = lampOn ? LIGHT_COLOR : glm::vec3(0.25f);

        drawSpherePart(bulbWorld, glm::vec3(0, -BULB_CORD_LENGTH, 0),
            glm::vec3(0.06f), bulbColor, true);

        // ---- B13. Table ----
        if (tableModel.loaded)
        {
            drawModel(tableModel, glm::vec3(0.0f, TABLE_FIT.y / 2.0f, 0.0f), tableScale, TABLE_ROT);
        }
        else
        {
            // Simple table made of cubes (if the model is missing).
            drawCube(glm::vec3(0, 0.80f, 0), glm::vec3(2.74f, 0.08f, 1.525f), COL_TABLE);   // top

            for (int sx = -1; sx <= 1; sx += 2)          // 4 legs
                for (int sz = -1; sz <= 1; sz += 2)
                    drawCube(glm::vec3(sx * 1.15f, 0.36f, sz * 0.60f),
                        glm::vec3(0.10f, 0.72f, 0.10f), COL_TABLE);

            drawCube(glm::vec3(0, 0.42f, -0.60f), glm::vec3(2.35f, 0.08f, 0.08f), COL_TABLE);   // bars
            drawCube(glm::vec3(0, 0.42f, 0.60f), glm::vec3(2.35f, 0.08f, 0.08f), COL_TABLE);
        }

        // ---- B14. Player racket ----
        if (racketPlayerModel.loaded)
            drawModel(racketPlayerModel, glm::vec3(playerX, RACKET_PLAYER_Y, playerZ),
                glm::vec3(playerRacketScale), RACKET_PLAYER_ROT);
        else
            drawRacket(playerX, playerZ, COL_PLAYER);

        // ---- B15. Computer racket ----
        if (racketComputerModel.loaded)
            drawModel(racketComputerModel, glm::vec3(opponentX, RACKET_COMPUTER_Y, opponentZ),
                glm::vec3(computerRacketScale), RACKET_COMPUTER_ROT);
        else
            drawRacket(opponentX, opponentZ, COL_COMPUTER);

        // ---- B16. Ball ----
        drawSphere(ballPosition, glm::vec3(BALL_RADIUS), COL_BALL);

        // ========================================================
        // TRANSPARENT OBJECTS AND 2D INTERFACE (always last)
        // ========================================================

        // ---- B17. Transparent panels ----
        if (glassOn)
            drawGlassPanels();

        // ---- B18. In-game help panel (on top of everything) ----
        helpOverlay.draw();

        // ---- B19. Finish the frame ----
        glfwSwapBuffers(window);     // show what we just drew
        glfwPollEvents();            // read keyboard and mouse
    }

    // ============================================================
    // PART C: CLEANUP
    // ============================================================

    helpOverlay.release();
    glfwTerminate();

    return 0;
}