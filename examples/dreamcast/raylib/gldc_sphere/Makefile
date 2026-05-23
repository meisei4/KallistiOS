TARGET := gldc_sphere.elf
OBJS := gldc_sphere.o

BUILD_DIR := build
ROMDISK_DIR := romdisk
WAVE_FILE := $(ROMDISK_DIR)/electronebl_22k_mono_pcm16.wav
GLDC_DIR := GLdc
RAYLIB_DIR := raylib_dc/src
GLDC_BUILD_DIR := $(BUILD_DIR)/gldc
RAYLIB_BUILD_DIR := $(BUILD_DIR)/raylib
GLDC_LIB := $(GLDC_BUILD_DIR)/libGL.a
RAYLIB_LIB := $(RAYLIB_BUILD_DIR)/libraylib.a
ROMDISK_OBJ := $(BUILD_DIR)/romdisk.o
GLDC_TOOLCHAIN := $(KOS_BASE)/utils/cmake/kallistios.toolchain.cmake
CMAKE_GENERATOR ?= Unix Makefiles

CPPFLAGS += -I$(RAYLIB_DIR) -I$(abspath $(GLDC_DIR))/include -DPLATFORM_DREAMCAST -DGRAPHICS_API_OPENGL_11
LDFLAGS += $(KOS_LIB_PATHS) -L$(KOS_PORTS)/libwav/inst/lib
LDLIBS := $(RAYLIB_LIB) $(GLDC_LIB) -lwav -lkosutils -lm -lpthread

all: $(TARGET)

.PHONY: all clean run

include $(KOS_BASE)/Makefile.rules

$(TARGET): $(OBJS) $(RAYLIB_LIB) $(GLDC_LIB) $(ROMDISK_OBJ)
	kos-cc $(LDFLAGS) -o $@ $(OBJS) $(ROMDISK_OBJ) $(LDLIBS)

$(ROMDISK_OBJ): $(WAVE_FILE)
	mkdir -p $(BUILD_DIR)
	$(KOS_GENROMFS) -f $(BUILD_DIR)/romdisk.img -d $(ROMDISK_DIR) -v -x .gitignore -x .DS_Store -x Thumbs.db
	$(KOS_BASE)/utils/bin2c/bin2c $(BUILD_DIR)/romdisk.img $(BUILD_DIR)/romdisk_tmp.c romdisk
	$(KOS_CC) $(KOS_CFLAGS) -o $(BUILD_DIR)/romdisk_tmp.o -c $(BUILD_DIR)/romdisk_tmp.c
	$(KOS_CC) -o $@ -r $(BUILD_DIR)/romdisk_tmp.o $(KOS_LIB_PATHS) -Wl,--whole-archive -lromdiskbase
	rm -f $(BUILD_DIR)/romdisk.img $(BUILD_DIR)/romdisk_tmp.c $(BUILD_DIR)/romdisk_tmp.o

$(GLDC_LIB):
	cd $(GLDC_DIR) && cmake --fresh -G "$(CMAKE_GENERATOR)" -S . -B $(abspath $(GLDC_BUILD_DIR)) -DCMAKE_TOOLCHAIN_FILE=$(GLDC_TOOLCHAIN) -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
	cmake --build $(GLDC_BUILD_DIR) --target GL --parallel

$(RAYLIB_LIB): $(GLDC_LIB)
	$(MAKE) -C $(RAYLIB_DIR) clean
	$(MAKE) -C $(RAYLIB_DIR) all \
		PLATFORM=PLATFORM_DREAMCAST \
		GRAPHICS=GRAPHICS_API_OPENGL_11 \
		KOS_CFLAGS="$(filter-out -I$(KOS_PORTS)/include,$(KOS_CFLAGS)) -I$(abspath $(GLDC_DIR))/include"
	mkdir -p $(RAYLIB_BUILD_DIR)
	cp -f $(RAYLIB_DIR)/libraylib.a $@

clean:
	-rm -f $(TARGET) $(OBJS)
	-rm -rf $(BUILD_DIR)

run:
	$(MAKE) clean
	$(MAKE) all
	@emu="$${FLYCAST_BIN:-flycast}"; \
	if ! command -v "$$emu" >/dev/null 2>&1 && [ ! -x "$$emu" ]; then \
		echo "flycast not found: $$emu" >&2; \
		echo "set FLYCAST_BIN to where you keep flycast executable" >&2; \
		exit 127; \
	fi; \
	"$$emu" $(TARGET)
