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

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "AssimpLoader.h"
#include "TransformNode.h"
#include "HelpOverlay.h"

using namespace std;

// ------------------------------------------------------------
// WINDOW
// ------------------------------------------------------------

const int WIDTH = 1280;
const int HEIGHT = 720;

// ------------------------------------------------------------
// GAME SETTINGS
// ------------------------------------------------------------

const float TABLE_HALF_LENGTH = 1.37f;
const float TABLE_HALF_WIDTH = 0.7625f;

const float BALL_RADIUS = 0.06f;
const float BALL_Y = 0.96f;
const float FLOOR_BALL_Y = 0.04f;

const float RACKET_HALF_X = 0.035f;
const float RACKET_HALF_Z = 0.115f;

const float SERVE_SPEED = 2.0f;
const float MAX_SPEED = 4.5f;
const float SPEED_UP = 1.04f;
const float OPPONENT_REACT = 8.0f;
const float RESPAWN_DELAY = 0.8f;
const float PLAYER_SPEED = 2.4f;
const float HIT_MARGIN = 0.04f;

// ------------------------------------------------------------
// CAMERA SETTINGS (keyboard: arrows = orbit, Q/E = zoom)
// ------------------------------------------------------------

const float CAMERA_TURN_SPEED = 90.0f;    // degrees per second
const float CAMERA_ZOOM_SPEED = 4.0f;     // units per second
const float CAMERA_MIN_DISTANCE = 3.0f;
const float CAMERA_MAX_DISTANCE = 15.0f;
const float CAMERA_MIN_PITCH = -10.0f;
const float CAMERA_MAX_PITCH = 75.0f;

// ------------------------------------------------------------
// LIGHT 1: SPOT (hanging lamp)
// Its position and direction come from the lamp scene graph.
// ------------------------------------------------------------

const glm::vec3 LIGHT_COLOR(1.0f, 0.92f, 0.70f);
const float LIGHT_INTENSITY = 1.7f;       // 1.0 = soft, 2.6 = strong

const float LIGHT_INNER_ANGLE = 38.0f;
const float LIGHT_OUTER_ANGLE = 54.0f;

const float LIGHT_CONSTANT = 1.0f;
const float LIGHT_LINEAR = 0.055f;
const float LIGHT_QUADRATIC = 0.014f;

// ------------------------------------------------------------
// LAMP SCENE GRAPH (3 levels)
//
//   Level 1  lampMount : pivot at the top, holds the cable
//     Level 2  lampHead : shade + body, at the end of the cable
//       Level 3  lampBulb : bulb hanging on a short cord
// ------------------------------------------------------------

const float LAMP_PIVOT_Y = 4.0f;          // top of the cable
const float LAMP_CABLE_LENGTH = 1.1f;     // pivot -> head
const float BULB_JOINT_DROP = 0.25f;      // head origin -> cord attachment
const float BULB_CORD_LENGTH = 0.20f;     // cord length (bulb hangs at its end)

const float SWING1_AMPLITUDE = 6.0f;      // degrees
const float SWING1_SPEED = 1.4f;          // radians per second
const float SWING2_AMPLITUDE = 4.0f;
const float SWING2_SPEED = 2.1f;
const float SWING3_AMPLITUDE = 12.0f;
const float SWING3_SPEED = 3.2f;

// ------------------------------------------------------------
// LIGHT 2: VIOLET NEON STRIP (along the wooden rail of the walls)
// ------------------------------------------------------------

// Height of the strip. If the line is not on the wooden rail of your
// wall textures, change this value (try 1.7 to 2.1).
const float NEON_Y = 1.9f;

// The tubes run along z = -E (back wall), x = -E (left wall), x = +E (right wall).
const float NEON_EXTENT = 3.9f;
const float NEON_THICKNESS = 0.04f;

const glm::vec3 NEON_LIGHT_COLOR(0.70f, 0.25f, 1.00f);   // violet light
const float NEON_INTENSITY = 1.4f;
const glm::vec3 NEON_TUBE_COLOR(0.85f, 0.45f, 1.00f);    // visible tube
const glm::vec3 NEON_ATTENUATION(1.0f, 1.5f, 3.0f);      // constant, linear, quadratic

// ------------------------------------------------------------
// LIGHT 3: CYAN NEON FRAME + RUNNING SEGMENT
// A hollow rectangle at table height, close to the table.
// A bright segment of the same shape runs around it, and the
// cyan light follows the center of that segment.
// ------------------------------------------------------------

const float FRAME_GAP = 0.10f;                              // space between table and frame
const float FRAME_HALF_X = TABLE_HALF_LENGTH + FRAME_GAP;   // half length of the rectangle
const float FRAME_HALF_Z = TABLE_HALF_WIDTH + FRAME_GAP;    // half width of the rectangle
const float FRAME_Y = 0.82f;                                // table top is at 0.84
const float FRAME_THICKNESS = 0.03f;

const float RUNNER_LENGTH = 0.80f;        // length of the bright segment
const int   RUNNER_PIECES = 14;           // small pieces that follow the path (corners)
const float RUNNER_SPEED = 1.5f;          // units per second along the rectangle
const float RUNNER_LIGHT_HEIGHT = 0.12f;  // the light is a bit above the segment

const glm::vec3 FRAME_COLOR(0.10f, 0.60f, 0.75f);        // dim cyan tube
const glm::vec3 RUNNER_COLOR(0.75f, 1.00f, 1.00f);       // bright segment
const glm::vec3 MOVE_LIGHT_COLOR(0.20f, 0.85f, 1.00f);
const float MOVE_INTENSITY = 1.5f;                       // moving cyan light strength
const glm::vec3 MOVE_ATTENUATION(1.0f, 0.22f, 0.26f);    // constant, linear, quadratic

// ------------------------------------------------------------
// FOG (advanced technique A2)
// ------------------------------------------------------------

const glm::vec3 FOG_COLOR(0.08f, 0.06f, 0.12f);   // also the background color
const float FOG_DEFAULT_DENSITY = 0.05f;
const float FOG_MAX_DENSITY = 0.30f;
const float FOG_CHANGE_SPEED = 0.06f;             // density change per second (R / T)

// ------------------------------------------------------------
// TRANSPARENT GLASS PANELS (advanced technique A3)
//
// Three glass screens standing on the floor around the cyan frame,
// like the glass of a small arena around the table:
//   - one behind the player's end of the table (violet, like the wall neon)
//   - one behind the computer's end of the table (cyan, like the frame)
//   - one along the back long side (amber, like the lamp)
// The front side stays open. Their positions follow the cyan frame.
// ------------------------------------------------------------

