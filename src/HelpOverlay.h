// ---------------------------------------------------------------
// HelpOverlay.h - "how to play" panel drawn on top of the game.
//
// OpenGL has no text function, so each letter is drawn with a small
// 5 x 7 pixel font: every lit pixel of a letter is a small square
// (two triangles). All the squares are built once, in init().
// The panel is drawn in 2D, in screen pixels, after the 3D scene.
//
// Use:
//     helpOverlay.init(width, height, "TITLE", lines);   // once, after GLAD
//     helpOverlay.toggle();                              // show / hide
//     helpOverlay.draw();                                // last, each frame
//     helpOverlay.release();                             // before glfwTerminate
// ---------------------------------------------------------------
#pragma once

#include <glad/glad.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

class HelpOverlay
{
public:
    bool visible = false;

    void init(
        int screenWidth,
        int screenHeight,
        const std::string& title,
        const std::vector<std::string>& lines
    )
    {
        width = (float)screenWidth;
        height = (float)screenHeight;

        program = makeProgram();

        locScreen = glGetUniformLocation(program, "uScreen");
        locColor = glGetUniformLocation(program, "uColor");

        buildGeometry(title, lines);
    }

    void toggle()
    {
        visible = !visible;
    }

    void draw()
    {
        if (!visible || program == 0)
            return;

        // 2D drawing: no depth test, blending for the transparent panel.
        GLboolean depthWasOn = glIsEnabled(GL_DEPTH_TEST);

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glUseProgram(program);
        glUniform2f(locScreen, width, height);

        glBindVertexArray(VAO);

        // Dark transparent background.
        glUniform4f(locColor, 0.02f, 0.02f, 0.06f, 0.78f);
        glDrawArrays(GL_TRIANGLES, 0, panelCount);

        // Title (cyan).
        glUniform4f(locColor, 0.40f, 0.95f, 1.00f, 1.0f);
        glDrawArrays(GL_TRIANGLES, panelCount, titleCount);

        // List of keys (white).
        glUniform4f(locColor, 1.0f, 1.0f, 1.0f, 1.0f);
        glDrawArrays(GL_TRIANGLES, panelCount + titleCount, bodyCount);

        glBindVertexArray(0);

        glDisable(GL_BLEND);

        if (depthWasOn)
            glEnable(GL_DEPTH_TEST);
    }

    // Must be called while the OpenGL context still exists.
    void release()
    {
        if (VBO) glDeleteBuffers(1, &VBO);
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (program) glDeleteProgram(program);

        VBO = 0;
        VAO = 0;
        program = 0;
    }

private:
    unsigned int program = 0;
    unsigned int VAO = 0;
    unsigned int VBO = 0;

    int locScreen = -1;
    int locColor = -1;

    float width = 1280.0f;
    float height = 720.0f;

    int panelCount = 0;   // vertices of the background
    int titleCount = 0;   // vertices of the title letters
    int bodyCount = 0;    // vertices of the list letters

    // ---------------- font 5 x 7 ----------------
    // Each letter = 7 rows. In a row, the 5 lowest bits are the 5 pixels
    // (the highest of the 5 bits is the left pixel).

    struct Glyph
    {
        char c;
        uint8_t rows[7];
    };

