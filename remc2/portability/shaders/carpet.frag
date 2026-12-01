// carpet.frag
// The VR carpet's picture (premultiplied alpha, mipmapped), lit by its folds (carpet.vert)
#version 450

layout(location = 0) in vec2 inUV;
layout(location = 1) in float inShade;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D uCarpet;

void main()
{
	const vec4 colour = texture(uCarpet, inUV);
	if (colour.a < 0.004)
		discard;
	outColor = vec4(min(colour.rgb * inShade, vec3(colour.a)), colour.a);
}