const float GLASS_OFFSET = 0.20f;       // distance between the cyan frame and the glass
const float GLASS_HEIGHT = 1.30f;       // the glass stands on the floor
const float GLASS_THICKNESS = 0.03f;
const float GLASS_ALPHA = 0.28f;        // 0 = invisible, 1 = opaque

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
    {
        glm::vec3(-GLASS_X, GLASS_HEIGHT / 2.0f, 0.0f),
        glm::vec3(GLASS_THICKNESS, GLASS_HEIGHT, GLASS_Z * 2.0f),
        glm::vec3(0.75f, 0.35f, 1.00f),
        GLASS_ALPHA
    },

    // computer's end (cyan)
    {
        glm::vec3(GLASS_X, GLASS_HEIGHT / 2.0f, 0.0f),
        glm::vec3(GLASS_THICKNESS, GLASS_HEIGHT, GLASS_Z * 2.0f),
        glm::vec3(0.30f, 0.90f, 1.00f),
        GLASS_ALPHA
    },

    // back long side (amber)
    {
        glm::vec3(0.0f, GLASS_HEIGHT / 2.0f, -GLASS_Z),
        glm::vec3(GLASS_X * 2.0f, GLASS_HEIGHT, GLASS_THICKNESS),
        glm::vec3(1.00f, 0.70f, 0.30f),
        GLASS_ALPHA
    }
};

// ------------------------------------------------------------
// COLORS
// ------------------------------------------------------------

const bool USE_COLORS = true;

const glm::vec3 COL_DEFAULT(0.65f);

const glm::vec3 COL_GRAY_FLOOR(0.65f);
const glm::vec3 COL_GRAY_WALL(0.65f);
const glm::vec3 COL_METAL(0.65f);

const glm::vec3 COL_TABLE(0.10f, 0.25f, 0.75f);
const glm::vec3 COL_PLAYER(0.85f, 0.10f, 0.10f);
const glm::vec3 COL_COMPUTER(0.08f, 0.08f, 0.08f);
const glm::vec3 COL_BALL(1.00f, 0.85f, 0.10f);

// ------------------------------------------------------------
// MODEL SETTINGS
// ------------------------------------------------------------

// Table dimensions after fitting.
// The model's long Z axis is rotated into the world X axis.
const glm::vec3 TABLE_FIT(1.525f, 0.84f, 2.74f);
const glm::vec3 TABLE_ROT(0.0f, 90.0f, 0.0f);

const float RACKET_WIDTH = 0.20f;

const float RACKET_PLAYER_Y = 0.96f;
const float RACKET_COMPUTER_Y = 0.92f;

const glm::vec3 RACKET_PLAYER_ROT(0.0f, 90.0f, 0.0f);
const glm::vec3 RACKET_COMPUTER_ROT(0.0f, 90.0f, 0.0f);

// ------------------------------------------------------------
// GAME STATE
// ------------------------------------------------------------

enum GameState
{
    WAITING,
    PLAYING,
    OUT
};

GameState state = WAITING;

// Camera
float cameraYaw = 52.0f;
float cameraPitch = 22.0f;
float cameraDistance = 8.0f;

glm::vec3 cameraTarget(0.0f, 0.5f, 0.0f);

// Mouse
float lastMouseX = WIDTH / 2.0f;
float lastMouseY = HEIGHT / 2.0f;
bool firstMouse = true;

// Rackets
float playerX = -1.05f;
float playerZ = 0.0f;

float opponentX = 1.05f;
float opponentZ = 0.0f;

// Ball
glm::vec3 ballStart(0.0f, BALL_Y, 0.0f);
glm::vec3 ballPosition = ballStart;
glm::vec3 ballVelocity(0.0f);

float outTimer = 0.0f;

// Score
int rally = 0;
int bestRally = 0;

int sphereCount = 0;

// Lamp (scene graph) and its switches
TransformNode lampMount;    // level 1
TransformNode lampHead;     // level 2 (child of lampMount)
TransformNode lampBulb;     // level 3 (child of lampHead)

bool lampOn = true;
bool lampSwing = true;
float swingTime = 0.0f;     // only advances while the lamp swings

// Fog, glass panels, specular map display
bool fogOn = true;
float fogDensity = FOG_DEFAULT_DENSITY;
bool glassOn = true;
int specMode = 0;           // 0 = normal, 1 = map ignored, 2 = map displayed

// Alpha used by the next draw call (1 = opaque)
float gAlpha = 1.0f;

// Key edge detection (one action per key press)
bool hKeyWasDown = false;
bool lKeyWasDown = false;
bool gKeyWasDown = false;
bool fKeyWasDown = false;
bool oKeyWasDown = false;
bool vKeyWasDown = false;

// In-game help panel (key H)
HelpOverlay helpOverlay;

// Textures
unsigned int texFloor = 0;
unsigned int texFloorSpec = 0;   // specular map of the floor
unsigned int texWallBack = 0;
unsigned int texWallLeft = 0;
unsigned int texWallRight = 0;

// Models
Model tableModel;
Model racketPlayerModel;
Model racketComputerModel;

// ------------------------------------------------------------
// FILE CHECKING AND MODEL LOADING
// ------------------------------------------------------------

bool fileExists(const string& path)
{
    ifstream file(path, ios::binary);
    return file.good();
}

bool loadModelFromPaths(const string& filename, Model& model)
{
    vector<string> paths =
    {
        "assets/" + filename,
        "../assets/" + filename,
        "../../assets/" + filename,
        "Assets/" + filename,
        "../Assets/" + filename
    };

    cout << "\nSearching for model: " << filename << endl;

    for (const string& path : paths)
    {
        if (!fileExists(path))
            continue;

        cout << "Found file: " << path << endl;

        if (chargerModele(path, model))
        {
            cout << "SUCCESS: " << filename << endl;
            return true;
        }

        cout << "Assimp could not load: " << path << endl;
    }

    cout << "ERROR: Could not find or load " << filename << endl;
    cout << "Check your assets folder and Visual Studio working directory."
        << endl;

    return false;
}

// Safe component-wise division.
// Prevents invalid scale if a model has a zero dimension.
glm::vec3 safeDivide(glm::vec3 target, glm::vec3 dimensions)
{
    const float EPSILON = 0.00001f;

    return glm::vec3(
        fabs(dimensions.x) > EPSILON ? target.x / dimensions.x : 1.0f,
        fabs(dimensions.y) > EPSILON ? target.y / dimensions.y : 1.0f,
        fabs(dimensions.z) > EPSILON ? target.z / dimensions.z : 1.0f
    );
}

// Safe uniform scaling for rackets.
float safeRacketScale(const Model& model)
{
    if (fabs(model.size.x) < 0.00001f)
    {
        cout << "WARNING: Racket model has an invalid X dimension."
            << endl;
        return 1.0f;
    }

    return RACKET_WIDTH / model.size.x;
}

// ------------------------------------------------------------
// SHADERS
// ------------------------------------------------------------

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

unsigned int makeShader(unsigned int type, string source)
{
    unsigned int shader = glCreateShader(type);

    const char* code = source.c_str();

    glShaderSource(shader, 1, &code, NULL);
    glCompileShader(shader);

    int ok = 0;
    char log[512];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

    if (!ok)
    {
        glGetShaderInfoLog(shader, 512, NULL, log);
        cout << "Shader error: " << log << endl;
    }

    return shader;
}

