uniform sampler2D texture;

void main()
{
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    float white = dot(pixel.rgb, vec3(1, 1, 1));

    gl_FragColor = vec4(white, white, white, pixel.a);
}