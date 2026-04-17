#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec3 VertexColor;
out vec3 GouraudColor;
out vec4 FragPosLightSpace;  // for shadow mapping

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;  // for shadow mapping

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
uniform Material material;
uniform int renderMode; // 0=mat,1=tex,2=blend,3=phong,4=gouraud

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;
uniform bool dirLightOn;
uniform vec3 viewPos;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;
    VertexColor = vec3(1.0);
    GouraudColor = vec3(1.0);

    // Compute light-space position for shadow lookup
    FragPosLightSpace = lightSpaceMatrix * vec4(FragPos, 1.0);

    if (renderMode == 4) { // Gouraud lighting computed per-vertex
        vec3 norm = normalize(Normal);
        vec3 lightDir = normalize(-dirLight.direction);
        float diff = max(dot(norm, lightDir), 0.0);

        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

        vec3 ambient = dirLight.ambient * material.ambient;
        vec3 diffuse = dirLight.diffuse * diff * material.diffuse;
        vec3 specular = dirLight.specular * spec * material.specular;
        GouraudColor = ambient + diffuse + specular;
    }

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
