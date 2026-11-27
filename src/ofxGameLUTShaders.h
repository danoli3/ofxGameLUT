#pragma once
#include <string>

namespace ofxGameLUTShaders {
struct Source {
    std::string vertex, fragment;
};
inline Source make(bool es, bool legacy, bool atlas, bool rectangle = false) {
    const std::string prefix =
        es ? (legacy ? "#version 100\nprecision highp float;\nprecision highp sampler2D;\n"
                     : "#version 300 es\nprecision highp float;\nprecision highp sampler2D;\nprecision highp sampler3D;\n")
           : "#version 150\n";
    Source result;
    result.vertex = prefix +
                    (legacy ? "attribute vec2 position;\nvarying vec2 uv;\n"
                            : "in vec2 position;\nout vec2 uv;\n") +
                    R"(
uniform mat4 mvp;
uniform vec4 bounds;
uniform vec2 extent;
uniform int flip;
void main() {
    vec2 q=position;
    uv=vec2(q.x,flip==1?1.0-q.y:q.y)*extent;
    gl_Position=mvp*vec4(bounds.xy+q*bounds.zw,0.0,1.0);
})";
    result.fragment =
        prefix +
        (rectangle ? "uniform sampler2DRect sourceTex;\n" : "uniform sampler2D sourceTex;\n") +
        (atlas ? "uniform sampler2D lutTex;\n" : "uniform sampler3D lutTex;\n") +
        (legacy ? "varying vec2 uv;\n#define SAMPLE texture2D\n#define OUTPUT gl_FragColor\n"
                : "in vec2 uv;\nout vec4 fragColor;\n#define SAMPLE texture\n#define OUTPUT "
                  "fragColor\n") +
        R"(
uniform vec3 domainMin, domainSpan;
uniform float lutSize, strength;
uniform int premultiplied;
)";
    if (atlas)
        result.fragment += R"(
uniform vec2 atlasSize;
uniform float atlasColumns;
vec3 lookup(vec3 c) {
    float z=c.b*(lutSize-1.0);
    float low=floor(z), high=min(low+1.0,lutSize-1.0);
    vec2 rg=c.rg*(lutSize-1.0)+0.5;
    vec2 a=(vec2(mod(low,atlasColumns),floor(low/atlasColumns))*lutSize+rg)/atlasSize;
    vec2 b=(vec2(mod(high,atlasColumns),floor(high/atlasColumns))*lutSize+rg)/atlasSize;
    return mix(SAMPLE(lutTex,a).rgb,SAMPLE(lutTex,b).rgb,z-low);
})";
    else
        result.fragment += R"(
vec3 lookup(vec3 c) { return SAMPLE(lutTex,(c*(lutSize-1.0)+0.5)/lutSize).rgb; }
)";
    result.fragment += R"(
void main() {
    vec4 s=SAMPLE(sourceTex,uv);
    if(strength==0.0) { OUTPUT=s; return; }
    vec3 rgb=s.rgb;
    if(premultiplied==1) rgb=s.a>0.0?rgb/s.a:vec3(0.0);
    vec3 index=clamp((rgb-domainMin)/domainSpan,0.0,1.0);
    rgb=mix(rgb,lookup(index),strength);
    if(premultiplied==1) rgb*=s.a;
    OUTPUT=vec4(rgb,s.a);
})";
    return result;
}
} // namespace ofxGameLUTShaders
