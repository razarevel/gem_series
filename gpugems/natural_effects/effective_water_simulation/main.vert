#version 460 core

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout: require

struct Vertex {
		float x,y,z;
};

layout(buffer_reference, scalar) readonly buffer Vertices{
		Vertex in_Vertices[];
};

struct Wave{
		vec2 direction;
		float amplitude;
		float wavelength;
		float speed;
		float padding;
};

layout(buffer_reference, scalar) readonly buffer WaveData{
		Wave in_wave[]; 
};

layout(push_constant) uniform PerFrameData{
		mat4 proj;
		mat4 view;
		mat4 model;
		vec3 color;
		float time;
		Vertices vertex;
		WaveData wav;
}pc;

const vec2 pos[4] = vec2[4](
        vec2(1.0, -1.0),
        vec2(1.0, 1.0),
        vec2(-1.0, -1.0),
        vec2(-1.0, 1.0)
    );

vec3 ApplyWaves(vec3 pos);

void main(){
		  Vertex vtx = pc.vertex.in_Vertices[gl_VertexIndex];
			vec3 pos = ApplyWaves(vec3(vtx.x, vtx.y, vtx.z));
			gl_Position = pc.proj * pc.view * pc.model * vec4(pos, 1.0f);
}

float getWaveValue(Wave wave, vec3 pos){
		float w = 2.0 / wave.wavelength;
		float speed = wave.speed * w; 
		float phase = sin(dot(wave.direction, pos.xy) * w + pc.time * speed);
		return wave.amplitude * phase;
}

vec3 ApplyWaves(vec3 pos){
		float height=0.0f;
		for(int i=0; i < 5;i++){
		height += getWaveValue(pc.wav.in_wave[i], pos);
		}
		pos.y += height;
		return pos;
}
