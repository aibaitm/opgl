#version 330 core

in vec3 Normal;
in vec3 FragPos;
in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D texture_diffuse1;

void main()
{
    // 光源位置（在视图空间，固定在摄像机前上方）
    vec3 lightPos = vec3(2.0, 2.0, 2.0);
    
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    
    // 漫反射
    float diff = max(dot(norm, lightDir), 0.0);
    
    // 镜面反射（Blinn-Phong）
    vec3 viewDir = normalize(-FragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(norm, halfwayDir), 0.0), 32.0);
    
    vec3 lightColor = vec3(1.0, 1.0, 1.0);
    vec3 objectColor = texture(texture_diffuse1, TexCoords).rgb;
    
    vec3 ambient = 0.15 * objectColor;
    vec3 diffuse = diff * lightColor * objectColor;
    vec3 specular = spec * lightColor * 0.3;
    
    FragColor = vec4(ambient + diffuse + specular, 1.0);
}
