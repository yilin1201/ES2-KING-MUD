# ES2M-primary compatibility integration

Date: 2026-12-21

Source of truth: wolfer168/es2-webmud, main @ 70adc9fa0efa152ed57f39bd36c3ac19893bd18e
Target: yilin1201/ES2-KING-MUD, branch sync/es2m-primary-compat-20261221
Starting KING HEAD: 92c893cfbf21d51fb829fe91eea94a9b09ee375b

Policy:
- ES2M upstream LPC source is authoritative for runtime game logic.
- The following runtime files are replaced byte-for-byte with the ES2M source snapshot:
- es2_king_expansion/runtime/mudlib/cmds/std/sneak.c
- es2_king_expansion/runtime/mudlib/custom/zhenwu/npc/lu_xinien.c
- es2_king_expansion/runtime/mudlib/custom/zhenwu/npc/mee_pei.c
- es2_king_expansion/runtime/mudlib/custom/zhenwu/npc/soldier.c
- es2_king_expansion/runtime/mudlib/custom/zhenwu/npc/zhenwu_soldier.c
- es2_king_expansion/runtime/mudlib/custom/zhenwu/obj/recruit_stone.c
- es2_king_expansion/runtime/mudlib/d/lee/creek.c
- es2_king_expansion/runtime/mudlib/d/lee/pawnshop.c
- es2_king_expansion/runtime/mudlib/d/lee/square_c.c
- es2_king_expansion/runtime/mudlib/d/lee/square_s.c
- es2_king_expansion/runtime/mudlib/d/lee/square_w.c
- es2_king_expansion/runtime/mudlib/d/lee/watermelon_n1.c
- es2_king_expansion/runtime/mudlib/d/lee/watermelon_s3.c
- es2_king_expansion/runtime/mudlib/d/lee/wroad3.c
- es2_king_expansion/runtime/mudlib/d/snow/npc/teacher.c
- es2_king_expansion/runtime/mudlib/daemon/skill/advance_lunmay.c
- es2_king_expansion/runtime/mudlib/daemon/skill/au-chan_sword.c
- es2_king_expansion/runtime/mudlib/daemon/skill/hainmay_force.c
- es2_king_expansion/runtime/mudlib/daemon/skill/lunmay.c
- es2_king_expansion/runtime/mudlib/feature/char/finance.c
- es2_king_expansion/runtime/mudlib/feature/char/skill.c
- es2_king_expansion/runtime/mudlib/d/snow/npc/waiter.c
- es2_king_expansion/runtime/mudlib/d/snow/npc/innkeeper.c
- adm/daemons/logind.c remains the KING-compatible version. A focused line comparison found only one KING-only compatibility addition: the explicit gender prompt used by the WebTelnet flow. All ES2M login logic remains unchanged.
- include/globals.h retains only deployment/platform settings required by KING: MUD_PORT 4000 for the internal WebTelnet connection and MOVED_PATH_D mapping for ES2M's moved-path compatibility daemon. Other definitions match the ES2M base.
- ES2M compiled object files data/chinese.o and data/emoted.o are not copied as runtime source artifacts; they must be built for the target driver/build environment.
- This integration branch does not merge PR #13 or update main.

Verification status:
- Source mirror inventory previously compared: 2,785 ES2M source blobs match the mirror.
- This branch's 23 runtime LPC replacements are staged as exact ES2M blob contents.
- Runtime compile, login smoke test, WebTelnet connection, gameplay regression, and Render deployment have NOT yet been run; do not label this integration production-verified.
