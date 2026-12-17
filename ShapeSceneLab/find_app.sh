#!/bin/bash
echo "=== /root ==="
ls -la /root | head -40
echo "=== find binaries/sqlite ==="
find /root /opt /var/tmp /tmp /usr/local /mnt/c/Users/nmalc/Downloads/ShapeSceneLab -iname '*ShapeScene*' -o -name 'shapes_lab.sqlite' 2>/dev/null | head -80
echo "=== running processes ==="
ps aux | grep -iE 'shape|qtcreator|cmake' | grep -v grep
echo "=== which cmake qmake ==="
which cmake qmake qtcreator g++ 2>/dev/null
echo "=== qt paths ==="
ls /usr/lib/qt* /usr/lib/x86_64-linux-gnu/qt* 2>/dev/null | head
