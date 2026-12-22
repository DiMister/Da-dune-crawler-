# Lengthen only the center of a Fusion 360 part

Use this when both ends of a body should stay the same and only the middle should get longer. Typical cases: a chassis rail, a cover, a tube, or an imported STEP/STL conversion.

Pick the method from the part you have:

| Situation | Method |
| --- | --- |
| Original sketch or extrusion still has a length dimension | [Edit the original dimension](#1-edit-the-original-dimension) |
| Imported body, or a part with holes, fillets, or other features in the middle | [Split, move, then loft](#2-split-move-then-loft) |
| Straight, simple middle with no features that must keep their size | [Stretch one half by moving faces](#3-stretch-one-half-by-moving-faces) |

The split-and-loft method is the reliable default.

## 1. Edit the original dimension

If the model was built in Fusion and the timeline still has the sketch or extrusion:

1. Find the sketch or feature that sets the length.
2. Edit the length dimension, or edit the extrusion distance.
3. Let Fusion rebuild the later features.

This keeps the design parametric. Use it whenever the history is still there and the later features still rebuild cleanly.

## 2. Split, move, then loft

This cuts the body in the middle, slides one half out by the extra length, and fills the gap. End features stay the same size.

### Prepare the body

The part must be a solid body. If you started from a mesh:

1. Convert the mesh to a solid (`Mesh` workspace → **Modify → Convert Mesh**).
2. Prefer **Prismatic** conversion when the part is made of flat and cylindrical faces.

### Cut through the middle

1. Create a construction plane through the cut:
   - **Construct → Midplane** if the extra length should sit on the center of two faces.
   - **Construct → Offset Plane** if the cut should sit at a measured distance from an end.
2. Place the plane so it crosses a straight, simple section of the part. Avoid cutting through a hole, fillet, boss, or other feature you want to keep intact.
3. **Modify → Split Body**.
4. Select the body, then select the plane as the splitting tool.
5. Confirm. The browser should now show two bodies.

### Move one half out

1. **Modify → Move/Copy**.
2. Set **Move Object** to **Bodies**.
3. Select one of the two halves.
4. Move it along the length axis by the extra amount you want. Example: `10 mm`.
5. Use **Translate** or enter an exact **X/Y/Z Distance** so the move is recorded and easy to edit later.
6. Confirm. There should now be a gap equal to the extra length.

### Fill the gap

1. **Create → Loft**.
2. Select the two cut faces, one on each half.
3. Set the operation to **Join** if Fusion offers it. Otherwise loft as a new body.
4. If the halves and the loft are still separate bodies, **Modify → Combine**, set the operation to **Join**, and join them into one solid.

Check that the loft follows the same profile as the cut. On a constant cross-section, the loft is a straight extrusion of that cut.

### If the loft fails

- Make sure both cut faces are planar and face each other.
- If the cut went through a hole or a curved feature, undo and move the plane to a simpler section.
- If the two cut profiles do not match, the plane was not square to the length, or the two halves were rotated during the move. Move with a pure translation along one axis.

## 3. Stretch one half by moving faces

This is faster on a plain bar, plate, or tube. Fusion moves the selected faces and stretches the faces that connect them to the unselected half.

1. **Modify → Move/Copy**.
2. Set **Move Object** to **Faces**.
3. Window-select every face on **one half** of the part:
   - Drag left to right to select only faces fully inside the window.
   - Drag right to left to select every face the window crosses.
4. Drag the manipulator, or enter an exact distance, along the length axis.
5. Confirm.

The middle walls stretch. End geometry that was fully selected moves as a rigid group.

Use this only when the stretched zone is a simple wall. Holes, slots, fillets, and bosses in that zone change size or shape.

## Choosing the cut location

Put the cut where the extra length belongs, and where the cross-section is constant:

- Center of a rail or cover: midplane, then add the extra length.
- Extra length needed in one bay of a frame: offset plane through that bay.
- Part with end mounts that must stay put: cut between the mounts, then move only one end assembly.

If both ends must stay equally far from a center feature, split into three bodies, move the two outer bodies apart by half the extra length each, then loft or combine.

## After the change

- Measure the new overall length and the features that were supposed to stay the same.
- Check holes, slots, and mounting faces on both ends.
- If the part is for printing, export the joined solid, not the separate halves.
- If you used **Move/Copy** with **Translate**, the distance is in the timeline and can be edited later. **Free Move** is not stored as a clean parameter.

## Quick checklist

1. Decide whether the original length dimension can still be edited.
2. Otherwise convert the part to a solid if it is still a mesh.
3. Split on a plane through a simple middle section.
4. Move one half by the extra length.
5. Loft the two cut faces and join the result.
6. Measure ends and overall length before exporting.
