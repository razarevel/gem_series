#version 460 core

#include <model.sp>

#extension GL_EXT_nonuniform_qualifier : require

layout(set = 0, binding = 0) uniform texture2D kTextures2D[];
layout(set = 0, binding = 1) uniform sampler kSamplers[];

layout(location = 0) in vec2 uv;
layout(location = 1) in vec3 normals;
layout(location = 2) in vec3 fragPos;
layout(location = 3) in mat3 TBN;

layout(location = 0) out vec4 out_FragColor;

layout(push_constant) uniform PushConstants {
		mat4 proj;
		mat4 view;
		mat4 model;
		Vertices vertex;
		ModelPerFrameBuffer modelData;
		BufferPerFrameData pd;
}pc;

vec4 textureBindless2D(uint textureid, uint samplerid, vec2 uv);

BufferPerFrame  perFrame = pc.pd.perFrameData;
ModelPerFrameData modelData = pc.modelData.perFrameData;

void main () {	
		vec4 albedo = textureBindless2D(modelData.diffuseTex, 0, uv);
		out_FragColor = vec4(albedo.xyz, 1.0f);
}

vec4 textureBindless2D(uint textureid, uint samplerid, vec2 uv) {
    return texture(nonuniformEXT(sampler2D(kTextures2D[textureid], kSamplers[samplerid])), uv);
}
