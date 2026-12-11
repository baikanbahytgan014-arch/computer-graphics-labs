from pathlib import Path
from PIL import Image, ImageChops, ImageDraw

project = Path('week14-srs')
frames = sorted((project / 'build/captures').glob('*.ppm'))
assert len(frames) == 7
sheet = Image.new('RGB', (1200, 480), '#e7e9ee')
draw = ImageDraw.Draw(sheet)
images = {}
for i, frame in enumerate(frames):
    with Image.open(frame) as image:
        assert image.size == (1000, 700)
        images[frame.stem] = image.copy()
        image.save(project / 'screenshots' / (frame.stem + '.png'))
        image.thumbnail((290, 203))
        x, y = i % 4 * 300 + 5, i // 4 * 240 + 5
        sheet.paste(image, (x, y))
        draw.text((x, y + 206), frame.stem, fill='black')
for first, second in [(2,3), (3,4), (1,5), (1,6)]:
    a, b = (images[frames[i-1].stem] for i in (first,second))
    difference = ImageChops.difference(a, b)
    assert difference.getbbox(), (first, second)
    print(first, second, difference.getbbox())
sheet.save(project / 'build/preview.png')
