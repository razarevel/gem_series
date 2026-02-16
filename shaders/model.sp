#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout: require

struct Vertex{
		float x, y, z;
		float nx, ny, nz;
		float u,v;
		float tx, ty, tz;
		float bx, by, bz;
};

layout(buffer_reference, scalar) readonly buffer Vertices{
		Vertex in_Vertex[];
};

struct BufferPerFrame{
		vec4 lightPos;
		vec4 lightColor;
		vec4 viewPos;
		vec4 specularColor;
		float ambientStrenght;
		float specularStrenght;
		uint tbn;
};

layout(buffer_reference, scalar) readonly buffer BufferPerFrameData{
		BufferPerFrame perFrameData;
};

struct ModelPerFrameData {
  vec3 color;
  uint diffuseTex;
  uint normalGlTex;
  uint armTex;
  uint aoTex;
  uint roughTex;
};

layout(buffer_reference, scalar) readonly buffer ModelPerFrameBuffer{
		ModelPerFrameData perFrameData;
};
