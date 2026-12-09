uniform float time;
uniform float bobAmplitude;
uniform float bobSpeed;

void main()
{
    // Read this bird's individual animation phase.
    float phase = gl_Color.r * 6.2831853;

    // Apply vertical bobbing.
    vec4 vertex = gl_Vertex;
    vertex.y -= sin(time * bobSpeed + phase) * bobAmplitude;

    // Transform the vertex into clip space.
    gl_Position = gl_ModelViewProjectionMatrix * vertex;

    // IMPORTANT: Apply SFML's texture transformation matrix.
    gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;

    // Preserve vertex colour and opacity.
    gl_FrontColor = gl_Color;
}