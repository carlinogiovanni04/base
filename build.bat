@echo off

cl.exe /std:c17 /wd5105 -FC -Zi -Od -W3 -WX -DDEBUG -Iinclude/ -Ivendor/c_d2d_dwrite/ examples/example.c -Fe:bin/example.exe -link user32.lib gdi32.lib d2d1.lib dwrite.lib