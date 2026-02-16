#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout: require

struct Vertex{
		float x,y,z;
		float nx,ny,nz;
		float u,v;
};

layout(buffer_reference, scalar) readonly buffer Vertices{
		Vertex in_Vertex[];
};

struct BufferPerFrame{
		vec4 lightPos;
		vec4 lightColor;
		vec4 viewPos;
		float ambientStrenght;
		float specularStrenght;
		float shiness;
		float padding;
};

layout(buffer_reference, scalar) readonly buffer BufferPerFrameData{
		BufferPerFrame perFrameData;
};
