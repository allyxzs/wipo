"""Generate illustrative, synthetic GIF walkthroughs for the README."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[1] / "assets"
FONT_PATH = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"


def font(size):
    try:
        return ImageFont.truetype(FONT_PATH, size)
    except OSError:
        return ImageFont.load_default()


def canvas(title, subtitle):
    image = Image.new("RGB", (840, 470), "#0d1020")
    d = ImageDraw.Draw(image)
    d.rounded_rectangle((22, 22, 818, 448), radius=22, fill="#192238", outline="#34445a", width=2)
    d.text((54, 51), "✳ WiPo  /  PIXELS NO AR", fill="#b7f5d5", font=font(20))
    d.text((54, 103), title, fill="#f3f5f7", font=font(30))
    d.text((54, 148), subtitle, fill="#8fa4b3", font=font(16))
    return image, d


def text_gif():
    frames = []
    words = ["W", "WI", "WIP", "WIPO", "WIPO!", "WIPO!", "WIPO!"]
    for i, word in enumerate(words):
        im, d = canvas("Sua mensagem, ao vivo", "Digite no navegador e envie para o display via HTTP")
        d.rounded_rectangle((54, 198, 785, 289), radius=13, fill="#0e1829", outline="#506676", width=2)
        d.text((76, 225), word, fill="#f5f8f9", font=font(30))
        d.rounded_rectangle((54, 316, 305, 381), radius=12, fill="#b5f4d3")
        d.text((76, 335), "ENVIAR  →", fill="#15302b", font=font(21))
        if i >= 5:
            d.rounded_rectangle((340, 316, 785, 381), radius=12, fill="#1b3838")
            d.text((360, 335), "● DISPLAY: WIPO!", fill="#b2f8d2", font=font(21))
        frames.append(im)
    frames[0].save(OUT / "message-flow.gif", save_all=True, append_images=frames[1:], duration=[350]*5+[650,850], loop=0, optimize=True)


def pixel_gif():
    frames = []
    heart = ["00000000", "01100110", "11111111", "11111111", "01111110", "00111100", "00011000", "00000000"]
    for stage in range(1, 10):
        im, d = canvas("Desenhe com o dedo", "Toque, arraste e envie 64 pixels para a matriz 8 × 8")
        for row, line in enumerate(heart):
            for col, bit in enumerate(line):
                active = bit == "1" and (stage >= 9 or row <= stage-2)
                x, y = 171 + col*55, 184 + row*30
                d.rounded_rectangle((x, y, x+41, y+24), radius=5, fill="#a9f2cf" if active else "#24424a")
        if stage == 9:
            d.rounded_rectangle((660, 293, 786, 365), radius=11, fill="#b5f4d3")
            d.text((674, 314), "ENVIAR", fill="#15302b", font=font(16))
        frames.append(im)
    frames[0].save(OUT / "pixel-flow.gif", save_all=True, append_images=frames[1:], duration=[210]*8+[1000], loop=0, optimize=True)


if __name__ == "__main__":
    text_gif()
    pixel_gif()
    print("Illustrative GIFs generated")
