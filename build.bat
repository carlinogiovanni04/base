@echo off

cl.exe -Zi -Od -W3 -WX -Iinclude/ examples/example.c -Fe:bin/example.exe