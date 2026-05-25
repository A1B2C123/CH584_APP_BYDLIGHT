import fitz
import os
import sys

pdf_path = sys.argv[1]
output_dir = os.path.join(os.path.dirname(pdf_path), "pdf_pages")
os.makedirs(output_dir, exist_ok=True)

doc = fitz.open(pdf_path)
print(f"Total pages: {doc.page_count}")

for i in range(doc.page_count):
    page = doc[i]
    pix = page.get_pixmap(dpi=250)
    out_path = os.path.join(output_dir, f"page_{i+1:03d}.png")
    pix.save(out_path)
    print(f"Page {i+1}/{doc.page_count} saved: {out_path} ({pix.width}x{pix.height})")

doc.close()
print("Done!")
