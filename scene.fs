#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 VertexColor;
in vec4 FragPosLightSpace;

// ============================================================
// Material
// ============================================================
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

// ============================================================
// Uniforms
// ============================================================
uniform Material material;
uniform sampler2D diffuseMap;
uniform sampler2D shadowMap;          // depth map from light pass
uniform int textureMode; // legacy flag for UV scaling
uniform int renderMode;  // 0=mat,1=tex,2=blend,3=phong,4=gouraud
uniform vec2 texScale; // To fix stretching
uniform bool isSkybox;
uniform vec3 skyTopColor;
uniform vec3 skyBottomColor;
uniform float skyGradientMix;
uniform vec3 globalAmbient;
uniform bool globalAmbientOn;
uniform bool emissiveOn;
uniform vec3 emissiveColor;
uniform float emissiveStrength;
uniform bool shadowsEnabled;         // toggle shadows on/off

// lighting
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;
uniform bool dirLightOn;
uniform vec3 viewPos;

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float k_c;
    float k_l;
    float k_q;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float k_c;
    float k_l;
    float k_q;
};

const int MAX_POINT_LIGHTS = 16;
uniform int numPointLights;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform bool spotLightOn;

in vec3 GouraudColor;

// ============================================================
// PCF Shadow calculation (3x3 kernel, softens shadow edges)
// ============================================================
float calcShadow(vec4 fragPosLightSpace, vec3 norm, vec3 lightDir)
{
    if (!shadowsEnabled) return 0.0;

    // Perform perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    // Transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;

    // Outside light frustum — no shadow
    if (projCoords.z > 1.0) return 0.0;

    // Bias to remove shadow acne — scale by angle
    float bias = max(0.005 * (1.0 - dot(norm, lightDir)), 0.0005);

    // PCF: sample 3x3 neighbourhood
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (projCoords.z - bias) > pcfDepth ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;

    return shadow;
}

vec3 calcPointLight(PointLight light, vec3 norm, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    float d = length(light.position - fragPos);
    float att = 1.0 / (light.k_c + light.k_l * d + light.k_q * d * d);

    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * diff * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    return (ambient + diffuse + specular) * att;
}

vec3 calcSpotLight(SpotLight light, vec3 norm, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = max(light.cutOff - light.outerCutOff, 0.0001);
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    float d = length(light.position - fragPos);
    float att = 1.0 / (light.k_c + light.k_l * d + light.k_q * d * d);

    vec3 ambient = light.ambient * material.ambient;
    vec3 diffuse = light.diffuse * diff * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    return ambient * att + (diffuse + specular) * att * intensity;
}

// ============================================================
// Main
// ============================================================
void main()
{
    vec2 finalTexCoords = TexCoords;
    if (texScale.x > 0.0 || texScale.y > 0.0) {
        finalTexCoords = TexCoords * texScale;
    }

    // Base color selection (unlit modes)
    vec3 baseColor = material.diffuse;
    if (renderMode == 1 && textureMode != 0) { // texture only
        baseColor = texture(diffuseMap, finalTexCoords).rgb;
    } else if ((renderMode == 2 || renderMode == 4) && textureMode != 0) { // blend
        baseColor *= texture(diffuseMap, finalTexCoords).rgb;
    }

    if (isSkybox) {
        float t = clamp((FragPos.y - viewPos.y + 110.0) / 220.0, 0.0, 1.0);
        vec3 gradient = mix(skyBottomColor, skyTopColor, t);
        baseColor = mix(baseColor, gradient, skyGradientMix);
    }

    if (renderMode < 3) {
        vec3 e = emissiveOn ? emissiveColor * emissiveStrength : vec3(0.0);
        FragColor = vec4(baseColor + e, 1.0);
        return;
    }

    // Gouraud lighting (per-vertex) * surface base color
    if (renderMode == 4) {
        vec3 e = emissiveOn ? emissiveColor * emissiveStrength : vec3(0.0);
        FragColor = vec4(baseColor * GouraudColor + e, 1.0);
        return;
    }

    // ---- Phong lighting per-fragment ----
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(-dirLight.direction);
    float diff = max(dot(norm, lightDir), 0.0);

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    vec3 ambient = dirLightOn ? dirLight.ambient * material.ambient : vec3(0.0);
    vec3 diffuse = dirLightOn ? dirLight.diffuse * diff * material.diffuse : vec3(0.0);
    vec3 specular = dirLightOn ? dirLight.specular * spec * material.specular : vec3(0.0);

    // Shadow factor — only dims directional diffuse + specular
    float shadow = calcShadow(FragPosLightSpace, norm, lightDir);

    vec3 lighting = ambient + (1.0 - shadow * 0.6) * (diffuse + specular);

    int count = min(numPointLights, MAX_POINT_LIGHTS);
    for (int i = 0; i < count; ++i) {
        lighting += calcPointLight(pointLights[i], norm, FragPos, viewDir);
    }

    if (spotLightOn) {
        lighting += calcSpotLight(spotLight, norm, FragPos, viewDir);
    }

    if (globalAmbientOn) {
        lighting += globalAmbient * material.ambient;
    }

    vec3 finalColor = baseColor * lighting;
    if (emissiveOn) {
        finalColor += emissiveColor * emissiveStrength;
    }

    FragColor = vec4(finalColor, 1.0);
}
