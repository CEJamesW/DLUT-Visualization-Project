import math
from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"


positions = []
texcoords = []
normals = []
faces = []


def normalize(v):
    x, y, z = v
    length = math.sqrt(x * x + y * y + z * z)
    if length == 0:
        return (0.0, 0.0, 1.0)
    return (x / length, y / length, z / length)


def cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def add_vertex(position, texcoord, normal):
    positions.append(position)
    texcoords.append(texcoord)
    normals.append(normalize(normal))
    return len(positions)


def add_tri(a, b, c, uva, uvb, uvc, normal=None):
    if normal is None:
        normal = cross(sub(b, a), sub(c, a))
    ia = add_vertex(a, uva, normal)
    ib = add_vertex(b, uvb, normal)
    ic = add_vertex(c, uvc, normal)
    faces.append((ia, ib, ic))


def add_quad(a, b, c, d, u0=0.0, v0=0.0, u1=1.0, v1=1.0, normal=None):
    add_tri(a, b, c, (u0, v1), (u1, v1), (u1, v0), normal)
    add_tri(a, c, d, (u0, v1), (u1, v0), (u0, v0), normal)


def add_grid_quad(a, b, c, d, nx, ny, uv_offset=(0.0, 0.0), uv_scale=(1.0, 1.0)):
    ax, ay, az = a
    bx, by, bz = b
    cx, cy, cz = c
    dx, dy, dz = d
    normal = cross(sub(b, a), sub(c, a))
    for iy in range(ny):
        ty0 = iy / ny
        ty1 = (iy + 1) / ny
        for ix in range(nx):
            tx0 = ix / nx
            tx1 = (ix + 1) / nx

            def interp(tx, ty):
                top = (ax + (bx - ax) * tx, ay + (by - ay) * tx, az + (bz - az) * tx)
                bottom = (dx + (cx - dx) * tx, dy + (cy - dy) * tx, dz + (cz - dz) * tx)
                return (
                    top[0] + (bottom[0] - top[0]) * ty,
                    top[1] + (bottom[1] - top[1]) * ty,
                    top[2] + (bottom[2] - top[2]) * ty,
                )

            p00 = interp(tx0, ty0)
            p10 = interp(tx1, ty0)
            p11 = interp(tx1, ty1)
            p01 = interp(tx0, ty1)
            u0 = uv_offset[0] + tx0 * uv_scale[0]
            u1 = uv_offset[0] + tx1 * uv_scale[0]
            v0 = uv_offset[1] + ty0 * uv_scale[1]
            v1 = uv_offset[1] + ty1 * uv_scale[1]
            add_quad(p00, p10, p11, p01, u0, v0, u1, v1, normal)


def add_box(center, size, uv_offset=(0.0, 0.0), uv_scale=(1.0, 1.0)):
    cx, cy, cz = center
    sx, sy, sz = (size[0] / 2.0, size[1] / 2.0, size[2] / 2.0)
    x0, x1 = cx - sx, cx + sx
    y0, y1 = cy - sy, cy + sy
    z0, z1 = cz - sz, cz + sz
    add_grid_quad((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), 4, 3, uv_offset, uv_scale)
    add_grid_quad((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), 4, 3, uv_offset, uv_scale)
    add_grid_quad((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), 3, 3, uv_offset, uv_scale)
    add_grid_quad((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), 3, 3, uv_offset, uv_scale)
    add_grid_quad((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0), 4, 2, uv_offset, uv_scale)
    add_grid_quad((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), 4, 2, uv_offset, uv_scale)


def roof_z_at_x(x, x_eave=0.075, z_eave=0.17, z_peak=0.26):
    return z_peak + (z_eave - z_peak) * (abs(x) / x_eave)


