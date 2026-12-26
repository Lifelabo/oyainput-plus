#!/bin/bash
# oyainput-plus が異常終了したときに再起動する。
# 正常終了 (oyainput-plus --stop や Ctrl+C) と緊急停止 (終了コード 2) のときは再起動しない。

while true; do
  echo "🌙 oyainput-plus を起動します…"
  oyainput-plus "$@"
  rc=$?
  if [ $rc -eq 0 ]; then
    echo "oyainput-plus は正常に終了しました。"
    break
  fi
  if [ $rc -eq 2 ]; then
    echo "oyainput-plus は緊急停止キーで終了しました。"
    break
  fi
  echo "💤 oyainput-plus が終了しました (終了コード $rc)。10秒後に再起動します…"
  sleep 10
done
