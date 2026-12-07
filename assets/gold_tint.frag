uniform sampler2D texture;

void main()
{
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    vec3 gold = pixel.rgb * vec3(1.0, 0.75, 0.3);

    gl_FragColor = vec4(gold, pixel.a);
}