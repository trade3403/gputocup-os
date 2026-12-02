#!/usr/bin/env bash
set -euo pipefail
umask 077
mkdir -p "$1"
cd "$1"
openssl req -x509 -newkey rsa:2048 -nodes -days 2 -subj /CN=OS10-Test-CA -keyout ca.key -out ca.pem
for name in server client; do
  openssl req -newkey rsa:2048 -nodes -subj "/CN=$name" -keyout "$name.key" -out "$name.csr"
  if [ "$name" = server ]; then
    printf 'subjectAltName=IP:10.0.2.2\nextendedKeyUsage=serverAuth\n' > ext
  else
    printf 'extendedKeyUsage=clientAuth\n' > ext
  fi
  openssl x509 -req -in "$name.csr" -CA ca.pem -CAkey ca.key -CAcreateserial -days 2 -extfile ext -out "$name.pem"
done
