# DoomGeneric4 for the PS4 (doomgeneric + OpenOrbis).  Two worlds:
#   make test   - input-mapping tests, patch_sfo tests, and the real engine on this PC (needs gcc, python3)
#                 if assets/freedoom1.wad exists the engine is run headless for a few hundred frames
#   make pkg    - build the PS4 package (OO_PS4_TOOLCHAIN must point to the OpenOrbis PS4 Toolchain)

TITLE      := DoomGeneric4
TITLE_ID   := DGEN00001
CONTENT_ID := IV0000-$(TITLE_ID)_00-DOOMGENERIC40000

ENG := third_party/doomgeneric
ENGINE_NAMES := dummy am_map doomdef doomstat dstrings d_event d_items d_iwad d_loop d_main d_mode d_net \
  f_finale f_wipe g_game hu_lib hu_stuff info i_cdmus i_endoom i_joystick i_scale i_sound i_system i_timer \
  memio m_argv m_bbox m_cheat m_config m_controls m_fixed m_menu m_misc m_random \
  p_ceilng p_doors p_enemy p_floor p_inter p_lights p_map p_maputl p_mobj p_plats p_pspr p_saveg p_setup \
  p_sight p_spec p_switch p_telept p_tick p_user r_bsp r_data r_draw r_main r_plane r_segs r_sky r_things \
  sha1 sounds statdump st_lib st_stuff s_sound tables v_video wi_stuff w_checksum w_file w_main w_wad z_zone \
  w_file_stdc i_input i_video doomgeneric mus2mid
ENGINE_SRC := $(addprefix $(ENG)/,$(addsuffix .c,$(ENGINE_NAMES)))
PS4_SRC    := src/doomgeneric_ps4.c src/input_map.c

.PHONY: test pkg clean
test:
	gcc -Wall -Wextra -fsanitize=address,undefined -g -Isrc -I$(ENG) tests/test_input_map.c src/input_map.c -o /tmp/doom_test_input
	/tmp/doom_test_input
	python3 tests/test_patch_sfo.py
	gcc -w -O1 -Isrc -I$(ENG) $(ENGINE_SRC) src/input_map.c tests/host_stub.c -lm -o /tmp/doom_host_smoke
	@if [ -f assets/freedoom1.wad ]; then /tmp/doom_host_smoke assets/freedoom1.wad 300; \
	 else echo "(assets/freedoom1.wad not found: engine built and linked, headless run skipped)"; fi

ifdef OO_PS4_TOOLCHAIN
TC      := $(OO_PS4_TOOLCHAIN)
CFLAGS  := -target x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -isysroot $(TC) -isystem $(TC)/include -Isrc -I$(ENG)
LDFLAGS := -m elf_x86_64 -pie --script $(TC)/link.x --eh-frame-hdr -L$(TC)/lib -lc -lkernel -lSceVideoOut -lScePad -lSceUserService
OBJ     := $(patsubst src/%.c,build/%.o,$(filter src/%,$(PS4_SRC))) $(patsubst $(ENG)/%.c,build/engine/%.o,$(ENGINE_SRC))

build/engine/%.o: $(ENG)/%.c
	@mkdir -p build/engine
	clang $(CFLAGS) -w -c $< -o $@

build/%.o: src/%.c
	@mkdir -p build
	clang $(CFLAGS) -Wall -c $< -o $@

pkg: $(OBJ)
	@test -f sce_sys/param.sfo || { echo "sce_sys/param.sfo not found: put param.sfo and icon0.png into sce_sys/"; exit 1; }
	@for f in freedoom1.wad freedoom2.wad freedm.wad; do test -f assets/$$f || { echo "assets/$$f missing (see README.md)"; exit 1; }; done
	ld.lld $(TC)/lib/crt1.o $(OBJ) $(LDFLAGS) -o build/eboot.elf
	$(TC)/bin/linux/create-fself -in=build/eboot.elf -out=build/eboot.oelf --eboot=build/eboot.bin --paid 0x3800000000000011
	rm -rf build/pkg && mkdir -p build/pkg/sce_sys build/pkg/assets
	cp sce_sys/* build/pkg/sce_sys/
	python3 tools/patch_sfo.py build/pkg/sce_sys/param.sfo --title "$(TITLE)" --title-id $(TITLE_ID) --content-id $(CONTENT_ID)
	cp assets/* build/pkg/assets/ && cp LICENSE build/pkg/assets/LICENSE-doomgeneric-GPL2.txt
	cp build/eboot.bin build/pkg/eboot.bin
	cd build/pkg && $(TC)/bin/linux/create-gp4 -out pkg.gp4 --content-id=$(CONTENT_ID) --files "$$(find . -type f | sed 's|^\./||' | tr '\n' ' ')"
	cd build/pkg && DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 $(TC)/bin/linux/PkgTool.Core pkg_build pkg.gp4 ..
	@ls -l build/*.pkg
else
pkg:
	@echo "Set OO_PS4_TOOLCHAIN to your OpenOrbis PS4 Toolchain directory"; exit 1
endif

clean:
	rm -rf build
