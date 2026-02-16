#version 460 core

layout(location = 0) out vec4 out_FragColor;

layout(push_constant) uniform PerFrameData{
		mat4 proj;
		mat4 view;
		mat4 model;
		vec3 color;
}pc;

void main () {
				out_FragColor = vec4(pc.color, 1.0f);
}
