#version 430 core

// =============================================================================
// Facial BlendShape Vertex Shader
//
// Computes: P_final = P_base + sum(W_i * Delta_P_i)
// All heavy lifting on GPU via SSBO indexed by gl_VertexID
// =============================================================================

// --- SSBO: Base vertex positions ---
layout(std430, binding = 0) readonly buffer BaseBuffer {
    vec3 basePositions[];
};

// --- SSBO: Flattened delta vectors ---
// Layout: [expr0_vert0, expr0_vert1, ..., expr0_vertN,
//           expr1_vert0, expr1_vert1, ..., expr1_vertN,
//           ...]
layout(std430, binding = 1) readonly buffer DeltaBuffer {
    vec3 deltas[];
};

// --- Uniforms ---
uniform float uWeights[64];   // blend weights per expression (up to 64)
uniform int   uNumExpressions; // number of active expressions
uniform int   uNumVertices;    // total vertex count (per expression)
uniform mat4  uMVP;           // model-view-projection matrix
uniform mat4  uModel;         // model matrix (for normal transform)
uniform mat3  uNormalMatrix;  // normal matrix (transpose of inverse model)

// --- Inputs ---
// (Position fetched from SSBO via gl_VertexID)
// Normal is also from SSBO at binding 2

layout(std430, binding = 2) readonly buffer NormalBuffer {
    vec3 baseNormals[];
};

// --- Outputs to fragment shader ---
out vec3 vWorldPos;
out vec3 vWorldNormal;
out vec3 vViewDir;
out vec3 vColor;

// Simple color mapping based on face region
vec3 regionColor(vec3 pos) {
    // Map regions to slightly different skin tones for visual clarity
    float cheekDist = length(pos.xy - vec2(0.3, -0.05));
    float lipDist = length(pos.xy - vec2(0.0, -0.35));

    vec3 skinBase = vec3(1.0, 0.85, 0.72);  // lighter skin tone for visibility

    // Slightly redder cheeks
    float cheekRed = exp(-cheekDist * cheekDist * 40.0) * 0.08;

    // Slightly pinker lips
    float lipPink = exp(-lipDist * lipDist * 60.0) * 0.12;

    vec3 color = skinBase;
    color.r += cheekRed + lipPink;
    color.g -= lipPink * 0.3;
    color.b -= cheekRed * 0.2 + lipPink * 0.5;

    return color;
}

void main() {
    // --- Step 1: Fetch base position ---
    vec3 pos = basePositions[gl_VertexID];

    // --- Step 2: Accumulate weighted deltas ---
    for (int i = 0; i < uNumExpressions; i++) {
        float w = uWeights[i];
        if (abs(w) > 0.0001) {
            vec3 delta = deltas[i * uNumVertices + gl_VertexID];
            pos += w * delta;
        }
    }

    // --- Step 3: Transform to clip space ---
    vec4 worldPos = uModel * vec4(pos, 1.0);
    gl_Position = uMVP * vec4(pos, 1.0);

    // --- Step 4: Compute normal ---
    // Use the base normal; for production code you'd also blend normals
    vec3 normal = baseNormals[gl_VertexID];
    vWorldNormal = normalize(uNormalMatrix * normal);

    // --- Step 5: Pass to fragment shader ---
    vWorldPos = worldPos.xyz;
    vColor = regionColor(pos);
}
