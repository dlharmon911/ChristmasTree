# ChristmasTree

A small C program that draws a procedurally generated 3D Christmas tree in an 800x600 window using [Allegro 5](https://liballeg.org/), OpenGL 3.3 and GLSL shaders.

## What it does

The tree is built in code at startup. Nothing is loaded from a model file, and it is different every run:

- **Trunk and branches:** a four-sided pyramid trunk narrows to a single point at the top. Branches start a little above the bottom, so some bare trunk shows. They spiral up the tree at random angles and droop slightly. Both their length and thickness shrink to nothing at the top, which gives the cone shape.
- **Leaves:** each branch has many small green triangles at random spots along it, randomly angled and sized relative to the branch.
- **Ornaments:** twenty glossy spheres hang from branch tips. More are placed near the bottom than the top. Their colors cycle continuously through the hue wheel.
- **Star:** a yellow five-pointed star sits on the top of the tree.

The tree is lit and shaded by a custom shader (`assets/shaders/`). It gives surfaces a brushed-metal grain, a Fresnel reflection of a room texture, and a specular highlight. The scene is drawn at 60 frames per second.

## License

See `LICENSE.txt`.