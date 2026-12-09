uniform float time;
uniform float bobAmplitude;
uniform float bobSpeed;

void main()
{
    // The red vertex-colour channel contains this bird's phase.
    float phase = gl_Color.r * 6.2831853;

    vec4 vertex = gl_Vertex;

    // Move the whole bird vertically.
    vertex.y -= sin(time * bobSpeed + phase) * bobAmplitude;

    gl_Position = gl_ModelViewProjectionMatrix * vertex;

    // Preserve the texture coordinates and opacity.
    gl_TexCoord[0] = gl_MultiTexCoord0;
    gl_FrontColor = vec4(1.0, 1.0, 1.0, gl_Color.a);
}