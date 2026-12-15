# Perspective and ray picking

`AbstractCamera` holds a `Projection`, either an `OrthographicProjection` or a `PerspectiveProjection`. Buttons are tested with the ray under the mouse, so they work with both on every layer, also when the camera or the button is tilted.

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

## Ray picking (implemented)

Under perspective a pixel is a line through the world, so each button is tested on its own.

1. `Scene::update` takes `Mouse::mouseRay`, which starts on the near plane, and passes it to `updateButton`. Only a window without a size switches all buttons off.
2. `Button` asks its `Surface` with `raycast(ray, getModelMatrix())` and keeps the hit, see `getMouseHit`. Nothing behind the near plane is hit, but things past the far plane are.
3. `Drag` moves on the plane that the x and y of its parent span through its own position, so it never leaves its layer and works on tilted parents. The grab offset is taken on that plane. While the ray misses it, the drag stays in hand and waits.
4. `DropAccordion` finds slots from the hit on its surface. The length of the row is a setting of its own, surfaces only answer rays.

`AbstractCamera::screenToWorld` and `Mouse::mouseWorld` stay on the z = 0 plane, for things like a custom cursor.

### Not done

- Buttons do not block each other. Once nodes overlap in 3D, sort the hits by distance and give the nearest one the click. A held card has to be left out, or drops under it are never reached.
- `Drop`, `StickyDrop` and `DropAccordion` place cards by world x and y on the layer of the card. On a tilted parent a card off the layer of its drop is not centered on it, and the accordion layout ignores the tilt.
