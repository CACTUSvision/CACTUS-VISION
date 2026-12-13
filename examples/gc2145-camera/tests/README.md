# Offline camera benchmark tests

From the repository root, install Python and [uv](https://docs.astral.sh/uv/), then run:

```sh
uv run --python 3.12 --with Pillow python -m unittest discover -s examples/gc2145-camera/tests -p 'test_bench_camera.py' -v
```

The six tests generate a 160 by 120 JPEG in memory and check preview timing
and heap metadata, feature vectors, and detection coordinates and confidence.
They use no camera, network, personal images, or board. Non-finite and
truncated vectors, out-of-bounds boxes and below-threshold scores must fail.
