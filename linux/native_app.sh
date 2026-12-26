#!/bin/bash
# linux/native_app.sh: puts what linux/native.py built into build/native/app, laid out as linux/tree.sh does, with the system's clang, lld and Python.
# Nothing of the game goes in. Start build/native/app/K2XPC.
set -e; cd "$(dirname "$0")/.."; B=build/native; K=$B/app
mkdir -p $K/sdk/{include/kz,game,shaders} $K/tools/{spurecomp,shaders,psarc,versions} $K/toolchain/llvm/bin $K/toolchain/python/bin
cp $B/K2XPC $K/; cp $B/ppurecomp tools/ppurecomp/hooks.txt $K/tools/
cp runtime/include/kz/*.h $K/sdk/include/kz/; cp runtime/game/game_module.cpp runtime/game/k2xpc_game.def $B/gen/exports.cpp linux/game/prefix.h linux/game/setjmp.h $K/sdk/game/; cp runtime/game/shaders/pipelines.k2x $K/sdk/shaders/
for f in spurecomp regflow floatrun spu_isa programs analyze; do cp tools/spurecomp/$f.py $K/tools/spurecomp/; done
for f in prepare extract sho; do cp tools/shaders/$f.py $K/tools/shaders/; done; cp tools/psarc/psarc.py $K/tools/psarc/; cp tools/versions/pspatch.py $K/tools/versions/
ln -sfn "$(command -v clang)" $K/toolchain/llvm/bin/clang; ln -sfn "$(command -v ld.lld)" $K/toolchain/llvm/bin/ld.lld; ln -sfn "$(command -v python3)" $K/toolchain/python/bin/python3
echo "$K/K2XPC"
