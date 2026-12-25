// SPDX-License-Identifier: MIT
#include "MeshShader.hpp"

namespace cnaui::cna
{
    namespace
    {
        std::string header(bool es) { return es ? "#version 300 es\nprecision highp float;\nprecision highp int;\n" : "#version 330 core\n"; }
    }

    std::string meshVertexShader(bool es)
    {
        return header(es) + R"(
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
uniform mat4 World;      // the shape's coordinates to those of its view
uniform mat4 View;
uniform mat4 Projection; // the view's coordinates to the clip space of the target, depth 0 .. 1 as in XNA
uniform mat4 toScene;    // the shape's coordinates to the scene's, where the lights and the eye are
uniform mat4 turnNormal; // the inverse transpose of toScene, for normals
out vec3 vScene;
out vec3 vNormal;
out vec2 vTexCoord;
void main()
{
    vec4 scene = toScene * vec4(aPosition, 1.0);
    vScene = scene.xyz / scene.w;
    vNormal = mat3(turnNormal) * aNormal;
    vTexCoord = aTexCoord;
    gl_Position = Projection * View * World * vec4(aPosition, 1.0);
    gl_Position.z = 2.0 * gl_Position.z - gl_Position.w; // OpenGL clips depth at -1 .. 1
}
)";
    }

    std::string meshFragmentShader(bool es)
    {
        return header(es) + R"(
in vec3 vScene;
in vec3 vNormal;
in vec2 vTexCoord;
out vec4 fragColor;
uniform vec4 diffuseColor; // straight colour and opacity of the material
uniform vec3 specularColor; // zero without a highlight
uniform float specularPower;
uniform float opacity;     // of the node and the parents it is drawn through
uniform int maps;          // 1 diffuse, 2 specular, 4 self-illumination, 8 bump
uniform sampler2D diffuseMap;
uniform sampler2D specularMap;
uniform sampler2D glowMap;
uniform sampler2D bumpMap;
uniform vec3 eye;
uniform vec3 ambient;
uniform int lampCount;
uniform vec4 lampColor[3];     // rgb; the kind in w: 1 point, 2 spot, 3 directional
uniform vec4 lampPosition[3];  // xyz; the range in w, negative without an end
uniform vec4 lampDirection[3]; // xyz; the falloff of a spot light in w
uniform vec4 lampWeakening[3]; // constant, linear and quadratic attenuation; the cosine of the outer angle
uniform vec4 lampInner[3];     // the cosine of the inner angle in x
void main()
{
    vec3 n = normalize(vNormal);
    if ((maps & 8) != 0)
    {
        // The frame of the face from how position and texture coordinates change from pixel to pixel: x along the
        // gradient of u, y along that of v (JavaFX 21, BumpLab), whichever way the target runs.
        vec3 dp1 = dFdx(vScene), dp2 = dFdy(vScene);
        vec2 duv1 = dFdx(vTexCoord), duv2 = dFdy(vTexCoord);
        vec3 dp2perp = cross(dp2, n), dp1perp = cross(n, dp1);
        float det = dot(dp1, dp2perp);
        if (det != 0.0)
        {
            vec3 t = (dp2perp * duv1.x + dp1perp * duv2.x) / det;
            vec3 b = (dp2perp * duv1.y + dp1perp * duv2.y) / det;
            vec3 bump = texture(bumpMap, vTexCoord).rgb * 2.0 - 1.0;
            vec3 bent = normalize(t) * bump.x + normalize(b) * bump.y + n * bump.z;
            if (dot(bent, bent) > 0.0)
                n = normalize(bent);
        }
    }
    vec3 toEye = normalize(eye - vScene);
    float power = specularPower;
    vec4 shineTexel = vec4(1.0);
    if ((maps & 2) != 0)
    {
        shineTexel = texture(specularMap, vTexCoord);
        power *= dot(shineTexel.rgb, vec3(0.299, 0.587, 0.114));
    }
    vec3 diffuse = ambient;
    vec3 shine = vec3(0.0);
    for (int i = 0; i < 3; ++i)
    {
        if (i >= lampCount)
            break;
        int kind = int(lampColor[i].w + 0.5);
        vec3 toLight;
        float strength = 1.0;
        if (kind == 3)
            toLight = -lampDirection[i].xyz;
        else
        {
            vec3 apart = lampPosition[i].xyz - vScene;
            float distance = length(apart);
            if (lampPosition[i].w >= 0.0 && distance > lampPosition[i].w)
                continue;
            toLight = apart / max(distance, 1e-20);
            float weakening = lampWeakening[i].x + lampWeakening[i].y * distance + lampWeakening[i].z * distance * distance;
            strength = weakening > 0.0 ? 1.0 / weakening : 0.0;
            if (kind == 2)
            {
                float cosA = dot(-toLight, lampDirection[i].xyz);
                float outer = lampWeakening[i].w;
                float inner = lampInner[i].x;
                float cone = inner > outer ? clamp((cosA - outer) / (inner - outer), 0.0, 1.0) : (cosA >= outer ? 1.0 : 0.0);
                strength *= pow(cone, lampDirection[i].w);
            }
        }
        float lambert = dot(n, toLight);
        if (lambert <= 0.0 || strength <= 0.0)
            continue;
        diffuse += lampColor[i].rgb * (lambert * strength);
        vec3 reflected = n * (2.0 * lambert) - toLight;
        shine += lampColor[i].rgb * (strength * pow(max(0.0, dot(reflected, toEye)), power));
    }
    float alpha = diffuseColor.a;
    vec4 color = vec4(min(vec3(1.0), diffuseColor.rgb * diffuse) * alpha, alpha);
    if ((maps & 1) != 0)
        color *= texture(diffuseMap, vTexCoord);
    color.rgb += min(vec3(1.0), specularColor * shine) * shineTexel.rgb;
    if ((maps & 4) != 0)
        color.rgb += texture(glowMap, vTexCoord).rgb;
    color *= opacity;
    if (color.a <= 0.0)
        discard; // what is transparent hides nothing, as in JavaFX
    fragColor = color;
}
)";
    }
}
