#version 460 core

#include <common.sp>

layout(push_constant) uniform PerFrameData{
		mat4 proj;
		mat4 view;
		mat4 model;
		vec3 color;
		uint texId;
		Vertices vertex;
}pc;

layout(location = 0) out vec2 uv;

void main () {
		Vertex vtx = pc.vertex.in_Vertex[gl_VertexIndex];
		vec4 pos = vec4(vtx.x, vtx.y, vtx.z, 1.0f);
		gl_Position = pc.proj * pc.view * pc.model * pos;

		uv  = vec2(vtx.u, vtx.v);
}
