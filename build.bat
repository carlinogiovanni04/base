@echo off

cl.exe -FC -Zi -Od -W3 -WX -DDEBUG -Iinclude/ examples/example.c -Fe:bin/example.exe