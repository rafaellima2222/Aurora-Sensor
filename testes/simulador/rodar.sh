#!/usr/bin/env bash
# Roda todos os testes. Leva cerca de 10 minutos.
cd "$(dirname "$0")"
falhou=0
for t in teste_*.py; do
  echo "== $t"
  saida=$(timeout 900 python3 "$t" 2>&1) || falhou=1
  grep -E '^ERRO|Traceback|Error' <<<"$saida" && falhou=1
  echo "aprovados: $(grep -c '^OK' <<<"$saida")  falhas: $(grep -c '^ERRO' <<<"$saida")"
done
exit $falhou
