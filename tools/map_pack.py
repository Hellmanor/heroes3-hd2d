"""Build MapHD textures from selected bordered RGBA uploads with ESPCN."""
from pathlib import Path
import sys
import cv2
import numpy as np


def model(folder, factor):
    net = cv2.dnn_superres.DnnSuperResImpl_create()
    net.readModel(str(folder / f"ESPCN_x{factor}.pb"))
    net.setModel("espcn", factor)
    return net


def build(folder):
    four, two = model(folder, 4), model(folder, 2)
    for name in (folder / "selection.txt").read_text().splitlines():
        if Path(name).name != name or not name.endswith(".rgba"):
            raise ValueError(name)
        w, h = map(int, name.split("-")[0].split("x"))
        src = np.fromfile(folder / "source" / name, np.uint8).reshape(h, w, 4)
        # Extend opaque colours into padding before convolution to avoid dark rims.
        mask = (src[:, :, 3] == 0).astype(np.uint8)
        if mask.all():
            continue
        _, labels = cv2.distanceTransformWithLabels(
            mask, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
        bgr = src[mask == 0, :3][labels - 1, ::-1].copy()
        for scale, net in [(4, four), (8, two)]:
            bgr = net.upsample(bgr)
            alpha = cv2.resize(src[:, :, 3], (w*scale, h*scale),
                               interpolation=cv2.INTER_CUBIC)
            dest = folder / f"{scale}x"
            dest.mkdir(exist_ok=True)
            np.dstack((bgr[:, :, ::-1], alpha)).tofile(dest / name)


def hybrid(folder):
    """Restore source luminance texture in opaque, low-contrast areas."""
    dest = folder / "hybrid"
    dest.mkdir(exist_ok=True)
    for name in (folder / "selection.txt").read_text().splitlines():
        if Path(name).name != name or not name.endswith(".rgba"):
            raise ValueError(name)
        w, h = map(int, name.split("-")[0].split("x"))
        src = np.fromfile(folder / "source" / name, np.uint8).reshape(h, w, 4)
        art = np.fromfile(folder / "rebout" / name, np.uint8).reshape(h*4, w*4, 4)
        # Homecoming castle: keep the original masonry, palette and roof geometry.
        if name == "160x139-f0ec9dc6ee20a175.rgba":
            mask = (src[:, :, 3] == 0).astype(np.uint8)
            _, labels = cv2.distanceTransformWithLabels(
                mask, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
            rgb = src[mask == 0, :3][labels - 1].astype(np.float32)
            enlarged = cv2.resize(rgb, (4*w, 4*h), interpolation=cv2.INTER_CUBIC)
            lum = cv2.cvtColor(enlarged, cv2.COLOR_RGB2GRAY)
            fine = lum - cv2.GaussianBlur(lum, (0, 0), 1.6)
            enhanced = enlarged + np.clip(.46*fine, -8, 8)[:, :, None]
            art[:, :, :3] = np.clip(np.rint(enhanced), 0, 255)
            art.tofile(dest / name)
            continue
        y = cv2.cvtColor(src, cv2.COLOR_RGBA2GRAY).astype(np.float32)
        # Suppress halos beside transparent padding and high-contrast ink lines.
        opaque = cv2.erode(src[:, :, 3], np.ones((3, 3), np.uint8)) / 255.
        residual = y - cv2.GaussianBlur(y, (3, 3), .85)
        detail = np.clip(residual, -22, 22) * opaque
        detail = cv2.resize(detail, (4*w, 4*h), interpolation=cv2.INTER_CUBIC)
        luma = cv2.cvtColor(art, cv2.COLOR_RGBA2GRAY).astype(np.float32)
        contrast = cv2.dilate(luma, None) - cv2.erode(luma, None)
        gain = .65 * np.clip(1 - contrast / 80, 0, 1)
        delta = np.clip(detail * gain, -14, 14)
        art[:, :, :3] = np.clip(np.rint(art[:, :, :3] + delta[:, :, None]), 0, 255)
        art.tofile(dest / name)


if __name__ == "__main__":
    (hybrid if "--hybrid" in sys.argv[2:] else build)(Path(sys.argv[1]))
