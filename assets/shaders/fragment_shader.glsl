#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 LocalPos;
in vec3 Normal;
in vec4 VertColor;

uniform sampler2D al_tex;     // Reflection texture passed to al_draw_prim
uniform bool al_use_tex;      // Built-in Allegro flag
uniform vec3 viewPos;         // Camera position in world space
uniform vec3 lightDir;        // Direction TO light
uniform float metallic;       // 1.0 = brushed aluminum/soda can, 0.1 = glass ornament

// Fast 3D hash and value noise
float hash(vec3 p) {
    p = fract(p * 0.3183099 + 0.1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float noise(vec3 x) {
    vec3 i = floor(x);
    vec3 f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    
    return mix(
        mix(mix(hash(i + vec3(0,0,0)), hash(i + vec3(1,0,0)), f.x),
            mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y),
        mix(mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
            mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y),
        f.z
    );
}

void main() {
    vec3 baseNorm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 lDir = normalize(lightDir);

    // Discard back-facing fragments
    float NdotV = dot(baseNorm, viewDir);
    if (NdotV <= 0.0) {
        discard;
    }

    // 1. Procedural Brushed-Metal Grain (UV-less, locked to object space)
    // Stretch noise: tight frequency across Y/Z (140.0), long streaks along X (6.0)
    vec3 brushCoord = LocalPos * vec3(6.0, 140.0, 140.0);
    float grain = noise(brushCoord);
    float grainOffset = noise(brushCoord + vec3(0.0, 0.25, 0.25));
    
    // Create micro-ridges from the noise derivative to perturb the normal
    float microSlope = (grainOffset - grain);
    // Tangent vector roughly perpendicular to the brush direction
    vec3 tangent = normalize(cross(baseNorm, abs(baseNorm.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0)));
    
    // Perturb normal slightly (scaled by `metallic` so glass stays smooth)
    vec3 norm = normalize(baseNorm + tangent * microSlope * 0.22 * metallic);
    NdotV = max(dot(norm, viewDir), 0.001);

    // 2. Reflection Vector & Spherical Environment Sampling
    vec3 R = reflect(-viewDir, norm);
    vec2 envUV = vec2(
        atan(R.z, R.x) / 6.2831853 + 0.5,
        asin(clamp(R.y, -1.0, 1.0)) / 3.1415926 + 0.5
    );

    vec3 envSample = al_use_tex ? texture(al_tex, envUV).rgb : vec3(0.5 + 0.5 * R.y);

    // 3. Metallic Tint & Grain Modulation
    // Subtle micro-variation (0.90 to 1.08) across the brushed lines
    float brushAlbedoMod = mix(1.0, 0.90 + grain * 0.18, metallic);
    vec3 reflectionTint = mix(vec3(1.0), VertColor.rgb * 1.4, metallic) * brushAlbedoMod;
    vec3 reflectedColor = envSample * reflectionTint;

    // 4. Specular Highlight (stretched slightly by the perturbed normal)
    vec3 halfDir = normalize(lDir + viewDir);
    float specAngle = max(dot(norm, halfDir), 0.0);
    float specular = pow(specAngle, mix(64.0, 24.0, metallic));
    vec3 specColor = reflectionTint * specular * 1.25;

    // 5. Schlick Fresnel
    float f0 = mix(0.05, 0.88, metallic);
    float fresnel = f0 + (1.0 - f0) * pow(1.0 - NdotV, 5.0);

    // 6. Final Color & Alpha
    vec3 baseBody = VertColor.rgb * brushAlbedoMod * (0.35 + 0.65 * max(dot(norm, lDir), 0.0));
    vec3 finalColor = mix(baseBody, reflectedColor, fresnel) + specColor;

    float baseAlpha = mix(0.35, 0.96, metallic);
    float alpha = clamp(baseAlpha + fresnel * 0.65 + specular * 0.5, 0.0, 1.0) * VertColor.a;

    FragColor = vec4(finalColor, alpha);
}
