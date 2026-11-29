# Illustrated examples

## 1. Select a walking animation

Open **Sprites → player_idle_right** in the BattleDroids sample. The large canvas shows the sheet; animation and frame settings are on the right.

![Sprite-sheet editor with a large sheet canvas and compact animation controls](images/sprite-editor.png)

1. Select **Detect Frames** to identify the regular grid.
2. Confirm the frame width and height. The sample contains **6 columns and 5 rows**.
3. Choose **Row**, **First column**, and **Last column**. Rows and columns start at **1**. A last column of **0** means the final available column.
4. For a single idle frame, set first and last column to the same value. For a walk, select several columns and set animation speed.
5. Watch the animation preview before choosing **Save Changes**.

The wheel scrolls the settings panel. **Ctrl + wheel** over the sheet zooms, and the **middle mouse button** pans. **Fit** shows the whole sheet again.

### Example in Game Loop

This assigns the sheet and chooses an exact row and frame range while the right arrow is held:

```csharp
if (KeyDown(Key.Right))
{
    this.Sprite("s1", 3, 1, 6);
}
```

This example only selects animation; movement is a separate instruction. Row 3 is the sample's right-facing walk. Different artwork can use a different row order.

## 2. Shape the strawberry's collision outline

Open **Entities → strawberry_static**. The controls are on the left; the sprite and mask are on the right.

![Strawberry Entity editor showing cyan collision pixels and orange polygon vertices](images/entity-mask.png)

- **Cyan** follows the collision pixels.
- **Orange** shows the convex physics outline. Its dots are editable vertices.
- The pale rectangle provides mask-bounds handles.

### Try a small edit

1. Drag an orange dot slightly inward. The mask switches to **Polygon**.
2. Double-click an orange edge to insert a dot, if there are fewer than eight vertices.
3. Right-click a dot to remove it. At least three must remain.
4. Choose **Save Changes**, then Run your collision test level.

The outline must stay convex and cannot cross itself. An invalid move is ignored. The strawberry's initial outline can already contain eight points; remove one before adding another. Pixel collisions and the physics body use the saved polygon.

For this sample, **Collision = Solid** and **Physics = Static** make the strawberry a stationary obstacle. A dynamic body can move under physics; changing only the mask does not enable physics.

**Reset Mask** returns to the sprite's Alpha mask. **Cancel** discards your unsaved edits.

## More illustrated guides to add

Next guides will cover creating a level, keyboard movement, timers, paths and mouse dragging. Each guide should be checked against the current engine before it is added.

