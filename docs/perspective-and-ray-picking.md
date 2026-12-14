# Perspective and ray picking

`AbstractCamera` holds a `Projection`, either an `OrthographicProjection` or a `PerspectiveProjection`. Buttons do not use rays yet: `AbstractCamera::screenToWorld` maps the mouse to one point on the z = 0 plane. With an orthographic camera that is exact as long as neither the camera nor the node under the mouse is tilted out of the xy plane. With a perspective or tilted camera it is only exact on layer 0.

## Projection (implemented)

- Each `Projection` subclass builds its matrix from a `Viewport`. `AbstractCamera` owns a copy of its projection and does not know which kind it is. `Camera2d` and `Camera3d` add the node that places it.
- The field of view covers the side the viewport keeps, like zoom does. Both projections then react the same when the window changes shape.
- A camera at `z = 1 / (zoom * tan(fov / 2))` frames the z = 0 plane like an orthographic camera with that zoom, see `Projection::getFramingZ`.
- Layers are real distances under perspective, so keep the steps small.
- Post shaders that turn depth back into layers with `uNear` and `uFar` assume an orthographic projection. `uInvProjection` works for both if the result is divided by w.
- The view uses the world position of the camera and the rotations of it and its parents. Scale is left out, so a scaled or mirrored parent does not zoom or flip the image.
- `AbstractCamera::screenToWorld` is infinite for rays parallel to the z = 0 plane, which a turned camera can have. `Scene::update` then treats the mouse as away.

### One formula for both (not implemented)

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

## Ray picking (not implemented)

Under perspective a pixel is a line through the world, so each button has to be tested on its own plane.

1. `AbstractCamera::screenToRay(viewport, screen)` gives that line for both projections, and `Mouse::mouseRay` gives it for the mouse. This part exists.
2. `updateButton` takes the `Ray` instead of a `vec2`. Overrides that only forward it just change the type.
3. A `Node2d` helper intersects the ray with the node's plane: the point is the world position, the normal is the world z axis. It returns nothing if the ray is parallel to the plane or the hit is behind the origin.
4. `Button` passes the hit through `pointToLocalSpace(vec3)` and tests the collider with x and y.
5. `Drag` keeps its grab offset on that plane, converts the target to parent space, and sets only x and y so its layer does not drift.
6. `DropAccordion` finds slots from the hit on its own plane. Its layout works in world xy, so tilted accordions need more than this.

`AbstractCamera::screenToWorld` and `Mouse::mouseWorld` can stay as the z = 0 plane version, for things like a custom cursor. `Scene::update` no longer has to switch all buttons off when that plane is out of view.

Buttons do not block each other today. Once nodes can overlap in 3D, sort the hits by distance and give the nearest one the click.

### Tests

- hover and drag land correctly on a layered and a tilted button under perspective
- the same with a tilted camera
