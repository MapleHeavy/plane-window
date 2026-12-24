# Puts the settings page and the two shared logbook scripts into page.h: python3 mkpage.py page.html book.js logedit.js page.h
import sys,re
h,b,e=(open(f,encoding='utf8').read() for f in sys.argv[1:4]);lean=lambda s:'\n'.join(l.strip() for l in s.split('\n') if l.strip() and not l.strip().startswith('//') and 'module.exports' not in l)
h=h.replace('@@BOOK@@',lean(b)).replace('@@EDIT@@',lean(e));assert ')HTML"' not in h and '@@' not in h
open(sys.argv[4],'w',encoding='utf8').write('// The settings page the screen serves at http://planewindow.local. Made by mkpage.py from page.html, book.js and logedit.js.\n#pragma once\nstatic const char PAGE[] PROGMEM = R"HTML('+h+')HTML";\n');print(len(h),'bytes')
