#version 460 core

#include <model.sp>

layout(push_constant) uniform PerFrameData{
		mat4 proj;
		mat4 view;
		mat4 model;
		Vertices vertex;
}pc;

layout(location = 0) out vec2 uv;
layout(location = 1) out vec3 normals;
layout(location = 2) out vec3 fragPos;
layout(location = 3) out mat3 TBN;

vec3 calculateDiffuse(vec3 pos, vec3 l);

void main () {
		Vertex vtx = pc.vertex.in_Vertex[gl_VertexIndex];
		vec4 pos = vec4(vtx.x, vtx.y, vtx.z, 1.0f);
		gl_Position = pc.proj * pc.view * pc.model * pos;
		uv  = vec2(vtx.u, vtx.v);
		vec3 norm = vec3(vtx.nx, vtx.ny, vtx.nz);
		normals  = norm;
		fragPos = vec3(pc.model * pos);

		vec3 T = normalize(vec3(vtx.tx, vtx.ty, vtx.tz));
		vec3 B = normalize(vec3(vtx.bx, vtx.by, vtx.bz));
		vec3 N = normalize(vec3(norm));

		TBN = mat3(T, B, N);
}