unsigned int makeProgram()
{
    unsigned int vs = makeShader(
        GL_VERTEX_SHADER,
        readFile("shaders/base.vert")
    );

    unsigned int fs = makeShader(
        GL_FRAGMENT_SHADER,
        readFile("shaders/base.frag")
    );

    unsigned int program = glCreateProgram();

    glAttachShader(program, vs);
    glAttachShader(program, fs);

    glLinkProgram(program);

    int ok = 0;
    char log[512];

    glGetProgramiv(program, GL_LINK_STATUS, &ok);

    if (!ok)
    {
        glGetProgramInfoLog(program, 512, NULL, log);
        cout << "Program link error: " << log << endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

// ------------------------------------------------------------
// SHADER HELPERS
// ------------------------------------------------------------

void setVec3(unsigned int shader, const char* name, glm::vec3 value)
{
    glUniform3fv(
        glGetUniformLocation(shader, name),
        1,
        glm::value_ptr(value)
    );
}

void setFloat(unsigned int shader, const char* name, float value)
{
    glUniform1f(
        glGetUniformLocation(shader, name),
        value
    );
}

void setBool(unsigned int shader, const char* name, bool value)
{
    glUniform1i(
        glGetUniformLocation(shader, name),
        value ? 1 : 0
    );
}

void setInt(unsigned int shader, const char* name, int value)
{
    glUniform1i(
        glGetUniformLocation(shader, name),
        value
    );
}

// ------------------------------------------------------------
// TEXTURES
// ------------------------------------------------------------

unsigned int loadTexture(const char* path)
{
    stbi_set_flip_vertically_on_load(true);

    int width, height, channels;

    unsigned char* data = stbi_load(
        path,
        &width,
        &height,
        &channels,
        0
    );

    if (!data)
    {
        cout << "Texture not found: " << path << endl;
        return 0;
    }

    // Gray + alpha images (2 channels) are not handled by OpenGL
    // the way we upload them: reload them as RGB.
    if (channels == 2)
    {
        stbi_image_free(data);

        data = stbi_load(path, &width, &height, &channels, 3);
        channels = 3;

        if (!data)
        {
            cout << "Texture not found: " << path << endl;
            return 0;
        }
    }

    GLenum format = GL_RGB;

    if (channels == 1)
        format = GL_RED;
    else if (channels == 3)
        format = GL_RGB;
    else if (channels == 4)
        format = GL_RGBA;

    unsigned int texture;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        format,
        width,
        height,
        0,
        format,
        GL_UNSIGNED_BYTE,
        data
    );

    // Mipmap pyramid for every texture.
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    stbi_image_free(data);

    cout << "Texture loaded: " << path
        << " (" << width << "x" << height
        << ", " << channels << " channel(s))" << endl;

    return texture;
}

// Looks for a texture in several folders, like the models.
// This finds the image even if the build folder has an old copy of assets/.
unsigned int loadTextureFromPaths(const string& filename)
{
    vector<string> folders =
    {
        "assets/",
        "../assets/",
        "../../assets/",
        "../../../assets/",
        "../../../../assets/",
        "Assets/"
    };

    for (const string& folder : folders)
    {
        string path = folder + filename;

        if (!fileExists(path))
            continue;

        unsigned int texture = loadTexture(path.c_str());

        if (texture != 0)
            return texture;
    }

    cout << "ERROR: texture not found anywhere: " << filename << endl;

    return 0;
}

// ------------------------------------------------------------
// CUBE GEOMETRY
// ------------------------------------------------------------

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

// ------------------------------------------------------------
// VAO CREATION
// ------------------------------------------------------------

unsigned int makeVAO(float* data, int size)
{
    unsigned int VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        size,
        data,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        8 * sizeof(float), (void*)0
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        8 * sizeof(float),
        (void*)(3 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE,
        8 * sizeof(float),
        (void*)(6 * sizeof(float))
    );
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    return VAO;
}

// ------------------------------------------------------------
// SPHERE
// ------------------------------------------------------------

unsigned int makeSphere()
{
    vector<float> vertices;

    int sectors = 24;
    int stacks = 16;

    float PI = 3.14159265f;

    for (int i = 0; i < stacks; i++)
    {
        float a1 = PI * i / stacks;
        float a2 = PI * (i + 1) / stacks;

        for (int j = 0; j < sectors; j++)
        {
            float b1 = 2 * PI * j / sectors;
            float b2 = 2 * PI * (j + 1) / sectors;

            glm::vec3 p1(
                sin(a1) * cos(b1),
                cos(a1),
                sin(a1) * sin(b1)
            );

            glm::vec3 p2(
                sin(a2) * cos(b1),
                cos(a2),
                sin(a2) * sin(b1)
            );

            glm::vec3 p3(
                sin(a2) * cos(b2),
                cos(a2),
                sin(a2) * sin(b2)
            );

            glm::vec3 p4(
                sin(a1) * cos(b2),
                cos(a1),
                sin(a1) * sin(b2)
            );

            glm::vec3 points[6] =
            {
                p1, p2, p3,
                p1, p3, p4
            };

            for (int k = 0; k < 6; k++)
            {
                vertices.push_back(points[k].x);
                vertices.push_back(points[k].y);
                vertices.push_back(points[k].z);

                vertices.push_back(points[k].x);
                vertices.push_back(points[k].y);
                vertices.push_back(points[k].z);

                vertices.push_back(0.0f);
                vertices.push_back(0.0f);
            }
        }
    }

    sphereCount = (int)vertices.size() / 8;

    return makeVAO(
        vertices.data(),
        (int)(vertices.size() * sizeof(float))
    );
}

// ------------------------------------------------------------
// DRAWING
// ------------------------------------------------------------

void drawMatrix(
    unsigned int shader,
    unsigned int VAO,
    int count,
    glm::mat4 model,
    glm::vec3 color,
    bool emissive = false,
    unsigned int texture = 0,
    unsigned int specTexture = 0
)
{
    if (!USE_COLORS)
        color = COL_DEFAULT;

    glUniformMatrix4fv(
        glGetUniformLocation(shader, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    setVec3(shader, "uColor", color);
    setFloat(shader, "uAlpha", gAlpha);
    setBool(shader, "uEmissive", emissive);

    // Diffuse map on texture unit 0.
    if (texture != 0)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);

        glUniform1i(
            glGetUniformLocation(shader, "uTexture"),
            0
        );

        setBool(shader, "uUseTexture", true);
    }
    else
    {
        setBool(shader, "uUseTexture", false);
    }

    // Specular map on texture unit 1.
    if (specTexture != 0)
    {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specTexture);

        glUniform1i(
            glGetUniformLocation(shader, "uSpecTexture"),
            1
        );

        setBool(shader, "uUseSpec", true);
    }
    else
    {
        setBool(shader, "uUseSpec", false);
    }

    glActiveTexture(GL_TEXTURE0);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, count);
}

