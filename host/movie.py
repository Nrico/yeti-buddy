"""Puts the films from host/inner.sh side by side: python3 host/movie.py <folder> m (or t). Writes images/moments.webp and images/thoughts.webp."""
import sys, pathlib
from PIL import Image
S = pathlib.Path(sys.argv[1]); OUT = pathlib.Path(__file__).resolve().parent.parent / "images"; Z, G = 192, 8
def grid(names, cols, out, secs, fps=10):
    ims = [Image.open(S / f"{n}.ppm") for n in names]; W, H = cols * (Z + G) - G, -(-len(names) // cols) * (Z + G) - G; frames = []
    for k in range(int(secs * fps)):
        o = Image.new("RGB", (W, H), "white")
        for i, im in enumerate(ims):
            n = im.height // 128; j = min(int(k * 15 / fps) % (n + 12), n - 1)
            o.paste(im.crop((0, j * 128, 128, j * 128 + 128)).resize((Z, Z), Image.LANCZOS), (i % cols * (Z + G), i // cols * (Z + G)))
        frames.append(o)
    frames[0].save(OUT / out, save_all=True, append_images=frames[1:], duration=1000 // fps, loop=0, quality=55, method=4)
    print(out, (OUT / out).stat().st_size // 1024, "KB", W, H)
Image.MAX_IMAGE_PIXELS = None
{"m": lambda: grid([f"act-{a}" for a in "penguin snow star lights peek sneeze yawn dizzy".split()], 4, "moments.webp", 11),
 "t": lambda: grid([f"think-{a}" for a in "snowflake fish mountain moon heart question cup keys cookie sun music".split()] + ["dream-sheep"], 4, "thoughts.webp", 6.8)}[sys.argv[2]]()
