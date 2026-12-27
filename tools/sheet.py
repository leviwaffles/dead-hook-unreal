"""Contact sheet: sheet.py out.jpg a.png b.png ... (two across)"""
import sys
from PIL import Image
F = sys.argv[2:]; W, H = 960, 540; S = Image.new('RGB', (W * 2, H * ((len(F) + 1) // 2)))
for i, f in enumerate(F): S.paste(Image.open(f).convert('RGB').resize((W, H)), (W * (i % 2), H * (i // 2)))
S.save(sys.argv[1], quality=88)