void draw(
    unsigned int shader,
    unsigned int VAO,
    int count,
    glm::vec3 pos,
    glm::vec3 scale,
    glm::vec3 color,
    bool emissive = false,
    unsigned int texture = 0,
    unsigned int specTexture = 0
)
{
    glm::mat4 model(1.0f);

    model = glm::translate(model, pos);
    model = glm::scale(model, scale);

    drawMatrix(
        shader,
        VAO,
        count,
        model,
        color,
        emissive,
        texture,
        specTexture
    );
}

// Draws a shape placed relative to a parent matrix (used by the lamp):
// the shape is translated and scaled in the parent's local space.
void drawPart(
    unsigned int shader,
    unsigned int VAO,
    int count,
    const glm::mat4& parentMatrix,
    glm::vec3 localPos,
    glm::vec3 localScale,
    glm::vec3 color,
    bool emissive = false
)
{
    glm::mat4 model = parentMatrix;

    model = glm::translate(model, localPos);
    model = glm::scale(model, localScale);

    drawMatrix(
        shader,
        VAO,
        count,
        model,
        color,
        emissive
    );
}

glm::mat4 rotationMatrix(glm::vec3 rotation)
{
    glm::mat4 r(1.0f);

    r = glm::rotate(
        r,
        glm::radians(rotation.y),
        glm::vec3(0, 1, 0)
    );

    r = glm::rotate(
        r,
        glm::radians(rotation.x),
        glm::vec3(1, 0, 0)
    );

    r = glm::rotate(
        r,
        glm::radians(rotation.z),
        glm::vec3(0, 0, 1)
    );

    return r;
}

// Draw a centered Assimp model.
// The order is important:
// translate to world position
// rotate
// scale
// move the original model center to the origin
void drawModel(
    unsigned int shader,
    const Model& modelData,
    glm::vec3 pos,
    glm::vec3 scale,
    glm::vec3 rotation
)
{
    if (!modelData.loaded || modelData.parts.empty())
        return;

    glm::mat4 model(1.0f);

    model = glm::translate(model, pos);
    model = model * rotationMatrix(rotation);
    model = glm::scale(model, scale);
    model = glm::translate(model, -modelData.center);

    for (const SubMesh& part : modelData.parts)
    {
        if (part.mesh == nullptr)
            continue;

        int vertexCount = (int)part.mesh->sommets.size();

        if (vertexCount <= 0)
            continue;

        drawMatrix(
            shader,
            part.mesh->identifiantVAO(),
            vertexCount,
            model,
            part.color
        );
    }

    glBindVertexArray(0);
}

// ------------------------------------------------------------
// FALLBACK RACKET
// ------------------------------------------------------------

void drawRacket(
    unsigned int shader,
    unsigned int cube,
    float x,
    float z,
    glm::vec3 color
)
{
    draw(
        shader, cube, 36,
        glm::vec3(x, 0.98f, z),
        glm::vec3(0.07f, 0.20f, 0.23f),
        color
    );

    draw(
        shader, cube, 36,
        glm::vec3(x, 0.82f, z),
        glm::vec3(0.055f, 0.12f, 0.075f),
        color
    );
}

// ------------------------------------------------------------
// CYAN FRAME PATH
// ------------------------------------------------------------

struct PathPoint
{
    glm::vec3 position;
    bool alongX;          // true if this side of the rectangle runs along x
};

// Point of the rectangle reached after travelling "distance" along its perimeter.
PathPoint framePoint(float distance)
{
    float lengthX = FRAME_HALF_X * 2.0f;
    float lengthZ = FRAME_HALF_Z * 2.0f;
    float perimeter = 2.0f * (lengthX + lengthZ);

    float s = fmod(distance, perimeter);

    if (s < 0.0f)
        s += perimeter;

    PathPoint p;

    // Side 1: back, going toward +x.
    if (s < lengthX)
    {
        p.position = glm::vec3(-FRAME_HALF_X + s, FRAME_Y, -FRAME_HALF_Z);
        p.alongX = true;
        return p;
    }

    s -= lengthX;

    // Side 2: right, going toward +z.
    if (s < lengthZ)
    {
        p.position = glm::vec3(FRAME_HALF_X, FRAME_Y, -FRAME_HALF_Z + s);
        p.alongX = false;
        return p;
    }

    s -= lengthZ;

    // Side 3: front, going toward -x.
    if (s < lengthX)
    {
        p.position = glm::vec3(FRAME_HALF_X - s, FRAME_Y, FRAME_HALF_Z);
        p.alongX = true;
        return p;
    }

    s -= lengthX;

    // Side 4: left, going toward -z.
    p.position = glm::vec3(-FRAME_HALF_X, FRAME_Y, FRAME_HALF_Z - s);
    p.alongX = false;
    return p;
}

// The bright segment: small pieces placed one behind the other along the
// rectangle, so the segment follows the corners.
void drawRunner(unsigned int shader, unsigned int cube, float headDistance)
{
    float step = RUNNER_LENGTH / (float)RUNNER_PIECES;
    float t = FRAME_THICKNESS * 1.6f;   // a bit thicker than the tube

    for (int i = 0; i < RUNNER_PIECES; i++)
    {
        PathPoint p = framePoint(headDistance - i * step);

        glm::vec3 scale = p.alongX
            ? glm::vec3(step * 1.4f, t, t)
            : glm::vec3(t, t, step * 1.4f);

        draw(shader, cube, 36, p.position, scale, RUNNER_COLOR, true);
    }
}

// ------------------------------------------------------------
// GAME LOGIC
// ------------------------------------------------------------

