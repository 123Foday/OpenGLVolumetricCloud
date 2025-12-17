#version 330 core

in vec2 TexCoord; // Updated from uv to match quad.vert

out vec4 FragColor;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D ssao;
uniform sampler2D cloudTexture;

uniform vec3 lightDir;

void main()
{
    // Retrieve data from G-buffer
    vec3 FragPos = texture(gPosition, TexCoord).rgb;
    vec3 Normal = texture(gNormal, TexCoord).rgb;
    vec3 CloudColor = texture(cloudTexture, TexCoord).rgb;
    float AO = texture(ssao, TexCoord).r;
    
    // Check if we hit geometry (assuming background Normal is (0,0,0))
    if (length(Normal) < 0.1) {
        // Background / Sky
        FragColor = vec4(CloudColor, 1.0);
    } 
    else {
        // Geometry Lighting with SSAO
        vec3 albedo = vec3(0.9, 0.8, 0.7); // Light gray/warm concrete
        vec3 lightColor = vec3(1.0, 0.95, 0.8); // Sun color
        
        // Ambient (Applied with SSAO)
        vec3 ambient = vec3(0.4) * albedo * AO; // Darker shadows in corners
        
        // Diffuse
        vec3 L = normalize(-lightDir);
        float diff = max(dot(Normal, L), 0.0);
        vec3 diffuse = diff * lightColor * albedo;
        
        // Simple Specular
        // vec3 viewDir = normalize(-FragPos); // Approximation if View Space
        // vec3 reflectDir = reflect(-L, Normal);
        // float spec = pow(max(dot(viewDir, reflectDir), 0.0), 8.0);
        // vec3 specular = vec3(0.3) * spec; 
        
        vec3 finalColor = ambient + diffuse;
        
        // Tone mapping / Gamma (Optional, but scene should match clouds style)
        // Clouds are already tone mapped in their shader?
        // Let's keep geometry linear and apply simple gamma correction to match
        finalColor = pow(finalColor, vec3(1.0/2.2));
        
        FragColor = vec4(finalColor, 1.0);
    }
}
