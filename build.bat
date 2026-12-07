@echo off

cl.exe /std:c17 /wd5105 -FC -Zi -Od -W3 -WX -DDEBUG -Iinclude/ examples/example.c -Fe:bin/example.exe -link user32.lib gdi32.lib