float randomRange(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

void updateTitle(GLFWwindow* window)
{
    char title[160];

    if (state == WAITING)
    {
        snprintf(
            title,
            sizeof(title),
            "Ping Pong a la Royale | Echange: %d | Record: %d | ESPACE pour servir | H = aide",
            rally,
            bestRally
        );
    }
    else
    {
        snprintf(
            title,
            sizeof(title),
            "Ping Pong a la Royale | Echange: %d | Record: %d",
            rally,
            bestRally
        );
    }

    glfwSetWindowTitle(window, title);
}

void respawnBall()
{
    ballPosition = ballStart;
    ballVelocity = glm::vec3(0.0f);

    outTimer = 0.0f;
    state = WAITING;

    rally = 0;
}

void serveBall()
{
    ballPosition = ballStart;

    ballVelocity = glm::vec3(
        SERVE_SPEED,
        0.0f,
        0.0f
    );

    rally = 0;
    state = PLAYING;
}

void updateGame(float dt)
{
    // Computer racket follows the ball.
    float target = 0.0f;

    if (state == PLAYING && ballVelocity.x > 0.0f)
        target = ballPosition.z;

    opponentZ +=
        (target - opponentZ) *
        glm::min(1.0f, OPPONENT_REACT * dt);

    opponentZ = glm::clamp(
        opponentZ,
        -0.65f,
        0.65f
    );

    // Waiting for serve.
    if (state == WAITING)
    {
        ballPosition = ballStart;
        return;
    }

    // Ball on the floor.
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

    // Move ball.
    ballPosition.x += ballVelocity.x * dt;
    ballPosition.z += ballVelocity.z * dt;

    ballPosition.y = BALL_Y;

    // Side bounces.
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

    // Computer racket collision.
    if (
        ballVelocity.x > 0.0f &&
        ballPosition.x + BALL_RADIUS >= opponentX - RACKET_HALF_X
        )
    {
        ballPosition.x =
            opponentX - RACKET_HALF_X - BALL_RADIUS;

        float speed = glm::min(
            glm::abs(ballVelocity.x) * SPEED_UP,
            MAX_SPEED
        );

        ballVelocity.x = -speed;
        ballVelocity.z = randomRange(-0.9f, 0.9f);
    }

    // Player racket collision.
    if (
        ballVelocity.x < 0.0f &&
        ballPosition.x - BALL_RADIUS <= playerX + RACKET_HALF_X &&
        ballPosition.x + BALL_RADIUS >= playerX - RACKET_HALF_X &&
        glm::abs(ballPosition.z - playerZ) <=
        RACKET_HALF_Z + BALL_RADIUS + HIT_MARGIN
        )
    {
        ballPosition.x =
            playerX + RACKET_HALF_X + BALL_RADIUS;

        float speed = glm::min(
            glm::abs(ballVelocity.x) * SPEED_UP,
            MAX_SPEED
        );

        ballVelocity.x = speed;

        float offset = ballPosition.z - playerZ;

        ballVelocity.z = glm::clamp(
            offset * 6.0f,
            -1.8f,
            1.8f
        );

        rally++;

        if (rally > bestRally)
            bestRally = rally;
    }

    // Player missed the ball.
    if (ballPosition.x < -TABLE_HALF_LENGTH)
    {
        state = OUT;

        outTimer = 0.0f;

        ballVelocity.x *= 0.3f;
        ballVelocity.y = 0.0f;
    }
}

// Animates the lamp scene graph. Each level has its own swing;
// the matrices are composed by TransformNode::worldMatrix().
void updateLamp(float dt)
{
    if (lampSwing)
        swingTime += dt;

    // Level 1: the whole lamp swings around its pivot (left / right).
    lampMount.rotation.z =
        SWING1_AMPLITUDE * sin(swingTime * SWING1_SPEED);

    // Level 2: the head tilts a little around the end of the cable (front / back).
    lampHead.rotation.x =
        SWING2_AMPLITUDE * sin(swingTime * SWING2_SPEED + 1.0f);

    // Level 3: the bulb swings on its cord.
    lampBulb.rotation.z =
        SWING3_AMPLITUDE * sin(swingTime * SWING3_SPEED + 2.0f);
}

// ------------------------------------------------------------
// CAMERA
// ------------------------------------------------------------

glm::vec3 getCameraPos()
{
    float yaw = glm::radians(cameraYaw);
    float pitch = glm::radians(cameraPitch);

    glm::vec3 pos;

    pos.x = cameraTarget.x +
        cameraDistance * cos(pitch) * sin(yaw);

    pos.y = cameraTarget.y +
        cameraDistance * sin(pitch);

    pos.z = cameraTarget.z +
        cameraDistance * cos(pitch) * cos(yaw);

    return pos;
}

glm::mat4 getView()
{
    return glm::lookAt(
        getCameraPos(),
        cameraTarget,
        glm::vec3(0, 1, 0)
    );
}

void mouse_callback(
    GLFWwindow* window,
    double xpos,
    double ypos
)
{
    if (firstMouse)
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

    cameraPitch = glm::clamp(
        cameraPitch,
        CAMERA_MIN_PITCH,
        CAMERA_MAX_PITCH
    );
}

void scroll_callback(
    GLFWwindow* window,
    double xoffset,
    double yoffset
)
{
    cameraDistance -= (float)yoffset * 0.4f;

    cameraDistance = glm::clamp(
        cameraDistance,
        CAMERA_MIN_DISTANCE,
        CAMERA_MAX_DISTANCE
    );
}

// ------------------------------------------------------------
// TRANSPARENT PANELS
// Drawn AFTER everything opaque, from the farthest to the nearest.
// Blending mixes each panel with what is already on screen, so the
// order matters. Depth writing is off so a panel does not hide the
// panels behind it.
// ------------------------------------------------------------

void drawGlassPanels(unsigned int shader, unsigned int cube)
{
    glm::vec3 cam = getCameraPos();

    // pointers to the panels, sorted from the farthest to the nearest
    vector<const GlassPanel*> order;

    for (int i = 0; i < 3; i++)
        order.push_back(&GLASS_PANELS[i]);

    sort(
        order.begin(),
        order.end(),
        [&cam](const GlassPanel* a, const GlassPanel* b)
        {
            return glm::distance(cam, a->position) >
                glm::distance(cam, b->position);
        }
    );

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (const GlassPanel* panel : order)
    {
        gAlpha = panel->alpha;

        draw(
            shader, cube, 36,
            panel->position,
            panel->scale,
            panel->color
        );
    }

    gAlpha = 1.0f;

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// ------------------------------------------------------------
// INPUT
// ------------------------------------------------------------

// The list of commands. It is used by the console AND by the in-game panel,
// so both always show the same keys.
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

// Prints the list of commands in the console (key H, also at startup).
void printCommands()
{
    cout << "\n=========== COMMANDES ===========" << endl;

    for (const Command& c : COMMANDS)
        cout << c.keys << " : " << c.action << endl;

    cout << AZERTY_NOTE << endl;
    cout << "=================================\n" << endl;
}

// True only on the frame where the key goes from released to pressed.
bool keyJustPressed(GLFWwindow* window, int key, bool& wasDown)
{
    bool down = (glfwGetKey(window, key) == GLFW_PRESS);
    bool pressed = down && !wasDown;

    wasDown = down;

    return pressed;
}

void processInput(GLFWwindow* window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Serve with SPACE.
    if (
        glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS &&
        state == WAITING
        )
    {
        serveBall();
    }

    // H: list of commands in the console (every press) and show / hide
    // the in-game help panel.
    if (keyJustPressed(window, GLFW_KEY_H, hKeyWasDown))
    {
        helpOverlay.toggle();
        printCommands();
    }

    // L: lamp on / off.
    if (keyJustPressed(window, GLFW_KEY_L, lKeyWasDown))
    {
        lampOn = !lampOn;
        cout << "Lampe : " << (lampOn ? "allumee" : "eteinte") << endl;
    }

    // G: stop / resume the lamp swing.
    if (keyJustPressed(window, GLFW_KEY_G, gKeyWasDown))
    {
        lampSwing = !lampSwing;
        cout << "Balancement de la lampe : "
            << (lampSwing ? "actif" : "arrete") << endl;
    }

    // F: fog on / off.
    if (keyJustPressed(window, GLFW_KEY_F, fKeyWasDown))
    {
        fogOn = !fogOn;
        cout << "Brouillard : " << (fogOn ? "actif" : "coupe")
            << " (densite " << fogDensity << ")" << endl;
    }

    // O: transparent panels on / off.
    if (keyJustPressed(window, GLFW_KEY_O, oKeyWasDown))
    {
        glassOn = !glassOn;
        cout << "Panneaux transparents : "
            << (glassOn ? "affiches" : "caches") << endl;
    }

    // V: specular map display (0 normal, 1 ignored, 2 displayed).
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

    // R / T: less / more fog (multiplied by the frame duration).
    float fogStep = FOG_CHANGE_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        fogDensity -= fogStep;

    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS)
        fogDensity += fogStep;

    fogDensity = glm::clamp(fogDensity, 0.0f, FOG_MAX_DENSITY);

    // ---- Player racket: W A S D ----
    float move = PLAYER_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        playerZ -= move;

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        playerZ += move;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        playerX += move;

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        playerX -= move;

    playerZ = glm::clamp(
        playerZ,
        -0.65f,
        0.65f
    );

    playerX = glm::clamp(
        playerX,
        -1.20f,
        -0.78f
    );

    // ---- Camera: arrow keys orbit around the table ----
    float turn = CAMERA_TURN_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        cameraYaw -= turn;

    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        cameraYaw += turn;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        cameraPitch += turn;

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        cameraPitch -= turn;

    cameraPitch = glm::clamp(
        cameraPitch,
        CAMERA_MIN_PITCH,
        CAMERA_MAX_PITCH
    );

    // ---- Camera zoom: Q = closer, E = farther ----
    float zoom = CAMERA_ZOOM_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        cameraDistance -= zoom;

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        cameraDistance += zoom;

    cameraDistance = glm::clamp(
        cameraDistance,
        CAMERA_MIN_DISTANCE,
        CAMERA_MAX_DISTANCE
    );
}

// ------------------------------------------------------------
// MAIN
// ------------------------------------------------------------

int main()
{
    srand((unsigned int)time(NULL));

    // Initialize GLFW.
    if (!glfwInit())
    {
        cout << "Failed to initialize GLFW." << endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    GLFWwindow* window = glfwCreateWindow(
        WIDTH,
        HEIGHT,
        "Ping Pong a la Royale",
        NULL,
        NULL
    );

    if (window == NULL)
    {
        cout << "Failed to create window." << endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Initialize GLAD.
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD." << endl;
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, WIDTH, HEIGHT);

    glEnable(GL_DEPTH_TEST);

    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glfwSetInputMode(
        window,
        GLFW_CURSOR,
        GLFW_CURSOR_DISABLED
    );

    cout << "\n====================================" << endl;
    cout << "PING PONG A LA ROYALE" << endl;
    cout << "====================================" << endl;

    printCommands();

    // --------------------------------------------------------
    // LAMP SCENE GRAPH: mount -> head -> bulb
    // --------------------------------------------------------

    // Level 1: pivot at the top, child of the world.
    lampMount.position = glm::vec3(0.0f, LAMP_PIVOT_Y, 0.0f);

    // Level 2: at the end of the cable, child of lampMount.
    lampHead.parent = &lampMount;
    lampHead.position = glm::vec3(0.0f, -LAMP_CABLE_LENGTH, 0.0f);

    // Level 3: cord attachment under the head, child of lampHead.
    lampBulb.parent = &lampHead;
    lampBulb.position = glm::vec3(0.0f, -BULB_JOINT_DROP, 0.0f);

    // Create shader and basic geometry.
    unsigned int shader = makeProgram();

    unsigned int cube = makeVAO(
        cubeVertices,
        sizeof(cubeVertices)
    );

    unsigned int sphere = makeSphere();

    // In-game help ("how to play"), built from the same list as the console.
    vector<string> helpLines;

    for (const Command& c : COMMANDS)
        helpLines.push_back(string(c.keys) + " : " + c.action);

    helpLines.push_back(AZERTY_NOTE);

    helpOverlay.init(WIDTH, HEIGHT, "HOW TO PLAY", helpLines);

    // Load room textures (searched in several folders).
    cout << "\n========== TEXTURE LOADING ==========" << endl;

    texFloor = loadTextureFromPaths("floor.png");
    texFloorSpec = loadTextureFromPaths("floor_spec.png");
    texWallBack = loadTextureFromPaths("wall_back.png");
    texWallLeft = loadTextureFromPaths("wall_left.png");
    texWallRight = loadTextureFromPaths("wall_right.png");

    cout << "Specular map of the floor: "
        << (texFloorSpec != 0 ? "LOADED" : "MISSING") << endl;

    // --------------------------------------------------------
    // LOAD MODELS
    // --------------------------------------------------------

    cout << "\n========== MODEL LOADING ==========" << endl;

    loadModelFromPaths(
        "table.obj",
        tableModel
    );

    loadModelFromPaths(
        "Raqqette_player.obj",
        racketPlayerModel
    );

    loadModelFromPaths(
        "raqquette_Computer.obj",
        racketComputerModel
    );

    cout << "\n========== MODEL SUMMARY ==========" << endl;

    cout << "Table loaded: "
        << (tableModel.loaded ? "YES" : "NO") << endl;

    if (tableModel.loaded)
    {
        cout << "Table dimensions: "
            << tableModel.size.x << " x "
            << tableModel.size.y << " x "
            << tableModel.size.z << endl;

        cout << "Table center: "
            << tableModel.center.x << ", "
            << tableModel.center.y << ", "
            << tableModel.center.z << endl;
    }

    cout << "Player racket loaded: "
        << (racketPlayerModel.loaded ? "YES" : "NO") << endl;

    if (racketPlayerModel.loaded)
    {
        cout << "Player racket dimensions: "
            << racketPlayerModel.size.x << " x "
            << racketPlayerModel.size.y << " x "
            << racketPlayerModel.size.z << endl;
    }

    cout << "Computer racket loaded: "
        << (racketComputerModel.loaded ? "YES" : "NO") << endl;

    if (racketComputerModel.loaded)
    {
        cout << "Computer racket dimensions: "
            << racketComputerModel.size.x << " x "
            << racketComputerModel.size.y << " x "
            << racketComputerModel.size.z << endl;
    }

    cout << "====================================\n" << endl;

    // Precalculate safe model scales.
    glm::vec3 tableScale = safeDivide(
        TABLE_FIT,
        tableModel.size
    );

    float playerRacketScale =
        safeRacketScale(racketPlayerModel);

    float computerRacketScale =
        safeRacketScale(racketComputerModel);

    float lastFrame = 0.0f;

    int lastRally = -1;
    GameState lastState = OUT;

    // --------------------------------------------------------
    // GAME LOOP
    // --------------------------------------------------------

    while (!glfwWindowShouldClose(window))
    {
        float now = (float)glfwGetTime();

        float dt = now - lastFrame;
        lastFrame = now;

        if (dt > 0.05f)
            dt = 0.05f;

        processInput(window, dt);
        updateGame(dt);
        updateLamp(dt);

        // Update window title when score/state changes.
        if (rally != lastRally || state != lastState)
        {
            updateTitle(window);

            lastRally = rally;
            lastState = state;
        }

        // The background has the color of the fog.
        glClearColor(
            FOG_COLOR.r,
            FOG_COLOR.g,
            FOG_COLOR.b,
            1.0f
        );

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        glUseProgram(shader);

        // Texture units: 0 = diffuse map, 1 = specular map.
        setInt(shader, "uTexture", 0);
        setInt(shader, "uSpecTexture", 1);
        setInt(shader, "uSpecMode", specMode);

        // Fog.
        setBool(shader, "uFogEnabled", fogOn);
        setFloat(shader, "uFogDensity", fogDensity);
        setVec3(shader, "uFogColor", FOG_COLOR);

        // Camera.
        glm::mat4 view = getView();

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)WIDTH / (float)HEIGHT,
            0.1f,
            100.0f
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shader, "view"),
            1,
            GL_FALSE,
            glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shader, "projection"),
            1,
            GL_FALSE,
            glm::value_ptr(projection)
        );

        setVec3(
            shader,
            "viewPos",
            getCameraPos()
        );

        // ----------------------------------------------------
        // LAMP MATRICES (world matrix of each level)
        // ----------------------------------------------------

        glm::mat4 mountWorld = lampMount.worldMatrix();   // level 1
        glm::mat4 headWorld = lampHead.worldMatrix();     // level 1 x level 2
        glm::mat4 bulbWorld = lampBulb.worldMatrix();     // level 1 x 2 x 3

        // The light sits at the center of the bulb and points "down"
        // in the bulb's frame, so it follows all three swings.
        glm::vec3 lampLightPos = glm::vec3(
            bulbWorld * glm::vec4(0.0f, -BULB_CORD_LENGTH, 0.0f, 1.0f)
        );

        glm::vec3 lampLightDir = glm::normalize(glm::vec3(
            bulbWorld * glm::vec4(0.0f, -1.0f, 0.0f, 0.0f)
        ));

        // ----------------------------------------------------
        // LIGHT 1: spot (lamp)
        // ----------------------------------------------------

        float lampPower = lampOn ? LIGHT_INTENSITY : 0.0f;

        setVec3(shader, "lightPos", lampLightPos);
        setVec3(shader, "lightDir", lampLightDir);
        setVec3(shader, "lightColor", LIGHT_COLOR * lampPower);

        setFloat(
            shader,
            "lightInnerCos",
            cos(glm::radians(LIGHT_INNER_ANGLE))
        );

        setFloat(
            shader,
            "lightOuterCos",
            cos(glm::radians(LIGHT_OUTER_ANGLE))
        );

        setFloat(shader, "lightConstant", LIGHT_CONSTANT);
        setFloat(shader, "lightLinear", LIGHT_LINEAR);
        setFloat(shader, "lightQuadratic", LIGHT_QUADRATIC);

        // ----------------------------------------------------
        // LIGHT 2: violet neon strip
        // ----------------------------------------------------

        setVec3(shader, "neonColor", NEON_LIGHT_COLOR * NEON_INTENSITY);
        setVec3(shader, "neonAtt", NEON_ATTENUATION);
        setFloat(shader, "neonY", NEON_Y);
        setFloat(shader, "neonExtent", NEON_EXTENT);

        // ----------------------------------------------------
        // LIGHT 3: cyan segment running around the table
        // (animated with the absolute time, not the frame rate)
        // ----------------------------------------------------

        float runnerHead = now * RUNNER_SPEED;

        // The light is at the center of the bright segment.
        glm::vec3 runnerCenter =
            framePoint(runnerHead - RUNNER_LENGTH / 2.0f).position;

        glm::vec3 runnerLightPos =
            runnerCenter + glm::vec3(0.0f, RUNNER_LIGHT_HEIGHT, 0.0f);

        setVec3(shader, "moveLightPos", runnerLightPos);
        setVec3(shader, "moveLightColor", MOVE_LIGHT_COLOR * MOVE_INTENSITY);
        setVec3(shader, "moveAtt", MOVE_ATTENUATION);

        // ----------------------------------------------------
        // ROOM
        // ----------------------------------------------------

        // Floor: texture only on the top face (normal +Y),
        // with its specular map.
        setVec3(shader, "uTexFace", glm::vec3(0, 1, 0));
        draw(
            shader, cube, 36,
            glm::vec3(0, -0.12f, 0),
            glm::vec3(8, 0.2f, 8),
            COL_GRAY_FLOOR,
            false,
            texFloor,
            texFloorSpec
        );

        // Back wall: inner face looks toward +Z.
        setVec3(shader, "uTexFace", glm::vec3(0, 0, 1));
        draw(
            shader, cube, 36,
            glm::vec3(0, 2, -4),
            glm::vec3(8, 4, 0.15f),
            COL_GRAY_WALL,
            false,
            texWallBack
        );

        // Left wall: inner face looks toward +X.
        setVec3(shader, "uTexFace", glm::vec3(1, 0, 0));
        draw(
            shader, cube, 36,
            glm::vec3(-4, 2, 0),
            glm::vec3(0.15f, 4, 8),
            COL_GRAY_WALL,
            false,
            texWallLeft
        );

        // Right wall: inner face looks toward -X.
        setVec3(shader, "uTexFace", glm::vec3(-1, 0, 0));
        draw(
            shader, cube, 36,
            glm::vec3(4, 2, 0),
            glm::vec3(0.15f, 4, 8),
            COL_GRAY_WALL,
            false,
            texWallRight
        );

        // No textured face for the rest of the scene.
        setVec3(shader, "uTexFace", glm::vec3(0, 0, 0));

        // ----------------------------------------------------
        // VIOLET NEON TUBES (visible part of light 2)
        // ----------------------------------------------------

        float neonLength = NEON_EXTENT * 2.0f;

        // Back wall.
        draw(
            shader, cube, 36,
            glm::vec3(0, NEON_Y, -NEON_EXTENT),
            glm::vec3(neonLength, NEON_THICKNESS, NEON_THICKNESS),
            NEON_TUBE_COLOR,
            true
        );

        // Left wall.
        draw(
            shader, cube, 36,
            glm::vec3(-NEON_EXTENT, NEON_Y, 0),
            glm::vec3(NEON_THICKNESS, NEON_THICKNESS, neonLength),
            NEON_TUBE_COLOR,
            true
        );

        // Right wall.
        draw(
            shader, cube, 36,
            glm::vec3(NEON_EXTENT, NEON_Y, 0),
            glm::vec3(NEON_THICKNESS, NEON_THICKNESS, neonLength),
            NEON_TUBE_COLOR,
            true
        );

        // ----------------------------------------------------
        // CYAN NEON FRAME (hollow rectangle at table height)
        // ----------------------------------------------------

        float frameLengthX = FRAME_HALF_X * 2.0f + FRAME_THICKNESS;
        float frameLengthZ = FRAME_HALF_Z * 2.0f + FRAME_THICKNESS;

        // Side along x, at z = -FRAME_HALF_Z.
        draw(
            shader, cube, 36,
            glm::vec3(0, FRAME_Y, -FRAME_HALF_Z),
            glm::vec3(frameLengthX, FRAME_THICKNESS, FRAME_THICKNESS),
            FRAME_COLOR,
            true
        );

        // Side along x, at z = +FRAME_HALF_Z.
        draw(
            shader, cube, 36,
            glm::vec3(0, FRAME_Y, FRAME_HALF_Z),
            glm::vec3(frameLengthX, FRAME_THICKNESS, FRAME_THICKNESS),
            FRAME_COLOR,
            true
        );

        // Side along z, at x = -FRAME_HALF_X.
        draw(
            shader, cube, 36,
            glm::vec3(-FRAME_HALF_X, FRAME_Y, 0),
            glm::vec3(FRAME_THICKNESS, FRAME_THICKNESS, frameLengthZ),
            FRAME_COLOR,
            true
        );

        // Side along z, at x = +FRAME_HALF_X.
        draw(
            shader, cube, 36,
            glm::vec3(FRAME_HALF_X, FRAME_Y, 0),
            glm::vec3(FRAME_THICKNESS, FRAME_THICKNESS, frameLengthZ),
            FRAME_COLOR,
            true
        );

        // The bright segment running around the rectangle.
        drawRunner(shader, cube, runnerHead);

        // ----------------------------------------------------
        // LAMP (3 levels, each part drawn in its parent's space)
        // ----------------------------------------------------

        // Level 1: cable, hanging from the pivot.
        drawPart(
            shader, cube, 36,
            mountWorld,
            glm::vec3(0, -LAMP_CABLE_LENGTH / 2.0f, 0),
            glm::vec3(0.025f, LAMP_CABLE_LENGTH, 0.025f),
            COL_METAL
        );

        // Level 2: shade and body, attached to the end of the cable.
        drawPart(
            shader, cube, 36,
            headWorld,
            glm::vec3(0, -0.05f, 0),
            glm::vec3(0.65f, 0.12f, 0.65f),
            COL_METAL
        );

        drawPart(
            shader, cube, 36,
            headWorld,
            glm::vec3(0, -0.18f, 0),
            glm::vec3(0.45f, 0.15f, 0.45f),
            COL_METAL
        );

        // Level 3: cord and bulb.
        drawPart(
            shader, cube, 36,
            bulbWorld,
            glm::vec3(0, -BULB_CORD_LENGTH / 2.0f, 0),
            glm::vec3(0.012f, BULB_CORD_LENGTH, 0.012f),
            COL_METAL
        );

        glm::vec3 bulbColor = lampOn ? LIGHT_COLOR : glm::vec3(0.25f);

        drawPart(
            shader, sphere, sphereCount,
            bulbWorld,
            glm::vec3(0, -BULB_CORD_LENGTH, 0),
            glm::vec3(0.06f),
            bulbColor,
            true
        );

        // ----------------------------------------------------
        // TABLE
        // ----------------------------------------------------

        if (tableModel.loaded)
        {
            drawModel(
                shader,
                tableModel,
                glm::vec3(0.0f, TABLE_FIT.y / 2.0f, 0.0f),
                tableScale,
                TABLE_ROT
            );
        }
        else
        {
            // Fallback table top.
            draw(
                shader, cube, 36,
                glm::vec3(0, 0.80f, 0),
                glm::vec3(2.74f, 0.08f, 1.525f),
                COL_TABLE
            );

            // Legs.
            draw(shader, cube, 36,
                glm::vec3(-1.15f, 0.36f, -0.60f),
                glm::vec3(0.10f, 0.72f, 0.10f),
                COL_TABLE);

            draw(shader, cube, 36,
                glm::vec3(1.15f, 0.36f, -0.60f),
                glm::vec3(0.10f, 0.72f, 0.10f),
                COL_TABLE);

            draw(shader, cube, 36,
                glm::vec3(-1.15f, 0.36f, 0.60f),
                glm::vec3(0.10f, 0.72f, 0.10f),
                COL_TABLE);

            draw(shader, cube, 36,
                glm::vec3(1.15f, 0.36f, 0.60f),
                glm::vec3(0.10f, 0.72f, 0.10f),
                COL_TABLE);

            // Support bars.
            draw(shader, cube, 36,
                glm::vec3(0, 0.42f, -0.60f),
                glm::vec3(2.35f, 0.08f, 0.08f),
                COL_TABLE);

            draw(shader, cube, 36,
                glm::vec3(0, 0.42f, 0.60f),
                glm::vec3(2.35f, 0.08f, 0.08f),
                COL_TABLE);
        }

        // ----------------------------------------------------
        // PLAYER RACKET
        // ----------------------------------------------------

        if (racketPlayerModel.loaded)
        {
            drawModel(
                shader,
                racketPlayerModel,
                glm::vec3(
                    playerX,
                    RACKET_PLAYER_Y,
                    playerZ
                ),
                glm::vec3(playerRacketScale),
                RACKET_PLAYER_ROT
            );
        }
        else
        {
            drawRacket(
                shader,
                cube,
                playerX,
                playerZ,
                COL_PLAYER
            );
        }

        // ----------------------------------------------------
        // COMPUTER RACKET
        // ----------------------------------------------------

        if (racketComputerModel.loaded)
        {
            drawModel(
                shader,
                racketComputerModel,
                glm::vec3(
                    opponentX,
                    RACKET_COMPUTER_Y,
                    opponentZ
                ),
                glm::vec3(computerRacketScale),
                RACKET_COMPUTER_ROT
            );
        }
        else
        {
            drawRacket(
                shader,
                cube,
                opponentX,
                opponentZ,
                COL_COMPUTER
            );
        }

        // ----------------------------------------------------
        // BALL
        // ----------------------------------------------------

        draw(
            shader,
            sphere,
            sphereCount,
            ballPosition,
            glm::vec3(BALL_RADIUS),
            COL_BALL
        );

        // ----------------------------------------------------
        // TRANSPARENT PANELS (always last, sorted far to near)
        // ----------------------------------------------------

        if (glassOn)
            drawGlassPanels(shader, cube);

        // In-game help panel: always drawn last, on top of everything.
        helpOverlay.draw();

        // Finish frame.
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    helpOverlay.release();

    glfwTerminate();

    return 0;
}