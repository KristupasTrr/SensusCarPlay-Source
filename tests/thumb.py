# thumb.py <built tests/thumb.cpp> <work folder>: small pictures of JPEGs that Qt writes, against Qt's own scaling
import subprocess, sys
from PySide6.QtGui import QImage, QImageWriter, QColor, QPainter, QLinearGradient
from PySide6.QtCore import Qt
tool, work = sys.argv[1:3]
def cover(w, h, grey):
    i = QImage(w, h, QImage.Format_RGB32); p = QPainter(i); g = QLinearGradient(0, 0, w, h)
    for at, c in ((0, '#d02030'), (.5, '#20c060'), (1, '#2040e0')): g.setColorAt(at, QColor(c))
    p.fillRect(i.rect(), g); p.fillRect(w//4, h//5, w//3, h//4, QColor('#f8f0c0')); p.fillRect(w//2, h//2, w//4, h//3, QColor('#101010')); p.end()
    return i.convertToFormat(QImage.Format_Grayscale8) if grey else i
for w, h, grey, progressive, quality in ((600, 600, 0, 0, 95), (600, 600, 0, 1, 95), (601, 333, 0, 0, 60), (333, 601, 0, 1, 80), (640, 640, 1, 0, 90), (1280, 1280, 0, 1, 90), (160, 160, 0, 0, 90)):
    a, b = f'{work}/thumb.jpg', f'{work}/thumb.bmp'; big = cover(w, h, grey)
    o = QImageWriter(a, b'jpeg'); o.setQuality(quality); o.setProgressiveScanWrite(bool(progressive)); assert o.write(big)
    n = int(subprocess.run([tool, a, b], capture_output=True, text=True, check=True).stdout); small = QImage(b)
    assert n and (small.width(), small.height()) == ((w+7)//8, (h+7)//8), (w, h, n)
    want = QImage(a).convertToFormat(QImage.Format_RGB32); worst = total = 0; count = 0
    for y in range(0, h//8, 3):
        for x in range(0, w//8, 3):
            c = want.copy(x*8, y*8, 8, 8).scaled(1, 1, Qt.IgnoreAspectRatio, Qt.SmoothTransformation).pixelColor(0, 0); s = small.pixelColor(x, y)
            total += abs(c.red()-s.red())+abs(c.green()-s.green())+abs(c.blue()-s.blue()); count += 3
    assert total/count < 5, (w, h, grey, progressive, total/count)
open(a, 'wb').write(b'\xff\xd8\xff\xe0'+bytes(500)); assert subprocess.run([tool, a, b], capture_output=True, text=True, check=True).stdout == '0\n'
print('OK')
