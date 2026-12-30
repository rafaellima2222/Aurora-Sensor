#!/usr/bin/env python3
"""Gera AuroraSensor/pagina.h a partir de AuroraSensor/pagina.html.

Rode depois de editar a página:  python3 firmware/gera_pagina.py
Use --confere para só verificar se os dois arquivos estão iguais.
"""
import pathlib
import re
import sys

PASTA = pathlib.Path(__file__).parent / "AuroraSensor"
html = (PASTA / "pagina.html").read_text(encoding="utf-8")
alvo = PASTA / "pagina.h"
atual = alvo.read_text(encoding="utf-8")
partes = re.fullmatch(r'(.*R"AURORA\()(.*)(\)AURORA".*)', atual, re.S)
if not partes:
    sys.exit("pagina.h fora do formato esperado")
if ')AURORA"' in html:
    sys.exit('a página não pode conter o texto )AURORA"')

if "--confere" in sys.argv:
    iguais = partes[2].strip() == html.strip()
    print("iguais" if iguais else "DIFERENTES: rode sem --confere")
    sys.exit(0 if iguais else 1)

alvo.write_text(partes[1] + html + partes[3], encoding="utf-8")
print("pagina.h atualizado")