    static const Glyph* findGlyph(char c)
    {
        static const Glyph FONT[] =
        {
            {' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00}},

            {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
            {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
            {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
            {'D', {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}},
            {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
            {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
            {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
            {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
            {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
            {'J', {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}},
            {'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}},
            {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
            {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}},
            {'N', {0x11,0x11,0x19,0x15,0x13,0x11,0x11}},
            {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
            {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
            {'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}},
            {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
            {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
            {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
            {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
            {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
            {'W', {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}},
            {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
            {'Y', {0x11,0x11,0x11,0x0A,0x04,0x04,0x04}},
            {'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},

            {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
            {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
            {'2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}},
            {'3', {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}},
            {'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}},
            {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
            {'6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}},
            {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
            {'8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}},
            {'9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},

            {':',  {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}},
            {'/',  {0x01,0x01,0x02,0x04,0x08,0x10,0x10}},
            {'-',  {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
            {'+',  {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}},
            {'=',  {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}},
            {'.',  {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}},
            {',',  {0x00,0x00,0x00,0x00,0x0C,0x04,0x08}},
            {'(',  {0x02,0x04,0x08,0x08,0x08,0x04,0x02}},
            {')',  {0x08,0x04,0x02,0x02,0x02,0x04,0x08}},
            {'\'', {0x04,0x04,0x08,0x00,0x00,0x00,0x00}}
        };

        for (const Glyph& g : FONT)
        {
            if (g.c == c)
                return &g;
        }

        return nullptr;
    }

    // ---------------- geometry ----------------

    // Width in pixels of a text drawn with a given pixel size.
    static float textWidth(const std::string& text, float pixel)
    {
        if (text.empty())
            return 0.0f;

        return (float)text.size() * 6.0f * pixel - pixel;
    }

    // Adds a rectangle (two triangles). Coordinates are in screen pixels,
    // the origin is the top-left corner of the window.
    static void addQuad(
        std::vector<float>& v,
        float x,
        float y,
        float w,
        float h
    )
    {
        float quad[12] =
        {
            x,     y,
            x + w, y,
            x + w, y + h,

            x,     y,
            x + w, y + h,
            x,     y + h
        };

        v.insert(v.end(), quad, quad + 12);
    }

    // Adds all the lit pixels of a text.
    static void addText(
        std::vector<float>& v,
        const std::string& text,
        float x,
        float y,
        float pixel
    )
    {
        for (char raw : text)
        {
            char c = (char)std::toupper((unsigned char)raw);

            const Glyph* glyph = findGlyph(c);

            if (glyph != nullptr)
            {
                for (int row = 0; row < 7; row++)
                {
                    for (int col = 0; col < 5; col++)
                    {
                        bool lit = (glyph->rows[row] >> (4 - col)) & 1;

                        if (lit)
                        {
                            addQuad(
                                v,
                                x + col * pixel,
                                y + row * pixel,
                                pixel,
                                pixel
                            );
                        }
                    }
                }
            }

            x += 6.0f * pixel;   // 5 pixels for the letter + 1 pixel of space
        }
    }

    void buildGeometry(
        const std::string& title,
        const std::vector<std::string>& lines
    )
    {
        const float bodyPixel = 3.0f;
        const float titlePixel = 4.0f;
        const float padding = 24.0f;
        const float left = 30.0f;
        const float top = 30.0f;

        float bodyLineHeight = 10.0f * bodyPixel;    // 7 rows + 3 pixels of space
        float titleHeight = 7.0f * titlePixel;
        float titleGap = 18.0f;

        float maxWidth = textWidth(title, titlePixel);

        for (const std::string& line : lines)
            maxWidth = std::max(maxWidth, textWidth(line, bodyPixel));

        float panelWidth = maxWidth + 2.0f * padding;

        float panelHeight =
            padding +
            titleHeight + titleGap +
            (float)lines.size() * bodyLineHeight - 3.0f * bodyPixel +
            padding;

        std::vector<float> panel;
        std::vector<float> titleVertices;
        std::vector<float> bodyVertices;

        addQuad(panel, left, top, panelWidth, panelHeight);

        float x = left + padding;
        float y = top + padding;

        addText(titleVertices, title, x, y, titlePixel);

        y += titleHeight + titleGap;

        for (const std::string& line : lines)
        {
            addText(bodyVertices, line, x, y, bodyPixel);
            y += bodyLineHeight;
        }

        panelCount = (int)(panel.size() / 2);
        titleCount = (int)(titleVertices.size() / 2);
        bodyCount = (int)(bodyVertices.size() / 2);

        std::vector<float> all;

        all.insert(all.end(), panel.begin(), panel.end());
        all.insert(all.end(), titleVertices.begin(), titleVertices.end());
        all.insert(all.end(), bodyVertices.begin(), bodyVertices.end());

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        glBufferData(
            GL_ARRAY_BUFFER,
            (GLsizeiptr)(all.size() * sizeof(float)),
            all.data(),
            GL_STATIC_DRAW
        );

        glVertexAttribPointer(
            0, 2, GL_FLOAT, GL_FALSE,
            2 * sizeof(float), (void*)0
        );
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
    }

    // ---------------- small 2D shader ----------------

    static unsigned int compile(GLenum type, const char* source)
    {
        unsigned int shader = glCreateShader(type);

        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        int ok = 0;

        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

        if (!ok)
        {
            char log[512];

            glGetShaderInfoLog(shader, 512, nullptr, log);

            std::cout << "Help overlay shader error: " << log << std::endl;
        }

        return shader;
    }

    static unsigned int makeProgram()
    {
        const char* vertexSource = R"GLSL(
#version 330 core

layout (location = 0) in vec2 aPos;

uniform vec2 uScreen;

void main()
{
    // pixels (origin top-left) -> clip space (-1 to 1, origin center)
    vec2 ndc = vec2(
        aPos.x / uScreen.x * 2.0 - 1.0,
        1.0 - aPos.y / uScreen.y * 2.0
    );

    gl_Position = vec4(ndc, 0.0, 1.0);
}
)GLSL";

        const char* fragmentSource = R"GLSL(
#version 330 core

out vec4 FragColor;

uniform vec4 uColor;

void main()
{
    FragColor = uColor;
}
)GLSL";

        unsigned int vs = compile(GL_VERTEX_SHADER, vertexSource);
        unsigned int fs = compile(GL_FRAGMENT_SHADER, fragmentSource);

        unsigned int p = glCreateProgram();

        glAttachShader(p, vs);
        glAttachShader(p, fs);
        glLinkProgram(p);

        int ok = 0;

        glGetProgramiv(p, GL_LINK_STATUS, &ok);

        if (!ok)
        {
            char log[512];

            glGetProgramInfoLog(p, 512, nullptr, log);

            std::cout << "Help overlay link error: " << log << std::endl;
        }

        glDeleteShader(vs);
        glDeleteShader(fs);

        return p;
    }
};