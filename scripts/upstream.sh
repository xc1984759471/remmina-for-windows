#!/usr/bin/env bash
# 访问子目录中保留的上游 Git 元数据。
#
# 背景：本仓库在 GitHub 上以整个目录发布源码，而 Remmina/ 与 vte-src/ 原本
# 各自内嵌一个指向官方上游的 .git。为避免嵌套仓库干扰，本地将其改名为
# .git-upstream（历史完整保留，不会推送到 GitHub）。本脚本临时切回 .git
# 执行 git 命令，结束后自动还原。
#
# 用法：
#   bash scripts/upstream.sh Remmina fetch --tags origin
#   bash scripts/upstream.sh Remmina tag --sort=-version:refname
#   bash scripts/upstream.sh Remmina status --short

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SUB="${1:-}"
if [ -z "$SUB" ]; then
    echo "用法: $0 <Remmina|vte-src> <git 参数...>" >&2
    exit 2
fi
shift

DIR="$ROOT/$SUB"
if [ ! -d "$DIR" ]; then
    echo "目录不存在: $DIR" >&2
    exit 2
fi

if [ -d "$DIR/.git" ]; then
    exec git -C "$DIR" "$@"
fi

if [ ! -d "$DIR/.git-upstream" ]; then
    echo "未找到上游 Git 元数据: $DIR/.git-upstream" >&2
    exit 2
fi

restore() {
    if [ -d "$DIR/.git" ] && [ ! -d "$DIR/.git-upstream" ]; then
        mv "$DIR/.git" "$DIR/.git-upstream"
    fi
}
trap restore EXIT

mv "$DIR/.git-upstream" "$DIR/.git"
git -C "$DIR" "$@"
