#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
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
// LIGHTING
// ------------------------------------------------------------

const glm::vec3 LIGHT_POS(0.0f, 2.6f, 0.0f);
const glm::vec3 LIGHT_DIR(0.0f, -1.0f, 0.0f);
const glm::vec3 LIGHT_COLOR(1.0f, 0.92f, 0.70f);

const float LIGHT_INNER_ANGLE = 35.0f;
const float LIGHT_OUTER_ANGLE = 50.0f;

const float LIGHT_CONSTANT = 1.0f;
const float LIGHT_LINEAR = 0.07f;
const float LIGHT_QUADRATIC = 0.017f;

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

// Textures
unsigned int texFloor = 0;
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
        << " (" << width << "x" << height << ")" << endl;

    return texture;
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
    unsigned int texture = 0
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
    setBool(shader, "uEmissive", emissive);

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
    unsigned int texture = 0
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
        texture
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
            "Ping Pong a la Royale | Echange: %d | Record: %d | ESPACE pour servir",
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
        -10.0f,
        75.0f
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
        3.0f,
        15.0f
    );
}

// ------------------------------------------------------------
// INPUT
// ------------------------------------------------------------

void processInput(GLFWwindow* window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (
        glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS &&
        state == WAITING
        )
    {
        serveBall();
    }

    float move = PLAYER_SPEED * dt;

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        playerZ -= move;

    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        playerZ += move;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        playerX += move;

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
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

    // Create shader and basic geometry.
    unsigned int shader = makeProgram();

    unsigned int cube = makeVAO(
        cubeVertices,
        sizeof(cubeVertices)
    );

    unsigned int sphere = makeSphere();

    // Load room textures.
    texFloor = loadTexture("assets/floor.png");
    texWallBack = loadTexture("assets/wall_back.png");
    texWallLeft = loadTexture("assets/wall_left.png");
    texWallRight = loadTexture("assets/wall_right.png");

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

        // Update window title when score/state changes.
        if (rally != lastRally || state != lastState)
        {
            updateTitle(window);

            lastRally = rally;
            lastState = state;
        }

        glClearColor(
            0.08f,
            0.08f,
            0.08f,
            1.0f
        );

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        glUseProgram(shader);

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

        // Spotlight.
        setVec3(shader, "lightPos", LIGHT_POS);
        setVec3(shader, "lightDir", LIGHT_DIR);
        setVec3(shader, "lightColor", LIGHT_COLOR);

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
        // ROOM
        // ----------------------------------------------------

        // Floor: texture only on the top face (normal +Y).
        setVec3(shader, "uTexFace", glm::vec3(0, 1, 0));
        draw(
            shader, cube, 36,
            glm::vec3(0, -0.12f, 0),
            glm::vec3(8, 0.2f, 8),
            COL_GRAY_FLOOR,
            false,
            texFloor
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
        // LAMP
        // ----------------------------------------------------

        draw(
            shader, cube, 36,
            glm::vec3(0, 3.3f, 0),
            glm::vec3(0.025f, 0.8f, 0.025f),
            COL_METAL
        );

        draw(
            shader, cube, 36,
            glm::vec3(0, 2.85f, 0),
            glm::vec3(0.65f, 0.12f, 0.65f),
            COL_METAL
        );

        draw(
            shader, cube, 36,
            glm::vec3(0, 2.72f, 0),
            glm::vec3(0.45f, 0.15f, 0.45f),
            COL_METAL
        );

        draw(
            shader, sphere, sphereCount,
            glm::vec3(0, 2.61f, 0),
            glm::vec3(0.06f),
            LIGHT_COLOR,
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

        // Finish frame.
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}