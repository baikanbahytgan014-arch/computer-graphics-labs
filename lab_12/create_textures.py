from PIL import Image, ImageDraw
import os

os.makedirs("assets", exist_ok=True)

# 1. Pattern texture — цветной узор
size = 512
pattern = Image.new("RGB", (size, size), (30, 90, 180))
draw = ImageDraw.Draw(pattern)

for y in range(0, size, 64):
    for x in range(0, size, 64):
        if (x // 64 + y // 64) % 2 == 0:
            draw.rectangle(
                [x, y, x + 63, y + 63],
                fill=(240, 170, 40)
            )
        else:
            draw.rectangle(
                [x, y, x + 63, y + 63],
                fill=(30, 90, 180)
            )

pattern.save("assets/pattern.png")

# 2. Logo texture — прозрачный фон и белая надпись
logo = Image.new("RGBA", (size, size), (0, 0, 0, 0))
draw = ImageDraw.Draw(logo)

draw.ellipse(
    [100, 100, 412, 412],
    fill=(220, 40, 40, 220)
)

draw.text(
    (180, 235),
    "LOGO",
    fill=(255, 255, 255, 255)
)

logo.save("assets/logo.png")

print("Текстуры успешно созданы!")
