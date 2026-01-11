#version 330 core

uniform vec3 lightColor;
uniform vec3 lightColor2;
uniform sampler2D texture1;
uniform vec3 lightPosition;
uniform vec3 lightPosition2;
uniform vec3 viewPosition;
uniform bool isSun;

out vec4 fragColor;

in vec2 textureCoordinates;
in vec3 fragmentPositions;
in vec3 normals;

void main()
{
    // I implemented a modified version of the Phong algorithm from learnopengl.com, suitable for 2 lights, and also handling alpha (for the cloud effect). I find it works better than when I tried to implement the algorithm from the lecture slides.

    vec3 textureColor = texture(texture1, textureCoordinates).rgb;
    vec3 norm = normalize(normals);
    vec3 viewDirection = normalize(viewPosition - fragmentPositions);

    // handle light1
    float ambientStrength1 = 0.2;
    if (isSun) { ambientStrength1 = 0.7; }
    float specularStrength1 = 0.9;

    vec3 lightDirection1 = normalize(lightPosition - fragmentPositions);
    vec3 reflectDirection1 = reflect(-lightDirection1, norm);

    float diff1 = max(dot(norm, lightDirection1), 0.0);
    float spec1 = pow(max(dot(viewDirection, reflectDirection1), 0.0), 32.0);

    vec3 ambient1 = ambientStrength1 * textureColor * lightColor;
    vec3 diffuse1 = diff1 * textureColor * lightColor;
    vec3 specular1 = specularStrength1 * spec1 * lightColor;

    // handle light2
    float ambientStrength2 = 0.1;
    float specularStrength2 = 0.9;

    vec3 lightDirection2 = normalize(lightPosition2 - fragmentPositions);
    vec3 reflectDirection2 = reflect(-lightDirection2, norm);

    float diff2 = max(dot(norm, lightDirection2), 0.0);
    float spec2 = pow(max(dot(viewDirection, reflectDirection2), 0.0), 32.0);

    vec3 ambient2 = ambientStrength2 * textureColor * lightColor2;
    vec3 diffuse2 = diff2 * textureColor * lightColor2;
    vec3 specular2 = specularStrength2 * spec2 * lightColor2;

    // combine lighting for final result
    vec3 result = ambient1 + ambient2 + diffuse1 + diffuse2 + specular1 + specular2;

    // handle alpha for clouds
    float alpha = texture(texture1, textureCoordinates).a;
    fragColor = vec4(result, alpha);
}