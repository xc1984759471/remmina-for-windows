OpenSSL 3 fallback runtime (libcrypto-3-x64.dll + libssl-3-x64.dll)
===================================================================

Version: 3.6.3 (x86_64), taken from a local qemu installation on 2026-12-07.

WHY THESE FILES EXIST
---------------------
clang64 ships OpenSSL 4 only (libcrypto-4/libssl-4). But several bundled DLLs
link against OpenSSL 3 and import from libcrypto-3/libssl-3:

  - libssh.dll, libssh2-1.dll  -> libcrypto-3 only
  - libcurl-4.dll, libngtcp2_crypto_ossl-0.dll, libspice-client-glib-2.0-8.dll
                               -> libcrypto-3 + libssl-3

collect_deps.py only searches clang64/bin by default, so these two DLLs were
originally treated as "system" libs and skipped -- the bundle then relied on
whatever OpenSSL 3 happened to be installed on the host, and broke on clean
machines. deploy_stage.sh now passes this directory via --dir so the pair is
always bundled.

WHY 3.6.3, NOT 3.4.x
--------------------
libngtcp2_crypto_ossl-0.dll imports the QUIC TLS callbacks
SSL_set_quic_tls_cbs / SSL_set_quic_tls_transport_params from libssl-3.
OpenSSL 3.4.x does NOT export these symbols, so a 3.4.x pair produces:

  "无法定位程序输入点 SSL_set_quic_tls_cbs 于动态链接库 libssl-3-x64.dll 上"

OpenSSL 3.6.3 exports them. Keep this pair at >= 3.6.x, and always replace
BOTH files together from the same source (mixing crypto/ssl versions is
unsupported).

HOW TO UPDATE
-------------
Replace both DLLs here from one consistent OpenSSL 3.6.x (or newer) x86_64
build, then rebuild: bash packaging/rebuild.sh
