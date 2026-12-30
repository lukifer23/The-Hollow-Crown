#!/bin/bash
# Run from the root of the 1.95 checkout after ./build.sh desktop and make trace.
# Uses local git history and disposable host storage. No device or player data.
set -euo pipefail
umask 077
export LP_NUM_THREADS=1 SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=offscreen
exec 9<build/.lock
flock -n 9
bash tools/trace.sh --verify
base=cf027b5e8515ecacd2b1ab5778bfd47a4e62c11c
b=$(mktemp -d build/models.XXXXXXXX)
echo "Output in $b"
git show "$base:src/render/rig.c" > "$b/original.c"
git show "$base:src/render/rig.h" > "$b/rig.h"
cat >"$b/paired.c" <<'EOF'
#include <rig.h>
#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
static Vertex retainedVertices[COUNT(verts)];
static uint64_t pairs, totalFaces, points, stamp[2][2];
static uint64_t now(void) {
 struct timespec t;
 assert(!clock_gettime(CLOCK_MONOTONIC_RAW,&t));
 return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
void __real_drawModel(const Rig *,const Model *);
void oldModel(const Rig *,const Model *);
static void print(void){
 printf("Pairs %llu triangles %llu points %llu\n",(unsigned long long)pairs,(unsigned long long)totalFaces,(unsigned long long)points);
 for (int k=0;k<2;k++)
  printf("Order %d old %.3f new %.3f ms\n",k,stamp[k][0]*1e-6,stamp[k][1]*1e-6);
}
void __wrap_drawModel(const Rig *r,const Model *m) {
 if(!pairs)atexit(print);
 int start=nv, count=-1;
 int x=(pairs++&1);
 for(int pass=0;pass<2;pass++){
  nv=start;
  int test=x^pass;
  uint64_t before=now();
  if(test)__real_drawModel(r,m);else oldModel(r,m);
  stamp[x][test]+=now()-before;
  if(pass==0) {
   count=nv-start;
   assert(count>=0 && count<=COUNT(verts) && count%3==0);
   memcpy(retainedVertices,verts+start,count*sizeof(Vertex));
   totalFaces+=count/3;points+=m->count;
  }else{
   assert(nv-start==count);
   assert(!memcmp(retainedVertices,verts+start,count*sizeof(Vertex)));
  }
 }
}
EOF
# Compile the old routine as it appeared against the old point definition. The caller always provides
# complete 8-byte addresses, the only stricter requirement is on the new side.
(
 echo '#include "rig.h"'
 echo '#include <assert.h>'
 echo '#include <stdlib.h>'
 echo '#include <stddef.h>'
 echo '#include <string.h>'
 sed -n '/^typedef float Four/,/^}/p' "$b/original.c"
 sed -n '/^void drawModel(/,/^}/p' "$b/original.c" | sed 's/^void drawModel(/void oldModel(/'
) >"$b/reference.c"
cat >"$b/compare.mk" <<'EOF'
include Makefile
$(LAB)/probe: $(native_game)
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) -c $(LAB)/reference.c -o $(LAB)/ref.o
	$(CC) $(OPT) $(WARN) $(SDL_CFLAGS) $(LDFLAGS) $(LAB)/paired.c $^ $(LAB)/ref.o $(SDL_LIBS) -lm -Wl,--wrap=drawModel -o $@
EOF
# Resolve the updated header only for the caller, keep the old type definition local to its routine.
make -sj3 -f "$b/compare.mk" LAB="$b" "$b/probe"
for k in lamp gonefishing merchant watch; do
 input=build/$k.txt
 frames=$(($(wc -l <"$input")/2))
 mkdir "$b/$k"; export XDG_DATA_HOME="$PWD"/"$b/$k"
 echo "$k $frames"
 "$b/probe" --hidden --scene-times --width 480 --bench "$b/$k/scene.csv" --trace "$input" --frames "$frames" >"$b/$k/output" 2>&1 || { tail "$b/$k/output";exit 1; }
 grep -E '^(Pairs|Order)' "$b/$k/output"
 test $((1+frames)) -eq "$(wc -l < "$b/$k/scene.csv")"
done
