"""
PDF to Images converter using PyMuPDF.
将PDF每页转为PNG图片，供视觉模型读取。

用法：
    python tools/pdf_to_images.py <pdf_path> [output_dir] [dpi]

示例：
    python tools/pdf_to_images.py "Hardware/xxx.pdf"
    python tools/pdf_to_images.py "Hardware/xxx.pdf" "Hardware/xxx_pages" 300
"""

import sys
import os

try:
    import fitz  # PyMuPDF
except ImportError:
    print("Error: PyMuPDF not installed. Run: pip install PyMuPDF")
    sys.exit(1)


def pdf_to_images(pdf_path, output_dir=None, dpi=200):
    """将PDF每页转为PNG图片。

    Args:
        pdf_path: PDF文件路径
        output_dir: 输出目录，默认为 pdf_path同目录/<filename>_pages/
        dpi: 渲染分辨率，默认200

    Returns:
        list: 生成的图片文件路径列表
    """
    pdf_path = os.path.abspath(pdf_path)
    if not os.path.exists(pdf_path):
        print(f"Error: File not found: {pdf_path}")
        return []

    # 默认输出目录：PDF同目录下 <filename>_pages/
    if output_dir is None:
        base = os.path.splitext(pdf_path)[0]
        output_dir = base + "_pages"

    os.makedirs(output_dir, exist_ok=True)

    doc = fitz.open(pdf_path)
    total = len(doc)
    print(f"PDF: {pdf_path}")
    print(f"Total pages: {total}")
    print(f"Output: {output_dir}")
    print(f"DPI: {dpi}")
    print()

    image_paths = []
    for i, page in enumerate(doc):
        pix = page.get_pixmap(dpi=dpi)
        out_path = os.path.join(output_dir, f"page_{i+1:02d}.png")
        pix.save(out_path)
        image_paths.append(out_path)
        print(f"Page {i+1}/{total} -> {out_path} ({pix.width}x{pix.height})")

    doc.close()
    print(f"\nDone! {total} pages converted.")
    return image_paths


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)

    pdf_path = sys.argv[1]
    output_dir = sys.argv[2] if len(sys.argv) > 2 else None
    dpi = int(sys.argv[3]) if len(sys.argv) > 3 else 200

    pdf_to_images(pdf_path, output_dir, dpi)
