# Perspective and ray picking (not implemented)

Design notes for later. Today `Camera` is orthographic, and `Camera::screenToWorld` maps the mouse to one point on the z = 0 plane. That is exact as long as the node under the mouse is not tilted out of the xy plane.

## Projection

Make the projection a value the camera holds, so it can be chosen in the constructor and switched at runtime:

```cpp
Camera a(width, height, Projection::orthographic(0.5f));
Camera b(width, height, Projection::perspective(glm::radians(60.0f)));
a.setProjection(Projection::perspective(glm::radians(60.0f)));
```

- `Projection` builds either matrix from an aspect, and is the only code that knows the difference.
- `Camera` stays one class outside the node tree, so code using `Camera*` does not change. It needs a z position and a rotation, which it does not have today.
- Use a horizontal field of view. The orthographic camera keeps its width fixed when the window changes shape, and this makes perspective do the same.
- A camera at `z = 1 / tan(fov / 2)` frames the z = 0 plane like an orthographic camera with zoom 1. Start perspective cameras there, at z = 0 they would see nothing on layer 0.
- The near plane must be above 0. 0.01 to 1000 is a reasonable default.
- Layers become real distances under perspective, so keep the steps small.
- Post shaders that turn depth back into layers assume an orthographic projection.

### One formula for both

With half-height `h` at focus distance `d`, aspect `a`, and clip planes `n` and `f`:

```
w  = 1 - k(z + d)      k = 1/d  perspective, vertical fov = 2 atan(h / d)
                       k = 0    orthographic
x' = x / (h a)
y' = y / h
z' = A z + B

A = -(w(n) + w(f)) / (f - n)
B = -w(n) + A n
w(n) = 1 - k(d - n)
w(f) = 1 - k(d - f)
```

`k = 1/d` gives the standard perspective matrix divided by `d`, which is the same projection. `d` has to be chosen: a perspective matrix alone does not say which distance should keep its size. `glm::ortho` and `glm::perspective` are enough unless something animates `k` between the two.

## Ray picking

Under perspective a pixel is a line through the world, so each button has to be tested on its own plane.

```cpp
struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};
```

1. `Camera::screenToRay(screen)` next to `screenToWorld`: unproject the pixel at two depths with the inverse of `projection * view`, and go from the near point to the far one. This works for both projections.
2. `updateButton` takes the `Ray` instead of a `vec2`. Overrides that only forward it just change the type.
3. A `Node2d` helper intersects the ray with the node's plane: the point is the world position, the normal is the world z axis. It returns nothing if the ray is parallel to the plane or the hit is behind the origin.
4. `Button` passes the hit through `pointToLocalSpace(vec3)` and tests the collider with x and y.
5. `Drag` keeps its grab offset on that plane, converts the target to parent space, and sets only x and y so its layer does not drift.
6. `DropAccordion` finds slots from the hit on its own plane. Its layout works in world xy, so tilted accordions need more than this.

`Camera::screenToWorld` and `Mouse::mouseWorld` can stay as the z = 0 plane version, for things like a custom cursor.

Buttons do not block each other today. Once nodes can overlap in 3D, sort the hits by distance and give the nearest one the click.

### Tests

- `worldToScreen` then `screenToRay` passes through the starting point, for both projections
- both projections frame z = 0 the same at several window shapes
- hover and drag land correctly on a layered and a tilted button under perspective
