// carpet.vert
// The VR carpet under the player (OpenXRRenderer): a grid lying flat in the headset's local space, waving gently.
// No vertex buffer: each quad of the grid is 6 vertices, made from gl_VertexIndex. The rows go from the carpet's front
// (far from the eyes) to its back, so with no depth test the nearer folds are drawn over the farther ones.
#version 450

const int kColumns = 48;   // along the carpet (its length, straight ahead)
const int kRows = 24;      // across it (its width)
// The vertex count to draw: kColumns * kRows * 6 (OpenXRRenderer kCarpetVertexCount)

layout(push_constant) uniform PushConstants
{
	mat4 viewProjection;   // the headset's local space to this eye's clip space
	vec4 carpet;           // length, width, metres below the eyes, its middle in front of the eyes (metres)
	vec4 wave;             // time (seconds), height of the waves (metres)
} pc;

layout(location = 0) out vec2 outUV;
layout(location = 1) out float outShade;

// The carpet's height above its rest, at x (right) and ahead (metres in front of the eyes)
float WaveHeight(float x, float ahead)
{
	const float t = pc.wave.x;
	// Calm where the player sits, the full waves from about a metre away
	const float calm = smoothstep(0.25, 1.1, length(vec2(x, ahead)));
	// Waves running back along the carpet, as the wind of flying would push them, and a slower sway across it
	const float along = sin(ahead * 4.8 + t * 2.2) + 0.45 * sin(ahead * 9.0 - x * 2.5 + t * 3.1);
	const float across = 0.25 * sin(x * 7.0 + t * 1.7);
	return pc.wave.y * calm * (along + across);
}

void main()
{
	const int quad = gl_VertexIndex / 6;
	const int corner = gl_VertexIndex % 6;
	const ivec2 corners[6] = ivec2[6](ivec2(0, 0), ivec2(1, 0), ivec2(0, 1), ivec2(1, 0), ivec2(1, 1), ivec2(0, 1));
	const int column = quad / kRows + corners[corner].x;   // 0: the front edge
	const int row = quad % kRows + corners[corner].y;      // 0: the left edge

	const float front = float(column) / float(kColumns);   // 0 at the front, 1 at the back
	const float side = float(row) / float(kRows);          // 0 on the left, 1 on the right
	const float length = pc.carpet.x;
	const float width = pc.carpet.y;
	const float x = (side - 0.5) * width;
	const float ahead = pc.carpet.w + (0.5 - front) * length;

	// The surface's slope (by small steps), to light the folds
	const float h = WaveHeight(x, ahead);
	const float e = 0.02;
	const float slopeX = (WaveHeight(x + e, ahead) - WaveHeight(x - e, ahead)) / (2.0 * e);
	const float slopeAhead = (WaveHeight(x, ahead + e) - WaveHeight(x, ahead - e)) / (2.0 * e);
	// Local space: x right, y up, -z ahead
	const vec3 normal = normalize(vec3(-slopeX, 1.0, slopeAhead));
	const vec3 light = normalize(vec3(0.3, 1.0, -0.5));   // from above, a little ahead and to the right
	outShade = clamp(dot(normal, light) / light.y, 0.55, 1.2);   // 1 where it lies flat

	// The picture's width along the carpet (its right side at the front), its top on the left
	outUV = vec2(1.0 - front, side);
	gl_Position = pc.viewProjection * vec4(x, h - pc.carpet.z, -ahead, 1.0);
}
