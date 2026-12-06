#!/usr/bin/env python3
"""Download Natural Earth 110m country polygons and emit compact JSON."""

import json
import pathlib
import urllib.request

URL = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/ne_110m_admin_0_countries.geojson"


def encode_ring(ring):
    out = []
    prev_lon = None
    prev_lat = None
    for pt in ring:
        lon = round(float(pt[0]), 2)
        lat = round(float(pt[1]), 2)
        if lon == prev_lon and lat == prev_lat:
            continue
        out.append(lon)
        out.append(lat)
        prev_lon = lon
        prev_lat = lat
    return out


def main():
    out_path = pathlib.Path(__file__).resolve().parent.parent / "data" / "world_countries.json"
    out_path.parent.mkdir(parents=True, exist_ok=True)

    with urllib.request.urlopen(URL, timeout=30) as resp:
        geojson = json.loads(resp.read().decode("utf-8"))

    polygons = []
    for feature in geojson.get("features", []):
        geom = feature.get("geometry") or {}
        gtype = geom.get("type")
        coords = geom.get("coordinates") or []
        if gtype == "Polygon":
            poly_list = [coords]
        elif gtype == "MultiPolygon":
            poly_list = coords
        else:
            continue

        for poly in poly_list:
            rings = []
            for ring in poly:
                flat = encode_ring(ring)
                if len(flat) >= 6:
                    rings.append(flat)
            if rings:
                polygons.append(rings)

    out_path.write_text(json.dumps(polygons, separators=(",", ":")), encoding="utf-8")
    size_kb = out_path.stat().st_size / 1024.0
    print(f"Wrote {len(polygons)} polygons to {out_path} ({size_kb:.1f} KiB)")
    assert len(polygons) > 150, f"Expected > 150 polygons, got {len(polygons)}"


if __name__ == "__main__":
    main()
