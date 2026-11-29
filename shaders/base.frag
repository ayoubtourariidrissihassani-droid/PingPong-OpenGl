#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

// ---------------- material ----------------
uniform vec3  uColor;
uniform float uAlpha;            // 1.0 = opaque, smaller = transparent
uniform bool  uEmissive;
uniform bool  uUseTexture;
uniform bool  uUseSpec;
uniform int   uSpecMode;         // 0 = normal, 1 = map ignored, 2 = map displayed
uniform sampler2D uTexture;      // diffuse map  (texture unit 0)
uniform sampler2D uSpecTexture;  // specular map (texture unit 1)

// direction of the only face that receives the texture (inner face)
uniform vec3 uTexFace;

// ---------------- camera ----------------
uniform vec3 viewPos;

// ---------------- fog ----------------
uniform bool  uFogEnabled;
uniform float uFogDensity;
uniform vec3  uFogColor;

// ---------------- light 1: spot (lamp) ----------------
uniform vec3  lightPos;
uniform vec3  lightDir;
uniform vec3  lightColor;
uniform float lightInnerCos;
uniform float lightOuterCos;
uniform float lightConstant;
uniform float lightLinear;
uniform float lightQuadratic;

// ---------------- light 2: violet neon strip ----------------
uniform vec3  neonColor;
uniform vec3  neonAtt;       // constant, linear, quadratic
uniform float neonY;
uniform float neonExtent;

// ---------------- light 3: moving cyan neon ----------------
uniform vec3 moveLightPos;
uniform vec3 moveLightColor;
uniform vec3 moveAtt;        // constant, linear, quadratic

// ---------------- settings ----------------
const float BASE_AMBIENT  = 0.22;
const float BASE_DIFFUSE  = 0.28;
const float SHININESS     = 16.0;
const float DEFAULT_SPEC  = 0.25;   // objects without a specular map
const float SPEC_MAP_GAIN = 1.2;    // specular strength where the map is white

// Exponential squared fog: the color fades toward the fog color with distance.
vec3 applyFog(vec3 color)
{
    if (!uFogEnabled)
        return color;

    float dist = length(viewPos - FragPos);
    float visibility = exp(-pow(uFogDensity * dist, 2.0));
    visibility = clamp(visibility, 0.0, 1.0);

    return mix(uFogColor, color, visibility);
}

// Point on the segment [a, b] that is closest to p
vec3 closestOnSegment(vec3 p, vec3 a, vec3 b)
{
    vec3 ab = b - a;
    float t = clamp(dot(p - a, ab) / dot(ab, ab), 0.0, 1.0);
    return a + t * ab;
}

// Phong contribution (diffuse + specular) of a point-like light
vec3 phongPoint(vec3 lightPosition, vec3 color, vec3 att,
                vec3 N, vec3 V, vec3 albedo, float specStrength)
{
    vec3 toLight = lightPosition - FragPos;
    float dist = length(toLight);
    vec3 L = toLight / max(dist, 0.0001);

    float attenuation = 1.0 / (att.x + att.y * dist + att.z * dist * dist);

    float diff = max(dot(N, L), 0.0);

    // Phong specular: reflected light direction against the view direction
    vec3 R = reflect(-L, N);
    float spec = (diff > 0.0) ? pow(max(dot(V, R), 0.0), SHININESS) : 0.0;

    return (diff * albedo + specStrength * spec) * color * attenuation;
}

void main()
{
    // emissive objects (bulb, neon tubes): always bright, not lit
    if (uEmissive)
    {
        FragColor = vec4(applyFog(uColor), 1.0);
        return;
    }

    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);

    // both maps are sampled outside any condition (safe for mipmaps)
    vec3  diffuseMap = texture(uTexture, TexCoord).rgb;
    float specMap    = texture(uSpecTexture, TexCoord).r;

    // texture only on the inner face, plain color elsewhere
    bool texturedFace = uUseTexture && dot(N, uTexFace) > 0.9;

    vec3 albedo = texturedFace ? diffuseMap : uColor;
    float specStrength = DEFAULT_SPEC;

    if (texturedFace && uUseSpec)
    {
        // mode 2: show the specular map itself (check that it is loaded)
        if (uSpecMode == 2)
        {
            FragColor = vec4(vec3(specMap), 1.0);
            return;
        }

        // mode 0: use the map, mode 1: ignore it
        if (uSpecMode == 0)
            specStrength = specMap * SPEC_MAP_GAIN;
    }

    // ---- base lighting (slightly dark) ----
    vec3 baseDir = normalize(vec3(-0.5, 1.0, 0.7));
    float baseDiffuse = max(dot(N, baseDir), 0.0);
    float intensity = BASE_AMBIENT + baseDiffuse * BASE_DIFFUSE;
    vec3 result = albedo * intensity;

    // ---- light 1: spot ----
    vec3 toSpot = lightPos - FragPos;
    vec3 Ls = normalize(toSpot);
    float theta = dot(Ls, normalize(-lightDir));
    float epsilon = lightInnerCos - lightOuterCos;
    float spot = clamp((theta - lightOuterCos) / epsilon, 0.0, 1.0);

    result += phongPoint(lightPos, lightColor,
                         vec3(lightConstant, lightLinear, lightQuadratic),
                         N, V, albedo, specStrength) * spot;

    // ---- light 2: violet neon strip ----
    float E = neonExtent;
    vec3 nBack  = closestOnSegment(FragPos, vec3(-E, neonY, -E), vec3( E, neonY, -E));
    vec3 nLeft  = closestOnSegment(FragPos, vec3(-E, neonY, -E), vec3(-E, neonY,  E));
    vec3 nRight = closestOnSegment(FragPos, vec3( E, neonY, -E), vec3( E, neonY,  E));

    result += phongPoint(nBack,  neonColor, neonAtt, N, V, albedo, specStrength);
    result += phongPoint(nLeft,  neonColor, neonAtt, N, V, albedo, specStrength);
    result += phongPoint(nRight, neonColor, neonAtt, N, V, albedo, specStrength);

    // ---- light 3: moving cyan neon ----
    result += phongPoint(moveLightPos, moveLightColor, moveAtt,
                         N, V, albedo, specStrength);

    // fog, then transparency (alpha is used when blending is enabled)
    FragColor = vec4(applyFog(result), uAlpha);
}