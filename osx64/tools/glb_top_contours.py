"""Top-view outlines of a .glb model of the mouse, for panel/ArtworkPhoto.mm.

Usage (from osx64/):
    python3 tools/glb_top_contours.py ../assets/delux_seeker_mouse.glb [render.png]

Projects the mesh into the drawing's coordinate space (1 unit = 470 px,
centered on 300,300, rotated 180°: front up, thumb side left), then prints:
- FULL: the full silhouette (base included);
- BODY: the body alone (height > 0.12, connected component, cable removed).
With a second argument, writes a shaded render with a grid (25 px step),
used to place the buttons by hand.

The file is read as data only (binary glTF, float/uint accessors).
"""
import json
import struct
import sys
from collections import deque

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SCALE, CENTER, SIZE = 470.0, 300.0, 600


def load_mesh(path):
    data = open(path, 'rb').read()
    offset, chunks = 12, []
    while offset < len(data):
        length, _ = struct.unpack_from('<I4s', data, offset)
        chunks.append(data[offset + 8:offset + 8 + length])
        offset += 8 + length
    gltf, binary = json.loads(chunks[0]), chunks[1]

    def accessor(index):
        a = gltf['accessors'][index]
        view = gltf['bufferViews'][a['bufferView']]
        width = {'SCALAR': 1, 'VEC3': 3}[a['type']]
        dtype = {5126: np.float32, 5125: np.uint32, 5123: np.uint16}[a['componentType']]
        start = view.get('byteOffset', 0) + a.get('byteOffset', 0)
        values = np.frombuffer(binary, dtype, a['count'] * width, start)
        return values.reshape(a['count'], width) if width > 1 else values

    primitive = gltf['meshes'][0]['primitives'][0]
    vertices = accessor(primitive['attributes']['POSITION']).astype(float)
    return vertices, accessor(primitive['indices']).reshape(-1, 3)


def height_map(xs, ys, heights, faces):
    image = Image.new('F', (SIZE, SIZE), -1.0)
    draw = ImageDraw.Draw(image)
    face_heights = heights[faces].mean(1)
    for i in np.argsort(face_heights):
        draw.polygon([(xs[j], ys[j]) for j in faces[i]], fill=float(face_heights[i]))
    return np.asarray(image)


def opened(mask, size):
    image = Image.fromarray((mask * 255).astype('uint8'))
    image = image.filter(ImageFilter.MinFilter(size)).filter(ImageFilter.MaxFilter(size))
    return np.asarray(image) > 0


def component(mask, seed):
    seen = np.zeros_like(mask)
    queue = deque([seed])
    seen[seed] = True
    while queue:
        y, x = queue.popleft()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            ny, nx = y + dy, x + dx
            if 0 <= ny < SIZE and 0 <= nx < SIZE and mask[ny, nx] and not seen[ny, nx]:
                seen[ny, nx] = True
                queue.append((ny, nx))
    return seen


def contour(mask, step=8):
    right, left = [], []
    rows = np.where(mask.any(1))[0]
    for y in list(range(rows.min(), rows.max(), step)) + [rows.max()]:
        xs = np.where(mask[y])[0]
        right.append((int(xs.max()), int(y)))
        left.append((int(xs.min()), int(y)))
    return right + left[::-1]


def shaded_grid(xs, ys, heights, faces, path):
    triangles = np.stack([xs, ys, heights * SCALE], 1)[faces]
    normals = np.cross(triangles[:, 1] - triangles[:, 0], triangles[:, 2] - triangles[:, 0])
    normals /= np.linalg.norm(normals, axis=1, keepdims=True) + 1e-12
    light = np.array([-0.45, -0.55, 0.7])
    shade = np.clip(np.abs(normals @ (light / np.linalg.norm(light))), 0, 1)
    image = Image.new('RGB', (SIZE * 2, SIZE * 2), (250, 250, 250))
    draw = ImageDraw.Draw(image)
    for i in np.argsort(triangles[:, :, 2].mean(1)):
        c = int(25 + 215 * shade[i])
        draw.polygon([(xs[j] * 2, ys[j] * 2) for j in faces[i]], fill=(c, c, c))
    for v in range(0, SIZE, 25):
        color = (255, 0, 0) if v % 100 == 0 else (255, 175, 175)
        draw.line([(v * 2, 0), (v * 2, SIZE * 2)], fill=color)
        draw.line([(0, v * 2), (SIZE * 2, v * 2)], fill=color)
        if v % 50 == 0:
            draw.text((v * 2 + 2, 2), str(v), fill=(200, 0, 0))
            draw.text((2, v * 2 + 2), str(v), fill=(200, 0, 0))
    image.save(path)


def main():
    vertices, faces = load_mesh(sys.argv[1])
    xs = CENTER - vertices[:, 0] * SCALE
    ys = CENTER - vertices[:, 2] * SCALE
    heights = vertices[:, 1]
    hmap = height_map(xs, ys, heights, faces)
    print('FULL', contour(component(opened(hmap >= 0, 13), (300, 330))))
    print('BODY', contour(component(opened(hmap > 0.12, 9), (300, 300))))
    if len(sys.argv) > 2:
        shaded_grid(xs, ys, heights, faces, sys.argv[2])


if __name__ == '__main__':
    main()
