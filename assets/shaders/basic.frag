#version 410 core

in vec3 vNormal;
in vec3 vColor;

// Direction the light travels FROM the surface TOWARD the light, world space.
uniform vec3 uLightDir;

out vec4 FragColor;

void main()
{
    vec3 n = normalize(vNormal);
    float diffuse = max(dot(n, normalize(uLightDir)), 0.0);
    float ambient = 0.25;
    FragColor = vec4(vColor * (ambient + 0.75 * diffuse), 1.0);
}
