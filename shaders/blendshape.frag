#version 430 core

// =============================================================================
// Facial BlendShape Fragment Shader
// Blinn-Phong lighting with normal visualization mode
// =============================================================================

// --- Inputs from vertex shader ---
in vec3 vWorldPos;
in vec3 vWorldNormal;
in vec3 vColor;

// --- Uniforms ---
uniform vec3  uLightPos;       // world-space light position
uniform vec3  uLightColor;     // light color (default white)
uniform vec3  uCameraPos;      // camera/eye position
uniform float uAmbientStrength;
uniform float uSpecularStrength;
uniform float uShininess;
uniform int   uRenderMode;     // 0 = shaded, 1 = normals, 2 = wireframe hint

// --- Output ---
out vec4 fragColor;

void main() {
    vec3 N = normalize(vWorldNormal);

    // --- Ambient ---
    vec3 ambient = uAmbientStrength * uLightColor;

    // --- Diffuse (Lambert) ---
    vec3 lightDir = normalize(uLightPos - vWorldPos);
    float diff = max(dot(N, lightDir), 0.0);
    vec3 diffuse = diff * uLightColor;

    // --- Specular (Blinn-Phong) ---
    vec3 viewDir = normalize(uCameraPos - vWorldPos);
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(N, halfDir), 0.0), uShininess);
    vec3 specular = uSpecularStrength * spec * uLightColor;

    // --- Combine lighting ---
    vec3 litColor = (ambient + diffuse + specular) * vColor;

    if (uRenderMode == 0) {
        // Shaded mode
        fragColor = vec4(litColor, 1.0);
    } else if (uRenderMode == 1) {
        // Normal visualization
        vec3 normalColor = N * 0.5 + 0.5;  // map [-1,1] → [0,1]
        fragColor = vec4(normalColor, 1.0);
    } else {
        // Wireframe-friendly: shaded with edge darkening
        float fresnel = pow(1.0 - abs(dot(N, viewDir)), 3.0);
        vec3 wireColor = mix(litColor, vec3(0.1), fresnel * 0.3);
        fragColor = vec4(wireColor, 1.0);
    }
}
