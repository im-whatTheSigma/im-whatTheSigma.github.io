#!/bin/bash
# usage: ./req.sh <path-value>
J=$(mktemp /tmp/ezerb.XXXX)
TOK=$(curl -sS -c $J --max-time 15 http://10.100.0.32:31008/ | grep -oP 'csrf-token" content="\K[^"]+')
curl -sS -b $J -c $J --max-time 20 -i -X POST http://10.100.0.32:31008/render \
  --form-string "authenticity_token=$TOK" --form-string "path=$1"
rm -f $J