def add_roof_chimney(center_xy, size_xy, top_z, embed=0.012, uv_offset=(0.72, 0.52), uv_scale=(0.18, 0.22)):
    cx, cy = center_xy
    sx, sy = size_xy[0] / 2.0, size_xy[1] / 2.0
    x0, x1 = cx - sx, cx + sx
    y0, y1 = cy - sy, cy + sy
    z00 = roof_z_at_x(x0) - embed
    z10 = roof_z_at_x(x1) - embed
    z11 = roof_z_at_x(x1) - embed
    z01 = roof_z_at_x(x0) - embed

    p000 = (x0, y0, z00)
    p100 = (x1, y0, z10)
    p110 = (x1, y1, z11)
    p010 = (x0, y1, z01)
    p001 = (x0, y0, top_z)
    p101 = (x1, y0, top_z)
    p111 = (x1, y1, top_z)
    p011 = (x0, y1, top_z)

    add_grid_quad(p010, p110, p111, p011, 4, 3, uv_offset, uv_scale)
    add_grid_quad(p100, p000, p001, p101, 4, 3, uv_offset, uv_scale)
    add_grid_quad(p000, p010, p011, p001, 3, 3, uv_offset, uv_scale)
    add_grid_quad(p110, p100, p101, p111, 3, 3, uv_offset, uv_scale)
    add_grid_quad(p011, p111, p101, p001, 4, 2, uv_offset, uv_scale)
    add_grid_quad(p000, p100, p110, p010, 4, 2, uv_offset, uv_scale)


def add_cylinder(center, radius, height, segments, uv_offset=(0.0, 0.72), uv_scale=(0.25, 0.25)):
    cx, cy, cz = center
    y0 = cy - height / 2.0
    y1 = cy + height / 2.0
    top_center = (cx, y1, cz)
    bottom_center = (cx, y0, cz)
    for i in range(segments):
        a0 = 2.0 * math.pi * i / segments
        a1 = 2.0 * math.pi * (i + 1) / segments
        p0 = (cx + radius * math.cos(a0), y0, cz + radius * math.sin(a0))
        p1 = (cx + radius * math.cos(a1), y0, cz + radius * math.sin(a1))
        p2 = (cx + radius * math.cos(a1), y1, cz + radius * math.sin(a1))
        p3 = (cx + radius * math.cos(a0), y1, cz + radius * math.sin(a0))
        n0 = normalize((math.cos(a0), 0.0, math.sin(a0)))
        n1 = normalize((math.cos(a1), 0.0, math.sin(a1)))
        u0 = uv_offset[0] + (i / segments) * uv_scale[0]
        u1 = uv_offset[0] + ((i + 1) / segments) * uv_scale[0]
        add_tri(p0, p1, p2, (u0, uv_offset[1]), (u1, uv_offset[1]), (u1, uv_offset[1] + uv_scale[1]), n0)
        add_tri(p0, p2, p3, (u0, uv_offset[1]), (u1, uv_offset[1] + uv_scale[1]), (u0, uv_offset[1] + uv_scale[1]), n1)
        add_tri(top_center, p3, p2, (uv_offset[0] + 0.12, uv_offset[1] + 0.12), (u0, uv_offset[1]), (u1, uv_offset[1]), (0.0, 1.0, 0.0))
        add_tri(bottom_center, p1, p0, (uv_offset[0] + 0.12, uv_offset[1] + 0.12), (u1, uv_offset[1]), (u0, uv_offset[1]), (0.0, -1.0, 0.0))


def build_house():
    # Modeling convention: X/Y lie on the ArUco marker plane, positive Z rises toward the camera.
    add_box((0.0, 0.0, 0.09), (0.12, 0.10, 0.16), (0.0, 0.0), (0.48, 0.50))

    z_eave = 0.17
    z_peak = 0.26
    x0, x1 = -0.075, 0.075
    y0, y1 = -0.065, 0.065
    add_tri((x0, y1, z_eave), (x1, y1, z_eave), (0.0, y1, z_peak), (0.52, 0.42), (0.94, 0.42), (0.73, 0.02))
    add_tri((x1, y0, z_eave), (x0, y0, z_eave), (0.0, y0, z_peak), (0.52, 0.42), (0.94, 0.42), (0.73, 0.02))

    # Roof slopes.
    add_grid_quad((x0, y0, z_eave), (0.0, y0, z_peak), (0.0, y1, z_peak), (x0, y1, z_eave), 8, 4, (0.52, 0.0), (0.42, 0.45))
    add_grid_quad((0.0, y0, z_peak), (x1, y0, z_eave), (x1, y1, z_eave), (0.0, y1, z_peak), 8, 4, (0.52, 0.0), (0.42, 0.45))

    # Door, windows, chimney, base, and marker-like shadow plate make the model identifiable.
    add_box((0.0, 0.052, 0.055), (0.028, 0.006, 0.055), (0.02, 0.55), (0.10, 0.14))
    add_box((-0.04, 0.052, 0.125), (0.024, 0.006, 0.028), (0.18, 0.55), (0.12, 0.12))
    add_box((0.04, 0.052, 0.125), (0.024, 0.006, 0.028), (0.18, 0.55), (0.12, 0.12))
    add_roof_chimney((0.045, -0.025), (0.025, 0.025), 0.285)
    add_box((0.0, 0.0, 0.015), (0.16, 0.14, 0.03), (0.42, 0.55), (0.18, 0.18))

    # Small antenna mast and bead add curved geometry.
    add_cylinder((-0.055, -0.02, 0.285), 0.006, 0.10, 20)
    add_cylinder((-0.055, -0.02, 0.345), 0.014, 0.018, 24, (0.28, 0.72), (0.18, 0.18))


