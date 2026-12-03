#!/usr/bin/env python3
"""Home-screen icons (iPhone 57/114, iPad 72/144) from the APK's launcher icon -> ios/resources/Icon*.png"""
import sys
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGB')
for name, px in (('Icon.png', 57), ('Icon@2x.png', 114), ('Icon-72.png', 72), ('Icon-72@2x.png', 144)):
    im.resize((px, px), Image.LANCZOS).save(f'ios/resources/{name}')
print('icons written')