def write_obj():
    obj_path = ASSETS / "model.obj"
    mtl_path = ASSETS / "model.mtl"
    with obj_path.open("w", encoding="ascii", newline="\n") as f:
        f.write("mtllib model.mtl\n")
        f.write("o AR_Detailed_House\n")
        for p in positions:
            f.write(f"v {p[0]:.6f} {p[1]:.6f} {p[2]:.6f}\n")
        for uv in texcoords:
            f.write(f"vt {uv[0]:.6f} {uv[1]:.6f}\n")
        for n in normals:
            f.write(f"vn {n[0]:.6f} {n[1]:.6f} {n[2]:.6f}\n")
        f.write("usemtl model_texture\n")
        for face in faces:
            a, b, c = face
            f.write(f"f {a}/{a}/{a} {b}/{b}/{b} {c}/{c}/{c}\n")

    with mtl_path.open("w", encoding="ascii", newline="\n") as f:
        f.write("newmtl model_texture\n")
        f.write("Ka 0.25 0.25 0.25\n")
        f.write("Kd 0.85 0.85 0.85\n")
        f.write("Ks 0.15 0.15 0.15\n")
        f.write("Ns 32\n")
        f.write("map_Kd model.png\n")


def make_texture():
    img = Image.new("RGB", (1024, 1024), (225, 215, 190))
    draw = ImageDraw.Draw(img)

    # Brick wall block.
    draw.rectangle((0, 0, 500, 500), fill=(210, 94, 66))
    for y in range(0, 501, 48):
        draw.line((0, y, 500, y), fill=(245, 215, 180), width=5)
        offset = 0 if (y // 48) % 2 == 0 else 55
        for x in range(-offset, 501, 110):
            draw.line((x, y, x, y + 48), fill=(245, 215, 180), width=5)

    # Roof tiles.
    draw.rectangle((520, 0, 1000, 470), fill=(138, 48, 40))
    for y in range(0, 470, 44):
        draw.line((520, y, 1000, y), fill=(90, 28, 28), width=4)
        for x in range(520, 1000, 70):
            draw.arc((x, y - 24, x + 70, y + 44), 0, 180, fill=(205, 82, 62), width=5)

    # Door and windows.
    draw.rectangle((20, 560, 150, 710), fill=(95, 54, 28))
    draw.rectangle((180, 560, 320, 700), fill=(72, 170, 210))
    draw.line((250, 560, 250, 700), fill=(245, 245, 230), width=8)
    draw.line((180, 630, 320, 630), fill=(245, 245, 230), width=8)

    # Stone base and metal chimney.
    draw.rectangle((420, 560, 610, 750), fill=(132, 138, 142))
    for y in range(570, 750, 38):
        draw.line((420, y, 610, y), fill=(185, 190, 190), width=4)
    draw.rectangle((720, 520, 930, 760), fill=(110, 115, 120))
    for x in range(730, 930, 28):
        draw.line((x, 520, x + 70, 760), fill=(170, 175, 178), width=3)

    img.save(ASSETS / "model.png")


if __name__ == "__main__":
    build_house()
    if not (ASSETS / "model.png").exists():
        make_texture()
    write_obj()
    print(f"Wrote {len(positions)} vertices and {len(faces)} triangles to {ASSETS / 'model.obj'}")
